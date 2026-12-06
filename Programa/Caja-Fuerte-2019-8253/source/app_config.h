#ifndef APP_CONFIG_H
#define APP_CONFIG_H

#include "board.h"
#include "fsl_device_registers.h"

/* ===== UART de la consola (MCU-Link): P0_2 RX, P0_3 TX ===== */
#define APP_UART              LPUART0
#define APP_UART_IRQn         LPUART0_IRQn
#define APP_UART_IRQHandler   LPUART0_IRQHandler

/* ===== SW2: cierra la caja, P1_7, activo en bajo, pull-up ===== */
#define APP_SW2_GPIO          GPIO1
#define APP_SW2_PORT          PORT1
#define APP_SW2_PIN           7U
#define APP_SW2_IRQn          GPIO1_IRQn
#define APP_SW2_IRQHandler    GPIO1_IRQHandler

/* ===== I2C: LCD (PCF8574) y P3T1755 en el mismo bus, LPI2C0 (P0_16 SDA, P0_17 SCL) ===== */
#define APP_I2C_ADDR_TEMP     0x48U
#define APP_TEMP_FALLBACK_C   20

/* ===== Base de tiempo de 1 ms ===== */
#define APP_TICK_TIMER        CTIMER0
#define APP_TICK_IRQn         CTIMER0_IRQn

#define APP_KEY_DEBOUNCE_MS   20U

/* ===== Teclado 4x4 (pines fijos en keypad_app.c) =====
   Filas:    P2_17 (J8 pin 8), P0_18 (15), P0_20 (17), P0_22 (19)
   Columnas: P2_0 (J8 pin 21), P4_2 (23), P4_4 (25), P4_6 (27)             */

/* ===== MAX7219 (matriz 8x8), tres GPIO ===== */
#define APP_MAX_DIN_GPIO      GPIO2     /* P2_1,  J8 pin 22 */
#define APP_MAX_DIN_PORT      PORT2
#define APP_MAX_DIN_PIN       1U
#define APP_MAX_CLK_GPIO      GPIO4     /* P4_3,  J8 pin 24 */
#define APP_MAX_CLK_PORT      PORT4
#define APP_MAX_CLK_PIN       3U
#define APP_MAX_CS_GPIO       GPIO4     /* P4_5,  J8 pin 26 */
#define APP_MAX_CS_PORT       PORT4
#define APP_MAX_CS_PIN        5U

/* ===== Buzzer pasivo: P4_7 (J8 pin 28), lo conmuta CTIMER1 por interrupcion ===== */
#define APP_BUZ_GPIO          GPIO4
#define APP_BUZ_PORT          PORT4
#define APP_BUZ_PIN           7U
#define APP_BUZ_TIMER         CTIMER1

/* ===== LEDs indicadores ===== */
#define APP_LEDG_GPIO         GPIO3     /* verde: P3_22, J8 pin 6 */
#define APP_LEDG_PORT         PORT3
#define APP_LEDG_PIN          22U
#define APP_LEDR_GPIO         GPIO2     /* rojo: P2_5, J4 pin 4 */
#define APP_LEDR_PORT         PORT2
#define APP_LEDR_PIN          5U

#endif /* APP_CONFIG_H */
