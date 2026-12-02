#include "board.h"
#include "lcd.h"
/* 3.3 V HD44780-compatible module, RW tied to GND. */
#define RS GPIO_Pin_8
#define EN GPIO_Pin_9
static void delay_us(unsigned us) {
    uint16_t start=(uint16_t)TIM2->CNT;
    while ((uint16_t)((uint16_t)TIM2->CNT-start)<us) {}
}
static void nibble(unsigned n) {
    GPIOB->BSRR=((~n&15U)<<28)|((n&15U)<<12);
    GPIOB->BSRR=EN; delay_us(2); GPIOB->BRR=EN; delay_us(2);
}
static void write_lcd(unsigned data,unsigned b) {
    if(data) GPIOB->BSRR=RS; else GPIOB->BRR=RS;
    nibble(b>>4);nibble(b);delay_us(55);
}
void lcd_init(void) {
    RCC_APB1PeriphClockCmd(RCC_APB1Periph_TIM2,ENABLE);
    TIM2->PSC=7; TIM2->ARR=65535; TIM2->EGR=TIM_EGR_UG; TIM2->CR1=TIM_CR1_CEN;
    GPIOB->BRR=RS|EN|0xf000U;pin(GPIOB,RS|EN|0xf000U,GPIO_Mode_Out_PP);
    delay_us(42000);nibble(3);delay_us(5000);nibble(3);delay_us(150);
    nibble(3);delay_us(150);nibble(2);delay_us(150);
    write_lcd(0,0x28);write_lcd(0,0x0c);write_lcd(0,0x06);
    write_lcd(0,0x01);delay_us(2000);
}
void lcd_line(unsigned row,const char *s) {
    write_lcd(0,row?0xc0:0x80);
    for(unsigned i=0;i<16;i++) write_lcd(1,*s?(uint8_t)*s++:' ');
}
