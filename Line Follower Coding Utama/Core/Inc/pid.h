#ifndef PID_H
#define PID_H

#include <stdint.h>

/* ============================================================
 * pid.h — Kontroler PID posisi garis dengan filter D & anti-windup
 * ============================================================ */

#define PID_DT_REF_MS   5.0f    /* periode acuan agar skala Kp/Ki/Kd konsisten */
#define PID_D_ALPHA     0.35f   /* LPF orde-1 untuk meredam noise ADC pada D    */
#define PID_I_LIMIT     250.0f  /* batas kontribusi suku I (anti-windup)        */

typedef struct {
    float   kp;
    float   ki;
    float   kd;
    float   out_limit;
    float   i_limit;
    float   integral;
    float   prev_error;
    float   d_filt;
    uint8_t first;
} PID_t;

void  PID_Init(PID_t *p, float kp, float ki, float kd, float out_limit);
void  PID_SetGains(PID_t *p, float kp, float ki, float kd);
void  PID_Reset(PID_t *p);
float PID_Compute(PID_t *p, float error, float dt_ms);

#endif /* PID_H */
