#ifndef LAB_NEC_H
#define LAB_NEC_H
#include <stdint.h>
typedef struct {
    uint32_t last_edge,last_ok,bits;
    uint8_t phase,count,last_address,last_command,have;
} NecDecoder;
typedef struct {uint8_t address,command,repeat;} NecEvent;
void nec_init(NecDecoder *d);
int nec_edge(NecDecoder *d,uint32_t us,int level,NecEvent *out);
#endif
