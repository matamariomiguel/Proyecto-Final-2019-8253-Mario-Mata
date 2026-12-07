#ifndef SAFE_LOGIC_H
#define SAFE_LOGIC_H

/* Logica de la caja fuerte. No toca hardware: recibe teclas, SW2 y el tiempo,
   y entrega eventos para que la capa de aplicacion los muestre y suene. */

#include <stdint.h>
#include <stdbool.h>

typedef enum
{
    SAFE_LOCKED = 0,
    SAFE_OPEN,
    SAFE_CHANGE,
    SAFE_ALARM
} safe_state_t;

typedef enum
{
    SAFE_EV_NONE = 0,
    SAFE_EV_KEY,           /* tecla aceptada (pitido corto) */
    SAFE_EV_CLEAR,         /* se borro lo escrito con * */
    SAFE_EV_OPEN,          /* PIN correcto */
    SAFE_EV_WRONG,         /* PIN incorrecto */
    SAFE_EV_ALARM_START,   /* tres PIN incorrectos seguidos */
    SAFE_EV_ALARM_END,     /* termino el bloqueo */
    SAFE_EV_CLOSE,         /* cerrada por B, SW2 o por inactividad */
    SAFE_EV_CHANGE_START,  /* A con la caja abierta */
    SAFE_EV_PIN_SAVED,     /* PIN nuevo guardado */
    SAFE_EV_CHANGE_CANCEL, /* B durante el cambio de PIN */
    SAFE_EV_INVALID        /* # con un PIN nuevo incompleto */
} safe_event_t;

void         Safe_Init(uint32_t nowMs);
void         Safe_Key(char key, uint32_t nowMs);
void         Safe_Sw2(uint32_t nowMs);
void         Safe_Service(uint32_t nowMs);
bool         Safe_TakeEvent(safe_event_t *ev);

safe_state_t Safe_State(void);
const char  *Safe_StateName(void);
uint32_t     Safe_EntryLen(void);
uint32_t     Safe_Attempts(void);
uint32_t     Safe_AlarmLeftS(uint32_t nowMs);   /* segundos que faltan, redondeado hacia arriba */
uint32_t     Safe_OpenLeftS(uint32_t nowMs);

#endif
