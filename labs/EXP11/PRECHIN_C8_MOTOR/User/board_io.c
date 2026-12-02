#include "stm32f10x.h"
#include "board_io.h"
#include "key_filter.h"

#define SEGMENTS 0x00FFU
#define MOTOR_PIN GPIO_Pin_8           /* J10 O1 via the ULN2003, active high */
#define DIGIT_A GPIO_Pin_5
#define DIGIT_B GPIO_Pin_4
#define DIGIT_C GPIO_Pin_3
#define SELECT_LINES (DIGIT_A | DIGIT_B | DIGIT_C)
#define KEY_MASK (GPIO_Pin_15 | GPIO_Pin_14 | GPIO_Pin_13)

enum { BLANK = 0, MINUS = 0x40, POINT = 0x80, CHAR_L = 0x38,
       CHAR_H = 0x76, CHAR_E = 0x79, CHAR_r = 0x50 };
static const uint8_t digit_codes[10] = {
    0x3F, 0x06, 0x5B, 0x4F, 0x66, 0x6D, 0x7D, 0x07, 0x7F, 0x6F
};
/* Leftmost digit = Y7, rightmost = Y0 on the 74HC138. */
static const uint16_t selects[8] = {
    DIGIT_C | DIGIT_B | DIGIT_A, DIGIT_C | DIGIT_B,
    DIGIT_C | DIGIT_A, DIGIT_C, DIGIT_B | DIGIT_A, DIGIT_B, DIGIT_A, 0U
};
static const uint8_t key_lines[3] = {15, 14, 13};
static KeyFilter filters[3];
static volatile uint32_t falling_edges;
static volatile uint8_t digits[8];
volatile uint32_t board_ms;

static void gpio_mode(GPIO_TypeDef *port, uint16_t pins, GPIOMode_TypeDef mode)
{
    GPIO_InitTypeDef cfg;
    cfg.GPIO_Pin = pins;
    cfg.GPIO_Mode = mode;
    cfg.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(port, &cfg);
}

void SysTick_Handler(void)
{
    static uint8_t pos;
    ++board_ms;
    GPIOA->BRR = SEGMENTS;             /* Blank before changing the address */
    uint32_t selected = selects[pos];
    GPIOB->BSRR = selected | (((uint32_t)SELECT_LINES & ~selected) << 16);
    GPIOA->BSRR = digits[pos];
    pos = (uint8_t)((pos + 1U) & 7U);
}

void EXTI15_10_IRQHandler(void)
{
    uint32_t pending = EXTI->PR & KEY_MASK;
    EXTI->PR = pending;
    falling_edges |= pending;
}

static void init_keys(void)
{
    gpio_mode(GPIOA, KEY_MASK, GPIO_Mode_IPU);
    for (unsigned i = 0; i < 3U; ++i) {
        uint16_t pin = (uint16_t)(1U << key_lines[i]);
        GPIO_EXTILineConfig(GPIO_PortSourceGPIOA, key_lines[i]);
        KeyFilter_Init(&filters[i], (GPIOA->IDR & pin) == 0U, board_ms);
    }
    EXTI_InitTypeDef exti;
    exti.EXTI_Line = KEY_MASK;
    exti.EXTI_Mode = EXTI_Mode_Interrupt;
    exti.EXTI_Trigger = EXTI_Trigger_Falling;
    exti.EXTI_LineCmd = ENABLE;
    EXTI_ClearITPendingBit(KEY_MASK);
    EXTI_Init(&exti);
    NVIC_SetPriority(EXTI15_10_IRQn, 2U);
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

uint8_t board_keys(void)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    uint32_t edges = falling_edges;
    falling_edges = 0U;
    uint32_t input = GPIOA->IDR;
    uint32_t now = board_ms;
    __set_PRIMASK(mask);

    uint8_t keys = 0U;
    for (unsigned i = 0; i < 3U; ++i) {
        uint16_t pin = (uint16_t)(1U << key_lines[i]);
        if (KeyFilter_Update(&filters[i], (input & pin) == 0U, (edges & pin) != 0U, now))
            keys |= (uint8_t)(1U << i);
    }
    return keys;
}

static void init_uart(void)
{
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1, ENABLE);
    gpio_mode(GPIOA, GPIO_Pin_9, GPIO_Mode_AF_PP);
    gpio_mode(GPIOA, GPIO_Pin_10, GPIO_Mode_IPU);
    USART_InitTypeDef uart;
    USART_StructInit(&uart);
    uart.USART_BaudRate = 115200U;
    USART_Init(USART1, &uart);
    USART_Cmd(USART1, ENABLE);
}

void board_uart_write(const char *text)
{
    while (*text != '\0') {
        while ((USART1->SR & USART_SR_TXE) == 0U) {}
        USART1->DR = (uint8_t)*text++;
    }
}

static void init_buzzer(void)
{
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
    TIM3->PSC = SystemCoreClock / 1000000U - 1U;
    TIM3->ARR = 499U;
    TIM3->CCR3 = 0U;
    TIM3->CCMR2 = TIM_CCMR2_OC3M_1 | TIM_CCMR2_OC3M_2;
    TIM3->CCER = TIM_CCER_CC3E;
    TIM3->EGR = TIM_EGR_UG;
    TIM3->CR1 = TIM_CR1_CEN;
    GPIOB->BRR = GPIO_Pin_0;
    gpio_mode(GPIOB, GPIO_Pin_0, GPIO_Mode_AF_PP);
}

void board_init(void)
{
    SystemCoreClockUpdate();
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA | RCC_APB2Periph_GPIOB |
                          RCC_APB2Periph_GPIOC | RCC_APB2Periph_AFIO, ENABLE);
    GPIO_PinRemapConfig(GPIO_Remap_SWJ_Disable, ENABLE);
    GPIOA->BRR = SEGMENTS;
    gpio_mode(GPIOA, SEGMENTS, GPIO_Mode_Out_PP);
    GPIOB->BRR = SELECT_LINES;
    gpio_mode(GPIOB, SELECT_LINES, GPIO_Mode_Out_PP);
    GPIOB->BRR = MOTOR_PIN;
    gpio_mode(GPIOB, MOTOR_PIN, GPIO_Mode_Out_PP);
    GPIOC->BSRR = GPIO_Pin_13;             /* The core board's D2 is active low */
    gpio_mode(GPIOC, GPIO_Pin_13, GPIO_Mode_Out_PP);
    init_keys();
    init_uart();
    init_buzzer();
    SysTick_Config(SystemCoreClock / 1000U);
    NVIC_SetPriority(SysTick_IRQn, 1U);
}

/* Put a signed integer into a right-aligned field. Inputs fit the field:
 * thresholds -55..125, temperatures -550..1250 in tenths of a degree. */
static void put_number(uint8_t *field, unsigned width, int value)
{
    unsigned mag = (unsigned)(value < 0 ? -value : value);
    unsigned pos = width;
    do {
        field[--pos] = digit_codes[mag % 10U];
        mag /= 10U;
    } while (mag != 0U);
    if (value < 0) field[--pos] = MINUS;
}

void board_display(const Control *ctl)
{
    uint8_t frame[8] = {BLANK};
    frame[0] = ctl->selected ? CHAR_H : CHAR_L;
    put_number(frame + 1, 3, ctl->selected ? ctl->high : ctl->low);

    if (ctl->state == NORMAL || ctl->state == HIGH || ctl->state == LOW) {
        int raw = ctl->raw;
        int mag = (raw < 0) ? -raw : raw;
        int tenths = (mag * 10 + 8) / 16;
        put_number(frame + 4, 4, raw < 0 ? -tenths : tenths);
        /* For -0.x the sign would occupy the integer digit. Shift it left. */
        if (tenths < 10) {
            frame[5] = raw < 0 ? MINUS : BLANK;
            frame[6] = digit_codes[0];
        }
        frame[6] |= POINT;
    } else if (ctl->state == WAITING) {
        frame[5] = frame[6] = frame[7] = MINUS;
    } else {
        frame[5] = CHAR_E;
        frame[6] = frame[7] = CHAR_r;
    }
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    for (unsigned i = 0; i < 8U; ++i) digits[i] = frame[i];
    __set_PRIMASK(mask);
}

void board_alarm(TempState state, uint32_t now)
{
    static TempState previous = WAITING;
    static uint32_t since;
    if (state != previous) {
        previous = state;
        since = now;
        if (state == HIGH)
            GPIOB->BSRR = MOTOR_PIN;
        else
            GPIOB->BRR = MOTOR_PIN;
    }
    GPIOC->BSRR = (state == LOW) ? ((uint32_t)GPIO_Pin_13 << 16) : GPIO_Pin_13;
    unsigned beep = 0U;
    if (state == LOW || state == HIGH) {
        beep = (uint32_t)(now - since) % 1000U < 140U;
    } else if (state == NO_SENSOR || state == CRC_FAULT || state == DATA_FAULT) {
        beep = (uint32_t)(now - since) % 4000U < 60U;
    }
    TIM3->CCR3 = beep ? 250U : 0U;
}

uint8_t board_motor_enabled(void)
{
    return (GPIOB->ODR & MOTOR_PIN) != 0U;
}
