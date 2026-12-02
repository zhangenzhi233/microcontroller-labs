#include "board.h"
#include "oled.h"
#include "font5x7.h"

#define SCL GPIO_Pin_6
#define SDA GPIO_Pin_7

static void settle(void) {
    /* Open-drain setup and hold at the board's 8 MHz system clock. */
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
    __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP(); __NOP();
}

static void data_line(int high) {
    if (high) GPIOB->BSRR = SDA;
    else GPIOB->BRR = SDA;
}

static int clock_high(void) {
    unsigned limit = 128U;
    GPIOB->BSRR = SCL;
    while (!(GPIOB->IDR & SCL) && --limit) { }
    settle();
    return limit != 0U;
}

static void clock_low(void) { GPIOB->BRR = SCL; settle(); }

static int start(void) {
    data_line(1);
    if (!clock_high() || !(GPIOB->IDR & SDA)) return 0;
    data_line(0); settle(); clock_low();
    return 1;
}

static void stop(void) {
    data_line(0); settle(); clock_high(); data_line(1); settle();
}

static int write_byte(uint8_t byte) {
    unsigned bit;
    int ack;
    for (bit = 0; bit < 8U; ++bit) {
        data_line((byte & 0x80U) != 0);
        settle();
        if (!clock_high()) { clock_low(); return 0; }
        clock_low(); byte <<= 1;
    }
    data_line(1); settle();
    ack = clock_high() && !(GPIOB->IDR & SDA);
    clock_low();
    return ack;
}

static int transfer(uint8_t address, uint8_t control, const uint8_t *buf, unsigned size) {
    unsigned i;
    int ok;
    if (!start()) return 0;
    ok = write_byte((uint8_t)(address << 1)) && write_byte(control);
    for (i = 0; ok && i < size; ++i) ok = write_byte(buf[i]);
    stop();
    return ok;
}

uint8_t oled_start(void) {
    static const uint8_t init[] = {
        0xae, 0xd5, 0x80, 0xa8, 0x3f, 0xd3, 0x00, 0x40, 0x8d, 0x14,
        0x20, 0x02, 0xa1, 0xc8, 0xda, 0x12, 0x81, 0x7f, 0xd9, 0xf1,
        0xdb, 0x40, 0xa4, 0xa6, 0x2e, 0xaf
    };
    uint8_t address;
    GPIOB->BSRR = SCL | SDA;
    pin(GPIOB, SCL | SDA, GPIO_Mode_Out_OD);
    for (address = 0x3c; address <= 0x3d; ++address) {
        if (transfer(address, 0x00, init, sizeof(init))) return address;
    }
    return 0;
}

int oled_write_row(uint8_t address, unsigned row, const char text[TEXT_COLS]) {
    uint8_t pixels[128], set_page[3] = { 0, 0x00, 0x10 };
    unsigned half, cell, col, bit;
    /* Each character cell is 8x16. A source pixel occupies two vertical pixels. */
    for (half = 0; half < 2U; ++half) {
        set_page[0] = (uint8_t)(0xb0U + row * 2U + half);
        if (!transfer(address, 0x00, set_page, sizeof(set_page))) return 0;
        for (cell = 0; cell < TEXT_COLS; ++cell) {
            const uint8_t *glyph = font5x7[(unsigned char)text[cell] - ' '];
            uint8_t *dst = &pixels[cell * 8U];
            dst[0] = dst[6] = dst[7] = 0;
            for (col = 0; col < 5U; ++col) {
                unsigned nibble = (glyph[col] >> (half * 4U)) & 15U;
                uint8_t dots = 0;
                for (bit = 0; bit < 4U; ++bit)
                    if (nibble & (1U << bit)) dots |= (uint8_t)(3U << (bit * 2U));
                dst[col + 1U] = dots;
            }
        }
        if (!transfer(address, 0x40, pixels, sizeof(pixels))) return 0;
    }
    return 1;
}
