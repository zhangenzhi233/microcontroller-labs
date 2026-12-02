#ifndef BOARD_H
#define BOARD_H
#include "stm32f10x.h"
/* The two C8 setups use different board wiring. */
#if defined(PRECHIN_C8)
#define HEART             GPIO_Pin_0    /* Baseboard LED row: D1, D2, D3 */
#define L1                GPIO_Pin_1
#define L2                GPIO_Pin_2
#define IR_INPUT_PORT     GPIOA
#define IR_IN             GPIO_Pin_8
#define IR_PORT_SOURCE    GPIO_PortSourceGPIOA
#define IR_PIN_SOURCE     GPIO_PinSource8
#define IR_EXTI_LINE      EXTI_Line8
#define IR_EXTI_IRQ       EXTI9_5_IRQn
#define IR_EXTI_HANDLER   EXTI9_5_IRQHandler

/* Set these four bytes from the serial log if the handset differs. */
#define IR_ADDRESS        0x00U
#define IR_COMMAND_D2     0x45U
#define IR_COMMAND_D3     0x46U
#define IR_COMMAND_BUZZER 0x47U
void prechin_outputs_init(void);
void prechin_set_buzzer(int on);
#else
#define HEART             GPIO_Pin_5
#define L1                GPIO_Pin_6
#define L2                GPIO_Pin_7
#define BZ                GPIO_Pin_8
#define IR_INPUT_PORT     GPIOB
#define IR_IN             GPIO_Pin_0
#define IR_PORT_SOURCE    GPIO_PortSourceGPIOB
#define IR_PIN_SOURCE     GPIO_PinSource0
#define IR_EXTI_LINE      EXTI_Line0
#define IR_EXTI_IRQ       EXTI0_IRQn
#define IR_EXTI_HANDLER   EXTI0_IRQHandler
#define IR_ADDRESS        0x00U
#define IR_COMMAND_D2     0x45U
#define IR_COMMAND_D3     0x46U
#define IR_COMMAND_BUZZER 0x47U
#endif
extern volatile uint32_t ms;
void base_init(void);
void pin(GPIO_TypeDef *p, uint16_t n, GPIOMode_TypeDef mode);
void serial_init(USART_TypeDef *u, uint32_t baud);
void send_text(const char *s);
void heart_step(void);
void active_low(uint16_t n, int on);
#endif
