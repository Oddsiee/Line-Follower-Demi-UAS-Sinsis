#include "track_runner.h"
#include "calibration.h"
#include <stddef.h>

typedef struct {
    uint8_t cnt;
    uint8_t front_cnt;
    uint8_t center_cnt;
    uint8_t left_wing;
    uint8_t right_wing;
    uint8_t left_outer;
    uint8_t right_outer;
    uint8_t left_half;
    uint8_t right_half;

    uint8_t cluster_cnt;
    uint8_t fl;
    uint8_t ll;
    uint8_t fr;
    uint8_t lr;

    uint8_t raw_blk_cnt;
    uint8_t raw_left_blk;
    uint8_t raw_right_blk;
    uint8_t raw_left_wing_blk;
    uint8_t raw_right_wing_blk;
    uint8_t raw_left_half;
    uint8_t raw_right_half;
    uint8_t raw_mid_white;
    uint8_t raw_mid_blk;
    uint8_t raw_front_blk;
    uint8_t raw_front_white;
    uint8_t raw_front_edge_l;
    uint8_t raw_front_edge_r;

    uint8_t adapt_valid;
    uint8_t adapt_front_blk;
    uint8_t adapt_front_white;
    uint8_t adapt_front_edge_l;
    uint8_t adapt_front_edge_r;
    uint8_t adapt_white_clusters;
    uint8_t adapt_blk_clusters;
} TrackFeat_t;

static int32_t clamp_i32(int32_t v, int32_t lo, int32_t hi)
{
    if (v < lo) { return lo; }
    if (v > hi) { return hi; }
    return v;
}

static float clamp_f(float v, float lo, float hi)
{
    if (v < lo) { return lo; }
    if (v > hi) { return hi; }
    return v;
}

static void normalize_polarity_adaptive(const uint16_t raw_blk[SENSOR_COUNT],
                                        uint8_t invert,
                                        bool front_only_stats,
                                        uint16_t line[SENSOR_COUNT])
{
    if (invert == 0U) {
        for (int i = 0; i < SENSOR_COUNT; i++) {
            line[i] = raw_blk[i];
        }
        return;
    }

    uint16_t inv_raw[SENSOR_COUNT];
    uint16_t front_sorted[8];
    for (int i = 0; i < SENSOR_COUNT; i++) {
        inv_raw[i] = (uint16_t)((uint16_t)SENSOR_NORM_MAX - raw_blk[i]);
    }
    for (int i = 0; i < 8; i++) {
        front_sorted[i] = inv_raw[4 + i];
    }
    for (int i = 1; i < 8; i++) {
        uint16_t key = front_sorted[i];
        int j = i - 1;
        while (j >= 0 && front_sorted[j] > key) {
            front_sorted[j + 1] = front_sorted[j];
            j--;
        }
        front_sorted[j + 1] = key;
    }

    uint16_t bg_floor = front_sorted[3];
    uint16_t pk_max = 0U;
    int pk_lo = front_only_stats ? 4 : 0;
    int pk_hi = front_only_stats ? 11 : (SENSOR_COUNT - 1);
    for (int i = pk_lo; i <= pk_hi; i++) {
        if (inv_raw[i] > pk_max) {
            pk_max = inv_raw[i];
        }
    }

    uint16_t span = (pk_max > bg_floor) ? (uint16_t)(pk_max - bg_floor) : 0U;
    if ((span >= 300U) && (pk_max >= 550U) && (bg_floor < 550U)) {
        for (int i = 0; i < SENSOR_COUNT; i++) {
            if (inv_raw[i] <= bg_floor) {
                line[i] = 0U;
            } else if (inv_raw[i] >= pk_max) {
                line[i] = (uint16_t)SENSOR_NORM_MAX;
            } else {
                line[i] = (uint16_t)(((uint32_t)(inv_raw[i] - bg_floor) * (uint32_t)SENSOR_NORM_MAX) / (uint32_t)span);
            }
        }
    } else if (pk_max < 620U) {
        for (int i = 0; i < SENSOR_COUNT; i++) {
            line[i] = 0U;
        }
    } else {
        for (int i = 0; i < SENSOR_COUNT; i++) {
            line[i] = inv_raw[i];
        }
    }
}

static void normalize_step_line(const uint16_t raw_blk[SENSOR_COUNT],
                                uint8_t invert,
                                bool inv_guard,
                                uint16_t line[SENSOR_COUNT])
{
    normalize_polarity_adaptive(raw_blk, invert, inv_guard, line);
    if ((invert != 0U) && inv_guard) {
        for (int i = 0; i <= 3; i++) {
            line[i] = 0U;
        }
        for (int i = 12; i <= 15; i++) {
            line[i] = 0U;
        }
    }
}

static void extract_features(const uint16_t raw_blk[SENSOR_COUNT],
                             const uint16_t line[SENSOR_COUNT],
                             uint16_t line_th,
                             TrackFeat_t *f)
{
    f->cnt            = 0U;
    f->front_cnt      = 0U;
    f->center_cnt     = 0U;
    f->left_wing      = 0U;
    f->right_wing     = 0U;
    f->left_outer     = 0U;
    f->right_outer    = 0U;
    f->left_half      = 0U;
    f->right_half     = 0U;
    f->cluster_cnt    = 0U;
    f->fl             = 0U;
    f->ll             = 0U;
    f->fr             = 0U;
    f->lr             = 0U;
    f->raw_blk_cnt        = 0U;
    f->raw_left_blk       = 0U;
    f->raw_right_blk      = 0U;
    f->raw_left_wing_blk  = 0U;
    f->raw_right_wing_blk = 0U;
    f->raw_left_half      = 0U;
    f->raw_right_half = 0U;
    f->raw_mid_white    = 0U;
    f->raw_mid_blk      = 0U;
    f->raw_front_blk    = 0U;
    f->raw_front_white  = 0U;
    f->raw_front_edge_l     = 0U;
    f->raw_front_edge_r     = 0U;
    f->adapt_valid          = 0U;
    f->adapt_front_blk      = 0U;
    f->adapt_front_white    = 0U;
    f->adapt_front_edge_l   = 0U;
    f->adapt_front_edge_r   = 0U;
    f->adapt_white_clusters = 0U;
    f->adapt_blk_clusters   = 0U;

    bool in_cluster = false;
    uint8_t cur_start = 0U;

    for (uint8_t i = 0U; i < (uint8_t)SENSOR_COUNT; i++) {
        bool active = (line[i] >= line_th);
        if (active) {
            f->cnt++;
            if (i >= 4U && i <= 11U) { f->front_cnt++; }
            if (i >= 5U && i <= 10U) { f->center_cnt++; }
            if (i <= 3U)              { f->left_wing++; }
            if (i >= 12U)             { f->right_wing++; }
            if (i <= 4U)              { f->left_outer++; }
            if (i >= 11U)             { f->right_outer++; }
            if (i < 8U)               { f->left_half++; }
            else                      { f->right_half++; }

            if (!in_cluster) {
                in_cluster = true;
                cur_start  = i;
                f->cluster_cnt++;
                if (f->cluster_cnt == 1U) {
                    f->fl = cur_start;
                }
                f->fr = cur_start;
            }
            if (f->cluster_cnt == 1U) {
                f->ll = i;
            }
            f->lr = i;
        } else {
            in_cluster = false;
        }

        bool rblk = (raw_blk[i] >= line_th);
        if (rblk) {
            f->raw_blk_cnt++;
            if (i <= 3U)  { f->raw_left_wing_blk++; }
            if (i >= 12U) { f->raw_right_wing_blk++; }
            if (i <= 4U)  { f->raw_left_blk++; }
            if (i >= 11U) { f->raw_right_blk++; }
            if (i < 8U)   { f->raw_left_half++; }
            else          { f->raw_right_half++; }
            if (i >= 3U && i <= 12U) { f->raw_mid_blk++; }
            if (i >= 4U && i <= 11U) { f->raw_front_blk++; }
        } else {
            if (i >= 3U && i <= 12U) { f->raw_mid_white++; }
            if (i >= 4U && i <= 11U) { f->raw_front_white++; }
        }
    }
    f->raw_front_edge_l = (raw_blk[4] >= line_th) ? 1U : 0U;
    f->raw_front_edge_r = (raw_blk[11] >= line_th) ? 1U : 0U;

    uint16_t f_min = (uint16_t)SENSOR_NORM_MAX;
    uint16_t f_max = 0U;
    for (uint8_t i = 4U; i <= 11U; i++) {
        if (raw_blk[i] < f_min) { f_min = raw_blk[i]; }
        if (raw_blk[i] > f_max) { f_max = raw_blk[i]; }
    }
    if ((f_max > f_min) && ((uint16_t)(f_max - f_min) >= 220U) && (f_max >= line_th)) {
        f->adapt_valid = 1U;
        uint16_t f_mid = (uint16_t)(((uint32_t)f_min + (uint32_t)f_max) / 2U);
        bool in_w = false;
        bool in_b = false;
        for (uint8_t i = 4U; i <= 11U; i++) {
            if (raw_blk[i] >= f_mid) {
                f->adapt_front_blk++;
                if (!in_b) {
                    in_b = true;
                    f->adapt_blk_clusters++;
                }
                in_w = false;
            } else {
                f->adapt_front_white++;
                if (!in_w) {
                    in_w = true;
                    f->adapt_white_clusters++;
                }
                in_b = false;
            }
        }
        f->adapt_front_edge_l = (raw_blk[4]  >= f_mid) ? 1U : 0U;
        f->adapt_front_edge_r = (raw_blk[11] >= f_mid) ? 1U : 0U;
    }
}

static int16_t weighted_pos_range(const uint16_t line[SENSOR_COUNT], int lo, int hi, uint16_t line_th, bool *ok)
{
    int32_t sum_w  = 0;
    int32_t sum_iw = 0;

    if (lo < 0) { lo = 0; }
    if (hi >= SENSOR_COUNT) { hi = SENSOR_COUNT - 1; }

    for (int i = lo; i <= hi; i++) {
        uint16_t val = line[i];
        if (val >= line_th) {
            sum_w  += (int32_t)val;
            sum_iw += (int32_t)val * i;
        }
    }

    if (sum_w <= 0) {
        if (ok != NULL) { *ok = false; }
        return 0;
    }

    int32_t pos = ((sum_iw * SENSOR_POS_SCALE) / sum_w) - SENSOR_POS_MAX;
    pos = clamp_i32(pos, -SENSOR_POS_MAX, SENSOR_POS_MAX);
    if (ok != NULL) { *ok = true; }
    return (int16_t)pos;
}

static int16_t compute_edge_black_r(const uint16_t raw_blk[SENSOR_COUNT], const TrackFeat_t *f)
{
    if (f->raw_blk_cnt >= 14U) {
        return -5500;
    }
    for (int i = 0; i < (SENSOR_COUNT - 1); i++) {
        if (raw_blk[i] >= 500U && raw_blk[i + 1] >= 400U) {
            if (i > 0 && raw_blk[i - 1] < 500U) {
                float denom = (float)(raw_blk[i] - raw_blk[i - 1]);
                float frac  = (denom > 1.0f) ? ((500.0f - (float)raw_blk[i - 1]) / denom) : 0.0f;
                float edge_idx = (float)(i - 1) + frac;
                return (int16_t)clamp_i32((int32_t)(edge_idx * 1000.0f) - SENSOR_POS_MAX,
                                          -SENSOR_POS_MAX, SENSOR_POS_MAX);
            }
            return -5500;
        }
    }
    if (raw_blk[SENSOR_COUNT - 1] >= 500U) {
        if (raw_blk[SENSOR_COUNT - 2] < 500U) {
            float denom = (float)(raw_blk[SENSOR_COUNT - 1] - raw_blk[SENSOR_COUNT - 2]);
            float frac  = (denom > 1.0f) ? ((500.0f - (float)raw_blk[SENSOR_COUNT - 2]) / denom) : 0.0f;
            float edge_idx = (float)(SENSOR_COUNT - 2) + frac;
            return (int16_t)clamp_i32((int32_t)(edge_idx * 1000.0f) - SENSOR_POS_MAX,
                                      -SENSOR_POS_MAX, SENSOR_POS_MAX);
        }
        return 7500;
    }
    return 5500;
}

static int16_t compute_edge_black_l(const uint16_t raw_blk[SENSOR_COUNT], const TrackFeat_t *f)
{
    if (f->raw_blk_cnt >= 14U) {
        return 5500;
    }
    for (int i = SENSOR_COUNT - 1; i >= 1; i--) {
        if (raw_blk[i] >= 500U && raw_blk[i - 1] >= 400U) {
            if (i < (SENSOR_COUNT - 1) && raw_blk[i + 1] < 500U) {
                float denom = (float)(raw_blk[i] - raw_blk[i + 1]);
                float frac  = (denom > 1.0f) ? ((500.0f - (float)raw_blk[i + 1]) / denom) : 0.0f;
                float edge_idx = (float)(i + 1) - frac;
                return (int16_t)clamp_i32((int32_t)(edge_idx * 1000.0f) - SENSOR_POS_MAX,
                                          -SENSOR_POS_MAX, SENSOR_POS_MAX);
            }
            return 5500;
        }
    }
    if (raw_blk[0] >= 500U) {
        if (raw_blk[1] < 500U) {
            float denom = (float)(raw_blk[0] - raw_blk[1]);
            float frac  = (denom > 1.0f) ? ((500.0f - (float)raw_blk[1]) / denom) : 0.0f;
            float edge_idx = 1.0f - frac;
            return (int16_t)clamp_i32((int32_t)(edge_idx * 1000.0f) - SENSOR_POS_MAX,
                                      -SENSOR_POS_MAX, SENSOR_POS_MAX);
        }
        return -7500;
    }
    return -5500;
}

static int16_t bias_pos_in_range(const uint16_t line[SENSOR_COUNT],
                                 int win_lo,
                                 int win_hi,
                                 bool bias_right,
                                 uint16_t line_th,
                                 bool *ok)
{
    int first_lo = -1, first_hi = -1;
    int last_lo  = -1, last_hi  = -1;
    bool in_cluster = false;
    int cur_lo = -1;

    if (win_lo < 0) { win_lo = 0; }
    if (win_hi >= SENSOR_COUNT) { win_hi = SENSOR_COUNT - 1; }

    uint16_t peak = 0U;
    for (int i = win_lo; i <= win_hi; i++) {
        if (line[i] > peak) {
            peak = line[i];
        }
    }
    uint16_t eff_th = line_th;
    if (peak >= 700U) {
        uint16_t half_pk = (uint16_t)(peak / 2U);
        if (half_pk > eff_th) {
            eff_th = half_pk;
        }
    }

    for (int i = win_lo; i <= win_hi; i++) {
        if (line[i] >= eff_th) {
            if (!in_cluster) {
                in_cluster = true;
                cur_lo = i;
                if (first_lo < 0) {
                    first_lo = cur_lo;
                }
                last_lo = cur_lo;
            }
            if (first_lo == cur_lo) {
                first_hi = i;
            }
            last_hi = i;
        } else {
            in_cluster = false;
        }
    }

    if (first_lo < 0) {
        if (ok != NULL) { *ok = false; }
        return 0;
    }

    if (bias_right) {
        int lo = last_hi - 2;
        if (lo < last_lo) { lo = last_lo; }
        return weighted_pos_range(line, lo, last_hi, eff_th, ok);
    } else {
        int hi = first_lo + 2;
        if (hi > first_hi) { hi = first_hi; }
        return weighted_pos_range(line, first_lo, hi, eff_th, ok);
    }
}

static int16_t compute_position(TrackFollowMode_t mode,
                                const uint16_t raw_blk[SENSOR_COUNT],
                                const uint16_t line[SENSOR_COUNT],
                                const TrackFeat_t *f,
                                uint16_t line_th,
                                bool front_only,
                                bool *vis)
{
    bool ok = false;
    int16_t pos = 0;

    switch (mode) {
    case FM_BIAS_LEFT:
    case FM_BIAS_RIGHT: {
        bool bias_right = (mode == FM_BIAS_RIGHT);
        if (front_only) {
            pos = weighted_pos_range(line, 5, 10, line_th, &ok);
            if (!ok) {
                pos = weighted_pos_range(line, 4, 11, line_th, &ok);
            }
        } else if (f->center_cnt > 0U) {
            /* Single continuous sharp corner away from bias side: follow the bend
               instead of clinging to the opposite edge of the center window. */
            if (bias_right && f->left_wing >= 2U && f->right_outer == 0U &&
                f->cluster_cnt == 1U && line[4] >= line_th && line[3] >= line_th) {
                pos = weighted_pos_range(line, 0, 11, line_th, &ok);
            } else if (!bias_right && f->right_wing >= 2U && f->left_outer == 0U &&
                       f->cluster_cnt == 1U && line[11] >= line_th && line[12] >= line_th) {
                pos = weighted_pos_range(line, 4, SENSOR_COUNT - 1, line_th, &ok);
            } else {
                int win_lo = (line[4] >= line_th && line[3] >= line_th) ? 3 : 4;
                int win_hi = (line[11] >= line_th && line[12] >= line_th) ? 12 : 11;
                pos = bias_pos_in_range(line, win_lo, win_hi, bias_right, line_th, &ok);
            }
        } else if (f->cnt > 0U) {
            pos = bias_pos_in_range(line, 0, SENSOR_COUNT - 1, bias_right, line_th, &ok);
        }
        *vis = ok;
        return pos;
    }

    case FM_STRAIGHT_LOCK:
        if (front_only) {
            if (f->front_cnt >= 6U) {
                *vis = true;
                return 0;
            }
            pos = weighted_pos_range(line, 4, 11, line_th, &ok);
            if (ok && f->front_cnt >= 4U) {
                pos = (int16_t)(((int32_t)pos * 7) / 10);
            }
            *vis = ok;
            return pos;
        }
        if (f->cnt >= 6U) {
            *vis = true;
            return 0;
        }
        if (f->center_cnt > 0U) {
            int lo = (line[4] >= line_th && line[3] >= line_th) ? 3 : 4;
            int hi = (line[11] >= line_th && line[12] >= line_th) ? 12 : 11;
            pos = weighted_pos_range(line, lo, hi, line_th, &ok);
        } else if (f->cnt > 0U) {
            pos = weighted_pos_range(line, 0, SENSOR_COUNT - 1, line_th, &ok);
        }
        if (ok && f->cnt >= 4U) {
            pos = (int16_t)(((int32_t)pos * 7) / 10);
        }
        *vis = ok;
        return pos;

    case FM_EDGE_BLACK_R:
        *vis = true;
        return compute_edge_black_r(raw_blk, f);

    case FM_EDGE_BLACK_L:
        *vis = true;
        return compute_edge_black_l(raw_blk, f);

    case FM_CENTER:
    default:
        if (front_only) {
            pos = weighted_pos_range(line, 5, 10, line_th, &ok);
            if (!ok) {
                pos = weighted_pos_range(line, 4, 11, line_th, &ok);
            }
        } else if (f->center_cnt > 0U) {
            int lo = (line[4] >= line_th && line[3] >= line_th) ? 3 : 4;
            int hi = (line[11] >= line_th && line[12] >= line_th) ? 12 : 11;
            if ((f->left_wing >= 2U) && (f->right_outer == 0U) && (lo == 3)) {
                lo = 0;
            } else if ((f->right_wing >= 2U) && (f->left_outer == 0U) && (hi == 12)) {
                hi = SENSOR_COUNT - 1;
            }
            pos = weighted_pos_range(line, lo, hi, line_th, &ok);
        } else if (f->cnt > 0U) {
            pos = weighted_pos_range(line, 0, SENSOR_COUNT - 1, line_th, &ok);
        }
        *vis = ok;
        return pos;
    }
}

static void classify_junction(const TrackFeat_t *f,
                              bool *is_left,
                              bool *is_right,
                              bool *is_t)
{
    *is_t     = ((f->left_outer >= 2U && f->right_outer >= 2U) ||
                 (f->cnt >= 6U && f->left_outer >= 2U && f->right_outer >= 1U && f->right_half >= 2U) ||
                 (f->cnt >= 6U && f->right_outer >= 2U && f->left_outer >= 1U && f->left_half >= 2U) ||
                 (f->cnt >= 7U && f->left_half >= 3U && f->right_half >= 3U));
    *is_left  = (((f->left_half >= 4U && f->left_wing >= 1U) ||
                  (f->left_wing >= 2U && f->left_half >= 3U)) &&
                 (f->right_wing == 0U));
    *is_right = (((f->right_half >= 4U && f->right_wing >= 1U) ||
                  (f->right_wing >= 2U && f->right_half >= 3U)) &&
                 (f->left_wing == 0U));
}

static bool eval_trigger_cond(TrackTrigger_t trig, const Params_t *params, const TrackFeat_t *f, float *req_debounce)
{
    bool is_left  = false;
    bool is_right = false;
    bool is_t     = false;
    classify_junction(f, &is_left, &is_right, &is_t);

    *req_debounce = (float)Params_GetTrigDebMs(params);

    switch (trig) {
    case TRIG_LEFT:
        return (is_left && !is_t);
    case TRIG_RIGHT:
        return (is_right && !is_t);
    case TRIG_T_OR_CROSS:
        return is_t;
    case TRIG_LEFT_OR_T:
        return (is_left || is_t);
    case TRIG_RIGHT_OR_T:
        return (is_right || is_t);
    case TRIG_T_OR_SPLIT:
        return (is_t || f->cluster_cnt >= 2U);
    case TRIG_ALL_BLACK:
        return (f->cnt >= 10U);
    case TRIG_ENTER_INVERT: {
        bool full_enter  = (f->raw_blk_cnt >= 8U && f->raw_front_blk >= 5U &&
                            f->raw_left_blk >= 2U && f->raw_right_blk >= 2U &&
                            (f->raw_mid_white >= 1U || f->adapt_front_white >= 1U));
        bool front_enter_static = (f->raw_front_blk >= 5U &&
                                   f->raw_front_white >= 1U && f->raw_front_white <= 3U &&
                                   f->raw_front_edge_l == 1U && f->raw_front_edge_r == 1U &&
                                   f->raw_mid_white >= 1U);
        bool front_enter_adapt  = (f->adapt_valid != 0U &&
                                   f->adapt_front_blk >= 5U &&
                                   f->adapt_front_white >= 1U && f->adapt_front_white <= 3U &&
                                   f->adapt_front_edge_l == 1U && f->adapt_front_edge_r == 1U &&
                                   f->adapt_white_clusters == 1U);
        bool shoulder_enter = ((f->raw_front_blk >= 5U || (f->adapt_valid != 0U && f->adapt_front_blk >= 5U)) &&
                               f->raw_left_wing_blk >= 1U && f->raw_right_wing_blk >= 1U);
        bool solid_enter = (f->raw_blk_cnt >= 10U && f->raw_front_blk >= 7U);
        float inv_deb = (float)Params_GetInvDebMs(params);
        float front_deb = (inv_deb < 4.0f) ? 4.0f : inv_deb;
        *req_debounce = (full_enter || shoulder_enter || solid_enter) ? inv_deb : front_deb;
        return (full_enter || front_enter_static || front_enter_adapt || shoulder_enter || solid_enter);
    }
    case TRIG_EXIT_INVERT: {
        *req_debounce = (float)Params_GetInvDebMs(params);
        bool full_exit  = ((SENSOR_COUNT - (int)f->raw_blk_cnt) >= 9 &&
                           f->raw_left_blk <= 1U && f->raw_right_blk <= 1U && f->raw_mid_blk >= 1U);
        bool front_exit = (f->raw_front_white >= 5U &&
                           f->raw_front_blk >= 1U && f->raw_front_blk <= 3U &&
                           f->raw_front_edge_l == 0U && f->raw_front_edge_r == 0U &&
                           f->raw_mid_blk >= 1U);
        bool front_exit_adapt = (f->adapt_valid != 0U &&
                                 f->adapt_front_white >= 5U &&
                                 f->adapt_front_blk >= 1U && f->adapt_front_blk <= 3U &&
                                 f->adapt_front_edge_l == 0U && f->adapt_front_edge_r == 0U &&
                                 f->adapt_blk_clusters == 1U);
        return (full_exit || front_exit || front_exit_adapt);
    }
    case TRIG_SPLIT:
        return (f->cluster_cnt >= 2U);
    case TRIG_SOLID_RIGHT:
        *req_debounce = TRACK_EDGE_DEBOUNCE_MS;
        return (f->raw_right_half >= 6U && f->raw_left_blk == 0U);
    case TRIG_SOLID_LEFT:
        *req_debounce = TRACK_EDGE_DEBOUNCE_MS;
        return (f->raw_left_half >= 6U && f->raw_right_blk == 0U);
    case TRIG_EDGE_EXIT:
        *req_debounce = TRACK_EDGE_DEBOUNCE_MS;
        return (f->raw_blk_cnt >= 1U && f->raw_blk_cnt <= 4U &&
                f->raw_left_blk <= 1U && f->raw_right_blk <= 1U);
    case TRIG_LINE_LOST:
    case TRIG_CLEAN_LINE:
    case TRIG_NONE:
    default:
        return false;
    }
}

static bool is_junction_trigger(TrackTrigger_t trig)
{
    switch (trig) {
    case TRIG_LEFT:
    case TRIG_RIGHT:
    case TRIG_T_OR_CROSS:
    case TRIG_LEFT_OR_T:
    case TRIG_RIGHT_OR_T:
    case TRIG_T_OR_SPLIT:
    case TRIG_SPLIT:
    case TRIG_ALL_BLACK:
        return true;
    default:
        return false;
    }
}

static bool is_trigger_clear(TrackTrigger_t trig, const Params_t *params, const TrackFeat_t *f)
{
    float dummy = 0.0f;
    if (eval_trigger_cond(trig, params, f, &dummy)) {
        return false;
    }
    switch (trig) {
    case TRIG_LEFT:
    case TRIG_LEFT_OR_T:
        return (f->left_wing == 0U);
    case TRIG_RIGHT:
    case TRIG_RIGHT_OR_T:
        return (f->right_wing == 0U);
    case TRIG_T_OR_CROSS:
        return (f->left_outer == 0U || f->right_outer == 0U);
    default:
        return true;
    }
}

static int32_t compute_step_base(const Params_t *params, const TrackStep_t *step)
{
    int32_t base_spd = clamp_i32((int32_t)params->base_speed, SIMPLE_MIN_SPEED, MOTOR_CMD_MAX);
    int32_t sb = (base_spd * (int32_t)step->speed_pct) / 100;
    return clamp_i32(sb, SIMPLE_MIN_SPEED, MOTOR_CMD_MAX);
}

static int32_t compute_spin_spd(const Params_t *params)
{
    return clamp_i32((int32_t)Params_GetSpinSpeed(params), 180, MOTOR_CMD_MAX);
}

static float cp_confirm_dist_cm(TrackCheckpoint_t cp)
{
    switch (cp) {
    case TRACK_CP_1: return 15.0f;
    case TRACK_CP_2: return 10.0f;
    case TRACK_CP_3: return 10.0f;
    case TRACK_CP_4: return 5.0f;
    case TRACK_CP_START:
    default:         return 0.0f;
    }
}

static void advance_step(TrackRunner_t *tr)
{
    uint8_t prev_inv = 0U;
    if (tr->step_idx < tr->step_count) {
        prev_inv = tr->steps[tr->step_idx].invert;
        TrackCheckpoint_t done_cp = tr->steps[tr->step_idx].cp;
        if ((uint8_t)done_cp > (uint8_t)tr->last_cp) {
            tr->last_cp = done_cp;
        }
    }
    tr->step_idx++;
    if (tr->step_idx >= tr->step_count) {
        tr->state = TRACK_ST_FINISHED;
        return;
    }
    tr->inv_entry_guard    = (prev_inv == 0U && tr->steps[tr->step_idx].invert != 0U) ? 1U : 0U;
    tr->inv_guard_clear_ms = 0.0f;
    if (tr->inv_entry_guard != 0U) {
        tr->last_pos = 0;
    }
    tr->step_dist_cm  = 0.0f;
    tr->clean_dist_cm = 0.0f;
    tr->trig_hold_ms  = 0.0f;
    tr->trig_armed    = 0U;
    tr->trig_clear_ms = 0.0f;
    tr->lost_ms       = 0.0f;
    tr->vis_hold_ms   = 0.0f;
    tr->spin_burst_ms = 0.0f;
    tr->last_wing_dir = 0;
    tr->wing_decay_ms = 0.0f;
    tr->state         = TRACK_ST_FOLLOW;
}

static void begin_action(TrackRunner_t *tr, const Params_t *params, const TrackStep_t *step)
{
    if (step->action == ACT_NONE) {
        advance_step(tr);
        return;
    }
    float push_scale   = (float)Params_GetPushScalePct(params) / 100.0f;
    tr->state          = TRACK_ST_ACTION;
    tr->act_phase      = 0U;
    tr->act_saw_clear  = 0U;
    tr->act_elapsed_ms = 0.0f;
    tr->act_push_ms    = ((step->action_ms > 0U) ? (float)step->action_ms : 40.0f) * push_scale;
}

static void run_zone_follow(TrackRunner_t *tr,
                            const Params_t *params,
                            int16_t pos,
                            int32_t step_base,
                            int16_t *out_l,
                            int16_t *out_r)
{
    int32_t max_spd  = clamp_i32((int32_t)params->max_speed, step_base, MOTOR_CMD_MAX);
    int32_t abs_pos  = (pos < 0) ? -(int32_t)pos : (int32_t)pos;

    uint8_t slow_pct   = Params_GetTurnSlow(params);
    int32_t turn_floor = (step_base * (100 - (int32_t)slow_pct)) / 100;
    if ((slow_pct > 0U) && (step_base >= SIMPLE_MIN_TURN_FLOOR) && (turn_floor < SIMPLE_MIN_TURN_FLOOR)) {
        turn_floor = SIMPLE_MIN_TURN_FLOOR;
    }

    int32_t turn_outer = clamp_i32(step_base - (((step_base - turn_floor) * 35) / 100),
                                   SIMPLE_MIN_SPEED, max_spd);

    int32_t outer;
    int32_t inner;

    int32_t rev_lim = clamp_i32((int32_t)Params_GetRevPwm(params), 100, 450);

    if (abs_pos <= 500) {
        outer = step_base;
        inner = step_base;
    } else if (abs_pos <= 1500) {
        outer = step_base;
        inner = (step_base * 65) / 100;
    } else if (abs_pos <= 2600) {
        outer = turn_outer;
        inner = (step_base * 25) / 100;
    } else if (abs_pos <= 3600) {
        outer = turn_outer;
        inner = 0;
    } else {
        int32_t sharp_outer = (turn_outer < TRACK_OUTER_SHARP_MIN) ? TRACK_OUTER_SHARP_MIN : turn_outer;
        outer = clamp_i32(sharp_outer, SIMPLE_MIN_SPEED, max_spd);
        int32_t rev_cap = (outer * 80) / 100;
        if (rev_cap > rev_lim) {
            rev_cap = rev_lim;
        }
        inner = -rev_cap;
    }

    int32_t l;
    int32_t r;
    if (pos > 0) {
        l = outer;
        r = inner;
    } else if (pos < 0) {
        l = inner;
        r = outer;
    } else {
        l = step_base;
        r = step_base;
    }

    tr->eff_speed = (int16_t)outer;
    *out_l = (int16_t)clamp_i32(l, -rev_lim, max_spd);
    *out_r = (int16_t)clamp_i32(r, -rev_lim, max_spd);
}

static void apply_motor_trim(const Params_t *params, int16_t *l, int16_t *r)
{
    int32_t trim = (int32_t)Params_GetMotorTrim(params);
    if ((trim != 0) && (*l > 0) && (*r > 0)) {
        int32_t dl = trim / 2;
        int32_t dr = trim - dl;
        *l = (int16_t)clamp_i32((int32_t)(*l) + dl, 0, MOTOR_CMD_MAX);
        *r = (int16_t)clamp_i32((int32_t)(*r) - dr, 0, MOTOR_CMD_MAX);
    }
}

static void run_action(TrackRunner_t *tr,
                       const Params_t *params,
                       const TrackStep_t *step,
                       const uint16_t raw_blk[SENSOR_COUNT],
                       const uint16_t line[SENSOR_COUNT],
                       const TrackFeat_t *f,
                       float dt_ms,
                       TrackRunner_Out_t *out)
{
    int32_t step_base = compute_step_base(params, step);
    int32_t spin_spd  = compute_spin_spd(params);
    float   push_scale = (float)Params_GetPushScalePct(params) / 100.0f;
    float   turn_min   = (float)Params_GetTurnMinMs(params);

    tr->act_elapsed_ms += dt_ms;

    switch (step->action) {
    case ACT_STRAIGHT: {
        float dur = ((step->action_ms > 0U) ? (float)step->action_ms : 70.0f) * push_scale;
        int16_t fwd = (int16_t)clamp_i32((step_base * 80) / 100, SIMPLE_MIN_SPEED, MOTOR_CMD_MAX);
        out->left  = fwd;
        out->right = fwd;
        if (tr->act_elapsed_ms >= dur) {
            advance_step(tr);
        }
        break;
    }

    case ACT_TURN_LEFT:
    case ACT_TURN_RIGHT: {
        bool is_left = (step->action == ACT_TURN_LEFT);
        if (tr->act_phase == 0U) {
            int16_t push_spd = (int16_t)clamp_i32((step_base * 75) / 100, SIMPLE_MIN_SPEED, MOTOR_CMD_MAX);
            out->left  = push_spd;
            out->right = push_spd;
            if (tr->act_elapsed_ms >= tr->act_push_ms) {
                tr->act_phase      = 1U;
                tr->act_elapsed_ms = 0.0f;
                tr->act_saw_clear  = (f->center_cnt == 0U) ? 1U : 0U;
            }
        } else {
            if (f->center_cnt == 0U) {
                tr->act_saw_clear = 1U;
            }
            out->left  = (int16_t)(is_left ? -spin_spd : spin_spd);
            out->right = (int16_t)(is_left ? spin_spd : -spin_spd);

            bool relock = (f->center_cnt >= 1U) &&
                          ((tr->act_saw_clear != 0U) || (tr->act_elapsed_ms >= 140.0f)) &&
                          ((f->cnt <= 7U) || (tr->act_elapsed_ms >= 220.0f));
            if ((tr->act_elapsed_ms >= turn_min && relock) ||
                (tr->act_elapsed_ms >= TRACK_TURN_TIMEOUT_MS)) {
                tr->last_pos      = 0;
                tr->last_wing_dir = 0;
                tr->eff_speed     = (int16_t)spin_spd;
                advance_step(tr);
            }
        }
        break;
    }

    case ACT_UTURN_LEFT:
    case ACT_UTURN_RIGHT: {
        bool is_left = (step->action == ACT_UTURN_LEFT);
        out->left  = (int16_t)(is_left ? -spin_spd : spin_spd);
        out->right = (int16_t)(is_left ? spin_spd : -spin_spd);
        if ((tr->act_elapsed_ms >= TRACK_UTURN_MIN_MS && f->center_cnt >= 1U) ||
            (tr->act_elapsed_ms >= TRACK_UTURN_TIMEOUT_MS)) {
            tr->last_pos      = 0;
            tr->last_wing_dir = 0;
            tr->eff_speed     = (int16_t)spin_spd;
            advance_step(tr);
        }
        break;
    }

    case ACT_KEEP_LEFT:
    case ACT_KEEP_RIGHT: {
        float dur = (step->action_ms > 0U) ? (float)step->action_ms : 140.0f;
        TrackFollowMode_t fm = (step->action == ACT_KEEP_LEFT) ? FM_BIAS_LEFT : FM_BIAS_RIGHT;
        bool vis = false;
        int16_t pos = compute_position(fm, raw_blk, line, f, Params_GetLineTh(params), false, &vis);
        if (!vis) {
            pos = tr->last_pos;
        } else {
            tr->last_pos = pos;
        }
        out->pos = pos;
        run_zone_follow(tr, params, pos, step_base, &out->left, &out->right);
        if (tr->act_elapsed_ms >= dur) {
            advance_step(tr);
        }
        break;
    }

    case ACT_FINISH_STOP: {
        float push_ms  = (step->action_ms > 0U) ? (float)step->action_ms : 120.0f;
        float coast_ms = push_ms + TRACK_FINISH_COAST_MS;
        float brake_ms = coast_ms + TRACK_FINISH_BRAKE_MS;
        if (tr->act_elapsed_ms < push_ms) {
            int16_t fwd = (int16_t)((step_base * 50) / 100);
            out->left  = fwd;
            out->right = fwd;
        } else if (tr->act_elapsed_ms < coast_ms) {
            out->left  = 0;
            out->right = 0;
            out->brake = 0U;
        } else if (tr->act_elapsed_ms < brake_ms) {
            out->left  = 0;
            out->right = 0;
            out->brake = 1U;
        } else {
            out->left  = 0;
            out->right = 0;
            out->brake = 0U;
            tr->state  = TRACK_ST_FINISHED;
        }
        break;
    }

    case ACT_NONE:
    default:
        advance_step(tr);
        break;
    }
}

void TrackRunner_Prepare(TrackRunner_t *tr,
                         const Params_t *params,
                         TrackArena_t arena,
                         TrackCheckpoint_t start_cp)
{
    if (tr == NULL) {
        return;
    }
    tr->arena          = arena;
    tr->start_cp       = ((uint8_t)start_cp < (uint8_t)TRACK_CP_COUNT) ? start_cp : TRACK_CP_START;
    tr->steps          = TrackMap_GetSteps(arena, &tr->step_count);
    tr->step_idx       = TrackMap_GetCheckpointIndex(arena, tr->start_cp);
    if (tr->step_idx >= tr->step_count) {
        tr->step_idx = 0U;
    }
    tr->last_cp        = tr->start_cp;
    tr->state          = TRACK_ST_IDLE;
    tr->act_phase      = 0U;
    tr->act_saw_clear  = 0U;
    tr->act_elapsed_ms = 0.0f;
    tr->act_push_ms    = 40.0f;
    tr->step_dist_cm   = 0.0f;
    tr->clean_dist_cm  = 0.0f;
    tr->trig_hold_ms       = 0.0f;
    tr->trig_armed         = 0U;
    tr->trig_clear_ms      = 0.0f;
    tr->inv_entry_guard    = 0U;
    tr->inv_guard_clear_ms = 0.0f;
    tr->lost_ms            = 0.0f;
    tr->vis_hold_ms    = 0.0f;
    tr->spin_burst_ms  = 0.0f;
    tr->elapsed_ms_acc = 0.0f;
    tr->elapsed_ms     = 0U;
    tr->eff_speed      = 0;
    tr->last_pos       = 0;
    tr->last_wing_dir  = 0;
    tr->wing_decay_ms  = 0.0f;
    (void)params;
}

void TrackRunner_Start(TrackRunner_t *tr, const Params_t *params)
{
    if (tr == NULL) {
        return;
    }
    TrackRunner_Prepare(tr, params, tr->arena, tr->start_cp);
    if (tr->start_cp == TRACK_CP_START || tr->start_cp == TRACK_CP_1) {
        tr->state = TRACK_ST_LAUNCH;
    } else {
        tr->state = TRACK_ST_FOLLOW;
    }
}

void TrackRunner_Stop(TrackRunner_t *tr)
{
    if (tr == NULL) {
        return;
    }
    tr->state     = TRACK_ST_IDLE;
    tr->eff_speed = 0;
}

void TrackRunner_Step(TrackRunner_t *tr,
                      const Params_t *params,
                      const uint16_t raw_adc[SENSOR_COUNT],
                      float dt_ms,
                      bool running,
                      TrackRunner_Out_t *out)
{
    if (out == NULL) {
        return;
    }
    out->state         = TRACK_ST_IDLE;
    out->left          = 0;
    out->right         = 0;
    out->brake         = 0U;
    out->active_invert = 0U;
    out->step_idx      = 0U;
    out->step_count    = 0U;
    out->last_cp       = TRACK_CP_START;
    out->step_label    = "";
    out->pos           = 0;
    out->elapsed_ms    = 0U;
    out->step_dist_cm  = 0U;
    out->inv_guard     = 0U;

    if ((tr == NULL) || (params == NULL) || (raw_adc == NULL) || (tr->steps == NULL) || (tr->step_count == 0U)) {
        return;
    }

    uint16_t idx = (tr->step_idx < tr->step_count) ? tr->step_idx : (uint16_t)(tr->step_count - 1U);
    const TrackStep_t *step = &tr->steps[idx];

    Params_t p_black = *params;
    p_black.invert = 0U;

    uint16_t raw_blk[SENSOR_COUNT];
    uint16_t line[SENSOR_COUNT];
    Calib_Normalize(&p_black, raw_adc, raw_blk);
    normalize_step_line(raw_blk, step->invert, (tr->inv_entry_guard != 0U), line);

    for (int i = 0; i < SENSOR_COUNT; i++) {
        out->line_norm[i] = line[i];
    }

    uint16_t line_th = Params_GetLineTh(params);

    TrackFeat_t feat;
    extract_features(raw_blk, line, line_th, &feat);

    float dt = clamp_f(dt_ms, 0.5f, 50.0f);

    if (!running) {
        bool vis = false;
        int16_t pos = compute_position(step->follow_mode, raw_blk, line, &feat, line_th, false, &vis);
        out->state         = tr->state;
        out->active_invert = step->invert;
        out->step_idx      = idx;
        out->step_count    = tr->step_count;
        out->last_cp       = tr->last_cp;
        out->step_label    = step->label;
        out->pos           = pos;
        out->elapsed_ms    = tr->elapsed_ms;
        out->step_dist_cm  = (tr->step_dist_cm > 0.0f) ? (uint16_t)(tr->step_dist_cm + 0.5f) : 0U;
        out->inv_guard     = tr->inv_entry_guard;
        return;
    }

    if (tr->state == TRACK_ST_FINISHED || tr->state == TRACK_ST_LOST_STOP) {
        out->state         = tr->state;
        out->active_invert = step->invert;
        out->step_idx      = idx;
        out->step_count    = tr->step_count;
        out->last_cp       = tr->last_cp;
        out->step_label    = step->label;
        out->elapsed_ms    = tr->elapsed_ms;
        out->step_dist_cm  = (tr->step_dist_cm > 0.0f) ? (uint16_t)(tr->step_dist_cm + 0.5f) : 0U;
        out->inv_guard     = tr->inv_entry_guard;
        return;
    }

    if (tr->state == TRACK_ST_IDLE) {
        tr->state = TRACK_ST_FOLLOW;
    }

    tr->elapsed_ms_acc += dt;
    tr->elapsed_ms      = (uint32_t)tr->elapsed_ms_acc;

    if (tr->state == TRACK_ST_LAUNCH) {
        int32_t step_base = compute_step_base(params, step);
        int16_t fwd = (int16_t)clamp_i32((step_base * TRACK_LAUNCH_SPEED_PCT) / 100,
                                         SIMPLE_MIN_SPEED, MOTOR_CMD_MAX);
        tr->act_elapsed_ms += dt;
        out->left  = fwd;
        out->right = fwd;
        out->pos   = 0;

        if (tr->act_elapsed_ms >= TRACK_LAUNCH_MIN_MS) {
            if (feat.cnt >= 1U) {
                tr->trig_hold_ms += dt;
                if (tr->trig_hold_ms >= TRACK_LAUNCH_CONFIRM_MS) {
                    bool vis = false;
                    tr->trig_hold_ms   = 0.0f;
                    tr->act_elapsed_ms = 0.0f;
                    tr->lost_ms        = 0.0f;
                    tr->vis_hold_ms    = 0.0f;
                    tr->spin_burst_ms  = 0.0f;
                    tr->eff_speed      = fwd;
                    tr->last_pos       = compute_position(step->follow_mode, raw_blk, line, &feat, line_th, false, &vis);
                    tr->state          = TRACK_ST_FOLLOW;
                }
            } else {
                tr->trig_hold_ms = 0.0f;
            }
        }

        if (tr->state == TRACK_ST_LAUNCH && tr->act_elapsed_ms >= TRACK_LAUNCH_TIMEOUT_MS) {
            out->left  = 0;
            out->right = 0;
            out->brake = 0U;
            tr->state  = TRACK_ST_LOST_STOP;
        }
    }

    if (tr->state == TRACK_ST_ACTION) {
        run_action(tr, params, step, raw_blk, line, &feat, dt, out);
    }

    if (tr->state == TRACK_ST_FOLLOW && tr->step_idx < tr->step_count) {
        if (tr->step_idx != idx) {
            idx  = tr->step_idx;
            step = &tr->steps[idx];
            normalize_step_line(raw_blk, step->invert, (tr->inv_entry_guard != 0U), line);
            for (int i = 0; i < SENSOR_COUNT; i++) {
                out->line_norm[i] = line[i];
            }
            extract_features(raw_blk, line, line_th, &feat);
        }

        if (tr->inv_entry_guard != 0U) {
            if (feat.raw_left_wing_blk >= 4U && feat.raw_right_wing_blk >= 4U) {
                tr->inv_guard_clear_ms += dt;
                if (tr->inv_guard_clear_ms >= 8.0f) {
                    tr->inv_entry_guard = 0U;
                }
            } else {
                tr->inv_guard_clear_ms = 0.0f;
            }
            if (tr->step_dist_cm >= 10.0f) {
                tr->inv_entry_guard = 0U;
            }
        }

        if (tr->inv_entry_guard != 0U) {
            tr->last_wing_dir = 0;
            tr->wing_decay_ms = 0.0f;
        } else if (feat.left_wing >= 1U && feat.right_wing == 0U &&
                   (feat.center_cnt == 0U || feat.left_wing >= 2U || feat.left_outer >= 2U)) {
            tr->last_wing_dir = -1;
            tr->wing_decay_ms = 0.0f;
        } else if (feat.right_wing >= 1U && feat.left_wing == 0U &&
                   (feat.center_cnt == 0U || feat.right_wing >= 2U || feat.right_outer >= 2U)) {
            tr->last_wing_dir = 1;
            tr->wing_decay_ms = 0.0f;
        } else if (feat.center_cnt >= 1U && feat.left_wing == 0U && feat.right_wing == 0U) {
            tr->wing_decay_ms += dt;
            if (tr->wing_decay_ms >= 50.0f) {
                tr->last_wing_dir = 0;
            }
        }

        bool vis = false;
        int16_t pos = compute_position(step->follow_mode, raw_blk, line, &feat, line_th, (tr->inv_entry_guard != 0U), &vis);
        int32_t step_base = compute_step_base(params, step);

        if (tr->trig_armed == 0U) {
            if (!is_junction_trigger(step->trigger)) {
                tr->trig_armed = 1U;
            } else if (is_trigger_clear(step->trigger, params, &feat)) {
                tr->trig_clear_ms += dt;
                if (tr->trig_clear_ms >= TRACK_TRIG_CLEAR_MS) {
                    tr->trig_armed = 1U;
                }
            } else {
                tr->trig_clear_ms = 0.0f;
            }
        }

        bool trig_fired = false;
        if (tr->step_dist_cm >= (float)step->min_dist) {
            if (step->trigger == TRIG_LINE_LOST) {
                float lost_th = (step->action_ms > 0U) ? (float)step->action_ms : 90.0f;
                if (!vis && tr->lost_ms >= lost_th) {
                    trig_fired = true;
                }
            } else if (step->trigger == TRIG_CLEAN_LINE) {
                if (tr->clean_dist_cm >= (float)step->min_dist) {
                    trig_fired = true;
                }
            } else if (step->trigger != TRIG_NONE) {
                float req_deb = (float)Params_GetTrigDebMs(params);
                if ((tr->trig_armed != 0U) && eval_trigger_cond(step->trigger, params, &feat, &req_deb)) {
                    tr->trig_hold_ms += dt;
                    if (tr->trig_hold_ms >= req_deb) {
                        trig_fired = true;
                    }
                } else {
                    tr->trig_hold_ms = 0.0f;
                }
            }
        }

        if (trig_fired) {
            begin_action(tr, params, step);
            if (tr->state == TRACK_ST_ACTION) {
                run_action(tr, params, step, raw_blk, line, &feat, dt, out);
            } else if (tr->state == TRACK_ST_FOLLOW && tr->step_idx < tr->step_count) {
                idx  = tr->step_idx;
                step = &tr->steps[idx];
                normalize_step_line(raw_blk, step->invert, (tr->inv_entry_guard != 0U), line);
                for (int i = 0; i < SENSOR_COUNT; i++) {
                    out->line_norm[i] = line[i];
                }
                extract_features(raw_blk, line, line_th, &feat);
                pos = compute_position(step->follow_mode, raw_blk, line, &feat, line_th, (tr->inv_entry_guard != 0U), &vis);
                step_base = compute_step_base(params, step);
            }
        }

        if (tr->state == TRACK_ST_FOLLOW) {
            if (step->trigger == TRIG_ENTER_INVERT && tr->trig_hold_ms > 0.0f) {
                uint16_t inv_line[SENSOR_COUNT];
                bool inv_ok = false;
                normalize_polarity_adaptive(raw_blk, 1U, true, inv_line);
                int16_t inv_pos = weighted_pos_range(inv_line, 5, 10, line_th, &inv_ok);
                if (!inv_ok) {
                    inv_pos = weighted_pos_range(inv_line, 4, 11, line_th, &inv_ok);
                }
                pos = inv_ok ? inv_pos : 0;
                vis = true;
            }
            if (vis) {
                tr->vis_hold_ms += dt;
                if (tr->vis_hold_ms >= TRACK_REACQUIRE_MS || feat.center_cnt >= 2U) {
                    tr->lost_ms = 0.0f;
                }
                if (feat.center_cnt >= 1U && tr->vis_hold_ms >= 120.0f) {
                    tr->spin_burst_ms = 0.0f;
                }
                tr->last_pos = pos;
                out->pos     = pos;
                run_zone_follow(tr, params, pos, step_base, &out->left, &out->right);
            } else {
                tr->vis_hold_ms = 0.0f;
                tr->lost_ms    += dt;
                out->pos        = tr->last_pos;
                int32_t abs_last = (tr->last_pos < 0) ? -(int32_t)tr->last_pos : (int32_t)tr->last_pos;
                bool micro_gap = (step->trigger != TRIG_LINE_LOST) &&
                                 (abs_last <= 1600) &&
                                 (tr->last_wing_dir == 0) &&
                                 (tr->lost_ms < TRACK_MICRO_GAP_MS);

                bool can_gap_bridge = (step->gap_bridge != 0U) &&
                                      (tr->last_wing_dir == 0) &&
                                      (abs_last < TRACK_GAP_POS_MAX) &&
                                      (tr->lost_ms < TRACK_GAP_MAX_MS);

                if (can_gap_bridge || micro_gap) {
                    int32_t fwd = (step_base * 80) / 100;
                    int32_t steer_tiny = clamp_i32((int32_t)tr->last_pos / 60, -45, 45);
                    out->left  = (int16_t)clamp_i32(fwd + steer_tiny, -step_base, step_base);
                    out->right = (int16_t)clamp_i32(fwd - steer_tiny, -step_base, step_base);
                    tr->eff_speed = (int16_t)fwd;
                } else {
                    tr->spin_burst_ms += dt;
                    float lost_stop_ms = (float)Params_GetLostStopMs(params);
                    if (tr->lost_ms < lost_stop_ms && tr->spin_burst_ms < TRACK_MAX_SPIN_BURST_MS) {
                        int32_t spin_spd = compute_spin_spd(params);
                        int8_t  dir = (tr->last_wing_dir != 0) ? tr->last_wing_dir : ((tr->last_pos < 0) ? -1 : 1);
                        out->left  = (int16_t)((dir < 0) ? -spin_spd : spin_spd);
                        out->right = (int16_t)((dir < 0) ? spin_spd : -spin_spd);
                    } else {
                        out->left  = 0;
                        out->right = 0;
                        out->brake = 0U;
                        tr->state  = TRACK_ST_LOST_STOP;
                    }
                }
            }

            /* Akumulasi jarak virtual & pelacakan clean-line untuk TRIG_CLEAN_LINE */
            int32_t avg_fwd = ((int32_t)out->left + (int32_t)out->right) / 2;
            if (avg_fwd > 0) {
                float d_cm = (((float)avg_fwd * dt) / TRACK_VDIST_PER_CM) *
                             ((float)Params_GetDistScalePct(params) / 100.0f);
                tr->step_dist_cm += d_cm;

                if (((uint8_t)step->cp > (uint8_t)tr->last_cp) &&
                    (tr->step_dist_cm >= cp_confirm_dist_cm(step->cp))) {
                    tr->last_cp = step->cp;
                }

                bool is_left  = false;
                bool is_right = false;
                bool is_t     = false;
                classify_junction(&feat, &is_left, &is_right, &is_t);
                if (feat.cnt >= 1U && feat.cnt <= 4U && feat.cluster_cnt == 1U &&
                    !is_t && !is_left && !is_right) {
                    tr->clean_dist_cm += d_cm;
                } else if (feat.cnt >= 6U || feat.cluster_cnt >= 2U || is_t || is_left || is_right) {
                    tr->clean_dist_cm = 0.0f;
                }
            }
        }
    }

    if ((out->brake == 0U) &&
        (tr->state != TRACK_ST_FINISHED) &&
        (tr->state != TRACK_ST_LOST_STOP) &&
        (tr->state != TRACK_ST_IDLE)) {
        apply_motor_trim(params, &out->left, &out->right);
    }

    uint16_t out_idx = (tr->step_idx < tr->step_count) ? tr->step_idx : (uint16_t)(tr->step_count - 1U);
    out->state         = tr->state;
    out->active_invert = tr->steps[out_idx].invert;
    out->step_idx      = out_idx;
    out->step_count    = tr->step_count;
    out->last_cp       = tr->last_cp;
    out->step_label    = tr->steps[out_idx].label;
    out->elapsed_ms    = tr->elapsed_ms;
    out->step_dist_cm  = (tr->step_dist_cm > 0.0f) ? (uint16_t)(tr->step_dist_cm + 0.5f) : 0U;
    out->inv_guard     = tr->inv_entry_guard;
}
