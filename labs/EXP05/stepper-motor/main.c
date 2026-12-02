#include <REG52.H>

/* AT89C52, 12 MHz, classic 12T.
 * Proteus: MOTOR-BISTEPPER, Step Angle = 7.5 degrees, VNOM = 12 V.
 * P1.0 -> L293D 1A pin 2; P1.1 -> 2A pin 7.
 * P1.2 -> L293D 3A pin 10; P1.3 -> 4A pin 15.
 * Coil A across outputs 1Y/2Y (pins 3/6).
 * Coil B across outputs 3Y/4Y (pins 11/14).
 * Both EN pins 1/9 and VCC1 pin 16 -> +5 V.
 * VCC2 pin 8 -> +12 V; GND pins 4/5/12/13 -> common GND.
 * Two-phase full-step drive; the last phase remains energized at pauses.
 */
unsigned char code phase_table[4] = {0x05, 0x06, 0x0A, 0x09};

/* Timer 0: 65536 - 10000 = 55536 = 0xD8F0, about 10 ms. */
void Delay10ms(void)
{
    TR0 = 0;
    TF0 = 0;
    TH0 = 0xD8;
    TL0 = 0xF0;
    TR0 = 1;
    while (TF0 == 0) {}
    TR0 = 0;
    TF0 = 0;
}

void DelayTicks(unsigned char ticks)
{
    while (ticks != 0)
    {
        Delay10ms();
        ticks--;
    }
}

void main(void)
{
    unsigned char phase;
    unsigned char step;

    P1 = 0xF0;
    EA = 0;
    TR0 = 0;
    TMOD = (TMOD & 0xF0) | 0x01;

    phase = 0;
    P1 = 0xF0 | phase_table[phase];
    DelayTicks(20);              /* Allow initial rotor alignment, about 200 ms. */

    while (1)
    {
        for (step = 0; step < 48; step++)
        {
            phase = (phase + 1) & 0x03;
            P1 = 0xF0 | phase_table[phase];
            DelayTicks(2);       /* About 20 ms per full step. */
        }
        DelayTicks(100);         /* Hold the last phase for about 1 s. */

        for (step = 0; step < 48; step++)
        {
            phase = (phase + 3) & 0x03;
            P1 = 0xF0 | phase_table[phase];
            DelayTicks(2);
        }
        DelayTicks(100);
    }
}
