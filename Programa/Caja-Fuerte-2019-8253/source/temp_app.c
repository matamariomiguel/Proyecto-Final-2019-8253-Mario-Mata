#include "app_config.h"
#include "app_time.h"
#include "temp_app.h"
#include "fsl_lpi2c.h"
#include "fsl_clock.h"
#include "fsl_reset.h"

#define TEMP_I2C          LPI2C0
#define TEMP_I2C_CLK_HZ   12000000U     /* FRO 12 MHz */
#define TEMP_I2C_BAUD_HZ  100000U       /* 100 kHz */

#define TEMP_REG_TEMP     0x00U
#define TEMP_REG_CONFIG   0x01U
#define TEMP_CONF_12BIT   0x60U         /* 12 bits, conversion continua */

#define TEMP_PERIOD_MS    1000U

static int32_t  s_centiC = 0;
static bool     s_valid = false;
static uint32_t s_last = 0U;
static uint32_t s_errors = 0U;

static bool Reg_Read(uint8_t reg, uint8_t *buf, size_t len)
{
    lpi2c_master_transfer_t x;

    x.flags = kLPI2C_TransferDefaultFlag;
    x.slaveAddress = APP_I2C_ADDR_TEMP;
    x.direction = kLPI2C_Read;
    x.subaddress = reg;
    x.subaddressSize = 1U;
    x.data = buf;
    x.dataSize = len;

    return (LPI2C_MasterTransferBlocking(TEMP_I2C, &x) == kStatus_Success);
}

static bool Reg_Write(uint8_t reg, uint8_t value)
{
    lpi2c_master_transfer_t x;
    uint8_t v = value;

    x.flags = kLPI2C_TransferDefaultFlag;
    x.slaveAddress = APP_I2C_ADDR_TEMP;
    x.direction = kLPI2C_Write;
    x.subaddress = reg;
    x.subaddressSize = 1U;
    x.data = &v;
    x.dataSize = 1U;

    return (LPI2C_MasterTransferBlocking(TEMP_I2C, &x) == kStatus_Success);
}

static bool Temp_Read(int32_t *centiC)
{
    uint8_t b[2];

    if (!Reg_Read(TEMP_REG_TEMP, b, 2U))
    {
        return false;
    }

    /* 16 bits con signo, la temperatura esta en los 12 bits altos, 0.0625 C/LSB */
    int32_t raw = (int32_t)(int16_t)(((uint16_t)b[0] << 8) | b[1]);
    raw = raw / 16;
    *centiC = (raw * 25) / 4;        /* raw * 0.0625 * 100 */
    return true;
}

bool Temp_Init(void)
{
    lpi2c_master_config_t cfg;

    /* Reloj y reset de LPI2C0 y del puerto 0 */
    CLOCK_SetClockDiv(kCLOCK_DivLPI2C0, 1U);
    CLOCK_AttachClk(kFRO12M_to_LPI2C0);
    CLOCK_EnableClock(kCLOCK_GateLPI2C0);
    CLOCK_EnableClock(kCLOCK_GatePORT0);
    RESET_ReleasePeripheralReset(kLPI2C0_RST_SHIFT_RSTn);

    /* P0_16 = SDA, P0_17 = SCL, funcion alterna 2, colector abierto con pull-up */
    PORT0->PCR[16] = PORT_PCR_MUX(2U) | PORT_PCR_IBE(1U) | PORT_PCR_PE(1U) |
                     PORT_PCR_PS(1U) | PORT_PCR_ODE(1U);
    PORT0->PCR[17] = PORT_PCR_MUX(2U) | PORT_PCR_IBE(1U) | PORT_PCR_PE(1U) |
                     PORT_PCR_PS(1U) | PORT_PCR_ODE(1U);

    LPI2C_MasterGetDefaultConfig(&cfg);
    cfg.baudRate_Hz = TEMP_I2C_BAUD_HZ;
    LPI2C_MasterInit(TEMP_I2C, &cfg, TEMP_I2C_CLK_HZ);

    if (!Reg_Write(TEMP_REG_CONFIG, TEMP_CONF_12BIT))
    {
        s_errors++;
        return false;
    }

    s_last = 0U;
    return true;
}

void Temp_Service(uint32_t nowMs)
{
    if (Time_Due(nowMs, &s_last, TEMP_PERIOD_MS))
    {
        int32_t c;

        if (Temp_Read(&c))
        {
            s_centiC = c;
            s_valid = true;
        }
        else
        {
            s_errors++;
        }
    }
}

int32_t Temp_GetCentiC(void)
{
    return s_valid ? s_centiC : ((int32_t)APP_TEMP_FALLBACK_C * 100);
}

bool Temp_IsValid(void)
{
    return s_valid;
}

uint32_t Temp_ErrorCount(void)
{
    return s_errors;
}
