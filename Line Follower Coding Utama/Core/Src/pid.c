#include "pid.h"
#include <stddef.h>

static float clamp_f(float val, float lo, float hi)
{
    if (val < lo) {
        return lo;
    }
    if (val > hi) {
        return hi;
    }
    return val;
}

void PID_Init(PID_t *p, float kp, float ki, float kd, float out_limit)
{
    if (p == NULL) {
        return;
    }
    p->kp        = kp;
    p->ki        = ki;
    p->kd        = kd;
    p->out_limit = (out_limit > 0.0f) ? out_limit : 0.0f;
    p->i_limit   = PID_I_LIMIT;
    PID_Reset(p);
}

void PID_SetGains(PID_t *p, float kp, float ki, float kd)
{
    if (p == NULL) {
        return;
    }
    p->kp = kp;
    p->ki = ki;
    p->kd = kd;
    if (ki <= 0.0f) {
        p->integral = 0.0f;
    }
}

void PID_Reset(PID_t *p)
{
    if (p == NULL) {
        return;
    }
    p->integral   = 0.0f;
    p->prev_error = 0.0f;
    p->d_filt     = 0.0f;
    p->first      = 1U;
}

float PID_Compute(PID_t *p, float error, float dt_ms)
{
    if (p == NULL) {
        return 0.0f;
    }

    float dt = clamp_f(dt_ms, 0.5f, 50.0f);
    float dt_norm = dt / PID_DT_REF_MS;

    if (p->first != 0U) {
        p->first  = 0U;
        p->d_filt = 0.0f;
    } else {
        float d_raw = (error - p->prev_error) / dt_norm;
        p->d_filt = (PID_D_ALPHA * d_raw) + ((1.0f - PID_D_ALPHA) * p->d_filt);
    }
    p->prev_error = error;

    float i_term = 0.0f;
    if (p->ki > 0.0f) {
        p->integral += error * dt_norm;
        float max_i = p->i_limit / p->ki;
        p->integral = clamp_f(p->integral, -max_i, max_i);
        i_term = p->ki * p->integral;
    } else {
        p->integral = 0.0f;
    }

    float out = (p->kp * error) + i_term + (p->kd * p->d_filt);
    return clamp_f(out, -p->out_limit, p->out_limit);
}
