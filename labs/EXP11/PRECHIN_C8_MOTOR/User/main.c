#include <stdio.h>
#include "stm32f10x.h"
#include "board_io.h"
#include "ds18b20.h"
#include "temp.h"

static Control control = {18, 28, 0, 0, WAITING};
static uint8_t scratch[9];

static void report_state(void)
{
    char value[16] = "--";
    char line[100];
    if (control.state == NORMAL || control.state == HIGH || control.state == LOW)
        format_temp(value, control.raw);
    board_display(&control);
    board_alarm(control.state, board_ms);
    snprintf(line, sizeof line, "T=%s C  L=%d H=%d SEL=%c STATE=%s D2=%s MOTOR=%s\r\n",
             value, control.low, control.high, control.selected ? 'H' : 'L',
             status_name(control.state), control.state == LOW ? "ON" : "OFF",
             board_motor_enabled() ? "ON" : "OFF");
    board_uart_write(line);
}

int main(void)
{
    board_init();
    ow_init();
    board_uart_write("EXP11 PRECHIN C8 TEMP MOTOR  J9=PA11 J10=PB8\r\n");
    report_state();
    uint32_t next = board_ms;
    uint32_t began = 0;
    int converting = 0;
    for (;;) {
        uint8_t keys = board_keys();
        if (keys != 0U) {
            for (unsigned i = 0; i < 3U; ++i)
                if ((keys & (1U << i)) != 0U) limits_key(&control, i);
            report_state();
        }
        uint32_t now = board_ms;
        if (converting && (uint32_t)(now - began) >= 380U) {
            if (read_sample(scratch)) accept_scratch(&control, scratch);
            else control.state = NO_SENSOR;
            converting = 0;
            report_state();
        }
        if (!converting && (int32_t)(now - next) >= 0) {
            next = now + 500U;
            if (start_sample()) {
                began = board_ms;
                converting = 1;
            } else {
                control.state = NO_SENSOR;
                report_state();
            }
        }
        board_alarm(control.state, board_ms);
        __WFI();
    }
}
