#ifndef PRECHIN_BOARD_IO_H
#define PRECHIN_BOARD_IO_H

#include <stdint.h>
#include "temp.h"

extern volatile uint32_t board_ms;
void board_init(void);
uint8_t board_keys(void);
void board_display(const Control *ctl);
void board_alarm(TempState state, uint32_t now);
uint8_t board_motor_enabled(void);
void board_uart_write(const char *text);

#endif
