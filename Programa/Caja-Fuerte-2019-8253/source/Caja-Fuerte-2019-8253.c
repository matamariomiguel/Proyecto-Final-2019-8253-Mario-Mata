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

/* MAIN TEMPORAL de prueba de la base (tick, UART, SW2, teclado, sensor, LCD y LEDs).
   Se reemplaza por el main definitivo al integrar la aplicacion. */
int main(void)
{
    uint32_t last = 0U;
    uint32_t lastLcd = 0U;
    uint32_t lastBlink = 0U;
    uint32_t clk;
    uint8_t  b;
    char     lastKey = '-';
    bool     tempOk;
    bool     blink = false;
    bool     blinkOn = false;

    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitBootPeripherals();
    BOARD_InitDebugConsole();

    clk = Tick_Init();
    Uart_Init();
    Sw2_Init();
    Keypad_Init();
    tempOk = Temp_Init();      /* inicia el I2C que usa tambien la LCD */
    Lcd_Init();
    Leds_Init();

    Uart_Printf("Caja fuerte: prueba de base. CTIMER0=%lu Hz\r\n", (unsigned long)clk);
    Uart_Printf("I2C P3T1755: %s\r\n", tempOk ? "responde" : "SIN RESPUESTA");
    if (Lcd_Address() != 0U)
    {
        Uart_Printf("LCD I2C: responde en 0x%02X\r\n", (unsigned)Lcd_Address());
    }
    else
    {
        Uart_Printf("LCD I2C: NO RESPONDE (revisa SDA/SCL, GND y 5V)\r\n");
    }
    Uart_Printf("LEDs: A=verde B=rojo C=ambos D=ninguno *=rojo parpadea. SW2 apaga todo.\r\n");

    while (1)
    {
        uint32_t now = Tick_GetMs();

        Temp_Service(now);
        Lcd_Service(now);

        if (blink && Time_Due(now, &lastBlink, APP_ALARM_BLINK_MS))
        {
            blinkOn = !blinkOn;
            Leds_Set(false, blinkOn);
        }

        if (Time_Due(now, &lastLcd, 500U))
        {
            char l0[20];
            char l1[20];
            int32_t t = Temp_GetCentiC();

            (void)snprintf(l0, sizeof(l0), "Caja fuerte %lus", (unsigned long)(now / 1000U));
            (void)snprintf(l1, sizeof(l1), "T=%ld.%01ldC Tecla:%c", (long)(t / 100),
                           (long)((t % 100) / 10), lastKey);
            (void)Lcd_Print(0U, l0);
            (void)Lcd_Print(1U, l1);
        }

        if (Time_Due(now, &last, 1000U))
        {
            int32_t t = Temp_GetCentiC();

            Uart_Printf("ms=%lu  temp=%ld.%02ld C  err=%lu  lcd_err=%lu\r\n", (unsigned long)now,
                        (long)(t / 100), (long)(t % 100), (unsigned long)Temp_ErrorCount(),
                        (unsigned long)Lcd_ErrorCount());
        }

        if (Sw2_Service(now))
        {
            blink = false;
            Leds_Set(false, false);
            Uart_Printf("SW2 #%lu en %lu ms: LEDs apagados\r\n", (unsigned long)Sw2_Count(), (unsigned long)now);
        }

        if (Keypad_Service(now))
        {
            lastKey = Keypad_LastKey();
            Uart_Printf("TECLA: %c (total=%lu)\r\n", lastKey, (unsigned long)Keypad_PressCount());

            if (lastKey == 'A')
            {
                blink = false;
                Leds_Set(true, false);
                Uart_Printf("LED: verde\r\n");
            }
            else if (lastKey == 'B')
            {
                blink = false;
                Leds_Set(false, true);
                Uart_Printf("LED: rojo\r\n");
            }
            else if (lastKey == 'C')
            {
                blink = false;
                Leds_Set(true, true);
                Uart_Printf("LED: ambos\r\n");
            }
            else if (lastKey == 'D')
            {
                blink = false;
                Leds_Set(false, false);
                Uart_Printf("LED: ninguno\r\n");
            }
            else if (lastKey == '*')
            {
                blink = true;
                lastBlink = now;
                Uart_Printf("LED: rojo parpadeando\r\n");
            }
            else
            {
                /* otras teclas: sin accion */
            }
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
