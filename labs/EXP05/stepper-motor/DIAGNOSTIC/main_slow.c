#include <REG52.H>

/* Diagnostic for the same AT89C52 / 12 MHz / L293D wiring.
 * Each two-phase full-step state lasts about 2 s.
 * P1.0/P1.1 -> IN1/IN2; P1.2/P1.3 -> IN3/IN4.
 * Measure coil A across OUT1 (+ lead) and OUT2 (- lead).
 * Measure coil B across OUT3 (+ lead) and OUT4 (- lead).
 * Expected voltage signs: ++, -+, --, +-, repeated.
 * The magnitude is below VS due to driver voltage drops.
 */
unsigned char code phases[4] = {0x05, 0x06, 0x0A, 0x09};

void Delay50ms(void)
{
    TR0 = 0;
    TF0 = 0;
    TH0 = 0x3C;
    TL0 = 0xB0;
    TR0 = 1;
    while (TF0 == 0) {}
    TR0 = 0;
    TF0 = 0;
}

void main(void)
{
    unsigned char phase;
    unsigned char count;
    P1 = 0xF0;
    EA = 0;
    TR0 = 0;
    TMOD = (TMOD & 0xF0) | 0x01;
    while (1)
    {
        for (phase = 0; phase < 4; phase++)
        {
            P1 = 0xF0 | phases[phase];
            for (count = 0; count < 40; count++) Delay50ms();
        }
    }
}
