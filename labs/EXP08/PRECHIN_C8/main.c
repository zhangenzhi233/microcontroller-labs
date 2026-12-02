#include "stm32f10x.h"

/* PRECHIN Jingling STM32F103C8T6 board:
 * PA0..PA7 = a,b,c,d,e,f,g,dp, active high (common cathode).
 * 74HC138 address inputs: PB5,PB4,PB3. All low selects one digit.
 * This experiment uses one fixed digit, so no multiplexing is needed.
 * PRECHIN_MODE: 0 = hold zero; 1 = hexadecimal loop; 2 = countdown;
 * 3 = countdown with accelerating beeps on the on-board passive buzzer.
 * Buzzer: PB0 / TIM3_CH3 -> ULN2003 IN5 -> OUT5 -> buzzer.
 */
#ifndef PRECHIN_MODE
#define PRECHIN_MODE 0
#endif

#define SEGMENT_MASK ((uint16_t)0x00FFU)
#define SELECT_MASK (GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5)

static const uint8_t segment_code[16] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07,
    0x7F, 0x6F, 0x77, 0x7C, 0x39, 0x5E, 0x79, 0x71
};

static void Segment_Write(uint8_t code)
{
    uint32_t value = code;
    GPIOA->BSRR = value | (((uint32_t)SEGMENT_MASK & ~value) << 16U);
}

static void Segment_Init(void)
{
    GPIO_InitTypeDef gpio;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
        RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);
    /* Release PB3/PB4 from JTAG while retaining PA13/PA14 SWD. */
    GPIO_PinRemapConfig(GPIO_Remap_SWJ_JTAGDisable, ENABLE);

    Segment_Write(0U);
    GPIO_ResetBits(GPIOB, SELECT_MASK);
    gpio.GPIO_Pin = SEGMENT_MASK;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOA, &gpio);
    gpio.GPIO_Pin = SELECT_MASK;
    GPIO_Init(GPIOB, &gpio);
}

#if PRECHIN_MODE == 1 || PRECHIN_MODE == 2
static void Delay_1s(void)
{
    /* The bundled system file selects internal HSI at 8 MHz. */
    SysTick->CTRL = 0U;
    SysTick->LOAD = SystemCoreClock - 1U;
    SysTick->VAL = 0U;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
    while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0U) {
    }
    SysTick->CTRL = 0U;
}
#endif

#if PRECHIN_MODE == 3
static void Buzzer_Init(void)
{
    GPIO_InitTypeDef gpio;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOB, ENABLE);
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
    RCC_APB1PeriphResetCmd(RCC_APB1Periph_TIM3, ENABLE);
    RCC_APB1PeriphResetCmd(RCC_APB1Periph_TIM3, DISABLE);

    /* HSI / HCLK / PCLK1 / TIM3 all run at 8 MHz in this project.
     * PB0 is TIM3_CH3 with the default (unremapped) pin assignment.
     * 8 MHz / (7+1) / (499+1) = 2 kHz; CCR3=250 is 50% duty.
     * CCR3=0 holds PB0 low and switches the ULN2003 channel off. */
    TIM3->PSC = (SystemCoreClock / 1000000U) - 1U;
    TIM3->ARR = 499U;
    TIM3->CCR3 = 0U;
    TIM3->CCMR2 = TIM_CCMR2_OC3M_1 | TIM_CCMR2_OC3M_2;
    TIM3->CCER = TIM_CCER_CC3E;
    TIM3->EGR = TIM_EGR_UG;
    TIM3->SR = 0U;
    TIM3->CR1 = TIM_CR1_ARPE | TIM_CR1_CEN;

    GPIO_ResetBits(GPIOB, GPIO_Pin_0);
    gpio.GPIO_Pin = GPIO_Pin_0;
    gpio.GPIO_Mode = GPIO_Mode_AF_PP;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOB, &gpio);
}

static void Buzzer_Set(uint8_t on)
{
    TIM3->CCR3 = on ? 250U : 0U;
}

static void Tick_Init(void)
{
    /* Free-running 1 ms timebase: sound generation does not delay the count.
     * No SysTick interrupt or interrupt handler is required. */
    SysTick->CTRL = 0U;
    SysTick->LOAD = (SystemCoreClock / 1000U) - 1U;
    SysTick->VAL = 0U;
    SysTick->CTRL = SysTick_CTRL_CLKSOURCE_Msk | SysTick_CTRL_ENABLE_Msk;
}

static void Tick_Wait(void)
{
    while ((SysTick->CTRL & SysTick_CTRL_COUNTFLAG_Msk) == 0U) {
    }
}

static void Countdown_Beep(void)
{
    uint8_t value;
    uint16_t tick;
    uint16_t period;

    Buzzer_Init();
    Tick_Init();
    for (value = 9U; value != 0U; --value) {
        Segment_Write(segment_code[value]);
        /* 9..7: 1 beep/s; 6..4: 2; 3..2: 4; 1: 8.
         * Each tone lasts 60 ms inside the same 1000 ms display interval. */
        period = value >= 7U ? 1000U :
                 value >= 4U ? 500U :
                 value >= 2U ? 250U : 125U;
        for (tick = 0U; tick < 1000U; ++tick) {
            Buzzer_Set((uint8_t)((tick % period) < 60U));
            Tick_Wait();
        }
    }

    Segment_Write(segment_code[0]);
    Buzzer_Set(1U);
    for (tick = 0U; tick < 2000U; ++tick) {
        Tick_Wait();
    }
    Buzzer_Set(0U);
    SysTick->CTRL = 0U;
    /* Hold zero silently. Press RST to start a fresh nine-second count. */
}
#endif

int main(void)
{
    SystemCoreClockUpdate();
    Segment_Init();
#if PRECHIN_MODE == 0
    Segment_Write(segment_code[0]);
    while (1) {
    }
#elif PRECHIN_MODE == 1
    uint8_t value;
    while (1) {
        for (value = 0U; value < 16U; ++value) {
            Segment_Write(segment_code[value]);
            Delay_1s();
        }
    }
#elif PRECHIN_MODE == 2
    uint8_t value = 9U;
    Segment_Write(segment_code[value]);
    while (value != 0U) {
        Delay_1s();
        --value;
        Segment_Write(segment_code[value]);
    }
    while (1) { /* Hold zero. Press RST to restart from nine. */
    }
#elif PRECHIN_MODE == 3
    Countdown_Beep();
    while (1) {
    }
#else
#error PRECHIN_MODE must be 0, 1, 2 or 3
#endif
}
