#ifndef SW2_APP_H
#define SW2_APP_H

#include <stdint.h>
#include <stdbool.h>

void     Sw2_Init(void);
bool     Sw2_Service(uint32_t nowMs);   /* true una vez por pulsacion valida */
uint32_t Sw2_Count(void);

#endif
