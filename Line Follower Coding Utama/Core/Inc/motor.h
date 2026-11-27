#ifndef MOTOR_H
#define MOTOR_H

#include <stdbool.h>
#include <stdint.h>
#include "config.h"

/* ============================================================
 * motor.h — Driver motor L298N dual H-bridge (TIM1 CH1..CH4)
 * Jumper ENA dan ENB dipasang (HIGH); kecepatan dikontrol via
 * PWM pada IN1..IN4 dengan mode Fast Decay (1000 Hz optimal L298N).
 *
 * Pemetaan arah aktual robot (terverifikasi fisik):
 *   Motor Kiri  (left)  : IN4 (Maju) = PA10 (D2/TIM1_CH3),
 *                         IN3 (Mndr) = PA11 (D3/TIM1_CH4)
 *   Motor Kanan (right) : IN1 (Maju) = PA9  (D1/TIM1_CH2),
 *                         IN2 (Mndr) = PA8  (D0/TIM1_CH1)
 *
 * Logika H-bridge (L298N, ENA/ENB = HIGH):
 *   Maju   : IN_fwd = PWM,  IN_rev = LOW
 *   Mundur : IN_fwd = LOW,  IN_rev = PWM
 *   Coast  : IN_fwd = LOW,  IN_rev = LOW   (Free-wheel / aman lepas daya)
 *   Rem    : IN_fwd = HIGH, IN_rev = HIGH  (Dynamic short brake)
 * ============================================================ */

#define MOTOR_PWM_FREQ_DEFAULT 1000U /* frekuensi optimal switching BJT L298N */
#define MOTOR_REV_DEADTIME_MS  12U   /* jeda coast otomatis saat balik arah (+) <-> (-) */
#define MOTOR_SLEW_PER_MS      10    /* batas laju naik PWM (/ms) cegah lonjakan >2A L298N */

void     Motor_Init(void);
void     Motor_Set(int16_t left, int16_t right);          /* -1000..+1000 */
void     Motor_Brake(void);
void     Motor_Coast(void);
void     Motor_SetChannelRaw(uint8_t ch_idx, uint16_t ccr); /* ch_idx 0..3 = D0..D3 */
void     Motor_SetFreqHz(uint32_t freq_hz);
uint32_t Motor_GetFreqHz(void);
void     Motor_SetSlowDecay(bool enable);
bool     Motor_GetSlowDecay(void);

#endif /* MOTOR_H */
