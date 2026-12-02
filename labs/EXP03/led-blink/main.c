#include <REG52.H>
#include <INTRINS.H>

sbit LED = P2^0;

void delay_ms(unsigned int ms)
{
    unsigned int i;

    while (ms--)
    {
        for (i = 0; i < 123; i++)
        {
            _nop_();
        }
    }
}

void main(void)
{
    LED = 1;

    while (1)
    {
        LED = 0;
        delay_ms(500);

        LED = 1;
        delay_ms(500);
    }
}
