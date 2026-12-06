#include <stdint.h>
#include <stdbool.h>
#include <string.h>

#include "fsl_device_registers.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include "fsl_gpio.h"

#include "app_config.h"
#include "app_params.h"
#include "app_time.h"
#include "max7219_app.h"

#define MAX_Q_SIZE   64U
#define MAX_Q_MASK   (MAX_Q_SIZE - 1U)

#define REG_DECODE     0x09U
#define REG_INTENSITY  0x0AU
#define REG_SCANLIMIT  0x0BU
#define REG_SHUTDOWN   0x0CU
#define REG_TEST       0x0FU

static uint16_t s_q[MAX_Q_SIZE];
static uint32_t s_head = 0U;
static uint32_t s_tail = 0U;
static uint32_t s_count = 0U;
static uint8_t  s_shown[8];
static bool     s_shownValid = false;

static void Pulse(void)
{
    volatile uint32_t i;

    for (i = 0U; i < 6U; i++)
    {
        __NOP();
    }
}

static void Frame(uint16_t word)
{
    int32_t b;

    GPIO_PinWrite(APP_MAX_CS_GPIO, APP_MAX_CS_PIN, 0U);
    for (b = 15; b >= 0; b--)
    {
        GPIO_PinWrite(APP_MAX_DIN_GPIO, APP_MAX_DIN_PIN, (uint8_t)((word >> (uint32_t)b) & 1U));
        Pulse();
        GPIO_PinWrite(APP_MAX_CLK_GPIO, APP_MAX_CLK_PIN, 1U);
        Pulse();
        GPIO_PinWrite(APP_MAX_CLK_GPIO, APP_MAX_CLK_PIN, 0U);
    }
    Pulse();
    GPIO_PinWrite(APP_MAX_CS_GPIO, APP_MAX_CS_PIN, 1U);
}

static bool Push(uint8_t reg, uint8_t data)
{
    if (s_count >= MAX_Q_SIZE)
    {
        return false;
    }
    s_q[s_tail] = (uint16_t)(((uint16_t)reg << 8U) | data);
    s_tail = (s_tail + 1U) & MAX_Q_MASK;
    s_count++;
    return true;
}

static void InitPin(GPIO_Type *gpio, PORT_Type *port, uint32_t pin, uint8_t level)
{
    gpio_pin_config_t cfg;

    port->PCR[pin] = PORT_PCR_MUX(0U);
    cfg.pinDirection = kGPIO_DigitalOutput;
    cfg.outputLogic = level;
    GPIO_PinInit(gpio, pin, &cfg);
}

static uint8_t Reverse8(uint8_t v)
{
    uint8_t r = 0U;
    uint32_t i;

    for (i = 0U; i < 8U; i++)
    {
        r = (uint8_t)((r << 1U) | ((v >> i) & 1U));
    }
    return r;
}

void Max7219_Init(void)
{
    CLOCK_EnableClock(kCLOCK_GatePORT2);
    CLOCK_EnableClock(kCLOCK_GateGPIO2);
    CLOCK_EnableClock(kCLOCK_GatePORT4);
    CLOCK_EnableClock(kCLOCK_GateGPIO4);
    RESET_ReleasePeripheralReset(kPORT2_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kGPIO2_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kPORT4_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kGPIO4_RST_SHIFT_RSTn);

    InitPin(APP_MAX_DIN_GPIO, APP_MAX_DIN_PORT, APP_MAX_DIN_PIN, 0U);
    InitPin(APP_MAX_CLK_GPIO, APP_MAX_CLK_PORT, APP_MAX_CLK_PIN, 0U);
    InitPin(APP_MAX_CS_GPIO, APP_MAX_CS_PORT, APP_MAX_CS_PIN, 1U);

    s_head = 0U;
    s_tail = 0U;
    s_count = 0U;
    s_shownValid = false;

    (void)Push(REG_TEST, 0x00U);                                   /* sin modo de prueba */
    (void)Push(REG_DECODE, 0x00U);                                 /* sin decodificar: LEDs directos */
    (void)Push(REG_SCANLIMIT, 0x07U);                              /* las 8 filas */
    (void)Push(REG_INTENSITY, (uint8_t)(APP_MATRIX_INTENSITY & 0x0FU));
    (void)Push(REG_SHUTDOWN, 0x01U);                               /* encendido */
}

void Max7219_Service(uint32_t nowMs)
{
    (void)nowMs;
    if (s_count == 0U)
    {
        return;
    }
    Frame(s_q[s_head]);
    s_head = (s_head + 1U) & MAX_Q_MASK;
    s_count--;
}

bool Max7219_Draw(const uint8_t rows[8])
{
    uint8_t out[8];
    uint32_t r;
    uint32_t need = 0U;

    for (r = 0U; r < 8U; r++)
    {
        uint8_t v = rows[r];

        if (APP_MATRIX_FLIP_BITS != 0U)
        {
            v = Reverse8(v);
        }
        out[(APP_MATRIX_FLIP_ROWS != 0U) ? (7U - r) : r] = v;
    }
    for (r = 0U; r < 8U; r++)
    {
        if ((!s_shownValid) || (out[r] != s_shown[r]))
        {
            need++;
        }
    }
    if (need == 0U)
    {
        return true;
    }
    if ((MAX_Q_SIZE - s_count) < need)
    {
        return false;     /* la cola esta llena: se reintenta en la siguiente llamada */
    }
    for (r = 0U; r < 8U; r++)
    {
        if ((!s_shownValid) || (out[r] != s_shown[r]))
        {
            (void)Push((uint8_t)(r + 1U), out[r]);
        }
    }
    (void)memcpy(s_shown, out, sizeof(s_shown));
    s_shownValid = true;
    return true;
}
