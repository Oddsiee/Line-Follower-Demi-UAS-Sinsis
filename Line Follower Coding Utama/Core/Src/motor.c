#include "motor.h"
#include "stm32f4xx_hal.h"

/* ============================================================
 * motor.c — Driver L298N dual H-bridge via TIM1 PWM (ENA/ENB HIGH)
 *
 * Pemetaan kanal fisik robot -> pin input L298N:
 *   D0 = PA8  (TIM1_CH1) -> L298N IN2 (Motor kanan Mundur)
 *   D1 = PA9  (TIM1_CH2) -> L298N IN1 (Motor kanan Maju)
 *   D2 = PA10 (TIM1_CH3) -> L298N IN4 (Motor kiri  Maju)
 *   D3 = PA11 (TIM1_CH4) -> L298N IN3 (Motor kiri  Mundur)
 * ============================================================ */

extern TIM_HandleTypeDef htim1;

static uint32_t s_freq_hz    = 1000U;
static bool     s_slow_decay = false;

typedef struct {
    int16_t  cur_cmd;
    int8_t   cur_dir;
    uint32_t dead_until_ms;
    uint32_t last_ms;
} MotorSafeCh_t;

static MotorSafeCh_t s_ch_left  = { 0, 0, 0U, 0U };
static MotorSafeCh_t s_ch_right = { 0, 0, 0U, 0U };

static void motor_safe_reset_ch(MotorSafeCh_t *ch, uint32_t dead_until_ms)
{
    ch->cur_cmd       = 0;
    ch->cur_dir       = 0;
    ch->dead_until_ms = dead_until_ms;
    ch->last_ms       = HAL_GetTick();
}

static int16_t motor_safe_filter(MotorSafeCh_t *ch, int16_t req, uint32_t now)
{
    if (req > MOTOR_CMD_MAX) {
        req = MOTOR_CMD_MAX;
    } else if (req < -MOTOR_CMD_MAX) {
        req = -MOTOR_CMD_MAX;
    }

    if (ch->dead_until_ms != 0U) {
        if ((int32_t)(now - ch->dead_until_ms) < 0) {
            ch->cur_cmd = 0;
            ch->cur_dir = 0;
            ch->last_ms = now;
            return 0;
        }
        ch->dead_until_ms = 0U;
    }

    if (((ch->cur_dir > 0) && (req < 0)) || ((ch->cur_dir < 0) && (req > 0))) {
        uint32_t dead_end = now + (uint32_t)MOTOR_REV_DEADTIME_MS;
        ch->dead_until_ms = (dead_end == 0U) ? 1U : dead_end;
        ch->cur_cmd       = 0;
        ch->cur_dir       = 0;
        ch->last_ms       = now;
        return 0;
    }

    int32_t abs_req = (req < 0) ? -(int32_t)req : (int32_t)req;
    int32_t abs_cur = (ch->cur_cmd < 0) ? -(int32_t)ch->cur_cmd : (int32_t)ch->cur_cmd;
    int16_t out     = req;

    if (abs_req > abs_cur) {
        uint32_t dt = now - ch->last_ms;
        if (dt > 10U) {
            dt = 10U;
        }
        int32_t max_step = (int32_t)dt * (int32_t)MOTOR_SLEW_PER_MS;
        if (req > 0) {
            int32_t lim = (int32_t)ch->cur_cmd + max_step;
            if ((int32_t)req > lim) {
                out = (int16_t)lim;
            }
        } else if (req < 0) {
            int32_t lim = (int32_t)ch->cur_cmd - max_step;
            if ((int32_t)req < lim) {
                out = (int16_t)lim;
            }
        }
        if (dt > 0U) {
            ch->last_ms = now;
        }
    } else {
        ch->last_ms = now;
    }

    ch->cur_cmd = out;
    ch->cur_dir = (out > 0) ? 1 : ((out < 0) ? -1 : 0);
    return out;
}

static uint32_t motor_get_tim1_clk(void)
{
    uint32_t pclk2 = HAL_RCC_GetPCLK2Freq();
    if ((RCC->CFGR & RCC_CFGR_PPRE2) != RCC_CFGR_PPRE2_DIV1) {
        pclk2 *= 2U;
    }
    return pclk2;
}

static void motor_apply(uint32_t ch_fwd, uint32_t ch_rev, int16_t cmd)
{
    if (cmd > MOTOR_CMD_MAX) {
        cmd = MOTOR_CMD_MAX;
    }
    if (cmd < -MOTOR_CMD_MAX) {
        cmd = -MOTOR_CMD_MAX;
    }

    if (cmd > 0) {
        uint32_t mag = (uint32_t)cmd;
        if (s_slow_decay) {
            __HAL_TIM_SET_COMPARE(&htim1, ch_fwd, (uint32_t)MOTOR_CMD_MAX);
            __HAL_TIM_SET_COMPARE(&htim1, ch_rev, (uint32_t)MOTOR_CMD_MAX - mag);
        } else {
            __HAL_TIM_SET_COMPARE(&htim1, ch_fwd, mag);
            __HAL_TIM_SET_COMPARE(&htim1, ch_rev, 0U);
        }
    } else if (cmd < 0) {
        uint32_t mag = (uint32_t)(-cmd);
        if (s_slow_decay) {
            __HAL_TIM_SET_COMPARE(&htim1, ch_fwd, (uint32_t)MOTOR_CMD_MAX - mag);
            __HAL_TIM_SET_COMPARE(&htim1, ch_rev, (uint32_t)MOTOR_CMD_MAX);
        } else {
            __HAL_TIM_SET_COMPARE(&htim1, ch_fwd, 0U);
            __HAL_TIM_SET_COMPARE(&htim1, ch_rev, mag);
        }
    } else {
        __HAL_TIM_SET_COMPARE(&htim1, ch_fwd, 0U);
        __HAL_TIM_SET_COMPARE(&htim1, ch_rev, 0U);
    }
}

void Motor_Init(void)
{
    s_slow_decay = false;
    Motor_SetFreqHz(MOTOR_PWM_FREQ_DEFAULT);

    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_1);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_2);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_3);
    HAL_TIM_PWM_Start(&htim1, TIM_CHANNEL_4);
    __HAL_TIM_MOE_ENABLE(&htim1);
    Motor_Coast();
}

void Motor_Set(int16_t left, int16_t right)
{
    uint32_t now = HAL_GetTick();
    int16_t safe_l = motor_safe_filter(&s_ch_left,  left,  now);
    int16_t safe_r = motor_safe_filter(&s_ch_right, right, now);
    motor_apply(TIM_CHANNEL_3, TIM_CHANNEL_4, safe_l); /* Kiri  : Maju=CH3(PA10/IN4), Mundur=CH4(PA11/IN3) */
    motor_apply(TIM_CHANNEL_2, TIM_CHANNEL_1, safe_r); /* Kanan : Maju=CH2(PA9/IN1),  Mundur=CH1(PA8/IN2)  */
}

void Motor_Brake(void)
{
    uint32_t dead_end = HAL_GetTick() + (uint32_t)MOTOR_REV_DEADTIME_MS;
    if (dead_end == 0U) {
        dead_end = 1U;
    }
    motor_safe_reset_ch(&s_ch_left,  dead_end);
    motor_safe_reset_ch(&s_ch_right, dead_end);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, (uint32_t)MOTOR_CMD_MAX);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, (uint32_t)MOTOR_CMD_MAX);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, (uint32_t)MOTOR_CMD_MAX);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_4, (uint32_t)MOTOR_CMD_MAX);
}

void Motor_Coast(void)
{
    motor_safe_reset_ch(&s_ch_left,  0U);
    motor_safe_reset_ch(&s_ch_right, 0U);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_1, 0U);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_2, 0U);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_3, 0U);
    __HAL_TIM_SET_COMPARE(&htim1, TIM_CHANNEL_4, 0U);
}

void Motor_SetChannelRaw(uint8_t ch_idx, uint16_t ccr)
{
    static const uint32_t CHANNELS[4] = {
        TIM_CHANNEL_1, TIM_CHANNEL_2, TIM_CHANNEL_3, TIM_CHANNEL_4
    };
    if (ccr > (uint16_t)MOTOR_CMD_MAX) {
        ccr = (uint16_t)MOTOR_CMD_MAX;
    }
    motor_safe_reset_ch(&s_ch_left,  0U);
    motor_safe_reset_ch(&s_ch_right, 0U);
    for (uint8_t i = 0U; i < 4U; i++) {
        __HAL_TIM_SET_COMPARE(&htim1, CHANNELS[i], (i == ch_idx) ? (uint32_t)ccr : 0U);
    }
}

void Motor_SetFreqHz(uint32_t freq_hz)
{
    if (freq_hz < 100U) {
        freq_hz = 100U;
    }
    if (freq_hz > 50000U) {
        freq_hz = 50000U;
    }

    uint32_t tim_clk = motor_get_tim1_clk();
    uint32_t period  = (uint32_t)MOTOR_PWM_ARR + 1U;
    uint32_t denom   = freq_hz * period;
    uint32_t div     = (tim_clk + (denom / 2U)) / denom;
    if (div < 1U) {
        div = 1U;
    }
    if (div > 65536U) {
        div = 65536U;
    }

    uint32_t psc = div - 1U;
    htim1.Init.Prescaler = psc;
    __HAL_TIM_SET_PRESCALER(&htim1, psc);
    htim1.Instance->EGR = TIM_EGR_UG;

    s_freq_hz = tim_clk / (div * period);
}

uint32_t Motor_GetFreqHz(void)
{
    return s_freq_hz;
}

void Motor_SetSlowDecay(bool enable)
{
    s_slow_decay = enable;
}

bool Motor_GetSlowDecay(void)
{
    return s_slow_decay;
}
