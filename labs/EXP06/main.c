/* Experiment 6: LCD1602 on the Prechin dual-core A6 board.
 * Target: STC89C5x, 12T mode, about 11.0592 or 12 MHz.
 * Data: P0; RS: P2.6; RW: P2.5; E: P2.7.
 * LCD_USE_4BIT = 1 is ONLY for the matching A6 adapter
 * whose LCD D4-D7 connect to P0.4-P0.7. Not an I2C module.
 */
#include <reg52.h>
#include <intrins.h>

#ifndef LCD_USE_4BIT
#define LCD_USE_4BIT 0
#endif

sbit LCD_RS = P2^6;
sbit LCD_RW = P2^5;
sbit LCD_E  = P2^7;

unsigned char code line1[] = "LCD Demo 06!";
unsigned char code line2[] = "0123456789";

/* Conservative software waits, not a precision millisecond clock.
 * volatile keeps the compiler from deleting the waiting loop.
 */
static void LCD_Delay(unsigned int ticks)
{
    volatile unsigned char i;
    while (ticks != 0)
    {
        ticks--;
        for (i = 200; i != 0; i--)
        {
            _nop_();
        }
    }
}

/* Put data on P0 and generate a high-to-low E pulse.
 * In 4-bit mode, only the upper four P0 pins are used.
 */
static void LCD_WriteBus(unsigned char value)
{
    LCD_E = 0;
    P0 = value;
    LCD_Delay(1);
    LCD_E = 1;
    LCD_Delay(1);
    LCD_E = 0;
    LCD_Delay(1);
}

static void LCD_WriteByte(unsigned char value, unsigned char is_data)
{
    LCD_RS = is_data;
    LCD_RW = 0;
#if LCD_USE_4BIT
    LCD_WriteBus(value & 0xF0);
    LCD_WriteBus((unsigned char)(value << 4));
#else
    LCD_WriteBus(value);
#endif
    LCD_Delay(2);
}

static void LCD_Command(unsigned char command)
{
    LCD_WriteByte(command, 0);
}

static void LCD_Init(void)
{
    LCD_E = 0;
    LCD_RS = 0;
    LCD_RW = 0;
    LCD_Delay(40);

    /* Recover a known bus mode after power-on or MCU reset. */
    LCD_WriteBus(0x30);
    LCD_Delay(5);
    LCD_WriteBus(0x30);
    LCD_Delay(5);
    LCD_WriteBus(0x30);
    LCD_Delay(5);
#if LCD_USE_4BIT
    LCD_WriteBus(0x20);
    LCD_Command(0x28);  /* 4-bit bus, two lines. */
#else
    LCD_Command(0x38);  /* 8-bit bus, two lines. */
#endif
    LCD_Command(0x08);  /* Display off during setup. */
    LCD_Command(0x01);  /* Clear display. */
    LCD_Delay(5);
    LCD_Command(0x06);  /* Cursor advances after each character. */
    LCD_Command(0x0C);  /* Display on, cursor off. */
}

/* row = 0: first line; row = 1: second line. */
static void LCD_ShowLine(unsigned char row, unsigned char code *text)
{
    unsigned char column;
    LCD_Command(row == 0 ? 0x80 : 0xC0);
    for (column = 0; column < 16 && text[column] != '\0'; column++)
    {
        LCD_WriteByte(text[column], 1);
    }
}

void main(void)
{
    LCD_Init();
    LCD_ShowLine(0, line1);
    LCD_ShowLine(1, line2);
    while (1)
    {
        /* The LCD retains its displayed characters. */
    }
}
