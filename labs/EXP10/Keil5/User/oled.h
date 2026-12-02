#ifndef OLED_H
#define OLED_H
#include <stdint.h>
#define TEXT_COLS 16U
#define TEXT_ROWS 4U

/* Four-pin 128x64 SSD1306 on OLED1. Addresses below are seven-bit. */
uint8_t oled_start(void);
int oled_write_row(uint8_t address, unsigned row, const char text[TEXT_COLS]);
#endif
