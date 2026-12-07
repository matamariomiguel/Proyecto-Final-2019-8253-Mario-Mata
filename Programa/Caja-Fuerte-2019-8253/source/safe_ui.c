#include <stdio.h>
#include <string.h>

#include "safe_ui.h"
#include "safe_logic.h"
#include "app_params.h"

static void PinMask(char out[17])
{
    uint32_t i;
    uint32_t n = Safe_EntryLen();

    (void)strcpy(out, "PIN: ");
    for (i = 0U; i < APP_PIN_LEN; i++)
    {
        out[5U + i] = (i < n) ? '*' : '_';
    }
    out[5U + APP_PIN_LEN] = '\0';
}

void SafeUi_Lcd(uint32_t nowMs, char line0[17], char line1[17])
{
    switch (Safe_State())
    {
    case SAFE_LOCKED:
        /* "BLOQUEADA INT:n/3" mide 17 caracteres y la LCD tiene 16: se abrevia a "BLOQ." */
        (void)snprintf(line0, 17U, "BLOQ. INT:%u/%u",
                       (unsigned)(Safe_Attempts() % 10U), (unsigned)(APP_MAX_ATTEMPTS % 10U));
        PinMask(line1);
        break;
    case SAFE_OPEN:
        (void)snprintf(line0, 17U, "CAJA ABIERTA");
        (void)snprintf(line1, 17U, "Cierra en %2u s", (unsigned)(Safe_OpenLeftS(nowMs) % 100U));
        break;
    case SAFE_CHANGE:
        (void)snprintf(line0, 17U, "NUEVO PIN #=OK");
        PinMask(line1);
        break;
    default:
        (void)snprintf(line0, 17U, "ALARMA BLOQUEO");
        (void)snprintf(line1, 17U, "Restan: %2u s", (unsigned)(Safe_AlarmLeftS(nowMs) % 100U));
        break;
    }
}

uint8_t SafeUi_RedBlink(uint32_t nowMs)
{
    return (uint8_t)(((nowMs / APP_ALARM_BLINK_MS) & 1U) == 0U);
}

/* Barra de progreso en la fila 7: dos columnas por digito escrito (de izquierda a derecha) */
static uint8_t Progress(void)
{
    uint32_t n = Safe_EntryLen();
    uint32_t cols = n * 2U;
    uint8_t v = 0U;
    uint32_t i;

    for (i = 0U; i < cols; i++)
    {
        v = (uint8_t)(v | (0x80U >> i));
    }
    return v;
}

void SafeUi_Icon(uint32_t nowMs, uint8_t rows[8])
{
    static const uint8_t lock[8]  = { 0x3CU, 0x42U, 0x42U, 0x7EU, 0x7EU, 0x7EU, 0x00U, 0x00U };
    static const uint8_t check[8] = { 0x00U, 0x01U, 0x03U, 0x86U, 0xCCU, 0x78U, 0x30U, 0x00U };
    static const uint8_t pch[8]   = { 0x7CU, 0x66U, 0x66U, 0x7CU, 0x60U, 0x60U, 0x00U, 0x00U };
    static const uint8_t cross[8] = { 0x81U, 0x42U, 0x24U, 0x18U, 0x18U, 0x24U, 0x42U, 0x81U };

    switch (Safe_State())
    {
    case SAFE_LOCKED:
        (void)memcpy(rows, lock, 8U);
        rows[7] = Progress();
        break;
    case SAFE_OPEN:
        (void)memcpy(rows, check, 8U);
        break;
    case SAFE_CHANGE:
        (void)memcpy(rows, pch, 8U);
        rows[7] = Progress();
        break;
    default:
        if (SafeUi_RedBlink(nowMs) != 0U)
        {
            (void)memcpy(rows, cross, 8U);
        }
        else
        {
            (void)memset(rows, 0, 8U);
        }
        break;
    }
}
