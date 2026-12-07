#ifndef BUZZER_APP_H
#define BUZZER_APP_H

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    BUZ_KEY = 0,      /* pitido corto por tecla */
    BUZ_OPEN,         /* acorde ascendente al abrir */
    BUZ_WRONG,        /* tono grave por PIN incorrecto */
    BUZ_ALARM,        /* alarma de dos tonos, se repite hasta Buzzer_Stop() */
    BUZ_CLOSE,        /* dos notas descendentes al cerrar */
    BUZ_SAVED         /* PIN guardado */
} buzzer_sound_t;

/* La frecuencia la genera CTIMER1: una interrupcion de comparacion conmuta el pin.
   La secuencia de notas la avanza Buzzer_Service cada milisegundo, sin esperas. */
void Buzzer_Init(void);
void Buzzer_Service(uint32_t nowMs);
void Buzzer_Play(buzzer_sound_t sound, uint32_t nowMs);
void Buzzer_Stop(void);
bool Buzzer_IsPlaying(void);

#endif
