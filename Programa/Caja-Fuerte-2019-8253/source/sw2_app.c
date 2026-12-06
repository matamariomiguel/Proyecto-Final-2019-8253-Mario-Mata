#include "sw2_app.h"
#include "app_config.h"
#include "app_time.h"
#include "fsl_gpio.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include "fsl_common.h"

#define SW2_LOCKOUT_MS  50U

static volatile uint32_t s_pending = 0U;
static uint32_t s_count  = 0U;
static uint32_t s_lastMs = 0U;
static bool     s_first  = true;

/* ISR: limpia todos los flags del puerto y avisa. Nada mas. */
void APP_SW2_IRQHandler(void)
{
    uint32_t flags = GPIO_GpioGetInterruptFlags(APP_SW2_GPIO);
    if (flags != 0U)
    {
        GPIO_GpioClearInterruptFlags(APP_SW2_GPIO, flags);
        if ((flags & (1UL << APP_SW2_PIN)) != 0U)
        {
            s_pending = 1U;
        }
    }
    SDK_ISR_EXIT_BARRIER;
}

void Sw2_Init(void)
{
    CLOCK_EnableClock(kCLOCK_GatePORT1);
    RESET_ReleasePeripheralReset(kPORT1_RST_SHIFT_RSTn);
    CLOCK_EnableClock(kCLOCK_GateGPIO1);
    RESET_ReleasePeripheralReset(kGPIO1_RST_SHIFT_RSTn);

    /* GPIO, pull-up interno, buffer de entrada habilitado: nunca flotante */
    APP_SW2_PORT->PCR[APP_SW2_PIN] = PORT_PCR_MUX(0U) | PORT_PCR_PE_MASK |
                                     PORT_PCR_PS_MASK | PORT_PCR_IBE_MASK;

    gpio_pin_config_t cfg = {kGPIO_DigitalInput, 0U};
    GPIO_PortInit(APP_SW2_GPIO);
    GPIO_PinInit(APP_SW2_GPIO, APP_SW2_PIN, &cfg);

    GPIO_GpioClearInterruptFlags(APP_SW2_GPIO, 1UL << APP_SW2_PIN);
    GPIO_SetPinInterruptConfig(APP_SW2_GPIO, APP_SW2_PIN, kGPIO_InterruptFallingEdge);
    EnableIRQ(APP_SW2_IRQn);
}

bool Sw2_Service(uint32_t nowMs)
{
    uint32_t irq = DisableGlobalIRQ();
    uint32_t p = s_pending;
    s_pending = 0U;
    EnableGlobalIRQ(irq);

    if ((p != 0U) && (s_first || (Time_Elapsed(nowMs, s_lastMs) >= SW2_LOCKOUT_MS)))
    {
        s_first  = false;
        s_lastMs = nowMs;
        s_count++;
        return true;
    }
    return false;
}

uint32_t Sw2_Count(void) { return s_count; }
