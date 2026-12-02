#include "board.h"
#include "panel.h"
#include "oled.h"
#include <string.h>

#define MOTOR GPIO_Pin_8
#define ALL_ROWS ((1U << TEXT_ROWS) - 1U)
#define MOTOR_PULSE_MS 1500U

static char screen[TEXT_ROWS][TEXT_COLS], line[11];
static unsigned row, col, line_len;
static uint8_t previous_cr, invalid_line, welcome;
static volatile uint8_t dirty, timed_run;
volatile uint8_t panel_status_pending;
static volatile uint32_t pulse_started;
static uint8_t oled_address;
static uint32_t last_probe;

static void blank_screen(void) {
    memset(screen, ' ', sizeof(screen));
    row = col = 0;
    dirty = ALL_ROWS;
}

static void next_row(void) {
    if (row + 1U < TEXT_ROWS) {
        ++row;
    } else {
        memmove(screen[0], screen[1], (TEXT_ROWS - 1U) * TEXT_COLS);
        memset(screen[TEXT_ROWS - 1U], ' ', TEXT_COLS);
        dirty = ALL_ROWS;
    }
    col = 0;
}

static void set_motor(int on) {
    timed_run = 0;
    if (on) GPIOB->BSRR = MOTOR;
    else GPIOB->BRR = MOTOR;
}

void panel_init(void) {
    GPIOB->BRR = MOTOR;
    pin(GPIOB, MOTOR, GPIO_Mode_Out_PP);
    blank_screen();
    memcpy(screen[0], "EXP10 READY", 11);
    welcome = 1;
    /* Give the OLED its power-on interval before its first command. */
    last_probe = ms - 400U;
}

static void finish_line(void) {
    if (!invalid_line) {
        line[line_len] = '\0';
        if (strcmp(line, "MOTOR ON") == 0) set_motor(1);
        else if (strcmp(line, "MOTOR OFF") == 0) set_motor(0);
        else if (strcmp(line, "MOTOR TEST") == 0) {
            set_motor(1);
            pulse_started = ms;
            timed_run = 1;
        } else if (strcmp(line, "STATUS") == 0) panel_status_pending = 1;
    }
    line_len = 0;
    invalid_line = 0;
}

void panel_bad_line(void) { invalid_line = 1; }

void panel_receive(uint8_t byte) {
    if (byte == '\f') {
        blank_screen();
        previous_cr = invalid_line = welcome = 0;
        line_len = 0;
        return;
    }
    if (welcome && ((byte >= ' ' && byte <= '~') || byte == '\r' || byte == '\n')) {
        welcome = 0;
        blank_screen();
    }
    if (byte == '\r' || byte == '\n') {
        if (byte == '\r' || !previous_cr) {
            finish_line();
            next_row();
        }
        previous_cr = (uint8_t)(byte == '\r');
        return;
    }
    previous_cr = 0;
    if (byte < ' ' || byte > '~') {
        invalid_line = 1;
        return;
    }
    if (line_len < sizeof(line) - 1U) line[line_len++] = (char)byte;
    else invalid_line = 1;
    if (col == TEXT_COLS) next_row();
    screen[row][col++] = (char)byte;
    dirty |= (uint8_t)(1U << row);
}

unsigned panel_take_status(char *reply) {
    const char *display = oled_address == 0x3c ? "OLED=0x3C " :
                         (oled_address == 0x3d ? "OLED=0x3D " : "OLED=NONE ");
    const char *motor = (GPIOB->ODR & MOTOR) ? "MOTOR=ON\r\n" : "MOTOR=OFF\r\n";
    unsigned n = (unsigned)strlen(display), k = (unsigned)strlen(motor);
    memcpy(reply, display, n);
    memcpy(reply + n, motor, k);
    panel_status_pending = 0;
    return n + k;
}

void panel_step(void) {
    unsigned next;
    char copy[TEXT_COLS];
    /* The timeout is the board's. It also runs when the PC closes its port. */
    if (timed_run) {
        __disable_irq();
        if (timed_run && (uint32_t)(ms - pulse_started) >= MOTOR_PULSE_MS) set_motor(0);
        __enable_irq();
    }
    if (!oled_address) {
        if ((uint32_t)(ms - last_probe) < 500U) return;
        last_probe = ms;
        oled_address = oled_start();
        if (!oled_address) return;
        __disable_irq();
        dirty = ALL_ROWS;
        __enable_irq();
    }
    if (!dirty) return;
    for (next = 0; next < TEXT_ROWS; ++next) {
        uint8_t bit = (uint8_t)(1U << next);
        if (dirty & bit) {
            __disable_irq();
            memcpy(copy, screen[next], sizeof(copy));
            dirty &= (uint8_t)~bit;
            __enable_irq();
            if (!oled_write_row(oled_address, next, copy)) {
                oled_address = 0;
                last_probe = ms;
            }
            break;
        }
    }
}
