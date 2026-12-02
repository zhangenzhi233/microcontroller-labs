#include "board.h"
#if LAB_PORT == 3
#define PORT USART3
#define BAUD 115200U
#define IRQ USART3_IRQn
#define ISR USART3_IRQHandler
#else
#define PORT USART1
#define BAUD 9600U
#define IRQ USART1_IRQn
#define ISR USART1_IRQHandler
#endif
/* RX producer / TX consumer run in one ISR. Capacity = 127 bytes. */
static uint8_t fifo[128], head, tail;
volatile uint32_t rx_errors, rx_dropped, tx_count;
void ISR(void) {
    uint32_t sr=PORT->SR;
    if(sr & (USART_SR_RXNE|USART_SR_ORE|USART_SR_FE|USART_SR_NE|USART_SR_PE)) {
        uint8_t b=(uint8_t)PORT->DR; /* SR then DR also clears errors. */
        if(sr & (USART_SR_ORE|USART_SR_FE|USART_SR_NE|USART_SR_PE)) {
            ++rx_errors; return; /* Queued TX is serviced by its own interrupt. */
        } else {
            uint8_t n=(uint8_t)((head+1U)&127U);
            if(n==tail) ++rx_dropped;
            else { fifo[head]=b; head=n; PORT->CR1|=USART_CR1_TXEIE; }
        }
    }
    if((sr & USART_SR_TXE) && (PORT->CR1 & USART_CR1_TXEIE)) {
        if(tail!=head) {
            PORT->DR=fifo[tail]; tail=(uint8_t)((tail+1U)&127U); ++tx_count;
        }
        if(tail==head) PORT->CR1&=~USART_CR1_TXEIE;
    }
}
int main(void) {
    base_init(); serial_init(PORT,BAUD);
    USART_ITConfig(PORT,USART_IT_RXNE,ENABLE); NVIC_EnableIRQ(IRQ);
    for(;;) { heart_step(); }
}
