#include <stdbool.h>
#include <stdio.h>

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

/* Reaccion minima a los eventos: sonido y LEDs. La LCD y la matriz llegan en la siguiente etapa. */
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

/* MAIN TEMPORAL de prueba de la logica en la placa. Se reemplaza por el main definitivo. */
int main(void)
{
    uint32_t last = 0U;
    uint32_t lastBlink = 0U;
    uint32_t clk;
    uint8_t  b;
    bool     blinkOn = false;
    safe_state_t prev = SAFE_LOCKED;

    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitBootPeripherals();
    BOARD_InitDebugConsole();

    clk = Tick_Init();
    Uart_Init();
    Sw2_Init();
    Keypad_Init();
    (void)Temp_Init();
    Lcd_Init();
    Leds_Init();
    Max7219_Init();
    Buzzer_Init();
    Safe_Init(Tick_GetMs());

    Leds_Set(false, true);

    Uart_Printf("Caja fuerte: prueba de la logica. CTIMER0=%lu Hz\r\n", (unsigned long)clk);
    Uart_Printf("PIN de fabrica 1234. # confirma, * borra. Abierta: A cambia PIN, B cierra. SW2 cierra.\r\n");
    Uart_Printf("3 PIN incorrectos = alarma de %u s sin respuesta a teclas ni SW2.\r\n", (unsigned)(APP_ALARM_MS / 1000U));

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

        /* LEDs segun el estado */
        if (Safe_State() == SAFE_ALARM)
        {
            if (Time_Due(now, &lastBlink, APP_ALARM_BLINK_MS))
            {
                blinkOn = !blinkOn;
                Leds_Set(false, blinkOn);
            }
        }
        else if (Safe_State() != prev)
        {
            if (Safe_State() == SAFE_LOCKED)
            {
                Leds_Set(false, true);
            }
            else
            {
                Leds_Set(true, false);
            }
        }
        else
        {
            /* sin cambio de estado */
        }
        prev = Safe_State();

        if (Time_Due(now, &last, 1000U))
        {
            Uart_Printf("ms=%lu  estado=%s  intentos=%lu  alarma=%lus  autocierre=%lus\r\n", (unsigned long)now,
                        Safe_StateName(), (unsigned long)Safe_Attempts(),
                        (unsigned long)Safe_AlarmLeftS(now), (unsigned long)Safe_OpenLeftS(now));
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
