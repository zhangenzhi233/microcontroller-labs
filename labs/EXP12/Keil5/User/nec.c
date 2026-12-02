#include "nec.h"
enum { IDLE,L_MARK,L_SPACE,B_MARK,B_SPACE,TRAIL,REP_MARK };
static int within(uint32_t dt,unsigned lo,unsigned hi) { return dt>=lo && dt<=hi; }
void nec_init(NecDecoder *d) { *d=(NecDecoder){0}; }
int nec_edge(NecDecoder *d,uint32_t t,int high,NecEvent *event) {
    uint32_t delta=t-d->last_edge; d->last_edge=t;
    if(d->have && t-d->last_ok>150000U) d->have=0;
    switch(d->phase) {
    case L_MARK:
        if(high && within(delta,8000,10000)) { d->phase=L_SPACE;return 0; }
        break;
    case L_SPACE:
        if(!high && within(delta,3800,5200)) {
            d->have=0; d->bits=0; d->count=0; d->phase=B_MARK; return 0;
        }
        if(!high && within(delta,1800,2800)) {d->phase=REP_MARK;return 0;}
        break;
    case B_MARK:
        if(high && within(delta,350,800)) { d->phase=B_SPACE;return 0; }
        break;
    case B_SPACE:
        if(!high && (within(delta,330,850)||within(delta,1250,2050))) {
            if(delta>1000U) d->bits|=(uint32_t)1U<<d->count;
            ++d->count;d->phase=d->count==32?TRAIL:B_MARK;return 0;
        }
        break;
    case TRAIL:
        if(high && within(delta,350,800)) {
            uint8_t a=(uint8_t)d->bits,ai=(uint8_t)(d->bits>>8);
            uint8_t c=(uint8_t)(d->bits>>16),ci=(uint8_t)(d->bits>>24);
            d->phase=IDLE;
            if((a^ai)!=0xff || (c^ci)!=0xff) return 0;
            d->have=1;d->last_address=a;d->last_command=c;d->last_ok=t;
            *event=(NecEvent){a,c,0};return 1;
        }
        break;
    case REP_MARK:
        d->phase=IDLE;
        if(high && within(delta,350,800) && d->have && t-d->last_ok<=150000U) {
            d->last_ok=t;*event=(NecEvent){d->last_address,d->last_command,1};return 1;
        }
        break;
    default:break;
    }
    /* A falling edge also starts the next candidate after a partial frame. */
    /* level is sampled as a single bit: low arms L_MARK, high returns IDLE. */
    d->phase=(uint8_t)(1U-((unsigned)high&1U));return 0;
}
