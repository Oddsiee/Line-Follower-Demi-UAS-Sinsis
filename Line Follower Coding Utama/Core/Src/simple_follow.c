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
    if (ctrl == NULL) {
        return;
    }
    float kp = (params != NULL) ? params->kp : DEFAULT_KP;
    float ki = (params != NULL) ? params->ki : DEFAULT_KI;
    float kd = (params != NULL) ? params->kd : DEFAULT_KD;
    PID_Init(&ctrl->pid, kp, ki, kd, (float)MOTOR_CMD_MAX);
    ctrl->eff_speed = 0;
}

void SimpleFollow_Step(SimpleFollow_Ctrl_t *ctrl,
                       const Params_t *params,
                       const uint16_t norm[SENSOR_COUNT],
                       float dt_ms,
                       bool running,
                       SimpleFollow_Out_t *out)
{
    if (out == NULL) {
        return;
    }

    out->state      = SF_STOP_WHITE;
    out->left       = 0;
    out->right      = 0;
    out->pos        = 0;
    out->eff_speed  = 0;
    out->pid_out    = 0;
    out->left_cnt   = 0U;
    out->right_cnt  = 0U;
    out->curve_flag = 0U;

    if ((ctrl == NULL) || (params == NULL) || (norm == NULL)) {
        return;
    }

    int32_t base_spd = clamp_i32((int32_t)params->base_speed, 0, MOTOR_CMD_MAX);
    int32_t max_spd  = clamp_i32((int32_t)params->max_speed, base_spd, MOTOR_CMD_MAX);

    int32_t sum_w     = 0;
    int32_t sum_iw    = 0;
    bool    outer_hit = false;

    for (int i = 0; i < SENSOR_COUNT; i++) {
        uint16_t val = norm[i];
        if (val >= (uint16_t)SIMPLE_BLACK_TH) {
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

    /* Putih semua -> berhenti & reset PID */
    if (sum_w == 0) {
        PID_Reset(&ctrl->pid);
        ctrl->eff_speed = 0;
        return;
    }

    /* Indeks 0..15 -> -7500..+7500 (tengah = 0) */
    int32_t pos = ((sum_iw * SENSOR_POS_SCALE) / sum_w) - SENSOR_POS_MAX;
    pos = clamp_i32(pos, -SENSOR_POS_MAX, SENSOR_POS_MAX);
    out->pos = (int16_t)pos;

    int32_t abs_pos    = (pos < 0) ? -pos : pos;
    uint8_t active_cnt = (uint8_t)(out->left_cnt + out->right_cnt);

    /* Perlambatan adaptif seketika saat mendeteksi belokan */
    uint8_t slow_pct   = Params_GetTurnSlow(params);
    int32_t turn_floor = (base_spd * (100 - (int32_t)slow_pct)) / 100;
    if ((slow_pct > 0U) && (base_spd >= SIMPLE_MIN_TURN_FLOOR) && (turn_floor < SIMPLE_MIN_TURN_FLOOR)) {
        turn_floor = SIMPLE_MIN_TURN_FLOOR;
    }

    int32_t drop_num = 0;
    if (outer_hit || (active_cnt >= 4U)) {
        drop_num = 1000;
    } else if (abs_pos > SIMPLE_SLOW_START_POS) {
        drop_num = clamp_i32(
            ((abs_pos - SIMPLE_SLOW_START_POS) * 1000) / (SIMPLE_SLOW_FULL_POS - SIMPLE_SLOW_START_POS),
            0, 1000);
    }

    int32_t target_spd = base_spd - (((base_spd - turn_floor) * drop_num) / 1000);

    /* Turun kecepatan seketika (asimetris), naik bertahap saat kembali ke lurus */
    if (!running || (ctrl->eff_speed <= 0) || (target_spd <= (int32_t)ctrl->eff_speed)) {
        ctrl->eff_speed = (int16_t)target_spd;
    } else {
        int32_t step = (int32_t)(dt_ms * 1.5f);
        if (step < 1) {
            step = 1;
        }
        int32_t next_spd = (int32_t)ctrl->eff_speed + step;
        ctrl->eff_speed = (int16_t)((next_spd > target_spd) ? target_spd : next_spd);
    }

    out->eff_speed  = ctrl->eff_speed;
    out->curve_flag = (drop_num > 0) ? 1U : 0U;

    /* Kontrol PID pada posisi garis */
    PID_SetGains(&ctrl->pid, params->kp, params->ki, params->kd);
    ctrl->pid.out_limit = (float)max_spd;

    float corr_f;
    if (running) {
        corr_f = PID_Compute(&ctrl->pid, (float)pos, dt_ms);
    } else {
        PID_Reset(&ctrl->pid);
        corr_f = params->kp * (float)pos;
    }

    int32_t corr = clamp_i32((int32_t)corr_f, -max_spd, max_spd);
    out->pid_out = (int16_t)corr;

    /* Saat belok terdeteksi, batasi roda luar agar tidak melebihi base_spd, dan batasi mundur (L298N safe) */
    int32_t max_w = (out->curve_flag != 0U) ? base_spd : max_spd;
    int32_t min_w = (base_spd > 280) ? -280 : -base_spd;

    int32_t l = clamp_i32((int32_t)ctrl->eff_speed + corr, min_w, max_w);
    int32_t r = clamp_i32((int32_t)ctrl->eff_speed - corr, min_w, max_w);

    if ((abs_pos < SIMPLE_DEADBAND) && !outer_hit) {
        out->state = SF_STRAIGHT;
    } else {
        out->state = (pos < 0) ? SF_LEFT : SF_RIGHT;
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
