#include <REG52.H>
#include <INTRINS.H>

sbit LED = P2^0;

void main(void)
{
    LED = 1;

    while (1)
    {
        LED = 0;

    }
}
