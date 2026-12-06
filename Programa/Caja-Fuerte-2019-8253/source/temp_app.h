#ifndef TEMP_APP_H
#define TEMP_APP_H

#include <stdint.h>
#include <stdbool.h>

/* Inicializa LPI2C0 (P0_16 SDA, P0_17 SCL) y configura el P3T1755 a 12 bits.
   Devuelve false si el sensor no responde. */
bool     Temp_Init(void);

/* Lectura periodica cada 1 s, sin bloquear. Llamar desde el main. */
void     Temp_Service(uint32_t nowMs);

/* Temperatura en centesimas de grado (2534 = 25.34 C).
   Si nunca hubo una lectura valida devuelve el valor de respaldo. */
int32_t  Temp_GetCentiC(void);
bool     Temp_IsValid(void);
uint32_t Temp_ErrorCount(void);

#endif
