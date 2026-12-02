#include <REG52.H>

/* AT89C52, classic 12T timing, 12 MHz clock.
 * P1.0 -> ULN2003A input 1 (pin 1).
 * ULN2003A output 1 (pin 16) -> motor negative terminal.
 * Motor positive and ULN2003A COM (pin 9) -> +5 V.
 * ULN2003A emitter/GND (pin 8) -> GND.
 * K1: P3.2 (pin 12) to GND, 10 kohm pull-up to +5 V.
 * Each stable press toggles the motor; release before retriggering.
 */
sbit MOTOR = P1^0;
sbit KEY = P3^2;

/* Timer 0 mode 1: 65536 - 50000 = 15536 = 0x3CB0.
 * At 12 MHz / 12, each timer tick is 1 us.
 */
void Delay50ms(void)
{
    TR0 = 0; TF0 = 0;
    TH0 = 0x3C; TL0 = 0xB0;
    TR0 = 1;
    while (TF0 == 0) {}
    TR0 = 0; TF0 = 0;
}

void main(void)
{
    MOTOR = 0; KEY = 1; EA = 0;
    TR0 = 0;
    TMOD = (TMOD & 0xF0) | 0x01;

    while (1)
    {
        if (KEY == 0)
        {
            Delay50ms();
            if (KEY == 0)
            {
                MOTOR = !MOTOR;
                /* Require a stable release so a long hold toggles once. */
                do {
                    while (KEY == 0) {}
                    Delay50ms();
                } while (KEY == 0);
            }
        }
    }
}
