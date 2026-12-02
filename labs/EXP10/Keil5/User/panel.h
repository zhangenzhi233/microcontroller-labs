#ifndef PANEL_H
#define PANEL_H
#include <stdint.h>

void panel_init(void);
void panel_receive(uint8_t byte);
void panel_bad_line(void);
void panel_step(void);
unsigned panel_take_status(char *reply);
extern volatile uint8_t panel_status_pending;
#endif
