#include <stdint.h>
#include <stdbool.h>

#include "fsl_device_registers.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include "fsl_gpio.h"

#include "app_config.h"
#include "app_time.h"
#include "keypad_app.h"

#define KP_ROWS      4U
#define KP_COLS      4U
#define KP_SCAN_MS   2U

typedef struct
{
    GPIO_Type *gpio;
    PORT_Type *port;
    uint32_t   pin;
} kp_pin_t;

/* Filas (cables negros): P2_17 (J8 pin 8), P0_18 (15), P0_20 (17), P0_22 (19) */
static const kp_pin_t s_rows[KP_ROWS] =
{
    { GPIO2, PORT2, 17U },
    { GPIO0, PORT0, 18U },
    { GPIO0, PORT0, 20U },
    { GPIO0, PORT0, 22U }
};

/* Columnas (cables blancos): P2_0 (J8 pin 21), P4_2 (23), P4_4 (25), P4_6 (27) */
static const kp_pin_t s_cols[KP_COLS] =
{
    { GPIO2, PORT2, 0U },
    { GPIO4, PORT4, 2U },
    { GPIO4, PORT4, 4U },
    { GPIO4, PORT4, 6U }
};

static const char s_keymap[KP_ROWS * KP_COLS] =
{
    '1', '2', '3', 'A',
    '4', '5', '6', 'B',
    '7', '8', '9', 'C',
    '*', '0', '#', 'D'
};

static uint32_t s_lastScanMs = 0U;
static uint32_t s_row = 0U;
static int32_t  s_raw = -1;
static int32_t  s_cand = -1;
static int32_t  s_stable = -1;
static uint32_t s_candMs = 0U;
static char     s_last = '\0';
static uint32_t s_presses = 0U;

void Keypad_Init(void)
{
    uint32_t i;
    gpio_pin_config_t outCfg;
    gpio_pin_config_t inCfg;

    CLOCK_EnableClock(kCLOCK_GatePORT0);
    CLOCK_EnableClock(kCLOCK_GateGPIO0);
    CLOCK_EnableClock(kCLOCK_GatePORT2);
    CLOCK_EnableClock(kCLOCK_GateGPIO2);
    CLOCK_EnableClock(kCLOCK_GatePORT4);
    CLOCK_EnableClock(kCLOCK_GateGPIO4);
    RESET_ReleasePeripheralReset(kPORT0_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kGPIO0_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kPORT2_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kGPIO2_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kPORT4_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kGPIO4_RST_SHIFT_RSTn);

    outCfg.pinDirection = kGPIO_DigitalOutput;
    outCfg.outputLogic = 1U;
    inCfg.pinDirection = kGPIO_DigitalInput;
    inCfg.outputLogic = 0U;

    for (i = 0U; i < KP_ROWS; i++)
    {
        s_rows[i].port->PCR[s_rows[i].pin] = PORT_PCR_MUX(0U);
        GPIO_PinInit(s_rows[i].gpio, s_rows[i].pin, &outCfg);
    }
    for (i = 0U; i < KP_COLS; i++)
    {
        s_cols[i].port->PCR[s_cols[i].pin] = PORT_PCR_MUX(0U) | PORT_PCR_IBE(1U) | PORT_PCR_PE(1U) | PORT_PCR_PS(1U);
        GPIO_PinInit(s_cols[i].gpio, s_cols[i].pin, &inCfg);
    }

    s_row = 0U;
    s_raw = -1;
    GPIO_PinWrite(s_rows[0].gpio, s_rows[0].pin, 0U);
}

bool Keypad_Service(uint32_t nowMs)
{
    uint32_t c;
    bool newKey = false;

    if (!Time_Due(nowMs, &s_lastScanMs, KP_SCAN_MS))
    {
        return false;
    }

    for (c = 0U; c < KP_COLS; c++)
    {
        if ((s_raw < 0) && (GPIO_PinRead(s_cols[c].gpio, s_cols[c].pin) == 0U))
        {
            s_raw = (int32_t)((s_row * KP_COLS) + c);
        }
    }

    GPIO_PinWrite(s_rows[s_row].gpio, s_rows[s_row].pin, 1U);
    s_row++;

    if (s_row >= KP_ROWS)
    {
        s_row = 0U;

        if (s_raw != s_cand)
        {
            s_cand = s_raw;
            s_candMs = nowMs;
        }
        else if (((uint32_t)(nowMs - s_candMs) >= APP_KEY_DEBOUNCE_MS) && (s_cand != s_stable))
        {
            s_stable = s_cand;
            if (s_stable >= 0)
            {
                s_last = s_keymap[s_stable];
                s_presses++;
                newKey = true;
            }
        }
        s_raw = -1;
    }

    GPIO_PinWrite(s_rows[s_row].gpio, s_rows[s_row].pin, 0U);
    return newKey;
}

char Keypad_LastKey(void)
{
    return s_last;
}

uint32_t Keypad_PressCount(void)
{
    return s_presses;
}
