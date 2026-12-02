#include "stm32f10x.h"
#include "key_filter.h"

#define LED_ROW ((uint16_t)0x00FFU)
#define KEY_MASK (GPIO_Pin_15 | GPIO_Pin_14 | GPIO_Pin_13 | GPIO_Pin_12)
#define BEEP_ON_MS 80U
#define BEEP_GAP_MS 40U

static const uint8_t key_lines[4] = {15U, 14U, 13U, 12U};
static const uint16_t leds_on[4] = {
    GPIO_Pin_0,
    GPIO_Pin_0 | GPIO_Pin_1,
    GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_2,
    0U
};
static KeyFilter keys[4];
static volatile uint32_t tick_ms;
static volatile uint32_t falling_edges;
volatile uint32_t key_count[4];
static uint32_t pending_beeps;

void SysTick_Handler(void)
{
    ++tick_ms;
}

void EXTI15_10_IRQHandler(void)
{
    uint32_t pending = EXTI->PR & KEY_MASK;
    EXTI->PR = pending;
    falling_edges |= pending;
}

static void Board_Init(void)
{
    GPIO_InitTypeDef gpio;
    EXTI_InitTypeDef exti;
    NVIC_InitTypeDef nvic;
    uint8_t i;

    RCC_APB2PeriphClockCmd(RCC_APB2Periph_AFIO | RCC_APB2Periph_GPIOA |
                          RCC_APB2Periph_GPIOB, ENABLE);
    /* K1-K3 need PA15/14/13 as GPIO. The board's CH340 bootloader uses PA9/10. */
    GPIO_PinRemapConfig(GPIO_Remap_SWJ_Disable, ENABLE);

    /* D1-D8 are active low. Preload the latch so the LED row starts off. */
    GPIO_SetBits(GPIOA, LED_ROW);
    gpio.GPIO_Pin = LED_ROW;
    gpio.GPIO_Mode = GPIO_Mode_Out_PP;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOA, &gpio);

    /* The segment bus is shared with the LEDs. Hold the digit address steady. */
    gpio.GPIO_Pin = GPIO_Pin_3 | GPIO_Pin_4 | GPIO_Pin_5;
    GPIO_ResetBits(GPIOB, gpio.GPIO_Pin);
    GPIO_Init(GPIOB, &gpio);

    gpio.GPIO_Pin = KEY_MASK;
    gpio.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOA, &gpio);

    for (i = 0U; i < 4U; ++i) {
        uint16_t pin = (uint16_t)(1U << key_lines[i]);
        GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, key_lines[i]);
        KeyFilter_Init(&keys[i], GPIO_ReadInputDataBit(GPIOA, pin) == Bit_RESET, tick_ms);
    }
    exti.EXTI_Line = KEY_MASK;
    exti.EXTI_Mode = EXTI_Mode_Interrupt;
    exti.EXTI_Trigger = EXTI_Trigger_Falling;
    exti.EXTI_LineCmd = ENABLE;
    EXTI_ClearITPendingBit(KEY_MASK);
    EXTI_Init(&exti);

    nvic.NVIC_IRQChannel = EXTI15_10_IRQn;
    nvic.NVIC_IRQChannelPreemptionPriority = 1U;
    nvic.NVIC_IRQChannelSubPriority = 0U;
    nvic.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&nvic);
}

static void Service_Keys(void)
{
    uint32_t primask = __get_PRIMASK();
    uint32_t events, now;
    uint16_t pressed;
    uint8_t i;

    __disable_irq();
    events = falling_edges;
    falling_edges = 0U;
    now = tick_ms;
    pressed = (uint16_t)~GPIO_ReadInputData(GPIOA);
    __set_PRIMASK(primask);

    for (i = 0U; i < 4U; ++i) {
        uint16_t pin = (uint16_t)(1U << key_lines[i]);
        if (KeyFilter_Update(&keys[i], (pressed & pin) != 0U, (events & pin) != 0U, now)) {

                        uint16_t on = leds_on[i];
            GPIOA->BSRR = ((uint32_t)on << 16) | (LED_ROW & ~on);
            ++pending_beeps;  /* 每次确认按下，点灯并安排一声提示音。 */
            ++key_count[i];
        }
    }
}

static void Buzzer_Init(void)
{
    GPIO_InitTypeDef gpio;
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
    RCC_APB1PeriphResetCmd(RCC_APB1Periph_TIM3, ENABLE);
    RCC_APB1PeriphResetCmd(RCC_APB1Periph_TIM3, DISABLE);

    /* PB0 = TIM3_CH3. A 1 MHz counter and 500 ticks per period give 2 kHz. */
    TIM3->PSC = SystemCoreClock / 1000000U - 1U;
    TIM3->ARR = 499U;
    TIM3->CCR3 = 0U;  /* Start silent. */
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

static void Buzzer_Service(uint32_t now)
{
    static uint32_t last_change_ms;
    static uint32_t wait_ms;
    if (now - last_change_ms < wait_ms) return;

    if (TIM3->CCR3 != 0U) {
        TIM3->CCR3 = 0U;
        wait_ms = BEEP_GAP_MS;
    } else if (pending_beeps != 0U) {
        --pending_beeps;
        TIM3->CCR3 = (TIM3->ARR + 1U) / 2U;  /* 50% duty cycle. */
        wait_ms = BEEP_ON_MS;
    } else {
        wait_ms = 0U;
        return;
    }
    last_change_ms = now;
}

int main(void)
{
    SystemCoreClockUpdate();
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    SysTick_Config(SystemCoreClock / 1000U);
    NVIC_SetPriority(SysTick_IRQn, 0U);
    Board_Init();
    Buzzer_Init();
    for (;;) {
        Service_Keys();
        Buzzer_Service(tick_ms);
        __WFI();
    }
}
