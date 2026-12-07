#ifndef SAFE_UI_H
#define SAFE_UI_H

/* Textos de la LCD e iconos de la matriz segun el estado de la caja.
   No toca hardware, asi que se puede probar en el PC. */

#include <stdint.h>

void SafeUi_Lcd(uint32_t nowMs, char line0[17], char line1[17]);
void SafeUi_Icon(uint32_t nowMs, uint8_t rows[8]);
uint8_t SafeUi_RedBlink(uint32_t nowMs);   /* 1 si el LED rojo debe estar encendido en alarma */

#endif
