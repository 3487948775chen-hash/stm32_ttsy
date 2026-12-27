#include "pwm_sample.h"
#include <assert.h>
#include <stdio.h>

int main(void)
{
    uint16_t result = 42;
    assert(!pwm_duty(0, 0, &result));
    assert(!pwm_duty(5, 6, &result));
    assert(result == 42);
    assert(pwm_duty(1000, 200, &result) && result == 2000);
    printf("Loopback fixture: 1000 us, %u.%02u%% duty\n",
           (unsigned)result / 100, (unsigned)result % 100);
    assert(pwm_duty(3, 1, &result) && result == 3333);
    assert(pwm_duty(3, 2, &result) && result == 6667);
    for (uint32_t period = 1; period <= UINT16_MAX; ++period) {
        assert(pwm_duty(period, 0, &result) && result == 0);
        assert(pwm_duty(period, period, &result) && result == 10000);
        assert(pwm_duty(period, period / 2, &result) && result <= 5000);
    }
    puts("PASS  65535 periods, endpoints, rounding, invalid captures");
    assert(!pwm_expired(10, 69));
    assert(pwm_expired(10, 70));
    assert(!pwm_expired(UINT32_MAX - 19, 39));
    assert(pwm_expired(UINT32_MAX - 19, 40));
    puts("PASS  60 ms timeout and 32-bit tick wrap");
    return 0;
}
