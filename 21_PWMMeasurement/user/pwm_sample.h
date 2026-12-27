#ifndef PWM_SAMPLE_H
#define PWM_SAMPLE_H

#include <stdint.h>

enum { PWM_TIMEOUT_MS = 60 };

/* Use unsigned subtraction across the 32-bit tick wrap. */
static inline int pwm_expired(uint32_t started, uint32_t now)
{
    return (uint32_t)(now - started) >= PWM_TIMEOUT_MS;
}

/* High time and period are 1 MHz timer counts. Return duty in 0.01%. */
static inline int pwm_duty(uint16_t period, uint16_t high, uint16_t *hundredths)
{
    if (period == 0 || high > period) return 0;
    *hundredths = (uint16_t)(((uint32_t)high * 10000u + period / 2u) / period);
    return 1;
}

#endif
