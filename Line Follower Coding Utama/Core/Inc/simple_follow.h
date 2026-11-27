#ifndef SIMPLE_FOLLOW_H
#define SIMPLE_FOLLOW_H

#include <stdbool.h>
#include <stdint.h>
#include "config.h"
#include "params.h"
#include "pid.h"

/* ============================================================
 * simple_follow.h — Pengikut garis hitam PID + perlambatan belokan adaptif
 * Kiri dominan -> belok kiri, kanan dominan -> belok kanan,
 * putih semua -> berhenti. Kecepatan langsung turun saat awal belok.
 * ============================================================ */

#define SIMPLE_BLACK_TH        350U  /* ambang norm (0..1000) deteksi hitam   */
#define SIMPLE_DEADBAND        200   /* |pos| < 200 dianggap lurus di tampilan */
#define SIMPLE_SLOW_START_POS  300   /* perlambatan mulai aktif |pos| > 300   */
#define SIMPLE_SLOW_FULL_POS   2500  /* perlambatan penuh pada |pos| >= 2500  */
#define SIMPLE_MIN_TURN_FLOOR  160   /* batas bawah PWM belok (kompensasi drop ~2.5V L298N) */
#define SIMPLE_MIN_SPEED       200   /* batas bawah base_speed agar motor kuat mulai jalan   */
#define SIMPLE_MAX_SPEED       900
#define SIMPLE_SPEED_STEP      25

typedef enum {
    SF_STOP_WHITE = 0,
    SF_STRAIGHT,
    SF_LEFT,
    SF_RIGHT
} SimpleFollow_State_t;

typedef struct {
    PID_t   pid;
    int16_t eff_speed;
} SimpleFollow_Ctrl_t;

typedef struct {
    SimpleFollow_State_t state;
    int16_t left;
    int16_t right;
    int16_t pos;
    int16_t eff_speed;
    int16_t pid_out;
    uint8_t left_cnt;
    uint8_t right_cnt;
    uint8_t curve_flag;
} SimpleFollow_Out_t;

/**
 * @brief Reset state PID & kecepatan efektif pengikut garis.
 */
void SimpleFollow_Reset(SimpleFollow_Ctrl_t *ctrl, const Params_t *params);

/**
 * @brief Jalankan 1 langkah kontrol PID + perlambatan adaptif saat belokan.
 */
void SimpleFollow_Step(SimpleFollow_Ctrl_t *ctrl,
                       const Params_t *params,
                       const uint16_t norm[SENSOR_COUNT],
                       float dt_ms,
                       bool running,
                       SimpleFollow_Out_t *out);

/**
 * @brief Kembalikan label singkat status pengikut garis (maks 10 karakter) untuk OLED.
 */
const char *SimpleFollow_StateName(SimpleFollow_State_t state);

#endif /* SIMPLE_FOLLOW_H */
