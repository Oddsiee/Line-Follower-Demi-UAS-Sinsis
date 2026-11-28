#include "params.h"
#include <stddef.h>
#include <string.h>

/* Kalibrasi aktual Dariyan-X 16CH (terukur live di lintasan: putih 224..298, hitam 2092..3871) */
static const uint16_t DEFAULT_CAL_MIN[SENSOR_COUNT] = {
    224U, 262U, 228U, 288U, 298U, 284U, 270U, 247U,
    266U, 272U, 272U, 257U, 286U, 229U, 278U, 270U
};
static const uint16_t DEFAULT_CAL_MAX[SENSOR_COUNT] = {
    2496U, 2654U, 2092U, 3041U, 3866U, 2844U, 2600U, 3287U,
    2634U, 3135U, 2448U, 3180U, 3871U, 2555U, 3485U, 2922U
};

static int32_t clamp_i32(int32_t v, int32_t lo, int32_t hi)
{
    if (v < lo) { return lo; }
    if (v > hi) { return hi; }
    return v;
}

void Params_ResetTuningDefaults(Params_t *p)
{
    if (p == NULL) {
        return;
    }
    p->line_th        = (uint16_t)DEFAULT_LINE_TH;
    p->spin_speed     = (uint16_t)DEFAULT_SPIN_SPEED;
    p->rev_pwm        = (uint16_t)DEFAULT_REV_PWM;
    p->dist_scale_pct = (uint8_t)DEFAULT_DIST_SCALE;
    p->motor_trim     = (int8_t)DEFAULT_MOTOR_TRIM;
    p->push_scale_pct = (uint8_t)DEFAULT_PUSH_SCALE;
    p->turn_min_ms    = (uint16_t)DEFAULT_TURN_MIN_MS;
    p->trig_deb_ms    = (uint8_t)DEFAULT_TRIG_DEB_MS;
    p->inv_deb_ms     = (uint8_t)DEFAULT_INV_DEB_MS;
    p->lost_stop_ms   = (uint16_t)DEFAULT_LOST_STOP_MS;
    p->profile_id     = (uint8_t)PARAMS_PROFILE_NORMAL;
}

void Params_ApplyProfile(Params_t *p, ParamsProfile_t prof)
{
    if (p == NULL) {
        return;
    }
    switch (prof) {
    case PARAMS_PROFILE_SAFE:
        p->base_speed     = 350;
        p->max_speed      = 550;
        Params_SetTurnSlow(p, 70U);
        p->spin_speed     = 230U;
        p->rev_pwm        = 210U;
        p->push_scale_pct = 110U;
        p->turn_min_ms    = 100U;
        p->profile_id     = (uint8_t)PARAMS_PROFILE_SAFE;
        break;
    case PARAMS_PROFILE_NORMAL:
        p->base_speed     = DEFAULT_BASE_SPEED;
        p->max_speed      = DEFAULT_MAX_SPEED;
        Params_SetTurnSlow(p, (uint8_t)DEFAULT_TURN_SLOW);
        p->spin_speed     = (uint16_t)DEFAULT_SPIN_SPEED;
        p->rev_pwm        = (uint16_t)DEFAULT_REV_PWM;
        p->push_scale_pct = (uint8_t)DEFAULT_PUSH_SCALE;
        p->turn_min_ms    = (uint16_t)DEFAULT_TURN_MIN_MS;
        p->profile_id     = (uint8_t)PARAMS_PROFILE_NORMAL;
        break;
    case PARAMS_PROFILE_FAST:
        p->base_speed     = 525;
        p->max_speed      = 850;
        Params_SetTurnSlow(p, 55U);
        p->spin_speed     = 310U;
        p->rev_pwm        = 310U;
        p->push_scale_pct = 85U;
        p->turn_min_ms    = 80U;
        p->profile_id     = (uint8_t)PARAMS_PROFILE_FAST;
        break;
    case PARAMS_PROFILE_CUSTOM:
    default:
        break;
    }
}

const char *Params_ProfileName(ParamsProfile_t prof)
{
    switch (prof) {
    case PARAMS_PROFILE_SAFE:   return "AMAN";
    case PARAMS_PROFILE_NORMAL: return "NORMAL";
    case PARAMS_PROFILE_FAST:   return "CEPAT";
    case PARAMS_PROFILE_CUSTOM:
    default:                    return "CUSTOM";
    }
}

ParamsProfile_t Params_GetProfile(const Params_t *p)
{
    if (p == NULL || p->profile_id > (uint8_t)PARAMS_PROFILE_CUSTOM) {
        return PARAMS_PROFILE_NORMAL;
    }
    return (ParamsProfile_t)p->profile_id;
}

void Params_MarkCustom(Params_t *p)
{
    if (p != NULL) {
        p->profile_id = (uint8_t)PARAMS_PROFILE_CUSTOM;
    }
}

void Params_ResetSpeedDefaults(Params_t *p)
{
    if (p == NULL) {
        return;
    }
    Params_ResetTuningDefaults(p);
    Params_ApplyProfile(p, PARAMS_PROFILE_NORMAL);
}

void Params_SetDefaults(Params_t *p)
{
    if (p == NULL) {
        return;
    }
    memset(p, 0, sizeof(*p));
    p->magic  = PARAMS_MAGIC;
    p->invert = 0U;
    Params_ResetSpeedDefaults(p);
    for (int i = 0; i < SENSOR_COUNT; i++) {
        p->cal_min[i] = DEFAULT_CAL_MIN[i];
        p->cal_max[i] = DEFAULT_CAL_MAX[i];
    }
}

uint8_t Params_GetTurnSlow(const Params_t *p)
{
    if ((p == NULL) || (p->turn_slow_code == 0U)) {
        return (uint8_t)DEFAULT_TURN_SLOW;
    }
    uint8_t pct = (uint8_t)(p->turn_slow_code - 1U);
    if (pct > 85U) {
        pct = 85U;
    }
    return pct;
}

void Params_SetTurnSlow(Params_t *p, uint8_t pct)
{
    if (p == NULL) {
        return;
    }
    if (pct > 85U) {
        pct = 85U;
    }
    p->turn_slow_code = (uint8_t)(pct + 1U);
}

uint8_t Params_GetArenaSide(const Params_t *p)
{
    if ((p == NULL) || (p->arena_side == 0U)) {
        return 0U;
    }
    return 1U;
}

void Params_SetArenaSide(Params_t *p, uint8_t side)
{
    if (p == NULL) {
        return;
    }
    p->arena_side = (side != 0U) ? 1U : 0U;
}

uint8_t Params_GetStartCp(const Params_t *p)
{
    if (p == NULL) {
        return 0U;
    }
    return (p->start_cp <= 4U) ? p->start_cp : 0U;
}

void Params_SetStartCp(Params_t *p, uint8_t cp)
{
    if (p == NULL) {
        return;
    }
    p->start_cp = (cp <= 4U) ? cp : 0U;
}

uint16_t Params_GetLineTh(const Params_t *p)
{
    if ((p == NULL) || (p->line_th == 0U)) {
        return (uint16_t)DEFAULT_LINE_TH;
    }
    return (uint16_t)clamp_i32((int32_t)p->line_th, 200, 650);
}

void Params_SetLineTh(Params_t *p, uint16_t th)
{
    if (p != NULL) {
        p->line_th = (uint16_t)clamp_i32((int32_t)th, 200, 650);
    }
}

uint16_t Params_GetSpinSpeed(const Params_t *p)
{
    if ((p == NULL) || (p->spin_speed == 0U)) {
        return (uint16_t)DEFAULT_SPIN_SPEED;
    }
    return (uint16_t)clamp_i32((int32_t)p->spin_speed, 200, 500);
}

void Params_SetSpinSpeed(Params_t *p, uint16_t spd)
{
    if (p != NULL) {
        p->spin_speed = (uint16_t)clamp_i32((int32_t)spd, 200, 500);
    }
}

uint16_t Params_GetRevPwm(const Params_t *p)
{
    if ((p == NULL) || (p->rev_pwm == 0U)) {
        return (uint16_t)DEFAULT_REV_PWM;
    }
    return (uint16_t)clamp_i32((int32_t)p->rev_pwm, 120, 420);
}

void Params_SetRevPwm(Params_t *p, uint16_t pwm)
{
    if (p != NULL) {
        p->rev_pwm = (uint16_t)clamp_i32((int32_t)pwm, 120, 420);
    }
}

uint8_t Params_GetDistScalePct(const Params_t *p)
{
    if ((p == NULL) || (p->dist_scale_pct == 0U)) {
        return (uint8_t)DEFAULT_DIST_SCALE;
    }
    return (uint8_t)clamp_i32((int32_t)p->dist_scale_pct, 60, 150);
}

void Params_SetDistScalePct(Params_t *p, uint8_t pct)
{
    if (p != NULL) {
        p->dist_scale_pct = (uint8_t)clamp_i32((int32_t)pct, 60, 150);
    }
}

int8_t Params_GetMotorTrim(const Params_t *p)
{
    if (p == NULL) {
        return (int8_t)DEFAULT_MOTOR_TRIM;
    }
    return (int8_t)clamp_i32((int32_t)p->motor_trim, -60, 60);
}

void Params_SetMotorTrim(Params_t *p, int8_t trim)
{
    if (p != NULL) {
        p->motor_trim = (int8_t)clamp_i32((int32_t)trim, -60, 60);
    }
}

uint8_t Params_GetPushScalePct(const Params_t *p)
{
    if ((p == NULL) || (p->push_scale_pct == 0U)) {
        return (uint8_t)DEFAULT_PUSH_SCALE;
    }
    return (uint8_t)clamp_i32((int32_t)p->push_scale_pct, 60, 150);
}

void Params_SetPushScalePct(Params_t *p, uint8_t pct)
{
    if (p != NULL) {
        p->push_scale_pct = (uint8_t)clamp_i32((int32_t)pct, 60, 150);
    }
}

uint16_t Params_GetTurnMinMs(const Params_t *p)
{
    if ((p == NULL) || (p->turn_min_ms == 0U)) {
        return (uint16_t)DEFAULT_TURN_MIN_MS;
    }
    return (uint16_t)clamp_i32((int32_t)p->turn_min_ms, 50, 160);
}

void Params_SetTurnMinMs(Params_t *p, uint16_t ms)
{
    if (p != NULL) {
        p->turn_min_ms = (uint16_t)clamp_i32((int32_t)ms, 50, 160);
    }
}

uint8_t Params_GetTrigDebMs(const Params_t *p)
{
    if ((p == NULL) || (p->trig_deb_ms == 0U)) {
        return (uint8_t)DEFAULT_TRIG_DEB_MS;
    }
    return (uint8_t)clamp_i32((int32_t)p->trig_deb_ms, 4, 24);
}

void Params_SetTrigDebMs(Params_t *p, uint8_t ms)
{
    if (p != NULL) {
        p->trig_deb_ms = (uint8_t)clamp_i32((int32_t)ms, 4, 24);
    }
}

uint8_t Params_GetInvDebMs(const Params_t *p)
{
    if ((p == NULL) || (p->inv_deb_ms == 0U)) {
        return (uint8_t)DEFAULT_INV_DEB_MS;
    }
    return (uint8_t)clamp_i32((int32_t)p->inv_deb_ms, 2, 24);
}

void Params_SetInvDebMs(Params_t *p, uint8_t ms)
{
    if (p != NULL) {
        p->inv_deb_ms = (uint8_t)clamp_i32((int32_t)ms, 2, 24);
    }
}

uint16_t Params_GetLostStopMs(const Params_t *p)
{
    if ((p == NULL) || (p->lost_stop_ms == 0U)) {
        return (uint16_t)DEFAULT_LOST_STOP_MS;
    }
    return (uint16_t)clamp_i32((int32_t)p->lost_stop_ms, 300, 1500);
}

void Params_SetLostStopMs(Params_t *p, uint16_t ms)
{
    if (p != NULL) {
        p->lost_stop_ms = (uint16_t)clamp_i32((int32_t)ms, 300, 1500);
    }
}
