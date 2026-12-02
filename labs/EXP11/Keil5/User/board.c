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
