#include "simple_follow.h"
#include <stddef.h>

static int32_t clamp_i32(int32_t val, int32_t lo, int32_t hi)
{
    if (val < lo) {
        return lo;
    }
    if (val > hi) {
        return hi;
    }
    return val;
}

void SimpleFollow_Reset(SimpleFollow_Ctrl_t *ctrl, const Params_t *params)
{
    (void)params;
    if (ctrl == NULL) {
        return;
    }
    ctrl->eff_speed = 0;
}

void SimpleFollow_Step(SimpleFollow_Ctrl_t *ctrl,
                       const Params_t *params,
                       const uint16_t norm[SENSOR_COUNT],
                       float dt_ms,
                       bool running,
                       SimpleFollow_Out_t *out)
{
    (void)dt_ms;
    (void)running;

    if (out == NULL) {
        return;
    }

    out->state      = SF_STOP_WHITE;
    out->left       = 0;
    out->right      = 0;
    out->pos        = 0;
    out->eff_speed  = 0;
    out->zone       = 0U;
    out->left_cnt   = 0U;
    out->right_cnt  = 0U;
    out->curve_flag = 0U;

    if ((ctrl == NULL) || (params == NULL) || (norm == NULL)) {
        return;
    }

    int32_t base_spd = clamp_i32((int32_t)params->base_speed, 0, MOTOR_CMD_MAX);
    int32_t max_spd  = clamp_i32((int32_t)params->max_speed, base_spd, MOTOR_CMD_MAX);
    uint16_t line_th = Params_GetLineTh(params);

    int32_t sum_w     = 0;
    int32_t sum_iw    = 0;
    bool    outer_hit = false;

    for (int i = 0; i < SENSOR_COUNT; i++) {
        uint16_t val = norm[i];
        if (val >= line_th) {
            if (i < (SENSOR_COUNT / 2)) {
                out->left_cnt++;
            } else {
                out->right_cnt++;
            }
            if ((i <= 4) || (i >= 11)) {
                /* Sensor luar depan & sayap melengkung memberi sinyal awal tikungan */
                outer_hit = true;
            }
            sum_w  += (int32_t)val;
            sum_iw += (int32_t)val * i;
        }
    }

    /* Putih semua -> berhenti */
    if (sum_w == 0) {
        ctrl->eff_speed = 0;
        return;
    }

    /* Indeks 0..15 -> -7500..+7500 (tengah = 0) */
    int32_t pos = ((sum_iw * SENSOR_POS_SCALE) / sum_w) - SENSOR_POS_MAX;
    pos = clamp_i32(pos, -SENSOR_POS_MAX, SENSOR_POS_MAX);
    out->pos = (int16_t)pos;

    int32_t abs_pos    = (pos < 0) ? -pos : pos;
    uint8_t slow_pct   = Params_GetTurnSlow(params);
    int32_t turn_floor = (base_spd * (100 - (int32_t)slow_pct)) / 100;
    if ((slow_pct > 0U) && (base_spd >= SIMPLE_MIN_TURN_FLOOR) && (turn_floor < SIMPLE_MIN_TURN_FLOOR)) {
        turn_floor = SIMPLE_MIN_TURN_FLOOR;
    }

    int32_t turn_outer = clamp_i32(base_spd - (((base_spd - turn_floor) * 35) / 100),
                                   SIMPLE_MIN_SPEED, max_spd);
    int32_t param_rev  = clamp_i32((int32_t)Params_GetRevPwm(params), 100, 450);
    int32_t rev_lim    = (base_spd > param_rev) ? param_rev : base_spd;

    uint8_t zone  = 0U;
    int32_t outer = base_spd;
    int32_t inner = base_spd;

    if (abs_pos <= 500) {
        zone  = 0U;
        outer = base_spd;
        inner = base_spd;
    } else if (abs_pos <= 1500) {
        zone  = 1U;
        outer = base_spd;
        inner = (base_spd * 65) / 100;
    } else if (abs_pos <= 2600) {
        zone  = 2U;
        outer = turn_outer;
        inner = (base_spd * 25) / 100;
    } else if (abs_pos <= 4000) {
        int32_t rev = (base_spd * 20) / 100;
        zone  = 3U;
        outer = turn_outer;
        inner = -((rev < 120) ? rev : 120);
    } else {
        int32_t rev = (base_spd * 55) / 100;
        zone  = 4U;
        outer = turn_outer;
        inner = -((rev < rev_lim) ? rev : rev_lim);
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
        l = base_spd;
        r = base_spd;
    }

    l = clamp_i32(l, -rev_lim, max_spd);
    r = clamp_i32(r, -rev_lim, max_spd);

    ctrl->eff_speed = (int16_t)outer;
    out->eff_speed  = ctrl->eff_speed;
    out->zone       = zone;
    out->curve_flag = (zone >= 2U) ? 1U : 0U;

    if ((zone == 0U) && !outer_hit) {
        out->state = SF_STRAIGHT;
    } else {
        out->state = (pos < 0) ? SF_LEFT : SF_RIGHT;
    }

    int32_t trim = (int32_t)Params_GetMotorTrim(params);
    if ((trim != 0) && (l > 0) && (r > 0)) {
        int32_t dl = trim / 2;
        int32_t dr = trim - dl;
        l = clamp_i32(l + dl, 0, max_spd);
        r = clamp_i32(r - dr, 0, max_spd);
    }

    out->left  = (int16_t)l;
    out->right = (int16_t)r;
}

const char *SimpleFollow_StateName(SimpleFollow_State_t state)
{
    switch (state) {
    case SF_STRAIGHT:   return "LURUS";
    case SF_LEFT:       return "BELOK KIRI";
    case SF_RIGHT:      return "BELOK KNN";
    case SF_STOP_WHITE:
    default:            return "STOP PUTIH";
    }
}
