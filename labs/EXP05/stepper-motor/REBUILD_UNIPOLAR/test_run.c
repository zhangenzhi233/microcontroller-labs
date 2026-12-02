#include <REG52.H>
/* Wiring check only: automatic slow rotation. AT89C52, 12MHz / 12T.
 * P1.0..P1.3 -> ULN2003A IN1..IN4, 2.2k pullups to +5V.
 * OUT1 -> A1; OUT2 -> A2; OUT3 -> B2; OUT4 -> B1.
 * MOTOR-STEPPER AC and BC -> +5V; ULN pin 8 -> GND, pin 9 -> +5V.
 */
unsigned char code phase_table[4] = {0x03, 0x06, 0x0C, 0x09};
void Delay1ms(void)
{
    TR0=0; TF0=0; TH0=0xFC; TL0=0x18;
    TR0=1;
    while(TF0==0) {}
    TR0=0; TF0=0;
}
void main(void)
{
    unsigned char phase, count;
    EA=0; TR0=0; P1=0xF0;
    TMOD=(TMOD & 0xF0) | 0x01;
    phase=0;
    while(1)
    {
        P1=0xF0 | phase_table[phase];
        for(count=0; count<100; count++) Delay1ms();
        phase=(phase+1)&3;
    }
}
