#include "board.h"
#include "ds18b20.h"
/* Single external sensor: PB5 <-> DQ, 4.7 k to 3.3 V. TIM2 ticks at 1 MHz. */
#define DQ GPIO_Pin_5
/* Only ever drive zero. Releasing the pin explicitly switches its output
   buffer off, so the external pull-up (or the slave) owns the bus. */
static inline void low(void) {
    GPIOB->BRR=DQ;GPIOB->CRL=(GPIOB->CRL&~0xf00000U)|0x600000U;
}
static inline void release(void) {
    GPIOB->CRL=(GPIOB->CRL&~0xf00000U)|0x400000U;
    GPIOB->BSRR=DQ;GPIOB->CRL=(GPIOB->CRL&~0xf00000U)|0x800000U;
}
static inline void wait_from(uint16_t t,unsigned us) {
    while ((uint16_t)((uint16_t)TIM2->CNT-t)<us) {}
}
void ow_init(void) {
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2,ENABLE);
    TIM2->PSC=7;TIM2->ARR=65535;TIM2->EGR=TIM_EGR_UG;TIM2->CR1=TIM_CR1_CEN;
    release();
}
static int reset_bus(void) {
    if(!(GPIOB->IDR&DQ)) return 0;
    low();wait_from((uint16_t)TIM2->CNT,500);
    uint32_t mask=__get_PRIMASK();__disable_irq();
    release();uint16_t start=(uint16_t)TIM2->CNT;
    wait_from(start,68);unsigned signal=GPIOB->IDR&DQ;
    __set_PRIMASK(mask);wait_from(start,480);
    if(signal!=0 || !(GPIOB->IDR&DQ)) return 0;
    return 1;
}
static unsigned bit_slot(unsigned one) {
    uint32_t mask=__get_PRIMASK();__disable_irq();
    low();uint16_t t=(uint16_t)TIM2->CNT;
    if(one) {
        wait_from(t,3);release();
        wait_from(t,12);one=(GPIOB->IDR>>5)&1U;
        __set_PRIMASK(mask);wait_from(t,70);
    } else {
        wait_from(t,62);release();
        __set_PRIMASK(mask);wait_from(t,72);
    }
    return one;
}
static void write_b(uint8_t x) {
    for(unsigned i=0;i<8;i++) {bit_slot(x&1U);x>>=1;}
}
static uint8_t read_b(void) {
    uint8_t x=0;
    for(unsigned i=0;i<8;i++) x|=(uint8_t)(bit_slot(1)<<i);
    return x;
}
int start_sample(void) {
    if(!reset_bus()) return 0;
    write_b(0xcc);write_b(0x4e);write_b(75);write_b(70);write_b(0x5f);
    if(!reset_bus()) return 0;
    write_b(0xcc);write_b(0x44);return 1;
}
int read_sample(uint8_t data[9]) {
    if(!reset_bus()) return 0;
    write_b(0xcc);write_b(0xbe);
    for(unsigned i=0;i<9;i++) data[i]=read_b();
    return 1;
}
