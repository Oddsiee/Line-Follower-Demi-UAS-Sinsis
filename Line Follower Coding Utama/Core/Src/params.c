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

void Params_ResetPidDefaults(Params_t *p)
{
    if (p == NULL) {
        return;
    }
    p->kp         = DEFAULT_KP;
    p->ki         = DEFAULT_KI;
    p->kd         = DEFAULT_KD;
    p->base_speed = DEFAULT_BASE_SPEED;
    p->max_speed  = DEFAULT_MAX_SPEED;
    Params_SetTurnSlow(p, (uint8_t)DEFAULT_TURN_SLOW);
}

void Params_SetDefaults(Params_t *p)
{
    if (p == NULL) {
        return;
    }
    memset(p, 0, sizeof(*p));
    p->magic  = PARAMS_MAGIC;
    p->invert = 0U;
    Params_ResetPidDefaults(p);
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
