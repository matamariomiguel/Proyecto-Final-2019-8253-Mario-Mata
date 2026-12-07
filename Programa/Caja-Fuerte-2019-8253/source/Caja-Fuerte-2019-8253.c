#include <stdbool.h>
#include <stdio.h>
#include <string.h>

#include "board.h"
#include "peripherals.h"
#include "pin_mux.h"
#include "clock_config.h"

#include "app_config.h"
#include "app_params.h"
#include "app_time.h"
#include "tick_app.h"
#include "uart_app.h"
#include "sw2_app.h"
#include "keypad_app.h"
#include "temp_app.h"
#include "lcd_app.h"
#include "leds_app.h"
#include "max7219_app.h"
#include "buzzer_app.h"
#include "safe_logic.h"
#include "safe_ui.h"

static const char *EventName(safe_event_t ev)
{
    switch (ev)
    {
    case SAFE_EV_KEY:          return "tecla aceptada";
    case SAFE_EV_CLEAR:        return "borrado con *";
    case SAFE_EV_OPEN:         return "PIN CORRECTO: abierta";
    case SAFE_EV_WRONG:        return "PIN INCORRECTO";
    case SAFE_EV_ALARM_START:  return "ALARMA 15 s";
    case SAFE_EV_ALARM_END:    return "fin de la alarma";
    case SAFE_EV_CLOSE:        return "caja cerrada";
    case SAFE_EV_CHANGE_START: return "cambio de PIN";
    case SAFE_EV_PIN_SAVED:    return "PIN nuevo guardado";
    case SAFE_EV_CHANGE_CANCEL:return "cambio cancelado";
    case SAFE_EV_INVALID:      return "PIN nuevo incompleto";
    default:                   return "?";
    }
}

static void React(safe_event_t ev, uint32_t now)
{
    switch (ev)
    {
    case SAFE_EV_KEY:           Buzzer_Play(BUZ_KEY, now);   break;
    case SAFE_EV_CLEAR:         Buzzer_Play(BUZ_KEY, now);   break;
    case SAFE_EV_OPEN:          Buzzer_Play(BUZ_OPEN, now);  break;
    case SAFE_EV_WRONG:         Buzzer_Play(BUZ_WRONG, now); break;
    case SAFE_EV_ALARM_START:   Buzzer_Play(BUZ_ALARM, now); break;
    case SAFE_EV_ALARM_END:     Buzzer_Stop();               break;
    case SAFE_EV_CLOSE:         Buzzer_Play(BUZ_CLOSE, now); break;
    case SAFE_EV_CHANGE_START:  Buzzer_Play(BUZ_KEY, now);   break;
    case SAFE_EV_PIN_SAVED:     Buzzer_Play(BUZ_SAVED, now); break;
    case SAFE_EV_CHANGE_CANCEL: Buzzer_Play(BUZ_CLOSE, now); break;
    case SAFE_EV_INVALID:       Buzzer_Play(BUZ_WRONG, now); break;
    default:                    break;
    }
}

/* LEDs segun el estado: rojo = bloqueada, verde = abierta, rojo parpadeando = alarma */
static void UpdateLeds(uint32_t now)
{
    switch (Safe_State())
    {
    case SAFE_OPEN:
    case SAFE_CHANGE:
        Leds_Set(true, false);
        break;
    case SAFE_ALARM:
        Leds_Set(false, SafeUi_RedBlink(now) != 0U);
        break;
    default:
        Leds_Set(false, true);
        break;
    }
}

/* MAIN TEMPORAL de prueba de la interfaz (logica + LCD + matriz + LEDs + buzzer).
   Se reemplaza por el main definitivo al integrar la aplicacion. */
int main(void)
{
    uint32_t last = 0U;
    uint32_t lastLcd = 0U;
    uint32_t lastMatrix = 0U;
    uint32_t clk;
    uint8_t  b;
    char     shown0[17] = "";
    char     shown1[17] = "";

    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitBootPeripherals();
    BOARD_InitDebugConsole();

    clk = Tick_Init();
    Uart_Init();
    Sw2_Init();
    Keypad_Init();
    (void)Temp_Init();         /* inicia el I2C que usa tambien la LCD */
    Lcd_Init();
    Leds_Init();
    Max7219_Init();
    Buzzer_Init();
    Safe_Init(Tick_GetMs());

    Uart_Printf("Caja fuerte: prueba de la interfaz. CTIMER0=%lu Hz\r\n", (unsigned long)clk);
    Uart_Printf("PIN de fabrica 1234. # confirma, * borra. Abierta: A cambia PIN, B cierra. SW2 cierra.\r\n");

    while (1)
    {
        uint32_t now = Tick_GetMs();
        safe_event_t ev;

        Buzzer_Service(now);
        Max7219_Service(now);
        Lcd_Service(now);
        Temp_Service(now);

        if (Sw2_Service(now))
        {
            Uart_Printf("SW2 en %lu ms\r\n", (unsigned long)now);
            Safe_Sw2(now);
        }

        if (Keypad_Service(now))
        {
            char k = Keypad_LastKey();

            Uart_Printf("TECLA %c\r\n", k);
            Safe_Key(k, now);
        }

        Safe_Service(now);

        while (Safe_TakeEvent(&ev))
        {
            Uart_Printf("EVENTO: %s  -> estado=%s  escrito=%lu  intentos=%lu\r\n", EventName(ev),
                        Safe_StateName(), (unsigned long)Safe_EntryLen(), (unsigned long)Safe_Attempts());
            React(ev, now);
        }

        UpdateLeds(now);

        /* LCD: solo se reescribe si el texto cambio */
        if (Time_Due(now, &lastLcd, APP_LCD_PERIOD_MS))
        {
            char l0[17];
            char l1[17];

            SafeUi_Lcd(now, l0, l1);
            if (strcmp(l0, shown0) != 0)
            {
                if (Lcd_Print(0U, l0))
                {
                    (void)strcpy(shown0, l0);
                }
            }
            if (strcmp(l1, shown1) != 0)
            {
                if (Lcd_Print(1U, l1))
                {
                    (void)strcpy(shown1, l1);
                }
            }
        }

        /* Matriz: Max7219_Draw solo envia las filas que cambiaron */
        if (Time_Due(now, &lastMatrix, APP_MATRIX_PERIOD_MS))
        {
            uint8_t rows[8];

            SafeUi_Icon(now, rows);
            (void)Max7219_Draw(rows);
        }

        if (Time_Due(now, &last, 1000U))
        {
            Uart_Printf("ms=%lu  estado=%s  intentos=%lu  alarma=%lus  autocierre=%lus  lcd_err=%lu\r\n",
                        (unsigned long)now, Safe_StateName(), (unsigned long)Safe_Attempts(),
                        (unsigned long)Safe_AlarmLeftS(now), (unsigned long)Safe_OpenLeftS(now),
                        (unsigned long)Lcd_ErrorCount());
        }

        while (Uart_ReadByte(&b))
        {
            char e[2];

            e[0] = (char)b;
            e[1] = '\0';
            Uart_Puts(e);
        }
        Uart_TxService();
    }
}
