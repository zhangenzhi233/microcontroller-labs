#include <REG52.H>

/* Experiment 5, part 2: forward / reverse / stop, AT89C52 12 MHz / 12T.
 * P1.0..P1.3 -> ULN2003A IN1..IN4; each input pulled up by 2.2k.
 * OUT1 -> A1, OUT2 -> A2, OUT3 -> B2, OUT4 -> B1 (Proteus MOTOR-STEPPER).
 * AC and BC -> +5V; ULN2003A pin 8 -> GND, pin 9 -> +5V.
 * K1 forward: P3.2 (pin 12) to GND.
 * K2 reverse: P3.3 (pin 13) to GND.
 * K3 stop:    P3.4 (pin 14) to GND.
 * Pull each key input up to +5 V through 10 kohm.
 * Startup: stopped, coils off. Stop after running: hold the last phase.
 * A held key generates one event; Stop takes priority while held.
 */
#define STOPPED 0
#define FORWARD 1
#define REVERSE 2
#define DEBOUNCE_MS 20
#define STEP_MS 20

unsigned char code phase_table[4] = {0x03, 0x06, 0x0C, 0x09};
unsigned char key_count[3];
unsigned char key_down;

void Delay1ms(void)
{
    TR0 = 0;
    TF0 = 0;
    TH0 = 0xFC;
    TL0 = 0x18;
    TR0 = 1;
    while (TF0 == 0) {}
    TR0 = 0;
    TF0 = 0;
}

/* Integrating debounce: each key must reach 20 low samples before an event,
 * and return to zero after release before it can generate another event.
 */
unsigned char ReadKeyEvents(void)
{
    unsigned char sample;
    unsigned char mask;
    unsigned char index;
    unsigned char events;

    sample = (P3 >> 2) & 0x07;
    mask = 1;
    events = 0;
    for (index = 0; index < 3; index++)
    {
        if ((sample & mask) == 0)
        {
            if (key_count[index] < DEBOUNCE_MS) key_count[index]++;
            if (key_count[index] == DEBOUNCE_MS && (key_down & mask) == 0)
            {
                key_down |= mask;
                events |= mask;
            }
        }
        else
        {
            if (key_count[index] > 0) key_count[index]--;
            if (key_count[index] == 0) key_down &= ~mask;
        }
        mask <<= 1;
    }
    return events;
}

void main(void)
{
    unsigned char mode;
    unsigned char previous_mode;
    unsigned char phase;
    unsigned char elapsed;
    unsigned char events;
    unsigned char energized;
    unsigned char index;

    P1 = 0xF0;
    P3 |= 0x1C;
    EA = 0;
    TR0 = 0;
    TMOD = (TMOD & 0xF0) | 0x01;
    for (index = 0; index < 3; index++) key_count[index] = 0;
    key_down = 0;
    mode = STOPPED;
    phase = 0;
    elapsed = 0;
    energized = 0;

    while (1)
    {
        Delay1ms();
        events = ReadKeyEvents();
        previous_mode = mode;
        if ((key_down & 0x04) != 0 || (events & 0x03) == 0x03)
            mode = STOPPED;
        else if ((events & 0x01) != 0)
            mode = FORWARD;
        else if ((events & 0x02) != 0)
            mode = REVERSE;

        if (mode != previous_mode) elapsed = 0;
        if (mode == STOPPED)
        {
            elapsed = 0;        /* Keep the last output: holding stop. */
        }
        else if (energized == 0)
        {
            P1 = 0xF0 | phase_table[phase];
            energized = 1;
            elapsed = 0;
        }
        else
        {
            elapsed++;
            if (elapsed >= STEP_MS)
            {
                elapsed = 0;
                if (mode == FORWARD) phase = (phase + 1) & 0x03;
                else phase = (phase + 3) & 0x03;
                P1 = 0xF0 | phase_table[phase];
            }
        }
    }
}
