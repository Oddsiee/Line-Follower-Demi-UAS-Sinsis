#ifndef PARAMS_H
#define PARAMS_H

#include <stdint.h>
#include "config.h"

/* ============================================================
 * params.h — Struct parameter, preset profil & kalibrasi sensor
 * Disimpan ke Flash Sektor 7 oleh storage.c.
 * ============================================================ */
typedef enum {
    PARAMS_PROFILE_SAFE   = 0,
    PARAMS_PROFILE_NORMAL = 1,
    PARAMS_PROFILE_FAST   = 2,
    PARAMS_PROFILE_CUSTOM = 3
} ParamsProfile_t;

typedef struct {
    uint32_t magic;                       /* PARAMS_MAGIC                   */
    int16_t  base_speed;                  /* 0..MOTOR_CMD_MAX               */
    int16_t  max_speed;                   /* 0..MOTOR_CMD_MAX               */
    uint16_t cal_min[SENSOR_COUNT];       /* nilai ADC min tiap channel     */
    uint16_t cal_max[SENSOR_COUNT];       /* nilai ADC max tiap channel     */
    uint8_t  invert;                      /* 1 = garis putih di atas hitam  */
    uint8_t  turn_slow_code;              /* 0=default(65%), 1..86 = (pct+1) */
    uint8_t  arena_side;                  /* 0 = Arena Kiri (Merah), 1 = Arena Kanan (Kuning) */
    uint8_t  start_cp;                    /* 0 = START, 1..4 = CP 1..CP 4                     */

    /* Parameter tuning lapangan (V3) */
    uint16_t line_th;                     /* 200..650 (default 380)         */
    uint16_t spin_speed;                  /* 200..500 (default 260)         */
    uint16_t rev_pwm;                     /* 120..420 (default 250)         */
    uint8_t  dist_scale_pct;              /* 60..150% (default 100)         */
    int8_t   motor_trim;                  /* -60..+60 (default 0)           */
    uint8_t  push_scale_pct;              /* 60..150% (default 100)         */
    uint16_t turn_min_ms;                 /* 50..160 ms (default 90)        */
    uint8_t  trig_deb_ms;                 /* 4..24 ms (default 8)           */
    uint8_t  inv_deb_ms;                  /* 2..24 ms (default 4)           */
    uint16_t lost_stop_ms;                /* 300..1500 ms (default 700)     */
    uint8_t  profile_id;                  /* ParamsProfile_t                */

    uint32_t checksum;                    /* diisi otomatis Storage_Save    */
} Params_t;

void            Params_SetDefaults(Params_t *p);
void            Params_ResetSpeedDefaults(Params_t *p);
void            Params_ResetTuningDefaults(Params_t *p);
void            Params_ApplyProfile(Params_t *p, ParamsProfile_t prof);
const char     *Params_ProfileName(ParamsProfile_t prof);
ParamsProfile_t Params_GetProfile(const Params_t *p);
void            Params_MarkCustom(Params_t *p);

uint8_t  Params_GetTurnSlow(const Params_t *p);
void     Params_SetTurnSlow(Params_t *p, uint8_t pct);
uint8_t  Params_GetArenaSide(const Params_t *p);
void     Params_SetArenaSide(Params_t *p, uint8_t side);
uint8_t  Params_GetStartCp(const Params_t *p);
void     Params_SetStartCp(Params_t *p, uint8_t cp);

uint16_t Params_GetLineTh(const Params_t *p);
void     Params_SetLineTh(Params_t *p, uint16_t th);
uint16_t Params_GetSpinSpeed(const Params_t *p);
void     Params_SetSpinSpeed(Params_t *p, uint16_t spd);
uint16_t Params_GetRevPwm(const Params_t *p);
void     Params_SetRevPwm(Params_t *p, uint16_t pwm);
uint8_t  Params_GetDistScalePct(const Params_t *p);
void     Params_SetDistScalePct(Params_t *p, uint8_t pct);
int8_t   Params_GetMotorTrim(const Params_t *p);
void     Params_SetMotorTrim(Params_t *p, int8_t trim);
uint8_t  Params_GetPushScalePct(const Params_t *p);
void     Params_SetPushScalePct(Params_t *p, uint8_t pct);
uint16_t Params_GetTurnMinMs(const Params_t *p);
void     Params_SetTurnMinMs(Params_t *p, uint16_t ms);
uint8_t  Params_GetTrigDebMs(const Params_t *p);
void     Params_SetTrigDebMs(Params_t *p, uint8_t ms);
uint8_t  Params_GetInvDebMs(const Params_t *p);
void     Params_SetInvDebMs(Params_t *p, uint8_t ms);
uint16_t Params_GetLostStopMs(const Params_t *p);
void     Params_SetLostStopMs(Params_t *p, uint16_t ms);

#endif /* PARAMS_H */
