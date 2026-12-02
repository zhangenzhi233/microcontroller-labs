#include "board.h"
#include "temp.h"
#include "ds18b20.h"
#include "lcd.h"
static Control ctl={18,28,0,0,WAITING};
static uint8_t sample[9];
static void add(char *s,const char *t) { while(*s) ++s; while((*s++=*t++)!=0) {} }
static void num(char *s,int n) {
    char text[13]; format_temp(text,(int16_t)(16*n));
    for(unsigned i=0;text[i];i++) if(text[i]=='.') {text[i]=0;break;}
    add(s,text);
}
static void display(void) {
    int valid=ctl.state==LOW||ctl.state==HIGH||ctl.state==NORMAL;
    char a[26]="",b[20]="",v[15];
    active_low(GPIO_Pin_6,ctl.state==LOW);
    if(ctl.state!=NORMAL && ctl.state!=WAITING) GPIOA->BSRR=GPIO_Pin_8;
    else GPIOA->BRR=GPIO_Pin_8;
    add(a,"T:");
    if(valid) { format_temp(v,ctl.raw);add(a,v);add(a,"C"); }
    else add(a,status_name(ctl.state));
    add(b,ctl.selected?"L:":"L>");num(b,ctl.low);
    add(b,ctl.selected?" H>":" H:");num(b,ctl.high);
    lcd_line(0,a);lcd_line(1,b);
    send_text(a);send_text("  ");send_text(b);send_text("  ");
    send_text(status_name(ctl.state));send_text("\r\n");
    if(ctl.state==CRC_FAULT || ctl.state==DATA_FAULT) {
        static const char hex[]="0123456789ABCDEF";char dump[28];
        for(unsigned i=0;i<9;i++) {dump[3*i]=hex[sample[i]>>4];dump[3*i+1]=hex[sample[i]&15];dump[3*i+2]=' ';}
        dump[27]=0;send_text(dump);send_text("\r\n");
    }
}
static void keys(void) {
    static unsigned prev=7,stable=7;static uint32_t when;
    uint32_t idr=GPIOB->IDR;
    unsigned pins=(idr&3U)|((idr>>8)&4U);
    if(pins!=prev) {prev=pins;when=ms;}
    if(ms-when>=25U && pins!=stable) {
        unsigned pressed=stable&~pins;stable=pins;
        for(unsigned k=0;k<3;k++) if(pressed&(1U<<k)) limits_key(&ctl,k);
        if(pressed) display();
    }
}
int main(void) {
    base_init();serial_init(USART1,9600);ow_init();
    active_low(GPIO_Pin_6,0);GPIOA->BRR=GPIO_Pin_8;
    pin(GPIOA,GPIO_Pin_6|GPIO_Pin_8,GPIO_Mode_Out_PP);
    pin(GPIOB,GPIO_Pin_0|GPIO_Pin_1|GPIO_Pin_10,GPIO_Mode_IPU);
    lcd_init(); display();
    uint32_t next=ms,began=0;int converting=0;
    for(;;) {
        heart_step(); keys();
        if(converting && ms-began>=380U) {
            if(!read_sample(sample)) ctl.state=NO_SENSOR;
            else (void)accept_scratch(&ctl,sample);
            display(); converting=0;
        }
        if(!converting && (int32_t)(ms-next)>=0) {
            next=ms+500U;
            if(start_sample()) {converting=1;began=ms;}
            else {ctl.state=NO_SENSOR;display();}
        }
    }
}
