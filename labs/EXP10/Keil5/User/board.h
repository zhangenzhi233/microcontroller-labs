#ifndef BOARD_H
#define BOARD_H
#include "stm32f10x.h"
#if defined(PRECHIN_C8)
#define HEART GPIO_Pin_0  /* D1 on the Prechin baseboard */
#else
#define HEART GPIO_Pin_5
#endif
extern volatile uint32_t ms;
void base_init(void);
void pin(GPIO_TypeDef *p, uint16_t n, GPIOMode_TypeDef mode);
void serial_init(USART_TypeDef *u, uint32_t baud);
void send_text(const char *s);
void heart_step(void);
void active_low(uint16_t n, int on);
#endif
