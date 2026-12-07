#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "app_core.h"
#include "app_config.h"
#include "app_params.h"
#include "app_time.h"
#include "tick_app.h"
#include "uart_app.h"
#include "sw2_app.h"
#include "temp_app.h"
#include "keypad_app.h"
#include "lcd_app.h"
#include "leds_app.h"
#include "max7219_app.h"
#include "buzzer_app.h"
#include "safe_logic.h"
#include "safe_ui.h"

static char     s_l0[17];
static char     s_l1[17];
static char     s_shown0[17];
static char     s_shown1[17];
static uint32_t s_lastLcd = 0U;
static uint32_t s_lastMatrix = 0U;
static uint32_t s_lastStatus = 0U;
static bool     s_bootNoticed = false;
static bool     s_tempOk = false;

void App_Init(void)
{
    uint32_t clk;

    clk = Tick_Init();
    Uart_Init();
    Sw2_Init();
    s_tempOk = Temp_Init();        /* inicia el I2C compartido con la LCD */
    Keypad_Init();
    Leds_Init();
    Buzzer_Init();
    Max7219_Init();
    Lcd_Init();
    Safe_Init(Tick_GetMs());

    s_shown0[0] = '\0';
    s_shown1[0] = '\0';

    Uart_Printf("Caja fuerte: CTIMER0=%lu Hz\r\n", (unsigned long)clk);
    Uart_Printf("Teclas: 0-9 PIN, # confirma, * borra, A cambiar PIN, B cerrar/cancelar, SW2 cierra\r\n");
}

static void Report(safe_event_t ev, uint32_t nowMs)
{
    switch (ev)
    {
    case SAFE_EV_KEY:
        Buzzer_Play(BUZ_KEY, nowMs);
        break;
    case SAFE_EV_CLEAR:
        Buzzer_Play(BUZ_KEY, nowMs);
        Uart_Printf("[%lu ms] BORRADO\r\n", (unsigned long)nowMs);
        break;
    case SAFE_EV_OPEN:
        Buzzer_Play(BUZ_OPEN, nowMs);
        Uart_Printf("[%lu ms] PIN CORRECTO: caja abierta\r\n", (unsigned long)nowMs);
        break;
    case SAFE_EV_WRONG:
        Buzzer_Play(BUZ_WRONG, nowMs);
        Uart_Printf("[%lu ms] PIN INCORRECTO: intento %lu/%lu\r\n", (unsigned long)nowMs,
                    (unsigned long)Safe_Attempts(), (unsigned long)APP_MAX_ATTEMPTS);
        break;
    case SAFE_EV_ALARM_START:
        Buzzer_Play(BUZ_ALARM, nowMs);
        Uart_Printf("[%lu ms] ALARMA: bloqueo de %lu s\r\n", (unsigned long)nowMs,
                    (unsigned long)(APP_ALARM_MS / 1000U));
        break;
    case SAFE_EV_ALARM_END:
        Buzzer_Stop();
        Uart_Printf("[%lu ms] Fin del bloqueo: caja cerrada\r\n", (unsigned long)nowMs);
        break;
    case SAFE_EV_CLOSE:
        Buzzer_Play(BUZ_CLOSE, nowMs);
        Uart_Printf("[%lu ms] Caja cerrada\r\n", (unsigned long)nowMs);
        break;
    case SAFE_EV_CHANGE_START:
        Buzzer_Play(BUZ_KEY, nowMs);
        Uart_Printf("[%lu ms] Cambio de PIN: escribe el nuevo y #\r\n", (unsigned long)nowMs);
        break;
    case SAFE_EV_PIN_SAVED:
        Buzzer_Play(BUZ_SAVED, nowMs);
        Uart_Printf("[%lu ms] PIN nuevo guardado\r\n", (unsigned long)nowMs);
        break;
    case SAFE_EV_CHANGE_CANCEL:
        Buzzer_Play(BUZ_KEY, nowMs);
        Uart_Printf("[%lu ms] Cambio de PIN cancelado\r\n", (unsigned long)nowMs);
        break;
    case SAFE_EV_INVALID:
        Buzzer_Play(BUZ_WRONG, nowMs);
        Uart_Printf("[%lu ms] PIN nuevo incompleto (faltan digitos)\r\n", (unsigned long)nowMs);
        break;
    default:
        break;
    }
}

static void UpdateLeds(uint32_t nowMs)
{
    switch (Safe_State())
    {
    case SAFE_LOCKED:
        Leds_Set(false, true);
        break;
    case SAFE_OPEN:
    case SAFE_CHANGE:
        Leds_Set(true, false);
        break;
    default:
        Leds_Set(false, SafeUi_RedBlink(nowMs) != 0U);
        break;
    }
}

void App_Service(uint32_t nowMs)
{
    safe_event_t ev;
    uint8_t b;

    Lcd_Service(nowMs);
    Max7219_Service(nowMs);
    Buzzer_Service(nowMs);

    /* Teclado: una tecla nueva por pulsacion, ya sin rebotes */
    if (Keypad_Service(nowMs))
    {
        char k = Keypad_LastKey();

        Uart_Printf("TECLA: %c\r\n", k);
        Safe_Key(k, nowMs);
    }

    /* SW2 por interrupcion: cierra la caja de inmediato */
    if (Sw2_Service(nowMs))
    {
        Uart_Printf("[%lu ms] SW2 #%lu\r\n", (unsigned long)nowMs, (unsigned long)Sw2_Count());
        Safe_Sw2(nowMs);
    }

    Safe_Service(nowMs);

    while (Safe_TakeEvent(&ev))
    {
        Report(ev, nowMs);
    }

    UpdateLeds(nowMs);

    /* LCD: solo se reescribe cuando cambia el texto (menos trafico en el bus I2C) */
    if (Time_Due(nowMs, &s_lastLcd, APP_LCD_PERIOD_MS))
    {
        SafeUi_Lcd(nowMs, s_l0, s_l1);
        if ((strcmp(s_l0, s_shown0) != 0) || (strcmp(s_l1, s_shown1) != 0))
        {
            if (Lcd_Print(0U, s_l0) && Lcd_Print(1U, s_l1))
            {
                (void)strcpy(s_shown0, s_l0);
                (void)strcpy(s_shown1, s_l1);
            }
        }
    }

    if (Time_Due(nowMs, &s_lastMatrix, APP_MATRIX_PERIOD_MS))
    {
        uint8_t rows[8];

        SafeUi_Icon(nowMs, rows);
        (void)Max7219_Draw(rows);
    }

    if ((!s_bootNoticed) && (Time_Elapsed(nowMs, 0U) >= 1500U))
    {
        s_bootNoticed = true;
        Uart_Printf("I2C P3T1755: %s\r\n", s_tempOk ? "responde" : "SIN RESPUESTA");
        if (Lcd_Address() != 0U)
        {
            Uart_Printf("LCD I2C: responde en 0x%02X\r\n", (unsigned)Lcd_Address());
        }
        else
        {
            Uart_Printf("LCD I2C: NO RESPONDE (revisa SDA/SCL, GND y 5V)\r\n");
        }
        Uart_Printf("Estado inicial: %s\r\n", Safe_StateName());
    }

    /* Registro periodico: estado y errores del bus I2C (la prueba pide lcd_err = 0) */
    if (Time_Due(nowMs, &s_lastStatus, 2000U))
    {
        Uart_Printf("ms=%lu estado=%s intentos=%lu lcd_err=%lu\r\n",
                    (unsigned long)nowMs, Safe_StateName(),
                    (unsigned long)Safe_Attempts(), (unsigned long)Lcd_ErrorCount());
    }

    /* Eco de lo que llegue por la UART */
    while (Uart_ReadByte(&b))
    {
        char e[2];

        e[0] = (char)b;
        e[1] = '\0';
        Uart_Puts(e);
    }
    Uart_TxService();
}
