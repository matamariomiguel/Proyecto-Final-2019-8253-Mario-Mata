#include <stdarg.h>
#include <stdio.h>
#include <string.h>

#include "app_config.h"
#include "uart_app.h"
#include "fsl_lpuart.h"
#include "fsl_clock.h"

/* ===== Buffer circular de recepcion (potencia de 2) ===== */
#define RX_SIZE   256U
#define RX_MASK   (RX_SIZE - 1U)

/* ===== Cola de transmision (potencia de 2) ===== */
#define TX_SIZE   1024U
#define TX_MASK   (TX_SIZE - 1U)

#define TX_BYTES_PER_CALL   16U
#define PRINTF_BUF_SIZE     160U

static uint8_t           s_rx[RX_SIZE];   /* head lo escribe la ISR, tail lo mueve main */
static uint8_t           s_tx[TX_SIZE];   /* solo se toca desde main */

static volatile uint32_t s_rxHead = 0U;
static volatile uint32_t s_rxTail = 0U;
static volatile uint32_t s_rxOverrun = 0U;   /* desbordes del hardware */
static volatile uint32_t s_rxLost = 0U;      /* bytes perdidos por buffer lleno */
static volatile bool     s_rxLostFlag = false;

static uint32_t          s_txHead = 0U;
static uint32_t          s_txTail = 0U;
static uint32_t          s_txDrop = 0U;

void Uart_Init(void)
{
    lpuart_config_t cfg;

    /* Pines P0_2 (RX) y P0_3 (TX): funcion alterna 2 (LPUART0), RX con pull-up */
    CLOCK_EnableClock(kCLOCK_GatePORT0);
    PORT0->PCR[2] = PORT_PCR_MUX(2U) | PORT_PCR_IBE(1U) | PORT_PCR_PE(1U) | PORT_PCR_PS(1U);
    PORT0->PCR[3] = PORT_PCR_MUX(2U) | PORT_PCR_IBE(1U);

    LPUART_GetDefaultConfig(&cfg);
    cfg.baudRate_Bps = BOARD_DEBUG_UART_BAUDRATE;
    cfg.enableTx = true;
    cfg.enableRx = true;

    (void)LPUART_Init(APP_UART, &cfg, BOARD_DEBUG_UART_CLK_FREQ);

    LPUART_EnableInterrupts(APP_UART,
        (uint32_t)kLPUART_RxDataRegFullInterruptEnable |
        (uint32_t)kLPUART_RxOverrunInterruptEnable);
    (void)EnableIRQ(APP_UART_IRQn);
}

/* ---------------- Recepcion ---------------- */

void APP_UART_IRQHandler(void)
{
    uint32_t flags = LPUART_GetStatusFlags(APP_UART);

    if ((flags & (uint32_t)kLPUART_RxOverrunFlag) != 0U)
    {
        LPUART_ClearStatusFlags(APP_UART, (uint32_t)kLPUART_RxOverrunFlag);
        s_rxOverrun++;
        s_rxLostFlag = true;
    }

    while ((LPUART_GetStatusFlags(APP_UART) & (uint32_t)kLPUART_RxDataRegFullFlag) != 0U)
    {
        uint8_t  b    = LPUART_ReadByte(APP_UART);
        uint32_t next = (s_rxHead + 1U) & RX_MASK;

        if (next != s_rxTail)
        {
            s_rx[s_rxHead] = b;
            s_rxHead = next;
        }
        else
        {
            s_rxLost++;
            s_rxLostFlag = true;
        }
    }

    __DSB();
}

bool Uart_ReadByte(uint8_t *byte)
{
    if (s_rxTail == s_rxHead)
    {
        return false;
    }

    *byte = s_rx[s_rxTail];
    s_rxTail = (s_rxTail + 1U) & RX_MASK;
    return true;
}

bool Uart_TakeRxLost(void)
{
    bool v = s_rxLostFlag;
    s_rxLostFlag = false;
    return v;
}

uint32_t Uart_RxOverrunCount(void)
{
    return s_rxOverrun;
}

uint32_t Uart_RxLostCount(void)
{
    return s_rxLost;
}

/* ---------------- Transmision ---------------- */

void Uart_Puts(const char *s)
{
    if (s == NULL)
    {
        return;
    }

    while (*s != '\0')
    {
        uint32_t used = (s_txHead - s_txTail) & TX_MASK;

        if (used >= (TX_SIZE - 1U))
        {
            s_txDrop++;      /* cola llena: se descarta, nunca se bloquea */
        }
        else
        {
            s_tx[s_txHead] = (uint8_t)*s;
            s_txHead = (s_txHead + 1U) & TX_MASK;
        }
        s++;
    }
}

void Uart_Printf(const char *fmt, ...)
{
    char buf[PRINTF_BUF_SIZE];
    va_list ap;

    va_start(ap, fmt);
    (void)vsnprintf(buf, sizeof(buf), fmt, ap);
    va_end(ap);

    Uart_Puts(buf);
}

void Uart_TxService(void)
{
    uint32_t n = 0U;

    while ((s_txTail != s_txHead) && (n < TX_BYTES_PER_CALL) &&
           ((LPUART_GetStatusFlags(APP_UART) & (uint32_t)kLPUART_TxDataRegEmptyFlag) != 0U))
    {
        LPUART_WriteByte(APP_UART, s_tx[s_txTail]);
        s_txTail = (s_txTail + 1U) & TX_MASK;
        n++;
    }
}

uint32_t Uart_TxDropCount(void)
{
    return s_txDrop;
}
