#include "key_filter.h"

void KeyFilter_Init(KeyFilter *key, uint8_t pressed, uint32_t now)
{
    key->changed_ms = now;
    key->raw_pressed = pressed;
    key->armed = (uint8_t)!pressed;
    key->candidate = 0U;
}

uint8_t KeyFilter_Update(KeyFilter *key, uint8_t pressed,
                         uint8_t falling_edge, uint32_t now)
{
    if (pressed != key->raw_pressed || falling_edge != 0U) {
        key->changed_ms = now;
        key->raw_pressed = pressed;
    }
    if (falling_edge != 0U) key->candidate = 1U;
    if ((uint32_t)(now - key->changed_ms) < 20U) return 0U;
    if (pressed == 0U) {
        key->armed = 1U;
        key->candidate = 0U;
    } else if (key->armed != 0U && key->candidate != 0U) {
        key->armed = 0U;
        key->candidate = 0U;
        return 1U;
    }
    return 0U;
}
