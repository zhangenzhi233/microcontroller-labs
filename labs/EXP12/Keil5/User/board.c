#include "board.h"
volatile uint32_t ms;
void SysTick_Handler(void) { ++ms; }
void pin(GPIO_TypeDef *p, uint16_t n, GPIOMode_TypeDef mode) {
    GPIO_InitTypeDef cfg;
    cfg.GPIO_Pin=n; cfg.GPIO_Mode=mode; cfg.GPIO_Speed=GPIO_Speed_2MHz;
    GPIO_Init(p,&cfg);
}
void active_low(uint16_t n,int on) { if(on) GPIOA->BRR=n; else GPIOA->BSRR=n; }
void base_init(void) {
    SystemCoreClockUpdate();
    RCC_APB2PeriphClockCmd(RCC_APB2Periph_GPIOA|RCC_APB2Periph_GPIOB|RCC_APB2Periph_AFIO,ENABLE);
    GPIOA->BSRR=HEART; pin(GPIOA,HEART,GPIO_Mode_Out_PP);
    SysTick_Config(SystemCoreClock/1000U);
}
void heart_step(void) {
    static uint32_t last;
    if ((uint32_t)(ms-last)>=200U) {
        last=ms;
        active_low(HEART,(GPIOA->ODR & HEART)!=0);
    }
}
void serial_init(USART_TypeDef *u,uint32_t baud) {
    USART_InitTypeDef cfg;
    if(u==USART1) {
        RCC_APB2PeriphClockCmd(RCC_APB2Periph_USART1,ENABLE);
        pin(GPIOA,GPIO_Pin_9,GPIO_Mode_AF_PP); pin(GPIOA,GPIO_Pin_10,GPIO_Mode_IPU);
    }
#if defined(STM32F10X_MD)
    else if(u==USART3) {
        RCC_APB1PeriphClockCmd(RCC_APB1Periph_USART3,ENABLE);
        pin(GPIOB,GPIO_Pin_10,GPIO_Mode_AF_PP); pin(GPIOB,GPIO_Pin_11,GPIO_Mode_IPU);
    }
#endif
    USART_StructInit(&cfg); cfg.USART_BaudRate=baud;
    USART_Init(u,&cfg); USART_Cmd(u,ENABLE);
}
void send_text(const char *s) {
    while(*s) {
        while(!(USART1->SR & USART_SR_TXE)) {}
        USART1->DR=(uint8_t)*s++;
    }
}

#if defined(PRECHIN_C8)
#define BUZZER_PERIOD_TICKS 500U

void prechin_outputs_init(void)
{
    /* D1-D8 share the active-low LED row. Start with all eight off. */
    const uint16_t led_row = 0x00FFU;
    GPIOA->BSRR = led_row;
    pin(GPIOA, led_row, GPIO_Mode_Out_PP);

    /* The on-board passive buzzer uses PB0 / TIM3_CH3. The APB1 prescaler
       is 1 here. Count in microseconds and generate a 2 kHz square wave. */
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM3, ENABLE);
    TIM3->PSC = SystemCoreClock / 1000000U - 1U;
    TIM3->ARR = BUZZER_PERIOD_TICKS - 1U;
    TIM3->CCR3 = 0U;
    TIM3->CCMR2 = TIM_CCMR2_OC3M_1 | TIM_CCMR2_OC3M_2;
    TIM3->CCER = TIM_CCER_CC3E;
    TIM3->EGR = TIM_EGR_UG;
    TIM3->SR = 0U;
    TIM3->CR1 = TIM_CR1_CEN;
    GPIOB->BRR = GPIO_Pin_0;
    pin(GPIOB, GPIO_Pin_0, GPIO_Mode_AF_PP);
}

void prechin_set_buzzer(int on)
{
    TIM3->CCR3 = on ? BUZZER_PERIOD_TICKS / 2U : 0U;
}
#endif
