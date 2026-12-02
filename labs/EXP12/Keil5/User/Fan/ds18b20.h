#ifndef DS18B20_H
#define DS18B20_H
#include <stdint.h>
void ow_init(void);
int start_sample(void);
int read_sample(uint8_t data[9]);
int decode_sample(const uint8_t data[9], int16_t *raw);
#endif
