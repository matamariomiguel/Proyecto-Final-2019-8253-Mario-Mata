#include <stdint.h>
#include <stdbool.h>

#include "fsl_device_registers.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include "fsl_gpio.h"

#include "app_config.h"
#include "app_params.h"
#include "leds_app.h"

static void Led_Write(GPIO_Type *gpio, uint32_t pin, bool on)
{
    uint8_t level = (uint8_t)on;

    if (APP_LED_ACTIVE_HIGH == 0U)
    {
        level = (uint8_t)(on ? 0U : 1U);
    }
    GPIO_PinWrite(gpio, pin, level);
}

void Leds_Init(void)
{
    gpio_pin_config_t cfg;

    CLOCK_EnableClock(kCLOCK_GatePORT2);
    CLOCK_EnableClock(kCLOCK_GateGPIO2);
    CLOCK_EnableClock(kCLOCK_GatePORT3);
    CLOCK_EnableClock(kCLOCK_GateGPIO3);
    RESET_ReleasePeripheralReset(kPORT2_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kGPIO2_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kPORT3_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kGPIO3_RST_SHIFT_RSTn);

    cfg.pinDirection = kGPIO_DigitalOutput;
    cfg.outputLogic = (APP_LED_ACTIVE_HIGH != 0U) ? 0U : 1U;   /* apagados */

    APP_LEDG_PORT->PCR[APP_LEDG_PIN] = PORT_PCR_MUX(0U);
    GPIO_PinInit(APP_LEDG_GPIO, APP_LEDG_PIN, &cfg);
    APP_LEDR_PORT->PCR[APP_LEDR_PIN] = PORT_PCR_MUX(0U);
    GPIO_PinInit(APP_LEDR_GPIO, APP_LEDR_PIN, &cfg);
}

void Leds_Set(bool green, bool red)
{
    Led_Write(APP_LEDG_GPIO, APP_LEDG_PIN, green);
    Led_Write(APP_LEDR_GPIO, APP_LEDR_PIN, red);
}
