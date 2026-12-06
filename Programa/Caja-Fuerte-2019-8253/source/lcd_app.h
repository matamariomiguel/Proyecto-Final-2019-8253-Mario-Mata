#ifndef LCD_APP_H_
#define LCD_APP_H_

#include <stdint.h>
#include <stdbool.h>

void     Lcd_Init(void);                          /* requiere Temp_Init() antes (inicia el I2C) */
void     Lcd_Service(uint32_t nowMs);             /* procesa la cola, un byte por ms */
bool     Lcd_Print(uint8_t row, const char *text);/* row 0 o 1, hasta 16 caracteres */
uint32_t Lcd_ErrorCount(void);                    /* errores del bus I2C */
uint8_t  Lcd_Address(void);                       /* direccion detectada, 0 si no responde */

#endif /* LCD_APP_H_ */
