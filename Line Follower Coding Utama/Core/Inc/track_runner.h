#ifndef TRACK_RUNNER_H
#define TRACK_RUNNER_H

#include <stdbool.h>
#include <stdint.h>
#include "config.h"
#include "params.h"
#include "simple_follow.h"
#include "track_map.h"

/* ============================================================
 * track_runner.h — Mesin navigasi rute arena TED 2026
 * ============================================================ */

/* Konstanta tuning utama (mudah disesuaikan saat uji lintasan) */
#define TRACK_LINE_TH           380U     /* ambang norm (0..1000) deteksi garis  */
#define TRACK_VDIST_PER_CM      7500.0f  /* skala (fwd_pwm * dt_ms) per cm (L298N drop comp.) */
#define TRACK_TRIG_DEBOUNCE_MS  8.0f     /* filter glitch percabangan / T        */
#define TRACK_INV_DEBOUNCE_MS   10.0f    /* filter glitch masuk/keluar invert    */
#define TRACK_EDGE_DEBOUNCE_MS  22.0f    /* filter glitch masuk/keluar tepi Rusa */
#define TRACK_TRIG_CLEAR_MS     8.0f     /* jeda garis bersih sebelum rearm trigger */
#define TRACK_GAP_MAX_MS        280.0f   /* batas waktu jembatani gap putih      */
#define TRACK_MICRO_GAP_MS      90.0f    /* jembatani strip cyan CP / celah singkat saat lurus */
#define TRACK_LOST_STOP_MS      700.0f   /* safety stop jika benar-benar hilang  */
#define TRACK_REACQUIRE_MS      25.0f    /* garis harus stabil >=25 ms sebelum reset lost_ms */
#define TRACK_MAX_SPIN_BURST_MS 1800.0f  /* watchdog kumulatif anti-putar-terus  */
#define TRACK_MAX_REV_PWM       280      /* batas mundur roda dalam saat belok (L298N) */
#define TRACK_REV_MIN_PWM       185      /* batas bawah PWM mundur roda dalam Zone 4 */
#define TRACK_OUTER_SHARP_MIN   230      /* batas bawah PWM roda luar Zone 4 tajam */
#define TRACK_SPIN_MAX_PWM      340      /* batas PWM maksimal saat spin tempat (L298N) */
#define TRACK_GAP_POS_MAX       2000     /* |last_pos| < 2000 -> bridge gap      */
#define TRACK_TURN_MIN_MS       90.0f    /* durasi putar minimum ACT_TURN_*      */
#define TRACK_TURN_TIMEOUT_MS   900.0f   /* timeout failsafe ACT_TURN_*          */
#define TRACK_UTURN_MIN_MS      260.0f   /* durasi putar minimum ACT_UTURN_*     */
#define TRACK_UTURN_TIMEOUT_MS  1300.0f  /* timeout failsafe ACT_UTURN_*         */
#define TRACK_FINISH_COAST_MS   20.0f    /* jeda coast sebelum rem pendek FINISH */
#define TRACK_FINISH_BRAKE_MS   80.0f    /* durasi rem aktif singkat saat FINISH */
#define TRACK_LAUNCH_MIN_MS     100.0f   /* maju lurus minimal keluar kotak merah/kuning */
#define TRACK_LAUNCH_CONFIRM_MS  10.0f   /* konfirmasi stabil saat sensor menyentuh hitam */
#define TRACK_LAUNCH_TIMEOUT_MS 1500.0f  /* timeout aman jika garis hitam tak ditemukan  */
#define TRACK_LAUNCH_SPEED_PCT   80      /* % dari step_base saat meluncur keluar kotak  */

typedef enum {
    TRACK_ST_IDLE = 0,
    TRACK_ST_LAUNCH,
    TRACK_ST_FOLLOW,
    TRACK_ST_ACTION,
    TRACK_ST_FINISHED,
    TRACK_ST_LOST_STOP
} TrackRunState_t;

typedef struct {
    TrackArena_t       arena;
    TrackCheckpoint_t  start_cp;
    const TrackStep_t *steps;
    uint16_t           step_count;
    uint16_t           step_idx;
    TrackCheckpoint_t  last_cp;

    TrackRunState_t    state;
    uint8_t            act_phase;
    uint8_t            act_saw_clear;
    float              act_elapsed_ms;
    float              act_push_ms;

    float              step_dist_cm;
    float              clean_dist_cm;
    float              trig_hold_ms;
    uint8_t            trig_armed;
    float              trig_clear_ms;
    uint8_t            inv_entry_guard;
    float              inv_guard_clear_ms;
    float              lost_ms;
    float              vis_hold_ms;
    float              spin_burst_ms;
    float              elapsed_ms_acc;
    uint32_t           elapsed_ms;

    int16_t            eff_speed;
    int16_t            last_pos;
    int8_t             last_wing_dir;
    float              wing_decay_ms;
} TrackRunner_t;

typedef struct {
    TrackRunState_t    state;
    int16_t            left;
    int16_t            right;
    uint8_t            brake;
    uint8_t            active_invert;
    uint16_t           step_idx;
    uint16_t           step_count;
    TrackCheckpoint_t  last_cp;
    const char        *step_label;
    int16_t            pos;
    uint32_t           elapsed_ms;
    uint16_t           step_dist_cm;
    uint8_t            inv_guard;
    uint16_t           line_norm[SENSOR_COUNT];
} TrackRunner_Out_t;

void TrackRunner_Prepare(TrackRunner_t *tr,
                         const Params_t *params,
                         TrackArena_t arena,
                         TrackCheckpoint_t start_cp);

void TrackRunner_Start(TrackRunner_t *tr, const Params_t *params);

void TrackRunner_Stop(TrackRunner_t *tr);

void TrackRunner_Step(TrackRunner_t *tr,
                      const Params_t *params,
                      const uint16_t raw_adc[SENSOR_COUNT],
                      float dt_ms,
                      bool running,
                      TrackRunner_Out_t *out);

#endif /* TRACK_RUNNER_H */
