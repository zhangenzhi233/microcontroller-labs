#include <REG52.H>

/* Classic 12T 8051, 12 MHz crystal, 4800 baud, 8-N-1. */
void UART_Init(void)
{
    TR1 = 0;
    TMOD = (TMOD & 0x0F) | 0x20; /* Timer 1: 8-bit auto-reload. */
    PCON |= 0x80;                /* SMOD = 1, double baud rate. */
    TH1 = 0xF4;
    TL1 = 0xF4;
    SCON = 0x50;                 /* UART mode 1, receiver enabled. */
    ET1 = 0;                    /* T1 supplies baud rate; no T1 ISR. */
    ES = 1;                     /* Enable serial interrupt. */
    EA = 1;                     /* Enable global interrupts. */
    TR1 = 1;
}

void UART_ISR(void) interrupt 4
{
    unsigned char received;

    if (TI)
    {
        TI = 0;                 /* TX and RX share interrupt 4. */
    }
    if (RI)
    {
        received = SBUF;        /* Read the received byte. */
        RI = 0;
        SBUF = received;        /* Echo it; return without waiting. */
    }
}

void main(void)
{
    UART_Init();
    while (1)
    {
        /* Receiving and echoing are handled by UART_ISR. */
    }
}
