#ifndef PARAMS_H
#define PARAMS_H

#include <stdint.h>
#include "config.h"

/* ============================================================
 * params.h — Struct parameter & kalibrasi sensor bersama
 * Disimpan ke Flash Sektor 7 oleh storage.c.
 * ============================================================ */
typedef struct {
    uint32_t magic;                       /* PARAMS_MAGIC                   */
    float    kp;
    float    ki;
    float    kd;
    int16_t  base_speed;                  /* 0..MOTOR_CMD_MAX               */
    int16_t  max_speed;                   /* 0..MOTOR_CMD_MAX               */
    uint16_t cal_min[SENSOR_COUNT];       /* nilai ADC min tiap channel     */
    uint16_t cal_max[SENSOR_COUNT];       /* nilai ADC max tiap channel     */
    uint8_t  invert;                      /* 1 = garis putih di atas hitam  */
    uint8_t  turn_slow_code;              /* 0=default(65%), 1..86 = (pct+1) */
    uint8_t  arena_side;                  /* 0 = Arena Kiri (Merah), 1 = Arena Kanan (Kuning) */
    uint8_t  start_cp;                    /* 0 = START, 1..4 = CP 1..CP 4                     */
    uint32_t checksum;                    /* diisi otomatis Storage_Save    */
} Params_t;

void    Params_SetDefaults(Params_t *p);
void    Params_ResetPidDefaults(Params_t *p);
uint8_t Params_GetTurnSlow(const Params_t *p);
void    Params_SetTurnSlow(Params_t *p, uint8_t pct);
uint8_t Params_GetArenaSide(const Params_t *p);
void    Params_SetArenaSide(Params_t *p, uint8_t side);
uint8_t Params_GetStartCp(const Params_t *p);
void    Params_SetStartCp(Params_t *p, uint8_t cp);

#endif /* PARAMS_H */
