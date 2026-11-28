#include "app.h"
#include "buttons.h"
#include "calibration.h"
#include "config.h"
#include "motor.h"
#include "params.h"
#include "sensor.h"
#include "sh1106.h"
#include "simple_follow.h"
#include "storage.h"
#include "stm32f4xx_hal.h"
#include "track_map.h"
#include "track_runner.h"
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>

/* ============================================================
 * Konstanta waktu & UI
 * ============================================================ */
#define BOOT_SETTLE_MS       150U
#define BOOT_SPLASH_MS       600U
#define OLED_BG_REFRESH_MS   400U
#define OLED_LIVE_MS          80U
#define MENU_ITEM_COUNT       10U
#define MENU_VISIBLE_ROWS      4U
#define SPEED_MENU_ITEMS      15U
#define SENSOR_TEST_PAGES      4U
#define CALIB_VIEW_PAGES       5U
#define OLED_TEST_PAGES        5U
#define MANUAL_SPD_STEP      100
#define MOTOR_WALK_PWM       600U
#define AUTO_L298N_PAUSE_MS  700U

typedef enum {
    MODE_MENU = 0,
    MODE_TRACK_KIRI,
    MODE_TRACK_KANAN,
    MODE_SIMPLE_FOLLOW,
    MODE_SPEED_SETUP,
    MODE_SENSOR_TEST,
    MODE_CALIB,
    MODE_MOTOR_PRESET,
    MODE_MOTOR_MANUAL,
    MODE_OLED_TEST,
    MODE_BUTTON_TEST
} TestMode_t;

typedef enum {
    MP_SET = 0,
    MP_BRAKE,
    MP_WALK,
    MP_AUTO_L298N
} MotorPhaseKind_t;

typedef struct {
    const char *label;
    int16_t     l;
    int16_t     r;
    uint32_t    dur_ms;
} AutoL298nStep_t;

static const AutoL298nStep_t AUTO_L298N_STEPS[] = {
    { "1/8 KIRI Maju (IN4)",   420,    0, 1500U },
    { "2/8 KIRI Mndr (IN3)",  -420,    0, 1500U },
    { "3/8 KNN Maju  (IN1)",     0,  420, 1500U },
    { "4/8 KNN Mndr  (IN2)",     0, -420, 1500U },
    { "5/8 MAJU Lurus",        450,  450, 1500U },
    { "6/8 MUNDUR Lurus",     -450, -450, 1500U },
    { "7/8 PUTAR Kiri",       -350,  350, 1200U },
    { "8/8 PUTAR Kanan",       350, -350, 1200U },
};
#define AUTO_L298N_COUNT ((uint8_t)(sizeof(AUTO_L298N_STEPS) / sizeof(AUTO_L298N_STEPS[0])))

typedef struct {
    const char      *name;
    MotorPhaseKind_t kind;
    int16_t          l;
    int16_t          r;
    uint8_t          ch;
} MotorPhase_t;

static const MotorPhase_t MOTOR_PHASES[] = {
    { "AUTO TEST L298N (8x)", MP_AUTO_L298N, 0,    0, 0 },
    { "KIRI Maju Pelan",      MP_SET,      400,    0, 0 },
    { "KIRI Maju Cepat",      MP_SET,      700,    0, 0 },
    { "KIRI Mundur",          MP_SET,     -400,    0, 0 },
    { "KANAN Maju Pelan",     MP_SET,        0,  400, 0 },
    { "KANAN Maju Cepat",     MP_SET,        0,  700, 0 },
    { "KANAN Mundur",         MP_SET,        0, -400, 0 },
    { "MAJU Lurus Pelan",     MP_SET,      450,  450, 0 },
    { "MAJU Lurus Cepat",     MP_SET,      700,  700, 0 },
    { "MUNDUR Lurus",         MP_SET,     -450, -450, 0 },
    { "PUTAR Kiri (Spin)",    MP_SET,     -350,  350, 0 },
    { "PUTAR Kanan (Spin)",   MP_SET,      350, -350, 0 },
    { "REM Aktif (Brake)",    MP_BRAKE,      0,    0, 0 },
    { "IN4 PA10 (Kiri+)",     MP_WALK,       0,    0, 2 },
    { "IN3 PA11 (Kiri-)",     MP_WALK,       0,    0, 3 },
    { "IN1 PA9  (Kanan+)",    MP_WALK,       0,    0, 1 },
    { "IN2 PA8  (Kanan-)",    MP_WALK,       0,    0, 0 },
};
#define MOTOR_PHASE_COUNT ((uint8_t)(sizeof(MOTOR_PHASES) / sizeof(MOTOR_PHASES[0])))

typedef struct {
    const char *label;
    uint8_t     target;
    uint16_t    freq_hz;
    bool        slow_decay;
} ManualProfile_t;

static const ManualProfile_t MANUAL_PROFILES[] = {
    { "KIRI+KANAN",  0U, 1000U, false },
    { "KIRI SAJA",   1U, 1000U, false },
    { "KANAN SAJA",  2U, 1000U, false },
    { "PUTAR KIRI",  3U, 1000U, false },
    { "PUTAR KANAN", 4U, 1000U, false },
    { "L+R 500Hz",   0U,  500U, false },
    { "L+R 2kHz",    0U, 2000U, false },
};
#define MANUAL_PROFILE_COUNT ((uint8_t)(sizeof(MANUAL_PROFILES) / sizeof(MANUAL_PROFILES[0])))

/* ============================================================
 * State internal & parameter tersimpan
 * ============================================================ */
static Params_t   s_params;
static uint8_t    s_flash_loaded = 0U;

static TestMode_t s_mode         = MODE_MENU;
static uint8_t    s_menu_idx     = 0U;
static uint8_t    s_menu_top     = 0U;
static uint8_t    s_oled_ok      = 0U;
static uint8_t    s_oled_addr    = 0x3C;
static uint8_t    s_oled_dirty   = 1U;

/* State Sensor & Kalibrasi */
static uint8_t    s_sens_page     = 0U; /* 0=Norm+Pos, 1=RawBar, 2=Raw0-7, 3=Raw8-15 */
static uint8_t    s_sens_hold     = 0U;
static uint16_t   s_disp_raw[SENSOR_COUNT];
static uint16_t   s_disp_norm[SENSOR_COUNT];
static int16_t    s_disp_pos      = 0;
static bool       s_disp_line_vis = false;
static uint32_t   s_disp_scan_us  = 0U;

static uint8_t    s_calib_running = 0U;
static uint8_t    s_calib_page    = 0U; /* 0=Info, 1=Min0-7, 2=Max0-7, 3=Min8-15, 4=Max8-15 */

/* State Motor */
static uint8_t    s_motor_armed    = 0U;
static uint8_t    s_motor_phase    = 0U;
static int16_t    s_cmd_left       = 0;
static int16_t    s_cmd_right      = 0;
static int16_t    s_manual_spd     = 400;
static uint8_t    s_manual_target  = 0U;
static uint8_t    s_manual_profile = 0U;
static uint8_t    s_auto_step      = 0U;
static uint8_t    s_auto_in_pause  = 0U;
static uint8_t    s_auto_done      = 0U;
static uint32_t   s_auto_step_t0   = 0U;

/* State Ikut Garis Hitam (5-Zona Follow) */
static SimpleFollow_Ctrl_t s_follow_ctrl;
static SimpleFollow_Out_t  s_follow_out;
static uint32_t            s_follow_last_cyc     = 0U;
static uint8_t             s_follow_inv          = 0U;
static float               s_follow_inv_ms       = 0.0f;
static uint8_t             s_follow_inv_guard    = 0U;
static float               s_follow_inv_guard_ms = 0.0f;

/* State Navigasi Lintasan TED 2026 (Arena Kiri & Kanan) */
static TrackRunner_t       s_track_runner;
static TrackRunner_Out_t   s_track_out;
static TrackArena_t        s_track_arena       = TRACK_ARENA_LEFT;
static TrackCheckpoint_t   s_track_cp          = TRACK_CP_START;
static TrackCheckpoint_t   s_track_max_cp      = TRACK_CP_START;
static uint16_t            s_track_retry_cnt   = 0U;
static uint32_t            s_track_race_ms     = 0U;
static uint8_t             s_track_retry_ready = 0U;
static uint8_t             s_track_ignore_rel  = 0U;
static uint16_t            s_track_last_step   = 0U;
static TrackRunState_t     s_track_stop_reason = TRACK_ST_IDLE;
static uint8_t             s_track_last_inv    = 0U;
static uint16_t            s_track_last_dist   = 0U;
static int16_t             s_track_last_pos    = 0;
static uint8_t             s_track_last_guard  = 0U;
static const char         *s_track_last_label  = "";
static uint8_t             s_track_show_report = 0U;
static uint32_t            s_track_last_cyc    = 0U;

/* State Setting Kecepatan */
static uint8_t             s_spd_idx  = 0U;
static uint8_t             s_spd_top  = 0U;
static uint8_t             s_spd_edit = 0U;

/* State Test OLED */
static uint8_t    s_oled_page        = 0U;
static uint8_t    s_oled_checker_inv = 0U;
static uint8_t    s_oled_frame_mode  = 0U;
static int16_t    s_anim_x10         = 75;
static int16_t    s_anim_dir         = 1;
static uint32_t   s_last_frame_ms    = 0U;

/* State Test Tombol */
static uint32_t   s_btn_cnt[4]        = { 0U, 0U, 0U, 0U };
static char       s_btn_last_evt[22]  = "Tekan tombol...";
static uint8_t    s_prev_raw_mask     = 0U;
static uint32_t   s_back_last_ms      = 0U;
static uint32_t   s_back_hold_t0      = 0U;

/* Timer loop */
static uint32_t   s_last_oled       = 0U;
static uint32_t   s_last_oled_retry = 0U;
static uint32_t   s_last_led        = 0U;

/* ============================================================
 * Helper OLED, Flash, & Motor
 * ============================================================ */
static void oled_init_safe(bool force_init)
{
    bool a3c = SH1106_Probe(0x3C);
    bool a3d = a3c ? false : SH1106_Probe(0x3D);
    g_sh1106_scan_count = (a3c ? 1U : 0U) + (a3d ? 1U : 0U);
    if (a3c || a3d) {
        s_oled_ok   = 1U;
        s_oled_addr = a3c ? 0x3C : 0x3D;
        SH1106_SetAddress(s_oled_addr);
        SH1106_Init();
    } else {
        s_oled_ok = 0U;
        if (force_init) {
            s_oled_addr = 0x3C;
            SH1106_SetAddress(s_oled_addr);
            SH1106_Init();
        }
    }
}

static void draw_boot_splash(void)
{
    char buf[24];
    SH1106_Clear();
    SH1106_DrawString(0,  4, "LF TED 2026 - SV UGM");
    SH1106_DrawLine(0, 14, 127, 14, true);
    SH1106_DrawString(0, 22, "DRV: L298N + 16CH");
    snprintf(buf, sizeof(buf), "Calib: %s", s_flash_loaded ? "FLASH OK" : "DEFAULT");
    SH1106_DrawString(0, 34, buf);
    snprintf(buf, sizeof(buf), "OLED: 0x%02X (%s)",
             (unsigned)s_oled_addr,
             (g_sh1106_swapped != 0U) ? "BitB" : "I2C1");
    SH1106_DrawString(0, 50, buf);
    SH1106_Update();
}

static void show_flash_message(const char *line1, const char *line2, uint32_t hold_ms)
{
    SH1106_Clear();
    SH1106_DrawRect(0, 0, SH1106_WIDTH, SH1106_HEIGHT, true);
    SH1106_DrawString(8, 20, line1);
    SH1106_DrawString(8, 34, line2);
    SH1106_Update();
    if (hold_ms > 0U) {
        HAL_Delay(hold_ms);
    }
}

static void motor_disarm_safe(void)
{
    s_motor_armed   = 0U;
    s_auto_in_pause = 0U;
    Motor_Coast();
    s_cmd_left  = 0;
    s_cmd_right = 0;
}

static void track_sync_preview_meta(void)
{
    s_track_out.step_idx   = s_track_runner.step_idx;
    s_track_out.step_count = s_track_runner.step_count;
    s_track_out.last_cp    = s_track_cp;
    s_track_out.step_label = (s_track_runner.steps != NULL && s_track_runner.step_idx < s_track_runner.step_count)
                           ? s_track_runner.steps[s_track_runner.step_idx].label
                           : "";
}

static void track_reset_match(void)
{
    s_track_max_cp      = TRACK_CP_START;
    s_track_cp          = TRACK_CP_START;
    s_track_retry_cnt   = 0U;
    s_track_race_ms     = 0U;
    s_track_retry_ready = 0U;
    s_track_show_report = 0U;
    s_track_stop_reason = TRACK_ST_IDLE;
    s_track_last_step   = 0U;
    s_track_last_inv    = 0U;
    s_track_last_dist   = 0U;
    s_track_last_pos    = 0;
    s_track_last_guard  = 0U;
    s_track_last_label  = "";
    Params_SetStartCp(&s_params, (uint8_t)s_track_cp);
    TrackRunner_Prepare(&s_track_runner, &s_params, s_track_arena, s_track_cp);
    s_track_out.state         = TRACK_ST_IDLE;
    s_track_out.left          = 0;
    s_track_out.right         = 0;
    s_track_out.brake         = 0U;
    s_track_out.active_invert = 0U;
    s_track_out.pos           = 0;
    s_track_out.elapsed_ms    = 0U;
    s_track_out.step_dist_cm  = 0U;
    s_track_out.inv_guard     = 0U;
    track_sync_preview_meta();
    s_oled_dirty = 1U;
}

static void track_enter_retry_standby(TrackRunState_t reason)
{
    s_track_race_ms    += s_track_out.elapsed_ms;
    s_track_last_step   = s_track_out.step_idx;
    s_track_stop_reason = reason;
    s_track_last_inv    = s_track_out.active_invert;
    s_track_last_dist   = s_track_out.step_dist_cm;
    s_track_last_pos    = s_track_out.pos;
    s_track_last_guard  = s_track_out.inv_guard;
    s_track_last_label  = (s_track_out.step_label != NULL) ? s_track_out.step_label : "";

    if ((uint8_t)s_track_out.last_cp > (uint8_t)s_track_max_cp) {
        s_track_max_cp = s_track_out.last_cp;
    }

    /* Kunci titik RETRY ke checkpoint terakhir yang sudah dicapai (unlimited retry) */
    s_track_cp = s_track_max_cp;
    Params_SetStartCp(&s_params, (uint8_t)s_track_cp);
    TrackRunner_Prepare(&s_track_runner, &s_params, s_track_arena, s_track_cp);
    track_sync_preview_meta();

    if (reason == TRACK_ST_FINISHED) {
        s_track_show_report = 1U;
        s_track_retry_ready = 0U;
    } else {
        s_track_retry_ready = 1U;
        s_track_show_report = 0U;
    }
    s_oled_dirty = 1U;
}

static void motor_compute_manual_lr(int16_t *out_l, int16_t *out_r)
{
    switch (s_manual_target) {
    case 1U: /* KIRI SAJA */
        *out_l = s_manual_spd;
        *out_r = 0;
        break;
    case 2U: /* KANAN SAJA */
        *out_l = 0;
        *out_r = s_manual_spd;
        break;
    case 3U: /* PUTAR KIRI */
        *out_l = (int16_t)(-s_manual_spd);
        *out_r = s_manual_spd;
        break;
    case 4U: /* PUTAR KANAN */
        *out_l = s_manual_spd;
        *out_r = (int16_t)(-s_manual_spd);
        break;
    case 0U: /* KIRI + KANAN */
    default:
        *out_l = s_manual_spd;
        *out_r = s_manual_spd;
        break;
    }
}

static void apply_manual_profile(uint8_t idx)
{
    const ManualProfile_t *mp = &MANUAL_PROFILES[idx];
    s_manual_profile = idx;
    s_manual_target  = mp->target;
    Motor_SetFreqHz(mp->freq_hz);
    Motor_SetSlowDecay(mp->slow_decay);
}

static void motor_apply_current(void)
{
    if (!s_motor_armed) {
        Motor_Coast();
        s_cmd_left  = 0;
        s_cmd_right = 0;
        return;
    }

    if (s_mode == MODE_MOTOR_MANUAL) {
        int16_t l = 0;
        int16_t r = 0;
        motor_compute_manual_lr(&l, &r);
        Motor_Set(l, r);
        s_cmd_left  = l;
        s_cmd_right = r;
        return;
    }

    const MotorPhase_t *p = &MOTOR_PHASES[s_motor_phase];
    switch (p->kind) {
    case MP_BRAKE:
        Motor_Brake();
        s_cmd_left  = 0;
        s_cmd_right = 0;
        break;

    case MP_WALK:
        Motor_SetChannelRaw(p->ch, MOTOR_WALK_PWM);
        s_cmd_left  = (p->ch == 2U) ?  (int16_t)MOTOR_WALK_PWM : ((p->ch == 3U) ? -(int16_t)MOTOR_WALK_PWM : 0);
        s_cmd_right = (p->ch == 1U) ?  (int16_t)MOTOR_WALK_PWM : ((p->ch == 0U) ? -(int16_t)MOTOR_WALK_PWM : 0);
        break;

    case MP_AUTO_L298N:
        if (s_auto_in_pause != 0U || s_auto_step >= AUTO_L298N_COUNT) {
            Motor_Coast();
            s_cmd_left  = 0;
            s_cmd_right = 0;
        } else {
            const AutoL298nStep_t *st = &AUTO_L298N_STEPS[s_auto_step];
            Motor_Set(st->l, st->r);
            s_cmd_left  = st->l;
            s_cmd_right = st->r;
        }
        break;

    case MP_SET:
    default:
        Motor_Set(p->l, p->r);
        s_cmd_left  = p->l;
        s_cmd_right = p->r;
        break;
    }
}

static void motor_auto_l298n_tick(uint32_t now)
{
    if (!s_motor_armed || (s_auto_step >= AUTO_L298N_COUNT)) {
        motor_disarm_safe();
        return;
    }

    uint32_t elapsed = now - s_auto_step_t0;
    if (s_auto_in_pause == 0U) {
        if (elapsed >= AUTO_L298N_STEPS[s_auto_step].dur_ms) {
            if ((uint8_t)(s_auto_step + 1U) >= AUTO_L298N_COUNT) {
                s_auto_done = 1U;
                motor_disarm_safe();
                s_oled_dirty = 1U;
                return;
            }
            s_auto_in_pause = 1U;
            s_auto_step_t0  = now;
            s_oled_dirty    = 1U;
        }
    } else {
        if (elapsed >= AUTO_L298N_PAUSE_MS) {
            s_auto_in_pause = 0U;
            s_auto_step++;
            s_auto_step_t0 = now;
            s_oled_dirty   = 1U;
        }
    }

    motor_apply_current();
}

static int32_t clamp_i32_app(int32_t v, int32_t lo, int32_t hi)
{
    if (v < lo) { return lo; }
    if (v > hi) { return hi; }
    return v;
}

static void speed_adjust_param(uint8_t idx, int8_t dir, bool fast)
{
    switch (idx) {
    case 0U: {
        ParamsProfile_t cur = Params_GetProfile(&s_params);
        ParamsProfile_t next_p;
        if (cur >= PARAMS_PROFILE_CUSTOM) {
            next_p = (dir > 0) ? PARAMS_PROFILE_NORMAL : PARAMS_PROFILE_SAFE;
        } else {
            int32_t v = ((int32_t)cur + (int32_t)dir + 3) % 3;
            next_p = (ParamsProfile_t)v;
        }
        Params_ApplyProfile(&s_params, next_p);
        break;
    }
    case 1U: {
        int32_t mult = fast ? 5 : 1;
        int32_t spd = clamp_i32_app((int32_t)s_params.base_speed + ((int32_t)dir * SIMPLE_SPEED_STEP * mult),
                                    SIMPLE_MIN_SPEED, SIMPLE_MAX_SPEED);
        s_params.base_speed = (int16_t)spd;
        if (s_params.max_speed < s_params.base_speed) {
            s_params.max_speed = s_params.base_speed;
        }
        Params_MarkCustom(&s_params);
        break;
    }
    case 2U: {
        int32_t mult = fast ? 5 : 1;
        int32_t lo  = (s_params.base_speed > 200) ? (int32_t)s_params.base_speed : 200;
        int32_t spd = clamp_i32_app((int32_t)s_params.max_speed + ((int32_t)dir * SIMPLE_SPEED_STEP * mult),
                                    lo, MOTOR_CMD_MAX);
        s_params.max_speed = (int16_t)spd;
        Params_MarkCustom(&s_params);
        break;
    }
    case 3U: {
        int32_t mult = fast ? 3 : 1;
        int32_t pct = clamp_i32_app((int32_t)Params_GetTurnSlow(&s_params) + ((int32_t)dir * 5 * mult), 0, 85);
        Params_SetTurnSlow(&s_params, (uint8_t)pct);
        Params_MarkCustom(&s_params);
        break;
    }
    case 4U: {
        int32_t mult = fast ? 3 : 1;
        int32_t spd = clamp_i32_app((int32_t)Params_GetSpinSpeed(&s_params) + ((int32_t)dir * 15 * mult), 200, 500);
        Params_SetSpinSpeed(&s_params, (uint16_t)spd);
        Params_MarkCustom(&s_params);
        break;
    }
    case 5U: {
        int32_t mult = fast ? 3 : 1;
        int32_t pwm = clamp_i32_app((int32_t)Params_GetRevPwm(&s_params) + ((int32_t)dir * 15 * mult), 120, 420);
        Params_SetRevPwm(&s_params, (uint16_t)pwm);
        Params_MarkCustom(&s_params);
        break;
    }
    case 6U: {
        int32_t mult = fast ? 3 : 1;
        int32_t trim = clamp_i32_app((int32_t)Params_GetMotorTrim(&s_params) + ((int32_t)dir * 5 * mult), -60, 60);
        Params_SetMotorTrim(&s_params, (int8_t)trim);
        break;
    }
    case 7U: {
        int32_t mult = fast ? 3 : 1;
        int32_t th = clamp_i32_app((int32_t)Params_GetLineTh(&s_params) + ((int32_t)dir * 20 * mult), 200, 650);
        Params_SetLineTh(&s_params, (uint16_t)th);
        break;
    }
    case 8U: {
        int32_t mult = fast ? 3 : 1;
        int32_t pct = clamp_i32_app((int32_t)Params_GetDistScalePct(&s_params) + ((int32_t)dir * 5 * mult), 60, 150);
        Params_SetDistScalePct(&s_params, (uint8_t)pct);
        break;
    }
    case 9U: {
        int32_t mult = fast ? 2 : 1;
        int32_t pct = clamp_i32_app((int32_t)Params_GetPushScalePct(&s_params) + ((int32_t)dir * 10 * mult), 60, 150);
        Params_SetPushScalePct(&s_params, (uint8_t)pct);
        Params_MarkCustom(&s_params);
        break;
    }
    case 10U: {
        int32_t mult = fast ? 2 : 1;
        int32_t ms = clamp_i32_app((int32_t)Params_GetTurnMinMs(&s_params) + ((int32_t)dir * 10 * mult), 50, 160);
        Params_SetTurnMinMs(&s_params, (uint16_t)ms);
        Params_MarkCustom(&s_params);
        break;
    }
    case 11U: {
        int32_t mult = fast ? 2 : 1;
        int32_t ms = clamp_i32_app((int32_t)Params_GetTrigDebMs(&s_params) + ((int32_t)dir * 2 * mult), 4, 24);
        Params_SetTrigDebMs(&s_params, (uint8_t)ms);
        break;
    }
    case 12U: {
        int32_t mult = fast ? 2 : 1;
        int32_t ms = clamp_i32_app((int32_t)Params_GetInvDebMs(&s_params) + ((int32_t)dir * 2 * mult), 2, 24);
        Params_SetInvDebMs(&s_params, (uint8_t)ms);
        break;
    }
    case 13U: {
        int32_t mult = fast ? 2 : 1;
        int32_t ms = clamp_i32_app((int32_t)Params_GetLostStopMs(&s_params) + ((int32_t)dir * 100 * mult), 300, 1500);
        Params_SetLostStopMs(&s_params, (uint16_t)ms);
        break;
    }
    default:
        break;
    }
}

static void follow_auto_invert_norm(const uint16_t raw_blk[SENSOR_COUNT],
                                    uint16_t line_th,
                                    float dt_ms,
                                    uint16_t out_norm[SENSOR_COUNT])
{
    uint16_t f_min = (uint16_t)SENSOR_NORM_MAX;
    uint16_t f_max = 0U;
    for (int i = 4; i <= 11; i++) {
        if (raw_blk[i] < f_min) { f_min = raw_blk[i]; }
        if (raw_blk[i] > f_max) { f_max = raw_blk[i]; }
    }

    uint8_t adapt_blk = 0U, adapt_wht = 0U, edge_l = 0U, edge_r = 0U;
    uint8_t w_clust = 0U, b_clust = 0U;
    uint8_t raw_front_blk = 0U, lw_blk = 0U, rw_blk = 0U;
    for (int i = 0; i < SENSOR_COUNT; i++) {
        if (raw_blk[i] >= line_th) {
            if (i <= 3)               { lw_blk++; }
            else if (i <= 11)         { raw_front_blk++; }
            else                      { rw_blk++; }
        }
    }
    if ((f_max > f_min) && ((uint16_t)(f_max - f_min) >= 220U) && (f_max >= line_th)) {
        uint16_t f_mid = (uint16_t)(((uint32_t)f_min + (uint32_t)f_max) / 2U);
        bool in_w = false, in_b = false;
        for (int i = 4; i <= 11; i++) {
            if (raw_blk[i] >= f_mid) {
                adapt_blk++;
                if (!in_b) { in_b = true; b_clust++; }
                in_w = false;
            } else {
                adapt_wht++;
                if (!in_w) { in_w = true; w_clust++; }
                in_b = false;
            }
        }
        edge_l = (raw_blk[4]  >= f_mid) ? 1U : 0U;
        edge_r = (raw_blk[11] >= f_mid) ? 1U : 0U;
    }

    float dt = (dt_ms < 0.5f) ? 0.5f : ((dt_ms > 50.0f) ? 50.0f : dt_ms);
    float inv_deb = (float)Params_GetInvDebMs(&s_params);
    if (s_follow_inv == 0U) {
        bool front_enter    = (adapt_blk >= 5U && adapt_wht >= 1U && adapt_wht <= 3U &&
                               edge_l == 1U && edge_r == 1U && w_clust == 1U);
        bool shoulder_enter = ((raw_front_blk >= 5U || adapt_blk >= 5U) &&
                               lw_blk >= 1U && rw_blk >= 1U);
        bool enter_cond     = (front_enter || shoulder_enter);
        if (enter_cond) {
            s_follow_inv_ms += dt;
            if (s_follow_inv_ms >= inv_deb) {
                s_follow_inv          = 1U;
                s_follow_inv_ms       = 0.0f;
                s_follow_inv_guard    = 1U;
                s_follow_inv_guard_ms = 0.0f;
            }
        } else {
            s_follow_inv_ms = 0.0f;
        }
    } else {
        bool exit_cond = (adapt_wht >= 5U && adapt_blk >= 1U && adapt_blk <= 3U &&
                          edge_l == 0U && edge_r == 0U && b_clust == 1U);
        if (exit_cond) {
            s_follow_inv_ms += dt;
            if (s_follow_inv_ms >= inv_deb) {
                s_follow_inv          = 0U;
                s_follow_inv_ms       = 0.0f;
                s_follow_inv_guard    = 0U;
                s_follow_inv_guard_ms = 0.0f;
            }
        } else {
            s_follow_inv_ms = 0.0f;
        }
    }

    if (s_follow_inv == 0U) {
        for (int i = 0; i < SENSOR_COUNT; i++) {
            out_norm[i] = raw_blk[i];
        }
        return;
    }

    if (s_follow_inv_guard != 0U) {
        s_follow_inv_guard_ms += dt;
        if ((lw_blk >= 4U && rw_blk >= 4U) || (s_follow_inv_guard_ms >= 250.0f)) {
            s_follow_inv_guard = 0U;
        }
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
    int pk_lo = (s_follow_inv_guard != 0U) ? 4 : 0;
    int pk_hi = (s_follow_inv_guard != 0U) ? 11 : (SENSOR_COUNT - 1);
    for (int i = pk_lo; i <= pk_hi; i++) {
        if (inv_raw[i] > pk_max) {
            pk_max = inv_raw[i];
        }
    }

    uint16_t span = (pk_max > bg_floor) ? (uint16_t)(pk_max - bg_floor) : 0U;
    if ((span >= 300U) && (pk_max >= 550U) && (bg_floor < 550U)) {
        for (int i = 0; i < SENSOR_COUNT; i++) {
            if (inv_raw[i] <= bg_floor) {
                out_norm[i] = 0U;
            } else if (inv_raw[i] >= pk_max) {
                out_norm[i] = (uint16_t)SENSOR_NORM_MAX;
            } else {
                out_norm[i] = (uint16_t)(((uint32_t)(inv_raw[i] - bg_floor) * (uint32_t)SENSOR_NORM_MAX) / (uint32_t)span);
            }
        }
    } else if (pk_max < 620U) {
        for (int i = 0; i < SENSOR_COUNT; i++) {
            out_norm[i] = 0U;
        }
    } else {
        for (int i = 0; i < SENSOR_COUNT; i++) {
            out_norm[i] = inv_raw[i];
        }
    }

    if (s_follow_inv_guard != 0U) {
        for (int i = 0; i <= 3; i++) {
            out_norm[i] = 0U;
        }
        for (int i = 12; i <= 15; i++) {
            out_norm[i] = 0U;
        }
    } else if ((raw_blk[4] >= line_th) && (raw_blk[11] >= line_th)) {
        bool lw_white = true, rw_white = true;
        for (int i = 0; i <= 3; i++) {
            if (raw_blk[i] >= line_th) { lw_white = false; }
        }
        for (int i = 12; i <= 15; i++) {
            if (raw_blk[i] >= line_th) { rw_white = false; }
        }
        if (lw_white) {
            for (int i = 0; i <= 3; i++) { out_norm[i] = 0U; }
        }
        if (rw_white) {
            for (int i = 12; i <= 15; i++) { out_norm[i] = 0U; }
        }
    }
}

static void enter_mode(TestMode_t m)
{
    motor_disarm_safe();
    Motor_SetFreqHz(1000U);
    Motor_SetSlowDecay(false);
    s_mode              = m;
    s_oled_dirty        = 1U;
    Buttons_Drain();

    if (m == MODE_TRACK_KIRI || m == MODE_TRACK_KANAN) {
        Motor_SetSlowDecay(false);
        if (s_params.base_speed < SIMPLE_MIN_SPEED) {
            s_params.base_speed = SIMPLE_MIN_SPEED;
        } else if (s_params.base_speed > SIMPLE_MAX_SPEED) {
            s_params.base_speed = SIMPLE_MAX_SPEED;
        }
        if (s_params.max_speed < s_params.base_speed) {
            s_params.max_speed = s_params.base_speed;
        } else if (s_params.max_speed > MOTOR_CMD_MAX) {
            s_params.max_speed = MOTOR_CMD_MAX;
        }
        s_track_arena = (m == MODE_TRACK_KIRI) ? TRACK_ARENA_LEFT : TRACK_ARENA_RIGHT;
        Params_SetArenaSide(&s_params, (uint8_t)s_track_arena);
        s_track_ignore_rel = 0U;
        track_reset_match();
        s_track_last_cyc   = DWT->CYCCNT;
    } else if (m == MODE_SIMPLE_FOLLOW) {
        /* Gunakan Fast Decay agar driver L298N tetap dingin & aman dari lonjakan arus */
        Motor_SetSlowDecay(false);
        if (s_params.base_speed < SIMPLE_MIN_SPEED) {
            s_params.base_speed = SIMPLE_MIN_SPEED;
        } else if (s_params.base_speed > SIMPLE_MAX_SPEED) {
            s_params.base_speed = SIMPLE_MAX_SPEED;
        }
        if (s_params.max_speed < s_params.base_speed) {
            s_params.max_speed = s_params.base_speed;
        } else if (s_params.max_speed > MOTOR_CMD_MAX) {
            s_params.max_speed = MOTOR_CMD_MAX;
        }
        SimpleFollow_Reset(&s_follow_ctrl, &s_params);
        s_follow_out.state      = SF_STOP_WHITE;
        s_follow_out.left       = 0;
        s_follow_out.right      = 0;
        s_follow_out.pos        = 0;
        s_follow_out.eff_speed  = 0;
        s_follow_out.zone       = 0U;
        s_follow_out.left_cnt   = 0U;
        s_follow_out.right_cnt  = 0U;
        s_follow_out.curve_flag = 0U;
        s_follow_inv            = 0U;
        s_follow_inv_ms         = 0.0f;
        s_follow_inv_guard      = 0U;
        s_follow_inv_guard_ms   = 0.0f;
        s_follow_last_cyc       = DWT->CYCCNT;
    } else if (m == MODE_SPEED_SETUP) {
        s_spd_edit = 0U;
        if (s_spd_idx >= SPEED_MENU_ITEMS) {
            s_spd_idx = 0U;
        }
    } else if (m == MODE_SENSOR_TEST) {
        s_sens_page = 0U;
        s_sens_hold = 0U;
    } else if (m == MODE_CALIB) {
        s_calib_running = 0U;
        s_calib_page    = 0U;
    } else if (m == MODE_MOTOR_PRESET) {
        s_motor_phase   = 0U;
        s_auto_step     = 0U;
        s_auto_in_pause = 0U;
        s_auto_done     = 0U;
    } else if (m == MODE_MOTOR_MANUAL) {
        s_manual_spd = 400;
        apply_manual_profile(0U);
    } else if (m == MODE_OLED_TEST) {
        s_oled_page        = 0U;
        s_oled_checker_inv = 0U;
        s_oled_frame_mode  = 0U;
    } else if (m == MODE_BUTTON_TEST) {
        snprintf(s_btn_last_evt, sizeof(s_btn_last_evt), "Tekan tombol...");
        s_back_last_ms  = 0U;
        s_back_hold_t0  = 0U;
        s_prev_raw_mask = Buttons_GetRawMask();
    }
}

/* ============================================================
 * Render tiap layar OLED
 * ============================================================ */
static void draw_pwm_bar(int x, int y, int w, int h, int16_t cmd)
{
    int mid = x + w / 2;
    if (cmd > MOTOR_CMD_MAX) {
        cmd = MOTOR_CMD_MAX;
    }
    if (cmd < -MOTOR_CMD_MAX) {
        cmd = -MOTOR_CMD_MAX;
    }

    SH1106_DrawRect(x, y, w, h, true);
    SH1106_DrawLine(mid, y, mid, y + h - 1, true);

    int len = (int)cmd * (w / 2) / MOTOR_CMD_MAX;
    if (len > 0) {
        SH1106_DrawFillRect(mid, y + 1, len, h - 2, true);
    } else if (len < 0) {
        SH1106_DrawFillRect(mid + len, y + 1, -len, h - 2, true);
    }
}

static void render_menu(void)
{
    static const char *const ITEMS[MENU_ITEM_COUNT] = {
        "1.Arena KIRI(Merah)",
        "2.Arena KANAN(Knng)",
        "3.Ikut Garis (Zona)",
        "4.Setting Robot",
        "5.Test Sensor 16CH",
        "6.Kalibrasi Sensor",
        "7.Test Motor Preset",
        "8.Test Motor Manual",
        "9.Test Layar OLED",
        "10.Test Tombol/Pin"
    };
    char buf[32];

    if (s_menu_idx < s_menu_top) {
        s_menu_top = s_menu_idx;
    } else if (s_menu_idx >= (uint8_t)(s_menu_top + MENU_VISIBLE_ROWS)) {
        s_menu_top = (uint8_t)(s_menu_idx - MENU_VISIBLE_ROWS + 1U);
    }

    SH1106_Clear();
    SH1106_DrawString(0, 0, "== TEST LF TED26 ==");

    for (uint8_t row = 0U; row < MENU_VISIBLE_ROWS; row++) {
        uint8_t idx = (uint8_t)(s_menu_top + row);
        if (idx >= MENU_ITEM_COUNT) {
            break;
        }
        snprintf(buf, sizeof(buf), "%c%s",
                 (idx == s_menu_idx) ? '>' : ' ', ITEMS[idx]);
        SH1106_DrawString(0, 12 + (int)row * 10, buf);
    }

    /* Indikator scroll kanan jika masih ada item di atas/bawah */
    if (s_menu_top > 0U) {
        SH1106_DrawChar(122, 12, '^');
    }
    if ((uint8_t)(s_menu_top + MENU_VISIBLE_ROWS) < MENU_ITEM_COUNT) {
        SH1106_DrawChar(122, 42, 'v');
    }

    SH1106_DrawLine(0, 53, 127, 53, true);
    SH1106_DrawString(0, 56, "U/D:Pilih  OK:Masuk");
    SH1106_Update();
}

static void render_track_run(void)
{
    char buf[32];
    const char *arena_short = TrackMap_ArenaShort(s_track_arena);
    SH1106_Clear();

    if (s_motor_armed) {
        snprintf(buf, sizeof(buf), "ARENA %-5s  [RUN!]", arena_short);
        SH1106_DrawString(0, 0, buf);
        if (s_track_retry_cnt > 0U) {
            snprintf(buf, sizeof(buf), "Retry#%u: %-11s",
                     (unsigned)s_track_retry_cnt,
                     TrackMap_CheckpointName(s_track_cp));
        } else {
            snprintf(buf, sizeof(buf), "Mulai : %-12s",
                     TrackMap_CheckpointName(s_track_cp));
        }
        SH1106_DrawString(0, 14, buf);
        snprintf(buf, sizeof(buf), "BaseSpd: %3d", (int)s_params.base_speed);
        SH1106_DrawString(0, 26, buf);
        SH1106_DrawString(0, 38, "Angkat/OK/BK: Retry");
        SH1106_DrawString(0, 55, "OK/BK:Stop->Retry");
    } else if (s_track_show_report) {
        snprintf(buf, sizeof(buf), "%-5s *** FINISH! ***", arena_short);
        SH1106_DrawString(0, 0, buf);

        snprintf(buf, sizeof(buf), "Total : %3lu.%02lu dtk",
                 (unsigned long)(s_track_race_ms / 1000U),
                 (unsigned long)((s_track_race_ms % 1000U) / 10U));
        SH1106_DrawString(0, 14, buf);

        uint32_t run_ms = s_track_out.elapsed_ms;
        snprintf(buf, sizeof(buf), "Run   : %3lu.%02lu dtk",
                 (unsigned long)(run_ms / 1000U),
                 (unsigned long)((run_ms % 1000U) / 10U));
        SH1106_DrawString(0, 26, buf);

        snprintf(buf, sizeof(buf), "Rty:%2ux  Max:%-5s",
                 (unsigned)s_track_retry_cnt,
                 TrackMap_CheckpointName(s_track_max_cp));
        SH1106_DrawString(0, 38, buf);

        SH1106_DrawString(0, 55, "OK:MatchBaru BK:Menu");
    } else if (s_track_retry_ready) {
        snprintf(buf, sizeof(buf), "%-5s RTY#%u->%s",
                 arena_short,
                 (unsigned)(s_track_retry_cnt + 1U),
                 TrackMap_CheckpointName(s_track_cp));
        SH1106_DrawString(0, 0, buf);

        const int barW = 6, gap = 2, x0 = 1, base = 26;
        for (int i = 0; i < SENSOR_COUNT; i++) {
            int h = (int)((uint32_t)s_disp_norm[i] * 16U / (uint32_t)SENSOR_NORM_MAX);
            int x = x0 + i * (barW + gap);
            if (h > 0) {
                SH1106_DrawFillRect(x, base - h, barW, h, true);
            } else {
                SH1106_DrawLine(x, base, x + barW - 1, base, true);
            }
        }
        SH1106_DrawLine(64, 9, 64, 11, true);

        uint16_t disp_dist = (s_track_last_dist > 99U) ? 99U : s_track_last_dist;
        snprintf(buf, sizeof(buf), "S%02u/%02u %s %s d%02ug%u",
                 (unsigned)(s_track_last_step + 1U),
                 (unsigned)s_track_out.step_count,
                 (s_track_stop_reason == TRACK_ST_LOST_STOP) ? "LST" : "STP",
                 (s_track_last_inv != 0U) ? "INV" : "NRM",
                 (unsigned)disp_dist,
                 (unsigned)(s_track_last_guard ? 1U : 0U));
        SH1106_DrawString(0, 29, buf);

        snprintf(buf, sizeof(buf), "%-13.13s %+6d",
                 (s_track_last_label != NULL && s_track_last_label[0] != '\0') ? s_track_last_label : "",
                 (int)s_track_last_pos);
        SH1106_DrawString(0, 41, buf);

        SH1106_DrawString(0, 55, "OK:GO! U/D:CP Hld:Rst");
    } else {
        snprintf(buf, sizeof(buf), "%-5s S:%3d  [SIAP]",
                 arena_short, (int)s_params.base_speed);
        SH1106_DrawString(0, 0, buf);

        const int barW = 6, gap = 2, x0 = 1, base = 26;
        for (int i = 0; i < SENSOR_COUNT; i++) {
            int h = (int)((uint32_t)s_disp_norm[i] * 16U / (uint32_t)SENSOR_NORM_MAX);
            int x = x0 + i * (barW + gap);
            if (h > 0) {
                SH1106_DrawFillRect(x, base - h, barW, h, true);
            } else {
                SH1106_DrawLine(x, base, x + barW - 1, base, true);
            }
        }
        SH1106_DrawLine(64, 9, 64, 11, true);

        uint16_t start_idx = TrackMap_GetCheckpointIndex(s_track_arena, s_track_cp);
        snprintf(buf, sizeof(buf), "Mulai:%-5s (%02u/%02u)",
                 TrackMap_CheckpointName(s_track_cp),
                 (unsigned)start_idx,
                 (unsigned)s_track_out.step_count);
        SH1106_DrawString(0, 29, buf);

        snprintf(buf, sizeof(buf), "Tgt:%-17s",
                 (s_track_out.step_label != NULL) ? s_track_out.step_label : "");
        SH1106_DrawString(0, 41, buf);

        SH1106_DrawString(0, 55, "U/D:CP OK:Run BK:Menu");
    }

    SH1106_Update();
}

static void render_simple_follow(void)
{
    char buf[32];
    SH1106_Clear();

    snprintf(buf, sizeof(buf), "ZONA %s S:%3d %s",
             (s_follow_inv != 0U) ? "PTH" : "HTM",
             (int)s_params.base_speed, s_motor_armed ? "[RUN!]" : "[STOP]");
    SH1106_DrawString(0, 0, buf);

    if (s_motor_armed) {
        SH1106_DrawString(0, 14, "  ROBOT BERJALAN!");
        snprintf(buf, sizeof(buf), "RemBelok:%2u%% SAFE",
                 (unsigned)Params_GetTurnSlow(&s_params));
        SH1106_DrawString(0, 26, buf);
        SH1106_DrawString(0, 38, "Putih semua = STOP");
        SH1106_DrawString(0, 55, "OK:Stop   BACK:Menu");
    } else {
        const int barW = 6, gap = 2, x0 = 1, base = 26;
        for (int i = 0; i < SENSOR_COUNT; i++) {
            int h = (int)((uint32_t)s_disp_norm[i] * 16U / (uint32_t)SENSOR_NORM_MAX);
            int x = x0 + i * (barW + gap);
            if (h > 0) {
                SH1106_DrawFillRect(x, base - h, barW, h, true);
            } else {
                SH1106_DrawLine(x, base, x + barW - 1, base, true);
            }
        }
        SH1106_DrawLine(64, 9, 64, 11, true);

        snprintf(buf, sizeof(buf), "K:%u Kn:%u %-10s",
                 (unsigned)s_follow_out.left_cnt,
                 (unsigned)s_follow_out.right_cnt,
                 SimpleFollow_StateName(s_follow_out.state));
        SH1106_DrawString(0, 29, buf);

        snprintf(buf, sizeof(buf), "E:%3d L:%+4d R:%+4d",
                 (int)s_follow_out.eff_speed,
                 (int)s_follow_out.left,
                 (int)s_follow_out.right);
        SH1106_DrawString(0, 41, buf);

        SH1106_DrawString(0, 55, "U/D:Spd OK:Run BK:Ex");
    }

    SH1106_Update();
}

static void render_speed_setup(void)
{
    char buf[32];

    if (s_spd_idx < s_spd_top) {
        s_spd_top = s_spd_idx;
    } else if (s_spd_idx >= (uint8_t)(s_spd_top + MENU_VISIBLE_ROWS)) {
        s_spd_top = (uint8_t)(s_spd_idx - MENU_VISIBLE_ROWS + 1U);
    }

    SH1106_Clear();
    if (s_spd_edit) {
        SH1106_DrawString(0, 0, "== EDIT NILAI ==");
    } else {
        snprintf(buf, sizeof(buf), "SETTING ROBOT %2u/%2u",
                 (unsigned)(s_spd_idx + 1U), (unsigned)SPEED_MENU_ITEMS);
        SH1106_DrawString(0, 0, buf);
    }

    for (uint8_t row = 0U; row < MENU_VISIBLE_ROWS; row++) {
        uint8_t idx = (uint8_t)(s_spd_top + row);
        if (idx >= SPEED_MENU_ITEMS) {
            break;
        }
        char cur = (idx == s_spd_idx) ? (s_spd_edit ? '*' : '>') : ' ';
        switch (idx) {
        case 0U:
            snprintf(buf, sizeof(buf), "%cProfil  : %-6s",
                     cur, Params_ProfileName(Params_GetProfile(&s_params)));
            break;
        case 1U:
            snprintf(buf, sizeof(buf), "%cBaseSpd : %4d", cur, (int)s_params.base_speed);
            break;
        case 2U:
            snprintf(buf, sizeof(buf), "%cMaxSpd  : %4d", cur, (int)s_params.max_speed);
            break;
        case 3U:
            snprintf(buf, sizeof(buf), "%cRemBelok: %3u%%",
                     cur, (unsigned)Params_GetTurnSlow(&s_params));
            break;
        case 4U:
            snprintf(buf, sizeof(buf), "%cSpinSpd : %4u",
                     cur, (unsigned)Params_GetSpinSpeed(&s_params));
            break;
        case 5U:
            snprintf(buf, sizeof(buf), "%cRevPwm  : %4u",
                     cur, (unsigned)Params_GetRevPwm(&s_params));
            break;
        case 6U:
            snprintf(buf, sizeof(buf), "%cMotTrim : %+4d",
                     cur, (int)Params_GetMotorTrim(&s_params));
            break;
        case 7U:
            snprintf(buf, sizeof(buf), "%cLineTh  : %4u",
                     cur, (unsigned)Params_GetLineTh(&s_params));
            break;
        case 8U:
            snprintf(buf, sizeof(buf), "%cDistCal : %3u%%",
                     cur, (unsigned)Params_GetDistScalePct(&s_params));
            break;
        case 9U:
            snprintf(buf, sizeof(buf), "%cPushPct : %3u%%",
                     cur, (unsigned)Params_GetPushScalePct(&s_params));
            break;
        case 10U:
            snprintf(buf, sizeof(buf), "%cTurnMin : %3ums",
                     cur, (unsigned)Params_GetTurnMinMs(&s_params));
            break;
        case 11U:
            snprintf(buf, sizeof(buf), "%cTrigDeb : %3ums",
                     cur, (unsigned)Params_GetTrigDebMs(&s_params));
            break;
        case 12U:
            snprintf(buf, sizeof(buf), "%cInvDeb  : %3ums",
                     cur, (unsigned)Params_GetInvDebMs(&s_params));
            break;
        case 13U:
            snprintf(buf, sizeof(buf), "%cLostMs  :%4ums",
                     cur, (unsigned)Params_GetLostStopMs(&s_params));
            break;
        case 14U:
        default:
            snprintf(buf, sizeof(buf), "%c[SIMPAN KE FLASH]", cur);
            break;
        }
        SH1106_DrawString(0, 12 + (int)row * 10, buf);
    }

    if (s_spd_top > 0U) {
        SH1106_DrawChar(122, 12, '^');
    }
    if ((uint8_t)(s_spd_top + MENU_VISIBLE_ROWS) < SPEED_MENU_ITEMS) {
        SH1106_DrawChar(122, 42, 'v');
    }

    SH1106_DrawLine(0, 53, 127, 53, true);
    SH1106_DrawString(0, 55, s_spd_edit ? "U/D:Ubah   OK:Selesai" : "OK:Edit HldOK:Default");
    SH1106_Update();
}

static void render_sensor_test(void)
{
    char buf[24];
    SH1106_Clear();

    if (s_sens_page == 0U) {
        /* Halaman 1/4: Bar Normalized (0..1000) + Marker Posisi */
        snprintf(buf, sizeof(buf), "NORM 1/4 %s %s",
                 s_params.invert ? "INV" : "NRM",
                 s_sens_hold ? "[H]" : "   ");
        SH1106_DrawString(0, 0, buf);

        const int barW = 6, gap = 2, x0 = 1, base = 42;
        for (int i = 0; i < SENSOR_COUNT; i++) {
            int h = (int)((uint32_t)s_disp_norm[i] * 26U / (uint32_t)SENSOR_NORM_MAX);
            int x = x0 + i * (barW + gap);
            if (h > 0) {
                SH1106_DrawFillRect(x, base - h, barW, h, true);
            } else {
                SH1106_DrawLine(x, base, x + barW - 1, base, true);
            }
        }

        /* Marker segitiga posisi (-7500..+7500 -> x = 6..122) */
        if (s_disp_line_vis) {
            int mx = 64 + ((int)s_disp_pos * 58) / SENSOR_POS_MAX;
            SH1106_DrawLine(mx - 2, 10, mx + 2, 10, true);
            SH1106_DrawLine(mx - 2, 10, mx,     13, true);
            SH1106_DrawLine(mx + 2, 10, mx,     13, true);
        }

        snprintf(buf, sizeof(buf), "pos:%+6d %s",
                 (int)s_disp_pos, s_disp_line_vis ? "LINE" : "LOST");
        SH1106_DrawString(0, 46, buf);

        snprintf(buf, sizeof(buf), "t:%4luus HldOK:Inv",
                 (unsigned long)s_disp_scan_us);
        SH1106_DrawString(0, 56, buf);
    } else if (s_sens_page == 1U) {
        /* Halaman 2/4: Bar Raw ADC (0..4095) */
        uint16_t mn = ADC_MAX;
        uint16_t mx = 0U;
        for (int i = 0; i < SENSOR_COUNT; i++) {
            if (s_disp_raw[i] < mn) { mn = s_disp_raw[i]; }
            if (s_disp_raw[i] > mx) { mx = s_disp_raw[i]; }
        }

        snprintf(buf, sizeof(buf), "RAW BAR 2/4 %s", s_sens_hold ? "[HOLD]" : "      ");
        SH1106_DrawString(0, 0, buf);

        const int barW = 6, gap = 2, x0 = 1, base = 42;
        for (int i = 0; i < SENSOR_COUNT; i++) {
            int h = (int)((uint32_t)s_disp_raw[i] * 28U / (uint32_t)ADC_MAX);
            int x = x0 + i * (barW + gap);
            if (h > 0) {
                SH1106_DrawFillRect(x, base - h, barW, h, true);
            } else {
                SH1106_DrawLine(x, base, x + barW - 1, base, true);
            }
        }

        snprintf(buf, sizeof(buf), "Mn:%4u Mx:%4u E:%lu",
                 (unsigned)mn, (unsigned)mx, (unsigned long)Sensor_GetAdcErr());
        SH1106_DrawString(0, 46, buf);
        SH1106_DrawString(0, 56, "U/D:Hal OK:Hold BK:Ex");
    } else {
        /* Halaman 3/4 (CH00..07) & 4/4 (CH08..15): Angka Raw */
        uint8_t base_ch = (s_sens_page == 2U) ? 0U : 8U;
        snprintf(buf, sizeof(buf), "RAW CH%02u-%02u %u/4 %s",
                 (unsigned)base_ch, (unsigned)(base_ch + 7U),
                 (unsigned)(s_sens_page + 1U),
                 s_sens_hold ? "H" : " ");
        SH1106_DrawString(0, 0, buf);

        for (uint8_t r = 0U; r < 4U; r++) {
            uint8_t c0 = (uint8_t)(base_ch + r * 2U);
            uint8_t c1 = (uint8_t)(c0 + 1U);
            snprintf(buf, sizeof(buf), "C%02u:%4u  C%02u:%4u",
                     (unsigned)c0, (unsigned)s_disp_raw[c0],
                     (unsigned)c1, (unsigned)s_disp_raw[c1]);
            SH1106_DrawString(0, 12 + (int)r * 10, buf);
        }
        SH1106_DrawString(0, 56, "U/D:Hal OK:Hold BK:Ex");
    }

    SH1106_Update();
}

static void render_calib(void)
{
    char buf[24];
    SH1106_Clear();

    if (s_calib_running) {
        uint16_t cmin[SENSOR_COUNT];
        uint16_t cmax[SENSOR_COUNT];
        uint32_t samples = 0U;
        Calib_GetLiveMinMax(cmin, cmax, &samples);

        uint8_t  ready = Calib_CountReadyChannels((uint16_t)SENSOR_CALIB_MIN_SPAN);
        uint16_t g_min = ADC_MAX;
        uint16_t g_max = 0U;

        SH1106_DrawString(0, 0, "KALIB! SAPU HTM+PTH");

        /* Bar spread (max - min) tiap channel 0..15 */
        const int barW = 6, gap = 2, x0 = 1, base = 36;
        for (int i = 0; i < SENSOR_COUNT; i++) {
            uint16_t span = (cmax[i] > cmin[i]) ? (uint16_t)(cmax[i] - cmin[i]) : 0U;
            if (cmin[i] < g_min) { g_min = cmin[i]; }
            if (cmax[i] > g_max) { g_max = cmax[i]; }
            int h = (int)((uint32_t)span * 24U / (uint32_t)ADC_MAX);
            int x = x0 + i * (barW + gap);
            if (h > 0) {
                SH1106_DrawFillRect(x, base - h, barW, h, true);
            } else {
                SH1106_DrawLine(x, base, x + barW - 1, base, true);
            }
        }

        snprintf(buf, sizeof(buf), "Siap:%2u/16 Smp:%4lu",
                 (unsigned)ready, (unsigned long)(samples % 10000U));
        SH1106_DrawString(0, 39, buf);

        snprintf(buf, sizeof(buf), "Mn:%4u  Mx:%4u",
                 (unsigned)((samples > 0U) ? g_min : 0U),
                 (unsigned)g_max);
        SH1106_DrawString(0, 48, buf);

        SH1106_DrawString(0, 56, "OK:Simpan  BK:Batal");
    } else if (s_calib_page == 0U) {
        uint32_t sum_span = 0U;
        for (int i = 0; i < SENSOR_COUNT; i++) {
            if (s_params.cal_max[i] > s_params.cal_min[i]) {
                sum_span += (uint32_t)(s_params.cal_max[i] - s_params.cal_min[i]);
            }
        }
        uint32_t avg_span = sum_span / SENSOR_COUNT;

        SH1106_DrawString(0, 0, "2. KALIBRASI 1/5");
        snprintf(buf, sizeof(buf), "Flash: %s",
                 s_flash_loaded ? "TERSIMPAN" : "DEFAULT");
        SH1106_DrawString(0, 11, buf);

        snprintf(buf, sizeof(buf), "Garis: %s",
                 s_params.invert ? "INVERT (PTH)" : "NORMAL (HTM)");
        SH1106_DrawString(0, 21, buf);

        snprintf(buf, sizeof(buf), "Avg Span: %4lu", (unsigned long)avg_span);
        SH1106_DrawString(0, 31, buf);

        SH1106_DrawString(0, 44, "OK:Mulai  HldOK:Inv");
        SH1106_DrawString(0, 55, "U/D:Data  BK:Menu");
    } else {
        /* Halaman 2..5: Preview cal_min & cal_max tersimpan */
        bool    is_max  = (s_calib_page == 2U || s_calib_page == 4U);
        uint8_t base_ch = (s_calib_page >= 3U) ? 8U : 0U;
        const uint16_t *arr = is_max ? s_params.cal_max : s_params.cal_min;

        snprintf(buf, sizeof(buf), "%s CH%02u-%02u %u/5",
                 is_max ? "MAX" : "MIN",
                 (unsigned)base_ch, (unsigned)(base_ch + 7U),
                 (unsigned)(s_calib_page + 1U));
        SH1106_DrawString(0, 0, buf);

        for (uint8_t r = 0U; r < 4U; r++) {
            uint8_t c0 = (uint8_t)(base_ch + r * 2U);
            uint8_t c1 = (uint8_t)(c0 + 1U);
            snprintf(buf, sizeof(buf), "C%02u:%4u  C%02u:%4u",
                     (unsigned)c0, (unsigned)arr[c0],
                     (unsigned)c1, (unsigned)arr[c1]);
            SH1106_DrawString(0, 12 + (int)r * 10, buf);
        }
        SH1106_DrawString(0, 56, "OK:Kalib U/D:Hal BK:Ex");
    }

    SH1106_Update();
}

static void render_motor_preset(void)
{
    char buf[24];
    const MotorPhase_t *p = &MOTOR_PHASES[s_motor_phase];

    SH1106_Clear();
    if (p->kind == MP_AUTO_L298N) {
        if (s_motor_armed) {
            uint8_t st = (s_auto_step < AUTO_L298N_COUNT) ? s_auto_step : 0U;
            snprintf(buf, sizeof(buf), "AUTO L298N %u/%u %s",
                     (unsigned)(st + 1U),
                     (unsigned)AUTO_L298N_COUNT,
                     s_auto_in_pause ? "[JEDA]" : "[RUN!]");
            SH1106_DrawString(0, 0, buf);
            SH1106_DrawString(0, 12,
                              s_auto_in_pause ? "Jeda aman (STOP)..." : AUTO_L298N_STEPS[st].label);
            snprintf(buf, sizeof(buf), "L:%+5d   R:%+5d", (int)s_cmd_left, (int)s_cmd_right);
            SH1106_DrawString(0, 24, buf);
            draw_pwm_bar(2,  36, 60, 12, s_cmd_left);
            draw_pwm_bar(66, 36, 60, 12, s_cmd_right);
            SH1106_DrawString(0, 55, "OK/BK:Stop   U/D:Fase");
        } else {
            snprintf(buf, sizeof(buf), "MOTOR %02u/%02u [STOP]",
                     (unsigned)(s_motor_phase + 1U),
                     (unsigned)MOTOR_PHASE_COUNT);
            SH1106_DrawString(0, 0, buf);
            if (s_auto_done != 0U) {
                SH1106_DrawString(0, 12, "AUTO L298N SELESAI!");
                SH1106_DrawString(0, 24, "Cek arah R & L td!");
            } else {
                SH1106_DrawString(0, 12, p->name);
                SH1106_DrawString(0, 24, "Angkat roda! OK:Run");
            }
            draw_pwm_bar(2,  36, 60, 12, 0);
            draw_pwm_bar(66, 36, 60, 12, 0);
            SH1106_DrawString(0, 55, "U/D:Fase OK:Run BK:Ex");
        }
    } else {
        snprintf(buf, sizeof(buf), "MOTOR %02u/%02u %s",
                 (unsigned)(s_motor_phase + 1U),
                 (unsigned)MOTOR_PHASE_COUNT,
                 s_motor_armed ? "[RUN!]" : "[STOP]");
        SH1106_DrawString(0, 0, buf);

        SH1106_DrawString(0, 12, p->name);

        snprintf(buf, sizeof(buf), "L:%+5d   R:%+5d", (int)s_cmd_left, (int)s_cmd_right);
        SH1106_DrawString(0, 24, buf);

        draw_pwm_bar(2,  36, 60, 12, s_cmd_left);
        draw_pwm_bar(66, 36, 60, 12, s_cmd_right);

        SH1106_DrawString(0, 55, "U/D:Fase OK:Run BK:Ex");
    }
    SH1106_Update();
}

static void render_motor_manual(void)
{
    char buf[24];
    int16_t preview_l = 0;
    int16_t preview_r = 0;
    motor_compute_manual_lr(&preview_l, &preview_r);

    SH1106_Clear();
    snprintf(buf, sizeof(buf), "MANUAL %+5d %s",
             (int)s_manual_spd,
             s_motor_armed ? "[RUN!]" : "[STOP]");
    SH1106_DrawString(0, 0, buf);

    snprintf(buf, sizeof(buf), "Tgt: %s", MANUAL_PROFILES[s_manual_profile].label);
    SH1106_DrawString(0, 11, buf);

    snprintf(buf, sizeof(buf), "PWM:%4luHz %s",
             (unsigned long)Motor_GetFreqHz(),
             Motor_GetSlowDecay() ? "SLOW" : "L298N");
    SH1106_DrawString(0, 21, buf);

    snprintf(buf, sizeof(buf), "L:%+5d   R:%+5d",
             (int)(s_motor_armed ? s_cmd_left  : preview_l),
             (int)(s_motor_armed ? s_cmd_right : preview_r));
    SH1106_DrawString(0, 31, buf);

    draw_pwm_bar(2,  41, 60, 11, s_motor_armed ? s_cmd_left  : 0);
    draw_pwm_bar(66, 41, 60, 11, s_motor_armed ? s_cmd_right : 0);

    SH1106_DrawString(0, 55, "U/D:Spd OK:Run/HldOpt");
    SH1106_Update();
}

static void render_oled_test(void)
{
    char buf[24];
    SH1106_Clear();

    if (s_oled_page == 0U) {
        SH1106_DrawString(0, 0, "5. OLED TEST 1/5");
        snprintf(buf, sizeof(buf), "Addr:0x%02X Bus:%s",
                 (unsigned)s_oled_addr,
                 (g_sh1106_swapped != 0U) ? "BitBang" : "HW I2C1");
        SH1106_DrawString(0, 10, buf);
        snprintf(buf, sizeof(buf), "SYSCLK: %lu MHz",
                 (unsigned long)(SystemCoreClock / 1000000UL));
        SH1106_DrawString(0, 20, buf);
        snprintf(buf, sizeof(buf), "I2C OK:%lu Err:%lu",
                 (unsigned long)g_sh1106_ok, (unsigned long)g_sh1106_fail);
        SH1106_DrawString(0, 29, buf);
        snprintf(buf, sizeof(buf), "Rec:%lu Up:%lus",
                 (unsigned long)g_sh1106_recover,
                 (unsigned long)(HAL_GetTick() / 1000U));
        SH1106_DrawString(0, 38, buf);
        SH1106_DrawString(0, 48, "OK:RstCnt U/D:Hal");
        SH1106_DrawString(0, 56, "BACK: Menu Utama");
    } else if (s_oled_page == 1U) {
        for (int y = 0; y < SH1106_HEIGHT; y += 8) {
            for (int x = 0; x < SH1106_WIDTH; x += 8) {
                uint8_t odd = (uint8_t)(((x / 8) + (y / 8)) & 1);
                if (odd ^ s_oled_checker_inv) {
                    SH1106_DrawFillRect(x, y, 8, 8, true);
                }
            }
        }
        SH1106_DrawFillRect(8, 22, 112, 20, false);
        SH1106_DrawRect(8, 22, 112, 20, true);
        SH1106_DrawString(12, 24, "CHECKER 2/5");
        SH1106_DrawString(12, 33, "OK:Inv U/D:Hal");
    } else if (s_oled_page == 2U) {
        if (!s_oled_frame_mode) {
            SH1106_DrawFillRect(0, 0, SH1106_WIDTH, SH1106_HEIGHT, true);
        } else {
            SH1106_DrawRect(0, 0, SH1106_WIDTH, SH1106_HEIGHT, true);
            SH1106_DrawRect(2, 2, SH1106_WIDTH - 4, SH1106_HEIGHT - 4, true);
            SH1106_DrawString(14, 18, "BINGKAI 128x64 3/5");
            SH1106_DrawString(14, 30, "OK:FullWhite");
            SH1106_DrawString(14, 42, "U/D:Hal  BK:Menu");
        }
    } else if (s_oled_page == 3U) {
        SH1106_DrawString(0, 0, "GEO & FONT 4/5");
        SH1106_DrawCircle(14, 24, 10, true);
        SH1106_DrawFillCircle(40, 24, 9, true);
        SH1106_DrawRect(56, 14, 22, 20, true);
        SH1106_DrawFillRect(84, 14, 20, 20, true);
        SH1106_DrawLine(110, 14, 125, 33, true);
        SH1106_DrawLine(125, 14, 110, 33, true);
        SH1106_DrawString(0, 38, "ABCabc 012345 !@#?");
        SH1106_DrawString(0, 48, "SH1106 128x64 OK");
        SH1106_DrawString(0, 56, "U/D:Hal  BK:Menu");
    } else {
        const int barW = 5, gap = 2, x0 = 9, base = 44;
        s_anim_x10 += s_anim_dir * 6;
        if (s_anim_x10 >= 145) { s_anim_x10 = 145; s_anim_dir = -1; }
        if (s_anim_x10 <= 5)   { s_anim_x10 = 5;   s_anim_dir =  1; }

        SH1106_DrawString(0, 0, "ANIMASI BAR 5/5");
        for (int i = 0; i < 16; i++) {
            int d = i * 10 - s_anim_x10;
            if (d < 0) { d = -d; }
            int h = 30 - d;
            if (h < 2) { h = 2; }
            if (h > 30) { h = 30; }
            int x = x0 + i * (barW + gap);
            SH1106_DrawFillRect(x, base - h, barW, h, true);
        }
        uint32_t fps = (s_last_frame_ms > 0U) ? (1000U / s_last_frame_ms) : 0U;
        snprintf(buf, sizeof(buf), "Frm:%lums ~%luFPS",
                 (unsigned long)s_last_frame_ms, (unsigned long)fps);
        SH1106_DrawString(0, 47, buf);
        SH1106_DrawString(0, 56, "U/D:Hal  BK:Menu");
    }

    SH1106_Update();
}

static void render_button_test(void)
{
    static const char *const LABELS[4] = { "UP", "DN", "OK", "BK" };
    uint8_t mask = Buttons_GetRawMask();
    char buf[24];

    SH1106_Clear();
    SH1106_DrawString(0, 0, "6. TEST TOMBOL & PIN");

    for (int i = 0; i < 4; i++) {
        int x = 4 + i * 31;
        if (mask & (uint8_t)(1U << i)) {
            SH1106_DrawFillRect(x, 12, 26, 14, true);
        } else {
            SH1106_DrawRect(x, 12, 26, 14, true);
        }
        SH1106_DrawString(x + 7, 28, LABELS[i]);
    }

    snprintf(buf, sizeof(buf), "U:%2lu D:%2lu O:%2lu B:%2lu",
             (unsigned long)(s_btn_cnt[0] % 100U),
             (unsigned long)(s_btn_cnt[1] % 100U),
             (unsigned long)(s_btn_cnt[2] % 100U),
             (unsigned long)(s_btn_cnt[3] % 100U));
    SH1106_DrawString(0, 38, buf);
    SH1106_DrawString(0, 47, s_btn_last_evt);
    SH1106_DrawString(0, 56, "2x/Hold BACK: Menu");
    SH1106_Update();
}

/* ============================================================
 * Proses input per mode
 * ============================================================ */
static void handle_input(void)
{
    Button_t evt_btn = BTN_NONE;
    uint8_t  is_long = 0U;

    while (Buttons_PopEvent(&evt_btn, &is_long)) {
        Button_t press  = (!is_long) ? evt_btn : BTN_NONE;
        Button_t lpress = (is_long)  ? evt_btn : BTN_NONE;
        s_oled_dirty = 1U;

        switch (s_mode) {
        case MODE_MENU:
            if (press == BTN_UP) {
                s_menu_idx = (s_menu_idx == 0U)
                           ? (MENU_ITEM_COUNT - 1U)
                           : (uint8_t)(s_menu_idx - 1U);
            } else if (press == BTN_DOWN) {
                s_menu_idx = (uint8_t)((s_menu_idx + 1U) % MENU_ITEM_COUNT);
            } else if (press == BTN_OK) {
                enter_mode((TestMode_t)(MODE_TRACK_KIRI + s_menu_idx));
                return;
            }
            break;

        case MODE_TRACK_KIRI:
        case MODE_TRACK_KANAN:
            if (s_track_ignore_rel && (evt_btn == BTN_OK || evt_btn == BTN_BACK)) {
                break;
            }
            if ((press == BTN_UP || lpress == BTN_UP) && !s_motor_armed) {
                s_track_cp = (s_track_cp == TRACK_CP_START)
                           ? (TrackCheckpoint_t)(TRACK_CP_COUNT - 1U)
                           : (TrackCheckpoint_t)((uint8_t)s_track_cp - 1U);
                s_track_max_cp = s_track_cp;
                Params_SetStartCp(&s_params, (uint8_t)s_track_cp);
                s_track_show_report = 0U;
                TrackRunner_Prepare(&s_track_runner, &s_params, s_track_arena, s_track_cp);
                track_sync_preview_meta();
            } else if ((press == BTN_DOWN || lpress == BTN_DOWN) && !s_motor_armed) {
                s_track_cp = (TrackCheckpoint_t)(((uint8_t)s_track_cp + 1U) % (uint8_t)TRACK_CP_COUNT);
                s_track_max_cp = s_track_cp;
                Params_SetStartCp(&s_params, (uint8_t)s_track_cp);
                s_track_show_report = 0U;
                TrackRunner_Prepare(&s_track_runner, &s_params, s_track_arena, s_track_cp);
                track_sync_preview_meta();
            } else if (press == BTN_OK) {
                if (s_motor_armed) {
                    motor_disarm_safe();
                    TrackRunner_Stop(&s_track_runner);
                    track_enter_retry_standby(TRACK_ST_IDLE);
                } else if (s_track_show_report) {
                    track_reset_match();
                } else {
                    if (s_track_retry_ready && s_track_retry_cnt < 9999U) {
                        s_track_retry_cnt++;
                    }
                    TrackRunner_Prepare(&s_track_runner, &s_params, s_track_arena, s_track_cp);
                    s_track_retry_ready = 0U;
                    s_track_show_report = 0U;
                    s_motor_armed       = 1U;
                    s_oled_dirty        = 0U;
                    if (s_oled_ok) {
                        render_track_run();
                    }
                    TrackRunner_Start(&s_track_runner, &s_params);
                    s_track_last_cyc = DWT->CYCCNT;
                    Buttons_Drain();
                    return;
                }
            } else if (lpress == BTN_OK && !s_motor_armed) {
                track_reset_match();
                Buttons_Drain();
            } else if (press == BTN_BACK || lpress == BTN_BACK) {
                if (!s_motor_armed) {
                    enter_mode(MODE_MENU);
                    return;
                }
            }
            break;

        case MODE_SIMPLE_FOLLOW:
            if (press == BTN_UP || lpress == BTN_UP) {
                if (s_params.base_speed <= (SIMPLE_MAX_SPEED - SIMPLE_SPEED_STEP)) {
                    s_params.base_speed = (int16_t)(s_params.base_speed + SIMPLE_SPEED_STEP);
                } else {
                    s_params.base_speed = SIMPLE_MAX_SPEED;
                }
                if (s_params.max_speed < s_params.base_speed) {
                    s_params.max_speed = s_params.base_speed;
                }
                Params_MarkCustom(&s_params);
                if (s_motor_armed) {
                    s_oled_dirty = 0U;
                }
            } else if (press == BTN_DOWN || lpress == BTN_DOWN) {
                if (s_params.base_speed >= (SIMPLE_MIN_SPEED + SIMPLE_SPEED_STEP)) {
                    s_params.base_speed = (int16_t)(s_params.base_speed - SIMPLE_SPEED_STEP);
                } else {
                    s_params.base_speed = SIMPLE_MIN_SPEED;
                }
                Params_MarkCustom(&s_params);
                if (s_motor_armed) {
                    s_oled_dirty = 0U;
                }
            } else if (press == BTN_OK) {
                if (s_motor_armed) {
                    motor_disarm_safe();
                    s_oled_dirty = 1U;
                } else {
                    s_motor_armed = 1U;
                    s_oled_dirty  = 0U;
                    /* Gambar layar RUN sebelum motor aktif agar tidak delay I2C saat jalan */
                    if (s_oled_ok) {
                        render_simple_follow();
                    }
                    SimpleFollow_Reset(&s_follow_ctrl, &s_params);
                    s_follow_last_cyc = DWT->CYCCNT;
                    Buttons_Drain();
                    return;
                }
            } else if (press == BTN_BACK || lpress == BTN_BACK) {
                enter_mode(MODE_MENU);
                return;
            }
            break;

        case MODE_SPEED_SETUP:
            if (s_spd_edit) {
                if (press == BTN_UP || lpress == BTN_UP) {
                    speed_adjust_param(s_spd_idx, 1, (lpress == BTN_UP));
                } else if (press == BTN_DOWN || lpress == BTN_DOWN) {
                    speed_adjust_param(s_spd_idx, -1, (lpress == BTN_DOWN));
                } else if (press == BTN_OK || press == BTN_BACK || lpress == BTN_BACK) {
                    s_spd_edit = 0U;
                }
            } else {
                if (press == BTN_UP) {
                    s_spd_idx = (s_spd_idx == 0U)
                              ? (SPEED_MENU_ITEMS - 1U)
                              : (uint8_t)(s_spd_idx - 1U);
                } else if (lpress == BTN_UP) {
                    s_spd_idx = (s_spd_idx >= MENU_VISIBLE_ROWS)
                              ? (uint8_t)(s_spd_idx - MENU_VISIBLE_ROWS)
                              : 0U;
                } else if (press == BTN_DOWN) {
                    s_spd_idx = (uint8_t)((s_spd_idx + 1U) % SPEED_MENU_ITEMS);
                } else if (lpress == BTN_DOWN) {
                    uint8_t next_idx = (uint8_t)(s_spd_idx + MENU_VISIBLE_ROWS);
                    s_spd_idx = (next_idx < SPEED_MENU_ITEMS) ? next_idx : (uint8_t)(SPEED_MENU_ITEMS - 1U);
                } else if (press == BTN_OK) {
                    if (s_spd_idx == (SPEED_MENU_ITEMS - 1U)) {
                        show_flash_message("MENYIMPAN FLASH...", "Sektor 7 (128KB)", 0U);
                        if (Storage_Save(&s_params)) {
                            s_flash_loaded = 1U;
                            show_flash_message("SETTING TERSIMPAN!", "Tersimpan di Flash", 800U);
                        } else {
                            show_flash_message("GAGAL SIMPAN!", "Aktif di RAM saja", 800U);
                        }
                        Buttons_Drain();
                    } else {
                        s_spd_edit = 1U;
                    }
                } else if (lpress == BTN_OK) {
                    Params_ResetSpeedDefaults(&s_params);
                    show_flash_message("SETTING DEFAULT", "Tekan Simpan u/Flash", 800U);
                    Buttons_Drain();
                } else if (press == BTN_BACK || lpress == BTN_BACK) {
                    enter_mode(MODE_MENU);
                    return;
                }
            }
            break;

        case MODE_SENSOR_TEST:
            if (press == BTN_UP) {
                s_sens_page = (s_sens_page == 0U)
                            ? (SENSOR_TEST_PAGES - 1U)
                            : (uint8_t)(s_sens_page - 1U);
            } else if (press == BTN_DOWN) {
                s_sens_page = (uint8_t)((s_sens_page + 1U) % SENSOR_TEST_PAGES);
            } else if (press == BTN_OK) {
                s_sens_hold = (uint8_t)!s_sens_hold;
            } else if (lpress == BTN_OK) {
                s_params.invert = (uint8_t)!s_params.invert;
            } else if (press == BTN_BACK || lpress == BTN_BACK) {
                enter_mode(MODE_MENU);
                return;
            }
            break;

        case MODE_CALIB:
            if (s_calib_running) {
                if (press == BTN_OK || lpress == BTN_OK) {
                    s_calib_running = 0U;
                    Calib_Finish(&s_params);
                    show_flash_message("MENYIMPAN FLASH...", "Sektor 7 (128KB)", 0U);
                    bool saved = Storage_Save(&s_params);
                    if (saved) {
                        s_flash_loaded = 1U;
                        show_flash_message("KALIBRASI SUKSES!", "Tersimpan di Flash", 900U);
                    } else {
                        show_flash_message("GAGAL SIMPAN!", "Aktif di RAM saja", 900U);
                    }
                    enter_mode(MODE_SENSOR_TEST);
                    return;
                } else if (press == BTN_BACK || lpress == BTN_BACK) {
                    s_calib_running = 0U;
                    Buttons_Drain();
                }
            } else {
                if (press == BTN_UP) {
                    s_calib_page = (s_calib_page == 0U)
                                 ? (CALIB_VIEW_PAGES - 1U)
                                 : (uint8_t)(s_calib_page - 1U);
                } else if (press == BTN_DOWN) {
                    s_calib_page = (uint8_t)((s_calib_page + 1U) % CALIB_VIEW_PAGES);
                } else if (press == BTN_OK) {
                    Calib_Start();
                    s_calib_running = 1U;
                } else if (lpress == BTN_OK) {
                    s_params.invert = (uint8_t)!s_params.invert;
                    show_flash_message("SIMPAN MODE GARIS",
                                       s_params.invert ? "INVERT (Putih)" : "NORMAL (Hitam)",
                                       0U);
                    if (Storage_Save(&s_params)) {
                        s_flash_loaded = 1U;
                    }
                    HAL_Delay(500U);
                    Buttons_Drain();
                } else if (press == BTN_BACK || lpress == BTN_BACK) {
                    enter_mode(MODE_MENU);
                    return;
                }
            }
            break;

        case MODE_MOTOR_PRESET:
            if (press == BTN_UP) {
                motor_disarm_safe();
                s_auto_done = 0U;
                s_motor_phase = (s_motor_phase == 0U)
                              ? (MOTOR_PHASE_COUNT - 1U)
                              : (uint8_t)(s_motor_phase - 1U);
            } else if (press == BTN_DOWN) {
                motor_disarm_safe();
                s_auto_done = 0U;
                s_motor_phase = (uint8_t)((s_motor_phase + 1U) % MOTOR_PHASE_COUNT);
            } else if (press == BTN_OK) {
                if (s_motor_armed) {
                    motor_disarm_safe();
                } else {
                    s_motor_armed = 1U;
                    if (MOTOR_PHASES[s_motor_phase].kind == MP_AUTO_L298N) {
                        s_auto_step     = 0U;
                        s_auto_in_pause = 0U;
                        s_auto_done     = 0U;
                        s_auto_step_t0  = HAL_GetTick();
                    }
                    motor_apply_current();
                }
            } else if (press == BTN_BACK || lpress == BTN_BACK) {
                enter_mode(MODE_MENU);
                return;
            }
            break;

        case MODE_MOTOR_MANUAL:
            if (press == BTN_UP || lpress == BTN_UP) {
                if (s_manual_spd <= (MOTOR_CMD_MAX - MANUAL_SPD_STEP)) {
                    s_manual_spd = (int16_t)(s_manual_spd + MANUAL_SPD_STEP);
                } else {
                    s_manual_spd = MOTOR_CMD_MAX;
                }
                if (s_motor_armed) {
                    motor_apply_current();
                }
            } else if (press == BTN_DOWN || lpress == BTN_DOWN) {
                if (s_manual_spd >= (-MOTOR_CMD_MAX + MANUAL_SPD_STEP)) {
                    s_manual_spd = (int16_t)(s_manual_spd - MANUAL_SPD_STEP);
                } else {
                    s_manual_spd = -MOTOR_CMD_MAX;
                }
                if (s_motor_armed) {
                    motor_apply_current();
                }
            } else if (press == BTN_OK) {
                s_motor_armed = (uint8_t)!s_motor_armed;
                motor_apply_current();
            } else if (lpress == BTN_OK) {
                motor_disarm_safe();
                apply_manual_profile((uint8_t)((s_manual_profile + 1U) % MANUAL_PROFILE_COUNT));
            } else if (press == BTN_BACK || lpress == BTN_BACK) {
                enter_mode(MODE_MENU);
                return;
            }
            break;

        case MODE_OLED_TEST:
            if (press == BTN_UP) {
                s_oled_page = (s_oled_page == 0U)
                            ? (OLED_TEST_PAGES - 1U)
                            : (uint8_t)(s_oled_page - 1U);
            } else if (press == BTN_DOWN) {
                s_oled_page = (uint8_t)((s_oled_page + 1U) % OLED_TEST_PAGES);
            } else if (press == BTN_OK) {
                if (s_oled_page == 0U) {
                    g_sh1106_ok      = 0U;
                    g_sh1106_fail    = 0U;
                    g_sh1106_recover = 0U;
                } else if (s_oled_page == 1U) {
                    s_oled_checker_inv = (uint8_t)!s_oled_checker_inv;
                } else if (s_oled_page == 2U) {
                    s_oled_frame_mode = (uint8_t)!s_oled_frame_mode;
                }
            } else if (press == BTN_BACK || lpress == BTN_BACK) {
                enter_mode(MODE_MENU);
                return;
            }
            break;

        case MODE_BUTTON_TEST: {
            static const char *const BNAMES[4] = { "UP", "DOWN", "OK", "BACK" };
            uint32_t now = HAL_GetTick();
            if (press != BTN_NONE) {
                int idx = (int)press - (int)BTN_UP;
                if (idx >= 0 && idx < 4) {
                    s_btn_cnt[idx]++;
                    snprintf(s_btn_last_evt, sizeof(s_btn_last_evt),
                             "Last: %s SHORT", BNAMES[idx]);
                }
                if (press == BTN_BACK) {
                    if (s_back_last_ms != 0U && (now - s_back_last_ms) <= 350U) {
                        enter_mode(MODE_MENU);
                        return;
                    }
                    s_back_last_ms = now;
                }
            }
            if (lpress != BTN_NONE) {
                if (lpress == BTN_BACK) {
                    enter_mode(MODE_MENU);
                    return;
                }
                int idx = (int)lpress - (int)BTN_UP;
                if (idx >= 0 && idx < 4) {
                    snprintf(s_btn_last_evt, sizeof(s_btn_last_evt),
                             "Last: %s LONG", BNAMES[idx]);
                }
            }
            break;
        }
        }
    }

    if (s_track_ignore_rel && ((Buttons_GetRawMask() & ((1U << 2) | (1U << 3))) == 0U)) {
        s_track_ignore_rel = 0U;
        Buttons_Drain();
    }

    /* Hentikan motor seketika saat tombol OK/BACK ditekan di mode track, atau BACK di mode lain */
    if ((s_mode == MODE_TRACK_KIRI || s_mode == MODE_TRACK_KANAN) && s_motor_armed) {
        if (Buttons_GetRawMask() & ((1U << 2) | (1U << 3))) {
            motor_disarm_safe();
            TrackRunner_Stop(&s_track_runner);
            track_enter_retry_standby(TRACK_ST_IDLE);
            Buttons_Drain();
            s_track_ignore_rel = 1U;
        }
    } else if ((s_mode == MODE_SIMPLE_FOLLOW || s_mode == MODE_MOTOR_PRESET || s_mode == MODE_MOTOR_MANUAL)
               && s_motor_armed) {
        if (Buttons_GetRawMask() & (1U << 3)) {
            motor_disarm_safe();
            s_oled_dirty = 1U;
        }
    }

    /* Update instan kotak tombol & deteksi tahan BACK >= 400 ms di MODE_BUTTON_TEST */
    if (s_mode == MODE_BUTTON_TEST) {
        uint8_t raw_mask = Buttons_GetRawMask();
        if (raw_mask != s_prev_raw_mask) {
            s_prev_raw_mask = raw_mask;
            s_oled_dirty    = 1U;
        }
        uint32_t now = HAL_GetTick();
        if (raw_mask & (1U << 3)) {
            if (s_back_hold_t0 == 0U) {
                s_back_hold_t0 = (now != 0U) ? now : 1U;
            } else if ((now - s_back_hold_t0) >= 400U) {
                enter_mode(MODE_MENU);
            }
        } else {
            s_back_hold_t0 = 0U;
        }
    }
}

/* ============================================================
 * Siklus hidup aplikasi utama
 * ============================================================ */
void App_Init(void)
{
    /* LED PC13 mati awal (active LOW) & motor dipastikan COAST secepat mungkin */
    HAL_GPIO_WritePin(LED_PORT, LED_PIN, GPIO_PIN_SET);
    Motor_Init();
    Motor_Coast();

    Sensor_Init();
    Buttons_Init();

    if (Storage_Load(&s_params)) {
        s_flash_loaded = 1U;
    } else {
        s_flash_loaded = 0U;
        Params_SetDefaults(&s_params);
    }

    /* Jeda stabilisasi catu daya sebelum diagnosa pin & komunikasi I2C OLED */
    HAL_Delay(BOOT_SETTLE_MS);
    SH1106_DiagPins();
    oled_init_safe(true);

    draw_boot_splash();
    HAL_Delay(BOOT_SPLASH_MS);

    enter_mode(MODE_MENU);
    s_last_oled       = 0U;
    s_last_oled_retry = HAL_GetTick();
    s_last_led        = HAL_GetTick();
}

void App_Update(void)
{
    uint32_t now = HAL_GetTick();

    handle_input();

    bool track_mode = (s_mode == MODE_TRACK_KIRI || s_mode == MODE_TRACK_KANAN);

    /* Pembacaan sensor 16CH saat di mode track, simple follow, sensor test, atau kalibrasi */
    if (track_mode) {
        uint16_t raw[SENSOR_COUNT];
        Sensor_ReadRaw(raw);

        uint32_t cyc = DWT->CYCCNT;
        uint32_t mhz = SystemCoreClock / 1000000U;
        if (mhz < 1U) {
            mhz = 1U;
        }
        float dt_ms = (float)(cyc - s_track_last_cyc) / ((float)mhz * 1000.0f);
        s_track_last_cyc = cyc;

        TrackRunner_Step(&s_track_runner, &s_params, raw, dt_ms,
                         (s_motor_armed != 0U), &s_track_out);

        for (int i = 0; i < SENSOR_COUNT; i++) {
            s_disp_norm[i] = s_track_out.line_norm[i];
        }

        if (s_motor_armed) {
            if ((uint8_t)s_track_out.last_cp > (uint8_t)s_track_max_cp) {
                s_track_max_cp = s_track_out.last_cp;
            }
            if (s_track_out.state == TRACK_ST_FINISHED || s_track_out.state == TRACK_ST_LOST_STOP) {
                if (s_track_out.brake != 0U) {
                    Motor_Brake();
                    HAL_Delay(60U);
                }
                motor_disarm_safe();
                track_enter_retry_standby(s_track_out.state);
            } else if (s_track_out.brake != 0U) {
                Motor_Brake();
                s_cmd_left  = 0;
                s_cmd_right = 0;
            } else {
                Motor_Set(s_track_out.left, s_track_out.right);
                s_cmd_left  = s_track_out.left;
                s_cmd_right = s_track_out.right;
            }
        } else {
            Motor_Coast();
            s_cmd_left  = 0;
            s_cmd_right = 0;
        }
    } else if (s_mode == MODE_SIMPLE_FOLLOW) {
        uint16_t raw[SENSOR_COUNT];
        uint16_t raw_blk[SENSOR_COUNT];
        uint16_t norm[SENSOR_COUNT];
        Params_t p_black = s_params;
        p_black.invert = 0U;

        Sensor_ReadRaw(raw);

        uint32_t cyc = DWT->CYCCNT;
        uint32_t mhz = SystemCoreClock / 1000000U;
        if (mhz < 1U) {
            mhz = 1U;
        }
        float dt_ms = (float)(cyc - s_follow_last_cyc) / ((float)mhz * 1000.0f);
        s_follow_last_cyc = cyc;

        Calib_Normalize(&p_black, raw, raw_blk);
        follow_auto_invert_norm(raw_blk, Params_GetLineTh(&s_params), dt_ms, norm);
        SimpleFollow_Step(&s_follow_ctrl, &s_params, norm, dt_ms,
                          (s_motor_armed != 0U), &s_follow_out);

        for (int i = 0; i < SENSOR_COUNT; i++) {
            s_disp_norm[i] = norm[i];
        }

        if (s_motor_armed) {
            if (s_follow_out.state == SF_STOP_WHITE) {
                Motor_Coast();
                s_cmd_left  = 0;
                s_cmd_right = 0;
            } else {
                Motor_Set(s_follow_out.left, s_follow_out.right);
                s_cmd_left  = s_follow_out.left;
                s_cmd_right = s_follow_out.right;
            }
        } else {
            Motor_Coast();
            s_cmd_left  = 0;
            s_cmd_right = 0;
        }
    } else if (s_mode == MODE_SENSOR_TEST) {
        uint16_t raw[SENSOR_COUNT];
        uint16_t norm[SENSOR_COUNT];
        bool     vis = false;
        Sensor_ReadRaw(raw);
        Calib_Normalize(&s_params, raw, norm);
        int16_t pos = Sensor_ComputePosition(norm, &vis);
        if (!s_sens_hold) {
            for (int i = 0; i < SENSOR_COUNT; i++) {
                s_disp_raw[i]  = raw[i];
                s_disp_norm[i] = norm[i];
            }
            s_disp_pos      = pos;
            s_disp_line_vis = vis;
            s_disp_scan_us  = Sensor_GetLastScanUs();
        }
    } else if (s_mode == MODE_CALIB && s_calib_running) {
        uint16_t raw[SENSOR_COUNT];
        Sensor_ReadRaw(raw);
        Calib_Update(raw);
    } else if (s_mode == MODE_MOTOR_PRESET || s_mode == MODE_MOTOR_MANUAL) {
        if (s_motor_armed != 0U) {
            if (s_mode == MODE_MOTOR_PRESET &&
                MOTOR_PHASES[s_motor_phase].kind == MP_AUTO_L298N) {
                motor_auto_l298n_tick(now);
            } else {
                motor_apply_current();
            }
        }
    }

    bool follow_running = ((s_mode == MODE_SIMPLE_FOLLOW || track_mode) && s_motor_armed);

    /* Heartbeat PC13: cepat (100 ms) saat motor [RUN!] atau kalibrasi aktif */
    uint32_t led_period = (s_motor_armed || (s_mode == MODE_CALIB && s_calib_running)) ? 100U : 500U;
    if ((now - s_last_led) >= led_period) {
        s_last_led = now;
        HAL_GPIO_TogglePin(LED_PORT, LED_PIN);
    }

    /* Hot-plug retry jika OLED belum terdeteksi saat boot (jangan ganggu loop jalan) */
    if (!follow_running && !s_oled_ok && (now - s_last_oled_retry) >= 500U) {
        s_last_oled_retry = now;
        oled_init_safe(false);
        if (s_oled_ok) {
            s_oled_dirty = 1U;
        }
    }

    /* Dirty-driven OLED refresh (saat follow_running, redraw hanya saat s_oled_dirty) */
    bool live_mode = (track_mode && !s_motor_armed && !s_track_show_report)
                  || (s_mode == MODE_SIMPLE_FOLLOW && !s_motor_armed)
                  || (s_mode == MODE_SENSOR_TEST)
                  || (s_mode == MODE_CALIB && s_calib_running)
                  || (s_mode == MODE_OLED_TEST && s_oled_page == 4U);
    uint32_t bg_period = live_mode ? OLED_LIVE_MS : OLED_BG_REFRESH_MS;

    if ((!follow_running && s_oled_ok && (now - s_last_oled) >= bg_period) || s_oled_dirty) {
        uint32_t t0 = HAL_GetTick();
        s_oled_dirty = 0U;
        switch (s_mode) {
        case MODE_MENU:          render_menu();          break;
        case MODE_TRACK_KIRI:
        case MODE_TRACK_KANAN:   render_track_run();     break;
        case MODE_SIMPLE_FOLLOW: render_simple_follow(); break;
        case MODE_SPEED_SETUP:   render_speed_setup();   break;
        case MODE_SENSOR_TEST:   render_sensor_test();   break;
        case MODE_CALIB:         render_calib();         break;
        case MODE_MOTOR_PRESET:  render_motor_preset();  break;
        case MODE_MOTOR_MANUAL:  render_motor_manual();  break;
        case MODE_OLED_TEST:     render_oled_test();     break;
        case MODE_BUTTON_TEST:   render_button_test();   break;
        }
        uint32_t t1 = HAL_GetTick();
        s_last_frame_ms = t1 - t0;
        s_last_oled     = t1;
    }

    if (!follow_running) {
        HAL_Delay(1);
    }
}
