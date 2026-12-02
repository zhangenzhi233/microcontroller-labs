#include "board.h"
#include "panel.h"

#define RING_MASK 127U
#define RECEIVE_ERRORS (USART_SR_ORE | USART_SR_NE | USART_SR_FE | USART_SR_PE)
typedef struct {
    uint8_t data[RING_MASK + 1U];
    volatile uint8_t head, tail;
} EchoRing;

static EchoRing console, homework;
static volatile uint32_t last_console_rx;
volatile uint32_t rx_errors, rx_dropped, tx_count;

static int enqueue(EchoRing *ring, uint8_t byte) {
    uint8_t next = (uint8_t)((ring->head + 1U) & RING_MASK);
    if (next == ring->tail) return 0;
    ring->data[ring->head] = byte;
    ring->head = next;
    return 1;
}

static void service_uart(USART_TypeDef *uart, EchoRing *ring, int front_panel) {
    uint32_t status = uart->SR;
    if (status & (USART_SR_RXNE | RECEIVE_ERRORS)) {
        uint8_t byte = (uint8_t)uart->DR;
        if (front_panel) last_console_rx = ms;
        if (status & RECEIVE_ERRORS) {
            ++rx_errors;
            if (front_panel) panel_bad_line();
            return;
        }
        if (enqueue(ring, byte)) {
            uart->CR1 |= USART_CR1_TXEIE;
            if (front_panel) panel_receive(byte);
        } else {
            ++rx_dropped;
            if (front_panel) panel_bad_line();
        }
    }
    if ((status & USART_SR_TXE) && (uart->CR1 & USART_CR1_TXEIE)) {
        if (ring->tail != ring->head) {
            uart->DR = ring->data[ring->tail];
            ring->tail = (uint8_t)((ring->tail + 1U) & RING_MASK);
            ++tx_count;
        }
        if (ring->tail == ring->head) uart->CR1 &= ~USART_CR1_TXEIE;
    }
}

void USART1_IRQHandler(void) { service_uart(USART1, &console, 1); }
void USART3_IRQHandler(void) { service_uart(USART3, &homework, 0); }

static void report_status(void) {
    char reply[40];
    unsigned length, i;
    if (!panel_status_pending) return;
    __disable_irq();
    /* Wait for the completed command, including a possible CRLF, to echo first. */
    if (console.head == console.tail && (uint32_t)(ms - last_console_rx) >= 5U) {
        length = panel_take_status(reply);
        for (i = 0; i < length; ++i) enqueue(&console, (uint8_t)reply[i]);
        USART1->CR1 |= USART_CR1_TXEIE;
    }
    __enable_irq();
}

int main(void) {
    base_init();
    panel_init();
    serial_init(USART1, 9600U);
    serial_init(USART3, 115200U);
    USART_ITConfig(USART1, USART_IT_RXNE, ENABLE);
    USART_ITConfig(USART3, USART_IT_RXNE, ENABLE);
    NVIC_EnableIRQ(USART1_IRQn);
    NVIC_EnableIRQ(USART3_IRQn);
    for (;;) {
        heart_step();
        panel_step();
        report_status();
    }
}
