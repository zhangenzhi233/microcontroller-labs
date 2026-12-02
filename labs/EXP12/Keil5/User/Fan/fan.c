#include <stdio.h>
#include <string.h>
#include "board.h"
#include "ds18b20.h"
#include "oled.h"
#include "fan.h"

#define MOTOR GPIO_Pin_8       /* J10 O1, PB8 high energizes the ULN2003 input */
#define SAMPLE_MS 500U
#define CONVERSION_MS 400U    /* DS18B20 at 11 bits: up to 375 ms */

enum SensorStatus { WAITING, VALID, NO_SENSOR, BAD_DATA };
static enum SensorStatus sensor;
static int16_t temperature;
static int automatic, motor_on, threshold = 27;
static uint32_t next_sample, conversion_start;
static int converting;
static uint8_t screen_address, dirty_rows;
static char screen[TEXT_ROWS][TEXT_COLS];

static void set_motor(int on)
{
    motor_on = on;
    if (on) GPIOB->BSRR = MOTOR;
    else GPIOB->BRR = MOTOR;
    active_low(L1, on);       /* bottom-board D2 mirrors the drive output */
}

static void apply_temperature(void)
{
    if (!automatic) return;
    if (sensor != VALID || temperature <= (threshold - 1) * 16) set_motor(0);
    else if (temperature >= threshold * 16) set_motor(1);
    /* Between the limits keep the previous output. */
}

static void queue_row(unsigned row, const char *text)
{
    char padded[TEXT_COLS];
    size_t used = strlen(text);
    if (used > sizeof padded) used = sizeof padded;
    memset(padded, ' ', sizeof padded);
    memcpy(padded, text, used);
    if (memcmp(screen[row], padded, sizeof padded) != 0) {
        memcpy(screen[row], padded, sizeof padded);
        dirty_rows |= (uint8_t)(1U << row);
    }
}

static void publish(void)
{
    char value[16], line[80];
    const char *mode = automatic ? "AUTO" : "MANUAL";
    const char *motor = motor_on ? "ON" : "OFF";
    if (sensor == VALID) {
        int mag = temperature < 0 ? -temperature : temperature;
        int tenths = (mag * 10 + 8) / 16;
        snprintf(value, sizeof value, "%s%d.%d", temperature < 0 ? "-" : "",
                 tenths / 10, tenths % 10);
        snprintf(line, sizeof line, "TEMP %s C", value);
    } else {
        const char *status = sensor == WAITING ? "WAIT" :
                             sensor == NO_SENSOR ? "NO SENSOR" : "DATA ERROR";
        snprintf(value, sizeof value, "%s", status);
        snprintf(line, sizeof line, "TEMP %s", status);
    }
    queue_row(1, line);
    snprintf(line, sizeof line, "%s  FAN %s", mode, motor);
    queue_row(0, line);
    snprintf(line, sizeof line, "START %d C", threshold);
    queue_row(2, line);
    snprintf(line, sizeof line, "STOP  %d C", threshold - 1);
    queue_row(3, line);
    snprintf(line, sizeof line, "FAN MODE=%s MOTOR=%s TEMP=%s START=%d STOP=%d\r\n",
             mode, motor, value, threshold, threshold - 1);
    send_text(line);
}

void fan_init(void)
{
    /* Latch low before switching PB8 from its reset input mode to output. */
    GPIOB->BRR = MOTOR;
    pin(GPIOB, MOTOR, GPIO_Mode_Out_PP);
    set_motor(0);
    active_low(L2, 0);
    ow_init();
    screen_address = oled_start();
    next_sample = ms;
    send_text("NEC FAN READY\r\n");
    publish();
}

void fan_command(uint8_t command)
{
    switch (command) {
    case FAN_KEY_ON:
    case FAN_KEY_OFF:
    case FAN_KEY_PLAY:
        automatic = 0;   /* A remote override lasts until Mode is pressed again. */
        set_motor(command == FAN_KEY_PLAY ? !motor_on : command == FAN_KEY_ON);
        break;
    case FAN_KEY_MODE:
        automatic = !automatic;
        apply_temperature();
        break;
    case FAN_KEY_COOLER:
        if (threshold > -54) --threshold;  /* stop threshold stays inside sensor range */
        apply_temperature();
        break;
    case FAN_KEY_WARMER:
        if (threshold < 125) ++threshold;
        apply_temperature();
        break;
    default:
        return;
    }
    active_low(L2, automatic);   /* bottom-board D3 indicates AUTO */
    publish();
}

static void update_sample(enum SensorStatus status, int16_t raw)
{
    if (sensor == status && (status != VALID || raw == temperature)) return;
    sensor = status;
    temperature = raw;
    apply_temperature();
    publish();
}

void fan_poll(void)
{
    uint32_t now = ms;
    if (converting && (uint32_t)(now - conversion_start) >= CONVERSION_MS) {
        uint8_t scratch[9];
        int16_t raw = 0;
        enum SensorStatus status = NO_SENSOR;
        if (read_sample(scratch))
            status = decode_sample(scratch, &raw) ? VALID : BAD_DATA;
        update_sample(status, raw);
        converting = 0;
    }
    if (!converting && (int32_t)(now - next_sample) >= 0) {
        converting = start_sample();
        conversion_start = ms;
        next_sample = conversion_start + SAMPLE_MS;
        if (!converting) update_sample(NO_SENSOR, 0);
    }
    /* A single changed row per pass lets the main loop service queued IR keys. */
    if (screen_address && dirty_rows) {
        unsigned row = 0;
        while (!(dirty_rows & (1U << row))) ++row;
        if (!oled_write_row(screen_address, row, screen[row])) screen_address = 0;
        dirty_rows &= (uint8_t)~(1U << row);
    }
}
