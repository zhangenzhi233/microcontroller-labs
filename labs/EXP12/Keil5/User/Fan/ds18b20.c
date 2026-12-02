#include "stm32f10x.h"
#include "ds18b20.h"

/* J9: externally powered DS18B20. PA11 is open drain with a 10 kOhm
 * pull-up on the baseboard. The NEC receiver already runs TIM2 at 1 MHz. */
#define DQ GPIO_Pin_11

static inline void wait_from(uint16_t start, unsigned us)
{
    while ((uint16_t)((uint16_t)TIM2->CNT - start) < us) {}
}

void ow_init(void)
{
    GPIO_InitTypeDef gpio;
    GPIOA->BSRR = DQ;
    gpio.GPIO_Pin = DQ;
    gpio.GPIO_Mode = GPIO_Mode_Out_OD;
    gpio.GPIO_Speed = GPIO_Speed_2MHz;
    GPIO_Init(GPIOA, &gpio);
}

static int reset_bus(void)
{
    if ((GPIOA->IDR & DQ) == 0U) return 0;
    GPIOA->BRR = DQ;
    wait_from((uint16_t)TIM2->CNT, 500U);
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    GPIOA->BSRR = DQ;
    uint16_t start = (uint16_t)TIM2->CNT;
    wait_from(start, 68U);
    unsigned present = (GPIOA->IDR & DQ) == 0U;
    __set_PRIMASK(mask);
    wait_from(start, 480U);
    return present && (GPIOA->IDR & DQ) != 0U;
}

static unsigned bit_slot(unsigned one)
{
    uint32_t mask = __get_PRIMASK();
    __disable_irq();
    GPIOA->BRR = DQ;
    uint16_t start = (uint16_t)TIM2->CNT;
    if (one != 0U) {
        wait_from(start, 3U);
        GPIOA->BSRR = DQ;
        wait_from(start, 12U);
        one = (GPIOA->IDR & DQ) != 0U;
    } else {
        wait_from(start, 62U);
        GPIOA->BSRR = DQ;
    }
    __set_PRIMASK(mask);
    wait_from(start, 72U);
    return one;
}

static void write_byte(uint8_t value)
{
    for (unsigned bit = 0; bit < 8U; ++bit) {
        bit_slot(value & 1U);
        value >>= 1;
    }
}

static uint8_t read_byte(void)
{
    uint8_t value = 0U;
    for (unsigned bit = 0; bit < 8U; ++bit)
        value |= (uint8_t)(bit_slot(1U) << bit);
    return value;
}

int start_sample(void)
{
    if (!reset_bus()) return 0;
    write_byte(0xCC);                /* Skip ROM: one sensor on J9 */
    write_byte(0x4E);                /* Volatile scratchpad configuration */
    write_byte(75);
    write_byte(70);
    write_byte(0x5F);                /* 11-bit conversion, up to 375 ms */
    if (!reset_bus()) return 0;
    write_byte(0xCC);
    write_byte(0x44);                /* Start the temperature conversion */
    return 1;
}

int read_sample(uint8_t data[9])
{
    if (!reset_bus()) return 0;
    write_byte(0xCC);
    write_byte(0xBE);
    for (unsigned i = 0; i < 9U; ++i) data[i] = read_byte();
    return 1;
}

/* Validate the scratchpad before using its signed 1/16 degree result. */
int decode_sample(const uint8_t data[9], int16_t *raw)
{
    uint8_t crc = 0;
    for (unsigned i = 0; i < 8; ++i) {
        crc ^= data[i];
        for (unsigned bit = 0; bit < 8; ++bit)
            crc = (uint8_t)((crc >> 1) ^ ((crc & 1U) ? 0x8cU : 0U));
    }
    int16_t value = (int16_t)((uint16_t)data[1] << 8 | data[0]);
    if (crc != data[8] || data[4] != 0x5f || (value & 1) ||
        value < -55 * 16 || value > 125 * 16) return 0;
    *raw = value;
    return 1;
}
