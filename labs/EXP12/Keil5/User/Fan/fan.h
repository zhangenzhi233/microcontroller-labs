#ifndef EXP12_FAN_H
#define EXP12_FAN_H
#include <stdint.h>

/* NEC command byte, address 00. The top three keys were measured on this handset. */
#define FAN_KEY_ON          0x45U  /* red power */
#define FAN_KEY_MODE        0x46U
#define FAN_KEY_OFF         0x47U  /* mute */
#define FAN_KEY_PLAY        0x44U
#define FAN_KEY_COOLER      0x15U  /* VOL- */
#define FAN_KEY_WARMER      0x09U  /* VOL+ */

void fan_init(void);
void fan_command(uint8_t command);
void fan_poll(void);
#endif
