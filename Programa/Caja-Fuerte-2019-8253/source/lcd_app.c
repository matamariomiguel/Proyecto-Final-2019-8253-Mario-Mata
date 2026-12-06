#include <stdint.h>
#include <stdbool.h>

#include "fsl_device_registers.h"
#include "fsl_lpi2c.h"

#include "app_time.h"
#include "lcd_app.h"

#define LCD_Q_SIZE     128U
#define LCD_Q_MASK     (LCD_Q_SIZE - 1U)
#define LCD_COLS       16U

/* Mapeo habitual del PCF8574: P0=RS P1=RW P2=E P3=luz P4..P7=D4..D7 */
#define PCF_RS   0x01U
#define PCF_E    0x04U
#define PCF_BL   0x08U

enum { K_NIB = 0, K_CMD = 1, K_DATA = 2 };

static uint8_t  s_kind[LCD_Q_SIZE];
static uint8_t  s_val[LCD_Q_SIZE];
static uint8_t  s_wait[LCD_Q_SIZE];
static uint32_t s_head = 0U;
static uint32_t s_tail = 0U;
static uint32_t s_count = 0U;

static uint32_t s_lastMs = 0U;
static uint32_t s_curWait = 30U;
static uint32_t s_errors = 0U;
static uint8_t  s_addr = 0U;

static bool Lcd_Probe(uint8_t addr)
{
    status_t st = LPI2C_MasterStart(LPI2C0, addr, kLPI2C_Write);
    (void)LPI2C_MasterStop(LPI2C0);
    return (st == kStatus_Success);
}

static void Lcd_I2cWrite(const uint8_t *buf, uint32_t len)
{
    status_t st;

    if (s_addr == 0U)
    {
        return;
    }
    st = LPI2C_MasterStart(LPI2C0, s_addr, kLPI2C_Write);
    if (st == kStatus_Success)
    {
        st = LPI2C_MasterSend(LPI2C0, (void *)buf, len);
    }
    if (st != kStatus_Success)
    {
        s_errors++;
    }
    (void)LPI2C_MasterStop(LPI2C0);
}

static bool Lcd_Push(uint8_t kind, uint8_t val, uint8_t waitMs)
{
    if (s_count >= LCD_Q_SIZE)
    {
        return false;
    }
    s_kind[s_tail] = kind;
    s_val[s_tail] = val;
    s_wait[s_tail] = waitMs;
    s_tail = (s_tail + 1U) & LCD_Q_MASK;
    s_count++;
    return true;
}

void Lcd_Init(void)
{
    s_head = 0U;
    s_tail = 0U;
    s_count = 0U;
    s_lastMs = 0U;
    s_curWait = 30U;     /* espera inicial tras encender */
    s_errors = 0U;

    /* detectar la direccion del modulo */
    if (Lcd_Probe(0x27U))
    {
        s_addr = 0x27U;
    }
    else if (Lcd_Probe(0x3FU))
    {
        s_addr = 0x3FU;
    }
    else
    {
        s_addr = 0U;
    }

    /* secuencia de inicio HD44780 en modo de 4 bits (sin bloquear) */
    (void)Lcd_Push(K_NIB, 0x03U, 5U);
    (void)Lcd_Push(K_NIB, 0x03U, 1U);
    (void)Lcd_Push(K_NIB, 0x03U, 1U);
    (void)Lcd_Push(K_NIB, 0x02U, 1U);
    (void)Lcd_Push(K_CMD, 0x28U, 1U);   /* 4 bits, 2 lineas, 5x8 */
    (void)Lcd_Push(K_CMD, 0x08U, 1U);   /* display apagado */
    (void)Lcd_Push(K_CMD, 0x01U, 3U);   /* borrar */
    (void)Lcd_Push(K_CMD, 0x06U, 1U);   /* incremento */
    (void)Lcd_Push(K_CMD, 0x0CU, 1U);   /* display encendido, sin cursor */
}

void Lcd_Service(uint32_t nowMs)
{
    uint8_t kind;
    uint8_t val;
    uint8_t buf[6];

    if (s_count == 0U)
    {
        return;
    }
    if ((uint32_t)(nowMs - s_lastMs) < s_curWait)
    {
        return;
    }

    kind = s_kind[s_head];
    val = s_val[s_head];
    s_curWait = s_wait[s_head];
    s_head = (s_head + 1U) & LCD_Q_MASK;
    s_count--;

    if (kind == K_NIB)
    {
        uint8_t d = (uint8_t)(((val & 0x0FU) << 4U) | PCF_BL);
        buf[0] = d;
        buf[1] = (uint8_t)(d | PCF_E);
        buf[2] = d;
        Lcd_I2cWrite(buf, 3U);
    }
    else
    {
        uint8_t rs = (kind == K_DATA) ? PCF_RS : 0U;
        uint8_t hi = (uint8_t)((val & 0xF0U) | PCF_BL | rs);
        uint8_t lo = (uint8_t)(((val & 0x0FU) << 4U) | PCF_BL | rs);
        buf[0] = hi;
        buf[1] = (uint8_t)(hi | PCF_E);
        buf[2] = hi;
        buf[3] = lo;
        buf[4] = (uint8_t)(lo | PCF_E);
        buf[5] = lo;
        Lcd_I2cWrite(buf, 6U);
    }
    s_lastMs = nowMs;
}

bool Lcd_Print(uint8_t row, const char *text)
{
    uint32_t i;
    bool end = false;

    if ((LCD_Q_SIZE - s_count) < (LCD_COLS + 1U))
    {
        return false;
    }

    (void)Lcd_Push(K_CMD, (uint8_t)(0x80U | ((row != 0U) ? 0x40U : 0x00U)), 1U);
    for (i = 0U; i < LCD_COLS; i++)
    {
        char c = ' ';
        if ((!end) && (text[i] != '\0'))
        {
            c = text[i];
        }
        else
        {
            end = true;
        }
        (void)Lcd_Push(K_DATA, (uint8_t)c, 1U);
    }
    return true;
}

uint32_t Lcd_ErrorCount(void)
{
    return s_errors;
}

uint8_t Lcd_Address(void)
{
    return s_addr;
}
