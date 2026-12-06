#include <stdbool.h>

#include "board.h"
#include "peripherals.h"
#include "pin_mux.h"
#include "clock_config.h"

#include "app_config.h"
#include "app_time.h"
#include "tick_app.h"
#include "uart_app.h"
#include "sw2_app.h"
#include "keypad_app.h"
#include "temp_app.h"

/* MAIN TEMPORAL de prueba de la base (tick, UART, SW2, teclado y sensor de temperatura).
   Se reemplaza por el main definitivo al integrar la aplicacion. */
int main(void)
{
    uint32_t last = 0U;
    uint32_t clk;
    uint8_t  b;
    bool     tempOk;

    BOARD_InitBootPins();
    BOARD_InitBootClocks();
    BOARD_InitBootPeripherals();
    BOARD_InitDebugConsole();

    clk = Tick_Init();
    Uart_Init();
    Sw2_Init();
    Keypad_Init();
    tempOk = Temp_Init();

    Uart_Printf("Caja fuerte: prueba de base. CTIMER0=%lu Hz\r\n", (unsigned long)clk);
    Uart_Printf("I2C P3T1755: %s\r\n", tempOk ? "responde" : "SIN RESPUESTA");
    Uart_Printf("Presiona SW2, el teclado, o escribe en la terminal (se hace eco).\r\n");

    while (1)
    {
        uint32_t now = Tick_GetMs();

        Temp_Service(now);

        if (Time_Due(now, &last, 1000U))
        {
            int32_t t = Temp_GetCentiC();

            Uart_Printf("ms=%lu  temp=%ld.%02ld C  err=%lu\r\n", (unsigned long)now,
                        (long)(t / 100), (long)(t % 100), (unsigned long)Temp_ErrorCount());
        }

        if (Sw2_Service(now))
        {
            Uart_Printf("SW2 #%lu en %lu ms\r\n", (unsigned long)Sw2_Count(), (unsigned long)now);
        }

        if (Keypad_Service(now))
        {
            Uart_Printf("TECLA: %c (total=%lu)\r\n", Keypad_LastKey(), (unsigned long)Keypad_PressCount());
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
