#ifndef KEY_FILTER_H
#define KEY_FILTER_H
#include <stdint.h>
typedef struct {
    uint32_t changed_ms;
    uint8_t raw_pressed;
    uint8_t armed;
    uint8_t candidate;
} KeyFilter;
void KeyFilter_Init(KeyFilter *key, uint8_t pressed, uint32_t now);
uint8_t KeyFilter_Update(KeyFilter *key, uint8_t pressed,
                         uint8_t falling_edge, uint32_t now);
#endif
