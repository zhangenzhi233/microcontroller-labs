#include "stm32f10x.h"

/* Target selection: simulation uses the textbook common-anode display;
 * hardware uses the A6 common-anode static display (DS1 / J8).
 * Segment order, bit 0..7: a, b, c, d, e, f, g, dp. */
#ifndef EXP08_BOARD
#define EXP08_BOARD 0
#endif
#ifndef EXP08_MODE
#define EXP08_MODE 1
#endif
#if EXP08_BOARD == 0
#define SEG_PORT GPIOC
#define SEG_CLOCK RCC_APB2Periph_GPIOC
#define SEG_SHIFT 0U
#define SEG_COMMON_ANODE 1
#elif EXP08_BOARD == 1
#define SEG_PORT GPIOB
#define SEG_CLOCK RCC_APB2Periph_GPIOB
#define SEG_SHIFT 8U
#define SEG_COMMON_ANODE 1
#else
#error EXP08_BOARD must be 0 or 1
#endif
#define SEG_MASK ((uint16_t)(0xFFU << SEG_SHIFT))

static const uint8_t segment_code[16] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07,
    0x7F, 0x6F, 0x77, 0x7C, 0x39, 0x5E, 0x79, 0x71
};

static void Segment_Write(uint8_t code)
{
    uint32_t pins;
#if SEG_COMMON_ANODE
    code = (uint8_t)~code;
#endif
    pins = (uint32_t)code << SEG_SHIFT;
    /* Change only the eight segment pins, in one atomic write. */
    SEG_PORT->BSRR = pins | (((uint32_t)SEG_MASK & ~pins) << 16U);
}

static void Segment_Init(void)
{
    GPIO_InitTypeDef gpio;
    RCC_APB2PeriphClockCmd(SEG_CLOCK, ENABLE);
    Segment_Write(0U); /* All segments off before enabling the output. */
    gpio.GPIO_Pin = SEG_MASK;
#if EXP08_BOARD == 1
    gpio.GPIO_Mode = GPIO_Mode_Out_OD; /* PB8..15 are 5 V tolerant. */
#else
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
#endif
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(SEG_PORT, &gpio);
}

static void Delay_1s(void)
{
    /* 8 MHz HSI: 7,999,999 reload fits the 24-bit SysTick counter. */
    SysTick->CTRL = 0U;
    SysTick->LOAD = SystemCoreClock - 1U;
    SysTick->VAL = 0U;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk |
                    SysTick_CTRL_ENABLE_Msk;
    while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0U) {
    }
    SysTick->CTRL = 0U;
}
int main(void)
{
    uint8_t value;
    SystemCoreClockUpdate(); /* Bundled system file selects HSI 8 MHz. */
    Segment_Init();
#if EXP08_MODE == 1
    while (1) {
        for (value = 0U; value < 16U; ++value) {
            Segment_Write(segment_code[value]);
            Delay_1s();
        }
    }
#elif EXP08_MODE == 2
    value = 9U;
    Segment_Write(segment_code[value]);
    while (value != 0U) {
        Delay_1s();
        --value;
        Segment_Write(segment_code[value]);
    }
    while (1) { /* Hold zero; reset the MCU to restart the countdown. */
    }
#else
#error EXP08_MODE must be 1 or 2
#endif
}
