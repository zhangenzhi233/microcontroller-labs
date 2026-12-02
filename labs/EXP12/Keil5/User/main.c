#include "board.h"
#include "nec.h"
#ifdef LAB_FAN
#include "Fan/fan.h"
#endif
static volatile uint32_t upper;
static NecDecoder decoder;
static volatile NecEvent fifo[8];
static volatile unsigned next_in,next_out;
volatile uint32_t ir_overflow,ir_frames,ir_repeats;
#ifndef LAB_FAN
static unsigned outputs;
#endif
static void timer_init(void) {
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2,ENABLE);
    TIM2->PSC=7;TIM2->ARR=65535;TIM2->EGR=TIM_EGR_UG;TIM2->SR=0;
    TIM2->DIER=TIM_DIER_UIE;NVIC_SetPriority(TIM2_IRQn,1);NVIC_EnableIRQ(TIM2_IRQn);
    TIM2->CR1=TIM_CR1_CEN;
}
void TIM2_IRQHandler(void) {
    if(TIM2->SR&TIM_SR_UIF) {TIM2->SR=(uint16_t)~TIM_SR_UIF;upper+=65536U;}
}
static uint32_t micros(void) {
    uint32_t mask=__get_PRIMASK(); __disable_irq();
    uint32_t hi=upper,lo=TIM2->CNT;
    if(TIM2->SR&TIM_SR_UIF) {hi+=65536U;lo=TIM2->CNT;}
    __set_PRIMASK(mask);return hi+(uint16_t)lo;
}
void IR_EXTI_HANDLER(void) {
    if(EXTI_GetITStatus(IR_EXTI_LINE)!=RESET) {
        EXTI_ClearITPendingBit(IR_EXTI_LINE);
        uint32_t now=micros();int high=(IR_INPUT_PORT->IDR&IR_IN)!=0;
        NecEvent e;
        if(nec_edge(&decoder,now,high,&e)) {
            unsigned ni=(next_in+1U)&7U;
            if(ni!=next_out) { fifo[next_in]=e;next_in=ni; }
            else ++ir_overflow;
        }
    }
}
static void hex_byte(uint8_t x) {
    static const char digits[]="0123456789ABCDEF";
    char b[]={digits[x>>4],digits[x&15],0};send_text(b);
}
static void consume(NecEvent e) {
    if(e.repeat) ++ir_repeats; else ++ir_frames;
#ifndef LAB_FAN
    if(!e.repeat && e.address==IR_ADDRESS) {
        if(e.command==IR_COMMAND_D2) outputs^=1U;
        if(e.command==IR_COMMAND_D3) outputs^=2U;
        if(e.command==IR_COMMAND_BUZZER) outputs^=4U;
    }
    active_low(L1,outputs&1U);active_low(L2,outputs&2U);
#if defined(PRECHIN_C8)
    prechin_set_buzzer((outputs & 4U) != 0U);
#else
    if(outputs&4U) GPIOA->BSRR=BZ;else GPIOA->BRR=BZ;
#endif
#endif
    send_text(e.repeat?"REP ":"KEY ");hex_byte(e.address);send_text(" ");
    hex_byte((uint8_t)~e.address);send_text(" ");hex_byte(e.command);
    send_text(" ");hex_byte((uint8_t)~e.command);
#ifdef LAB_FAN
    send_text("\r\n");
    if (!e.repeat && e.address == IR_ADDRESS) fan_command(e.command);
#else
    send_text(" OUT=");hex_byte((uint8_t)outputs);send_text("\r\n");
#endif
}
#if LAB_SIM
/* Proteus stimulus: jumper PB9 to PB0. Board target omits the transmitter. */
static void pulse(int high,unsigned us) {
    if(high) GPIOB->BSRR=GPIO_Pin_9; else GPIOB->BRR=GPIO_Pin_9;
    uint32_t start=micros(); while(micros()-start<us) {}
}
static void replay(uint8_t cmd) {
    uint8_t b[]={0,0xff,cmd,(uint8_t)~cmd};
    pulse(0,9000);pulse(1,4500);
    for(unsigned i=0;i<32;i++) {
        pulse(0,560);pulse(1,(b[i/8]>>(i%8))&1?1690:560);
    }
    pulse(0,560);pulse(1,40000);pulse(0,9000);pulse(1,2250);
    pulse(0,560);GPIOB->BSRR=GPIO_Pin_9;
}
#endif
int main(void) {
    base_init();
#ifdef LAB_FAN
    serial_init(USART1,115200);
#else
    serial_init(USART1,9600);
#endif
    timer_init();
#if defined(PRECHIN_C8)
    prechin_outputs_init();
#else
    GPIOA->BSRR=L1|L2; GPIOA->BRR=BZ;pin(GPIOA,L1|L2|BZ,GPIO_Mode_Out_PP);
#endif
#if LAB_SIM
    GPIOB->BSRR=GPIO_Pin_9;pin(GPIOB,GPIO_Pin_9,GPIO_Mode_Out_OD);
    uint32_t prev=ms-750U;unsigned step=0;
#endif
    nec_init(&decoder);pin(IR_INPUT_PORT, IR_IN, GPIO_Mode_IPU);
    GPIO_EXTILineConfig(IR_PORT_SOURCE, IR_PIN_SOURCE);
    EXTI_InitTypeDef cfg={IR_EXTI_LINE,EXTI_Mode_Interrupt,EXTI_Trigger_Rising_Falling,ENABLE};
    EXTI_ClearITPendingBit(IR_EXTI_LINE);EXTI_Init(&cfg);
    NVIC_SetPriority(IR_EXTI_IRQ,4);NVIC_EnableIRQ(IR_EXTI_IRQ);
#ifdef LAB_FAN
    fan_init();
#else
    send_text("NEC READY\r\n");
#endif
    for(;;) {
        heart_step();
        while(next_out!=next_in) {
            NecEvent e=fifo[next_out];next_out=(next_out+1U)&7U;consume(e);
        }
#ifdef LAB_FAN
        fan_poll();
#endif
#if LAB_SIM
        if(ms-prev>=1250U) {
            prev=ms;replay((uint8_t)(0x45U+step));step=(step+1U)%3U;
        }
#endif
    }
}
