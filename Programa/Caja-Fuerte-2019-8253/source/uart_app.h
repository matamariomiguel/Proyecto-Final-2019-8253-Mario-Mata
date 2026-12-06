#ifndef UART_APP_H
#define UART_APP_H

#include <stdint.h>
#include <stdbool.h>

void     Uart_Init(void);

/* Recepcion (ISR -> buffer circular de 256 bytes) */
bool     Uart_ReadByte(uint8_t *byte);
bool     Uart_TakeRxLost(void);
uint32_t Uart_RxOverrunCount(void);
uint32_t Uart_RxLostCount(void);

/* Transmision (cola de 1024 bytes, no bloqueante) */
void     Uart_Puts(const char *s);
void     Uart_Printf(const char *fmt, ...);
void     Uart_TxService(void);
uint32_t Uart_TxDropCount(void);

#endif
