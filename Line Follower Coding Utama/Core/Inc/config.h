#ifndef CONFIG_H
#define CONFIG_H

#include <stdint.h>
#include "stm32f4xx_hal.h"

/* ============================================================
 * config.h — konstanta hardware & pinout STM32F411CEU6
 * Mengacu pada dokumentasi_master_robot_line_follower_ted_2026.md
 * ============================================================ */

/* ---- Sensor: kanal ADC (Out1..Out4) ---- */
#define SENS_ADC_CH_OUT1    ADC_CHANNEL_0   /* PA0 */
#define SENS_ADC_CH_OUT2    ADC_CHANNEL_1   /* PA1 */
#define SENS_ADC_CH_OUT3    ADC_CHANNEL_2   /* PA2 */
#define SENS_ADC_CH_OUT4    ADC_CHANNEL_9   /* PB1 */

/* ---- Sensor: pin selektor multiplexer ---- */
#define MUX_IN1_PORT        GPIOA
#define MUX_IN1_PIN         GPIO_PIN_3      /* PA3 = bit0 */
#define MUX_IN2_PORT        GPIOB
#define MUX_IN2_PIN         GPIO_PIN_0      /* PB0 = bit1 */

/* ---- OLED SH1106 (I2C1) ---- */
#define OLED_I2C            I2C1
#define OLED_SCL_PORT       GPIOB
#define OLED_SCL_PIN        GPIO_PIN_6
#define OLED_SDA_PORT       GPIOB
#define OLED_SDA_PIN        GPIO_PIN_7
#define OLED_I2C_AF         GPIO_AF4_I2C1

/* ---- Driver motor L298N Dual H-Bridge (TIM1 CH1..CH4, jumper ENA/ENB HIGH) ---- */
#define MOTOR_TIM           TIM1
#define MOTOR_D0_PORT       GPIOA
#define MOTOR_D0_PIN        GPIO_PIN_8      /* TIM1_CH1 -> L298N IN2 (Kiri Mundur)  */
#define MOTOR_D1_PORT       GPIOA
#define MOTOR_D1_PIN        GPIO_PIN_9      /* TIM1_CH2 -> L298N IN1 (Kiri Maju)    */
#define MOTOR_D2_PORT       GPIOA
#define MOTOR_D2_PIN        GPIO_PIN_10     /* TIM1_CH3 -> L298N IN4 (Kanan Maju)   */
#define MOTOR_D3_PORT       GPIOA
#define MOTOR_D3_PIN        GPIO_PIN_11     /* TIM1_CH4 -> L298N IN3 (Kanan Mundur) */

/* Alias pinout standar modul L298N */
#define L298N_IN1_PORT      MOTOR_D1_PORT   /* PA9  -> OUT1/OUT2 Motor Kiri (+)     */
#define L298N_IN1_PIN       MOTOR_D1_PIN
#define L298N_IN2_PORT      MOTOR_D0_PORT   /* PA8  -> OUT1/OUT2 Motor Kiri (-)     */
#define L298N_IN2_PIN       MOTOR_D0_PIN
#define L298N_IN3_PORT      MOTOR_D3_PORT   /* PA11 -> OUT3/OUT4 Motor Kanan (-)    */
#define L298N_IN3_PIN       MOTOR_D3_PIN
#define L298N_IN4_PORT      MOTOR_D2_PORT   /* PA10 -> OUT3/OUT4 Motor Kanan (+)    */
#define L298N_IN4_PIN       MOTOR_D2_PIN

/* ---- Tombol navigasi (input pull-up, aktif LOW) ---- */
#define BTN_PORT            GPIOA
#define BTN_UP_PIN          GPIO_PIN_7
#define BTN_DOWN_PIN        GPIO_PIN_6
#define BTN_OK_PIN          GPIO_PIN_5
#define BTN_BACK_PIN        GPIO_PIN_4

/* ---- LED onboard (aktif LOW) ---- */
#define LED_PORT            GPIOC
#define LED_PIN             GPIO_PIN_13

/* ---- Sensor Dariyan-X 16CH ---- */
#define SENSOR_COUNT          16
#define SENSOR_GROUPS         4
#define MUX_STATES            4
#define MUX_SETTLE_US         50U           /* settling mux terverifikasi M2 */
#define SENSOR_OVERSAMPLE     4U            /* rata-rata 4x per state mux    */
#define ADC_MAX               4095
#define SENSOR_NORM_MAX       1000
#define SENSOR_POS_MAX        7500
#define SENSOR_POS_SCALE      1000
#define SENSOR_ON_LINE_MIN    300
#define SENSOR_CALIB_MIN_SPAN 300U          /* ambang kontras kalibrasi baik */

/* ---- Default parameter PID & kecepatan ---- */
#define DEFAULT_KP            0.07f
#define DEFAULT_KI            0.0f
#define DEFAULT_KD            0.45f
#define DEFAULT_BASE_SPEED    425           /* kompensasi drop ~2.5V L298N */
#define DEFAULT_MAX_SPEED     700
#define DEFAULT_TURN_SLOW     65U           /* pengurangan kecepatan di belokan (%) */

/* ---- Motor (L298N, TIM1) ---- */
#define MOTOR_CMD_MAX       1000            /* rentang -1000..+1000 */
#define MOTOR_PWM_ARR       999             /* ARR TIM1 = 999       */

/* ---- Penyimpanan Flash (STM32F411CEU6: 512 KB, Sektor 7 = 128 KB) ---- */
#define FLASH_PARAMS_SECTOR FLASH_SECTOR_7
#define FLASH_PARAMS_ADDR   0x08060000UL
#define PARAMS_MAGIC        0x4C465432UL    /* "LFT2" */

#endif /* CONFIG_H */
