#ifndef KEYPAD_APP_H_
#define KEYPAD_APP_H_

#include <stdint.h>
#include <stdbool.h>

void     Keypad_Init(void);
bool     Keypad_Service(uint32_t nowMs);   /* true cuando hay una tecla nueva */
char     Keypad_LastKey(void);
uint32_t Keypad_PressCount(void);

#endif /* KEYPAD_APP_H_ */
