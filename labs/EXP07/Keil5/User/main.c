#include "stm32f10x.h"

/* The Keil target defines EXP07_MODE: 1 = blink, 2 = button control. */
#ifndef EXP07_MODE
#define EXP07_MODE 1
#endif

static void GPIO_Config(void)
{
    GPIO_InitTypeDef gpio;

    /* GPIOA and GPIOB are peripherals on the APB2 bus. */
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
                          RCC_APB2Periph_GPIOB, ENABLE);

    /* 3.3V -> 330 ohm -> LED anode; LED cathode -> PA5. */
    GPIO_SetBits(GPIOA, GPIO_Pin_5);
    gpio.GPIO_Pin = GPIO_Pin_5;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOA, &gpio);

    /* PB0 -> normally-open button -> GND; released=1, pressed=0. */
    gpio.GPIO_Pin = GPIO_Pin_0;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOB, &gpio);
}

static void Delay_ms(uint32_t ms)
{
    /* Poll SysTick at 1 ms intervals; no interrupt handler is needed. */
    SysTick->LOAD = SystemCoreClock / 1000U - 1U;
    SysTick->VAL = 0U;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
    while (ms-- != 0U)
    {
        while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0U)
        {
        }
    }
    SysTick->CTRL = 0U;
}
#if EXP07_MODE == 2
static void WaitForPress(void)
{
    while (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_0) == Bit_SET) {
    }
}

static void WaitForRelease(void)
{
    uint8_t released_ms = 0U;
    while (released_ms < 20U) {
        Delay_ms(1U);
        if (GPIO_ReadInputDataBit(GPIOB, GPIO_Pin_0) == Bit_SET)
            ++released_ms;
        else
            released_ms = 0U;
    }
}
#endif

int main(void)
{
    /* The supplied system file selects the internal 8 MHz HSI clock. */
    SystemCoreClockUpdate();
    GPIO_Config();

    while (1)
    {
#if EXP07_MODE == 1
        GPIO_ResetBits(GPIOA, GPIO_Pin_5);   /* PA5=0: LED on. */
        Delay_ms(500U);
        GPIO_SetBits(GPIOA, GPIO_Pin_5); /* PA5=1: LED off. */
        Delay_ms(500U);
#elif EXP07_MODE == 2
        WaitForPress();
        GPIO_ResetBits(GPIOA, GPIO_Pin_5);
        WaitForRelease();

        WaitForPress();
        GPIO_SetBits(GPIOA, GPIO_Pin_5);
        WaitForRelease();
#else
#error EXP07_MODE must be 1 or 2
#endif
    }
}
