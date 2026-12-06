#ifndef MAX7219_APP_H
#define MAX7219_APP_H

#include <stdint.h>
#include <stdbool.h>

/* Driver propio del MAX7219 (matriz 8x8) por tres GPIO: DIN, CLK y CS.
   Sin esperas bloqueantes: cada llamada a Max7219_Service envia como maximo un
   dato de 16 bits (unos pocos microsegundos). */
void Max7219_Init(void);
void Max7219_Service(uint32_t nowMs);

/* Dibuja 8 filas (bit 7 = columna izquierda). Solo envia las filas que cambiaron. */
bool Max7219_Draw(const uint8_t rows[8]);

#endif
