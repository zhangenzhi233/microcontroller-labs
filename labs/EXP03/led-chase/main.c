#include <REG52.H>
#include <INTRINS.H>

/* 软件延时，用于控制流水灯速度 */
void delay(void)
{
    unsigned int i, j;

    for (i = 0; i < 500; i++)
    {
        for (j = 0; j < 123; j++)
        {
            _nop_();
        }
    }
}

void main(void)
{
    unsigned char led = 0xFE;

    P2 = 0xFF;

    while (1)
    {
        P2 = led;
        delay();
        led = _crol_(led, 1);
    }
}