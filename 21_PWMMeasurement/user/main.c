#include "stm32f10x.h"
#include "usart.h"
#include "delay.h"
#include "pwm_sample.h"

void App_USART1_Init(void);
void App_TIM3_Init(void);
void App_TIM1_Init(void);

static int wait_rise(uint32_t started)
{
    while (TIM_GetFlagStatus(TIM1, TIM_FLAG_CC1) == RESET) {
        if (pwm_expired(started, (uint32_t)GetTick())) return 0;
    }
    return !pwm_expired(started, (uint32_t)GetTick());
}

static int capture(uint16_t *period, uint16_t *duty)
{
    uint16_t high, flags;
    const uint16_t overruns = TIM_FLAG_CC1OF | TIM_FLAG_CC2OF;
    uint32_t started = (uint32_t)GetTick();

    /* Synchronize to a rising edge before accepting a pulse. */
    TIM_ClearFlag(TIM1, TIM_FLAG_CC1);
    if (!wait_rise(started)) return 0;
    TIM_ClearFlag(TIM1, TIM_FLAG_CC1 | TIM_FLAG_CC2 | overruns);
    if (!wait_rise(started)) return 0;
    flags = TIM1->SR;
    *period = TIM_GetCapture1(TIM1);
    high = TIM_GetCapture2(TIM1);
    if (!(flags & TIM_FLAG_CC2) || ((flags | TIM1->SR) & overruns)
        || (TIM1->SR & (TIM_FLAG_CC1 | TIM_FLAG_CC2))) return 0;
    return pwm_duty(*period, high, duty);
}

/* Integer-only formatting keeps both Keil and GNU builds independent of
   floating-point printf and host-side semihosting. */
static void send_number(uint16_t value, unsigned digits)
{
    char buffer[5];
    unsigned count = 0;
    do {
        buffer[count++] = (char)('0' + value % 10u);
        value /= 10u;
    } while (value || count < digits);
    while (count) My_USART_SendChar(USART1, buffer[--count]);
}

int main(void)
{
    App_USART1_Init();
    App_TIM3_Init();
    App_TIM1_Init();
    TIM_SetCompare1(TIM3, 200);
    for (;;) {
        uint16_t period, duty;
        if (capture(&period, &duty)) {
            My_USART_SendString(USART1, "period_us=");
            send_number(period, 1);
            My_USART_SendString(USART1, " duty=");
            send_number(duty / 100u, 1);
            My_USART_SendChar(USART1, '.');
            send_number(duty % 100u, 2);
            My_USART_SendString(USART1, "%\r\n");
        } else {
            My_USART_SendString(USART1, "invalid capture or timeout\r\n");
        }
        Delay(1000);
    }
}

void App_USART1_Init(void)
{
	// #1.初始化IO引脚 PA9 AF_PP
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);

	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_9;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(GPIOA,&GPIO_InitStruct);

	// #2.初始化USART1引脚
	// #2.1开启USART1的时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1,ENABLE);

	// #2.2配置USART1的参数
	USART_InitTypeDef USART_InitStruct;
	USART_InitStruct.USART_BaudRate = 115200;
	USART_InitStruct.USART_HardwareFlowControl = USART_HardwareFlowControl_None;
	USART_InitStruct.USART_Mode = USART_Mode_Tx;
	USART_InitStruct.USART_Parity = USART_Parity_No;
	USART_InitStruct.USART_StopBits = USART_StopBits_1;
	USART_InitStruct.USART_WordLength = USART_WordLength_8b;

	USART_Init(USART1,&USART_InitStruct);

	// #2.3闭合总开关
	USART_Cmd(USART1,ENABLE);
}

void App_TIM3_Init(void)
{
	// #1.初始化时基单元
	// #1.1开启TIM3时钟
	RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3,ENABLE);

	// #1.2配置时基单元的参数
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct = {0};

	TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStruct.TIM_Period = 999;
	TIM_TimeBaseInitStruct.TIM_Prescaler = 71;
	TIM_TimeBaseInitStruct.TIM_RepetitionCounter = 0;
	TIM_TimeBaseInit(TIM3,&TIM_TimeBaseInitStruct);

	// #1.3开启ARR的预加载
	TIM_ARRPreloadConfig(TIM3,ENABLE);

	// #1.4闭合时基单元的总开关
	TIM_Cmd(TIM3,ENABLE);

	// #2.初始化输出比较的通道1
	// #2.1 初始化PA6
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);

	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_AF_PP;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_6;
	GPIO_InitStruct.GPIO_Speed = GPIO_Speed_2MHz;
	GPIO_Init(GPIOA,&GPIO_InitStruct);

	// #2.2配置OC1的参数
	TIM_OCInitTypeDef TIM_OCInitStruct = {0};

	TIM_OCInitStruct.TIM_OCMode = TIM_OCMode_PWM1;
	TIM_OCInitStruct.TIM_OCPolarity = TIM_OCPolarity_High;
	TIM_OCInitStruct.TIM_OutputState = ENABLE;
	TIM_OCInitStruct.TIM_Pulse = 0;

	TIM_OC1Init(TIM3,&TIM_OCInitStruct);

	TIM_OC1PreloadConfig(TIM3, TIM_OCPreload_Enable);
}

void App_TIM1_Init(void)
{
	// #1.初始化时基单元
	// #1.1开启TIM1时钟
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1,ENABLE);

	// #1.2配置时基单元的参数
	TIM_TimeBaseInitTypeDef TIM_TimeBaseInitStruct = {0};

	TIM_TimeBaseInitStruct.TIM_CounterMode = TIM_CounterMode_Up;
	TIM_TimeBaseInitStruct.TIM_Period = 65535;
	TIM_TimeBaseInitStruct.TIM_Prescaler = 71;
	TIM_TimeBaseInitStruct.TIM_RepetitionCounter = 0;
	TIM_TimeBaseInit(TIM1,&TIM_TimeBaseInitStruct);

	// #1.3开启ARR的预加载
	TIM_ARRPreloadConfig(TIM1,ENABLE);

	// #1.4闭合时基单元的总开关
	TIM_Cmd(TIM1,ENABLE);

	// 2.初始化输入捕获
	// #2.1初始化PA8引脚 IPD
	RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA,ENABLE);

	GPIO_InitTypeDef GPIO_InitStruct = {0};
	GPIO_InitStruct.GPIO_Mode = GPIO_Mode_IPD;
	GPIO_InitStruct.GPIO_Pin = GPIO_Pin_8;
	GPIO_Init(GPIOA,&GPIO_InitStruct);

	// #2.2初始化输入捕获通道1
	TIM_ICInitTypeDef TIM_ICInitStruct;

	TIM_ICInitStruct.TIM_Channel = TIM_Channel_1;
	TIM_ICInitStruct.TIM_ICFilter = 0;
	TIM_ICInitStruct.TIM_ICPolarity = TIM_ICPolarity_Rising;
	TIM_ICInitStruct.TIM_ICPrescaler = TIM_ICPSC_DIV1;
	TIM_ICInitStruct.TIM_ICSelection = TIM_ICSelection_DirectTI;
	TIM_ICInit(TIM1,&TIM_ICInitStruct);

	// #2.3初始化输入捕获通道2
	TIM_ICInitStruct.TIM_Channel = TIM_Channel_2;
	TIM_ICInitStruct.TIM_ICFilter = 0;
	TIM_ICInitStruct.TIM_ICPolarity = TIM_ICPolarity_Falling;
	TIM_ICInitStruct.TIM_ICPrescaler = TIM_ICPSC_DIV1;
	TIM_ICInitStruct.TIM_ICSelection = TIM_ICSelection_IndirectTI;
	TIM_ICInit(TIM1,&TIM_ICInitStruct);

	// #2.4初始化从模式控制器
	TIM_SelectInputTrigger(TIM1,TIM_TS_TI1FP1);
	TIM_SelectSlaveMode(TIM1,TIM_SlaveMode_Reset);	
}
