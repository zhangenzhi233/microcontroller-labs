#include "stm32f10x.h"
#include "key_filter.h"

#ifndef EXP09_MODE
#define EXP09_MODE 1
#endif
#ifndef EXP09_BOARD
#define EXP09_BOARD 0
#endif
#define LED1 GPIO_Pin_5
#define LED2 GPIO_Pin_6
#define LED3 GPIO_Pin_7
#define KEY_PINS (GPIO_Pin_0 | GPIO_Pin_1 | GPIO_Pin_10 | GPIO_Pin_11)

volatile uint32_t tick_ms;
volatile uint32_t timer_irq_count;
volatile uint32_t key_count[4];
volatile uint8_t freq_index = 1U;
volatile uint8_t duty_index = 2U;
volatile uint8_t muted = 1U;
#if EXP09_MODE <= 2
static volatile uint32_t key_edges;
static KeyFilter keys[4];
static const uint16_t key_pins[4] = {
    GPIO_Pin_0, GPIO_Pin_1, GPIO_Pin_10, GPIO_Pin_11
};
#endif

void SysTick_Handler(void) { ++tick_ms; }

#if EXP09_MODE != 1
static void LED_Toggle(uint16_t pin)
{
    /* Atomic BSRR/BRR writes do not overwrite another LED's state. */
    if (GPIO_ReadOutputDataBit(GPIOA, pin) == Bit_SET)
        GPIO_ResetBits(GPIOA, pin);
    else GPIO_SetBits(GPIOA, pin);
}
#endif

static void GPIO_Config(void)
{
    GPIO_InitTypeDef g;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA |
        RCC_APB2Periph_GPIOB | RCC_APB2Periph_AFIO, ENABLE);
    GPIO_SetBits(GPIOA, LED1 | LED2 | LED3);
    g.GPIO_Pin = LED1 | LED2 | LED3;
    g.GPIO_Mode = GPIO_Mode_Out_PP;
    g.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOA, &g);
    g.GPIO_Pin = KEY_PINS;
    g.GPIO_Mode = GPIO_Mode_IPU;
    GPIO_Init(GPIOB, &g);
}

#if EXP09_MODE <= 2
static void EXTI_Config(void)
{
    EXTI_InitTypeDef e;
    NVIC_InitTypeDef n;
    uint8_t i;
    const uint8_t src[4] = {0U, 1U, 10U, 11U};
    const uint8_t irq[3] = {
        EXTI0_IRQn, EXTI1_IRQn, EXTI15_10_IRQn
    };
    for (i = 0U; i < 4U; ++i) {
        GPIO_EXTILineConfig(GPIO_PortSourceGPIOB, src[i]);
        KeyFilter_Init(&keys[i], (uint8_t)(
            GPIO_ReadInputDataBit(GPIOB, key_pins[i]) == Bit_RESET),
            tick_ms);
    }
    e.EXTI_Line = KEY_PINS;
    e.EXTI_Mode = EXTI_Mode_Interrupt;
    e.EXTI_Trigger = EXTI_Trigger_Falling;
    e.EXTI_LineCmd = ENABLE;
    EXTI_ClearITPendingBit(KEY_PINS);
    EXTI_Init(&e);
    n.NVIC_IRQChannelPreemptionPriority = 1U;
    n.NVIC_IRQChannelCmd = ENABLE;
    for (i = 0U; i < 3U; ++i) {
        n.NVIC_IRQChannel = irq[i];
        n.NVIC_IRQChannelSubPriority = i;
        NVIC_Init(&n);
    }
}

static void RecordEdge(uint32_t line, uint32_t event)
{
    if (EXTI_GetITStatus(line) != RESET) {
        EXTI_ClearITPendingBit(line);
        key_edges |= event;
    }
}
void EXTI0_IRQHandler(void) { RecordEdge(EXTI_Line0, 1U); }
void EXTI1_IRQHandler(void) { RecordEdge(EXTI_Line1, 2U); }
void EXTI15_10_IRQHandler(void)
{
    RecordEdge(EXTI_Line10, 4U);
    RecordEdge(EXTI_Line11, 8U);
}

#if EXP09_MODE == 2
static void Buzzer_Apply(void)
{
    const uint16_t hz[4] = {500U, 1000U, 2000U, 4000U};
    const uint8_t duty[3] = {10U, 25U, 50U};
    uint16_t period = (uint16_t)(1000000U / hz[freq_index]);
    uint16_t pulse = muted ? 0U :
        (uint16_t)((uint32_t)period * duty[duty_index] / 100U);
    TIM_Cmd(TIM1, DISABLE);
    TIM_SetAutoreload(TIM1, (uint16_t)(period - 1U));
    TIM_SetCompare1(TIM1, pulse);
    TIM_GenerateEvent(TIM1, TIM_EventSource_Update);
    TIM_ClearFlag(TIM1, TIM_FLAG_Update);
    TIM_Cmd(TIM1, ENABLE);
}
static void Buzzer_Init(void)
{
    GPIO_InitTypeDef g;
    TIM_TimeBaseInitTypeDef t;
    TIM_OCInitTypeDef oc;
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_TIM1, ENABLE);
    GPIO_ResetBits(GPIOA, GPIO_Pin_8);
    g.GPIO_Pin = GPIO_Pin_8;
    g.GPIO_Mode = GPIO_Mode_AF_PP;
    g.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOA, &g);
    TIM_TimeBaseStructInit(&t);
    t.TIM_Prescaler = 7U; /* 8 MHz / 8 = 1 MHz. */
    t.TIM_Period = 999U;
    TIM_TimeBaseInit(TIM1, &t);
    TIM_OCStructInit(&oc);
    oc.TIM_OCMode = TIM_OCMode_PWM1;
    oc.TIM_OutputState = TIM_OutputState_Enable;
    oc.TIM_Pulse = 0U;
    oc.TIM_OCPolarity = TIM_OCPolarity_High;
    TIM_OC1Init(TIM1, &oc);
    TIM_OC1PreloadConfig(TIM1, TIM_OCPreload_Enable);
    TIM_ARRPreloadConfig(TIM1, ENABLE);
    TIM_CtrlPWMOutputs(TIM1, ENABLE);
    Buzzer_Apply();
}
#endif

static void HandleKey(uint8_t k)
{
#if EXP09_MODE == 1
    static const uint16_t lit[4] = { LED1, LED1 | LED2, LED1 | LED2 | LED3, 0U };
    uint16_t on = lit[k];
    /* Active-low LEDs: drive selected pins low and the others high together. */
    GPIOA->BSRR = ((uint32_t)on << 16) | ((LED1 | LED2 | LED3) & ~on);
#else
    if (k == 0U && freq_index < 3U) ++freq_index;
    if (k == 1U && freq_index > 0U) --freq_index;
    if (k == 2U) duty_index = (uint8_t)((duty_index + 1U) % 3U);
    if (k == 3U) muted ^= 1U;
    Buzzer_Apply();
    GPIO_WriteBit(GPIOA, LED2, muted ? Bit_SET : Bit_RESET);
#endif
    ++key_count[k];
}

static void Keys_Service(void)
{
    uint32_t events, now, saved;
    uint16_t pressed;
    uint8_t i;
    /* Take the edge flags, time and inputs as one consistent snapshot. */
    saved = __get_PRIMASK();
    __disable_irq();
    events = key_edges;
    key_edges = 0U;
    now = tick_ms;
    pressed = (uint16_t)~GPIO_ReadInputData(GPIOB);
    __set_PRIMASK(saved);
    for (i = 0U; i < 4U; ++i) {
        if (KeyFilter_Update(&keys[i],
            (uint8_t)((pressed & key_pins[i]) != 0U),
            (uint8_t)((events & (1UL << i)) != 0U), now))
            HandleKey(i);
    }
}
#else
#if EXP09_MODE == 5
#define LAB_TIM TIM3
#define LAB_TIM_CLK RCC_APB1Periph_TIM3
#define LAB_TIM_IRQ TIM3_IRQn
#define LAB_TIM_HANDLER TIM3_IRQHandler
#define LAB_ARR 249U
#elif EXP09_MODE == 3 || EXP09_MODE == 4
#if EXP09_BOARD
#define LAB_TIM TIM4
#define LAB_TIM_CLK RCC_APB1Periph_TIM4
#define LAB_TIM_IRQ TIM4_IRQn
#define LAB_TIM_HANDLER TIM4_IRQHandler
#else
/* R6 is low density: TIM2 provides the TIM4-equivalent demonstration. */
#define LAB_TIM TIM2
#define LAB_TIM_CLK RCC_APB1Periph_TIM2
#define LAB_TIM_IRQ TIM2_IRQn
#define LAB_TIM_HANDLER TIM2_IRQHandler
#endif
#if EXP09_MODE == 3
#define LAB_ARR 499U
#else
#define LAB_ARR 999U
#endif
#else
#error Unsupported EXP09_MODE
#endif
static void Timer_Init(void)
{
    TIM_TimeBaseInitTypeDef t;
    NVIC_InitTypeDef n;
    RCC_APB1PeriphClockCmd(LAB_TIM_CLK, ENABLE);
    TIM_TimeBaseStructInit(&t);
    t.TIM_Prescaler = 7999U;
    t.TIM_Period = LAB_ARR;
    TIM_TimeBaseInit(LAB_TIM, &t);
    /* TimeBaseInit generates UG; clear UIF before enabling interrupts. */
    TIM_ClearITPendingBit(LAB_TIM, TIM_IT_Update);
    n.NVIC_IRQChannel = LAB_TIM_IRQ;
    n.NVIC_IRQChannelPreemptionPriority = 1U;
    n.NVIC_IRQChannelSubPriority = 0U;
    n.NVIC_IRQChannelCmd = ENABLE;
    NVIC_Init(&n);
    TIM_ITConfig(LAB_TIM, TIM_IT_Update, ENABLE);
    TIM_Cmd(LAB_TIM, ENABLE);
}
void LAB_TIM_HANDLER(void)
{
    if (TIM_GetITStatus(LAB_TIM, TIM_IT_Update) != RESET) {
        TIM_ClearITPendingBit(LAB_TIM, TIM_IT_Update);
        ++timer_irq_count;
        LED_Toggle(LED2);
    }
}
#endif

int main(void)
{
#if EXP09_MODE != 1
    uint32_t last_led = 0U;
#endif
    SystemCoreClockUpdate();
    NVIC_PriorityGroupConfig(NVIC_PriorityGroup_2);
    GPIO_Config();
    SysTick_Config(SystemCoreClock / 1000U);
    NVIC_SetPriority(SysTick_IRQn, 0U);
#if EXP09_MODE <= 2
    EXTI_Config();
#if EXP09_MODE == 2
    Buzzer_Init();
#endif
#else
    Timer_Init();
#endif
    while (1) {
#if EXP09_MODE <= 2
        Keys_Service();
#endif
#if EXP09_MODE != 1
        if ((uint32_t)(tick_ms - last_led) >= 200U) {
            last_led += 200U;
            LED_Toggle(LED1);
        }
#endif
    }
}
