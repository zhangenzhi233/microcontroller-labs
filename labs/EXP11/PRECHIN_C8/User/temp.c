#include "temp.h"
static uint8_t crc8(const uint8_t *b,unsigned n) {
    uint8_t crc=0;
    while(n--) {
        uint8_t v=*b++;
        for(unsigned i=0;i<8;i++) {
            unsigned mix=(crc^v)&1U;
            crc>>=1; if(mix) crc^=0x8cU; v>>=1;
        }
    }
    return crc;
}
const char *status_name(TempState s) {
    static const char *const names[]={"WAIT","OK","LOW","HIGH","NO SENSOR","CRC ERROR","DATA ERROR"};
    return names[s];
}
void classify(Control *c) {
    c->state=c->raw<c->low*16?LOW:(c->raw>c->high*16?HIGH:NORMAL);
}
int accept_scratch(Control *c,const uint8_t s[9]) {
    if(crc8(s,8)!=s[8]) { c->state=CRC_FAULT;return 0; }
    int16_t v=(int16_t)((uint16_t)s[1]<<8 | s[0]);
    if(s[4]!=0x5f || (v&1)!=0 || v < -55*16 || v > 125*16) {
        c->state=DATA_FAULT;return 0;
    }
    c->raw=v;classify(c);return 1;
}
void limits_key(Control *c,unsigned key) {
    if(key==0) c->selected^=1;
    else {
        int d=key==1?-1:1;
        if(c->selected && c->high+d>c->low && c->high+d<=125) c->high+=d;
        if(!c->selected && c->low+d<c->high && c->low+d>=-55) c->low+=d;
    }
    if(c->state==NORMAL||c->state==LOW||c->state==HIGH) classify(c);
}
void format_temp(char *s,int16_t raw) {
    int mag=raw;
    if(mag<0) {*s++='-';mag=-mag;}
    int whole=mag/16, frac=(mag%16)*625;
    if(whole>=100) *s++=(char)('0'+whole/100);
    if(whole>=10) *s++=(char)('0'+whole/10%10);
    *s++=(char)('0'+whole%10); *s++='.';
    *s++=(char)('0'+frac/1000); *s++=(char)('0'+frac/100%10);
    *s++=(char)('0'+frac/10%10); *s++=(char)('0'+frac%10);*s=0;
}
