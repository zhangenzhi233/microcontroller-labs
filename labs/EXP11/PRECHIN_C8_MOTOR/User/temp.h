#ifndef TEMP_H
#define TEMP_H
#include <stdint.h>
typedef enum { WAITING, NORMAL, LOW, HIGH, NO_SENSOR, CRC_FAULT, DATA_FAULT } TempState;
typedef struct { int low, high, selected; int16_t raw; TempState state; } Control;
void limits_key(Control *c,unsigned key);
int accept_scratch(Control *c,const uint8_t s[9]);
void classify(Control *c);
void format_temp(char *s,int16_t raw);
const char *status_name(TempState s);
#endif
