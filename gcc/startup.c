#include <stdint.h>

extern uint32_t _stack, _initial, _data, _edata, _bss, _ebss;
extern void SystemInit(void);
extern void SysTick_Handler(void);
extern int main(void);

static void Trap(void) { for (;;) {} }

void Reset_Handler(void)
{
    uint32_t *src = &_initial;
    for (uint32_t *dst = &_data; dst < &_edata;) *dst++ = *src++;
    for (uint32_t *dst = &_bss; dst < &_ebss;) *dst++ = 0;
    SystemInit();
    main();
    Trap();
}

/* Experiment 21 uses SysTick and polls the timer channels. */
__attribute__((section(".vectors"), used))
const uintptr_t vectors[16 + 43] = {
    [0] = (uintptr_t)&_stack,
    [1] = (uintptr_t)Reset_Handler,
    [2 ... 14] = (uintptr_t)Trap,
    [15] = (uintptr_t)SysTick_Handler,
    [16 ... 58] = (uintptr_t)Trap,
};
