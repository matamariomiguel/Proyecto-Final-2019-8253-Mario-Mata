#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "../Programa/Caja-Fuerte-2019-8253/source/safe_logic.h"

static int fails = 0;
#define CHECK(c, msg) do { if (!(c)) { printf("FALLA: %s\n", msg); fails++; } else { printf("ok: %s\n", msg); } } while (0)

static uint32_t now = 0U;
static void Type(const char *s) { while (*s) { Safe_Key(*s++, now); now += 50U; Safe_Service(now); } }
static int CountEv(safe_event_t want)
{
    safe_event_t e; int n = 0;
    while (Safe_TakeEvent(&e)) { if (e == want) { n++; } }
    return n;
}
static void Drain(void) { safe_event_t e; while (Safe_TakeEvent(&e)) {} }

int main(void)
{
    Safe_Init(now);
    CHECK(Safe_State() == SAFE_LOCKED, "arranca bloqueada");

    /* PIN correcto */
    Type("1234#");
    CHECK(Safe_State() == SAFE_OPEN, "PIN 1234 + # abre");
    Safe_Init(now);

    /* PIN incorrecto una vez */
    Type("1111#");
    CHECK(Safe_State() == SAFE_LOCKED && Safe_Attempts() == 1U && Safe_EntryLen() == 0U, "1 error: INT 1/3 y se borra lo escrito");
    Drain();

    /* 5 digitos: el quinto se ignora */
    Type("12345");
    CHECK(Safe_EntryLen() == 4U, "maximo 4 digitos");
    Type("*");
    CHECK(Safe_EntryLen() == 0U, "* borra");

    /* PIN incompleto con # cuenta como error */
    Type("12#");
    CHECK(Safe_Attempts() == 2U, "PIN incompleto cuenta como error");
    Drain();

    /* tercer error: alarma */
    Type("9999#");
    CHECK(Safe_State() == SAFE_ALARM, "3 errores seguidos: alarma");
    CHECK(Safe_AlarmLeftS(now) == 15U || Safe_AlarmLeftS(now) == 14U, "cuenta regresiva ~15 s");
    Drain();

    /* teclas ignoradas durante la alarma, incluso el PIN correcto */
    Type("1234#");
    CHECK(Safe_State() == SAFE_ALARM && Safe_EntryLen() == 0U, "teclas ignoradas en alarma");
    Safe_Sw2(now);
    CHECK(Safe_State() == SAFE_ALARM, "SW2 no cancela la alarma");
    now += 14000U; Safe_Service(now);
    CHECK(Safe_State() == SAFE_ALARM, "sigue en alarma antes de 15 s");
    now += 1500U; Safe_Service(now);
    CHECK(Safe_State() == SAFE_LOCKED && Safe_Attempts() == 0U, "a los 15 s vuelve a bloqueada con intentos en 0");
    CHECK(CountEv(SAFE_EV_ALARM_END) == 1, "evento fin de alarma");

    /* cambio de PIN */
    Type("1234#");
    CHECK(Safe_State() == SAFE_OPEN, "abre otra vez");
    Type("A");
    CHECK(Safe_State() == SAFE_CHANGE, "A inicia cambio de PIN");
    Type("12#");
    CHECK(Safe_State() == SAFE_CHANGE, "PIN nuevo incompleto no se guarda");
    Type("*5678#");
    CHECK(Safe_State() == SAFE_OPEN, "PIN nuevo guardado");
    Type("B");
    CHECK(Safe_State() == SAFE_LOCKED, "B cierra");
    Drain();
    Type("1234#");
    CHECK(Safe_State() == SAFE_LOCKED && Safe_Attempts() == 1U, "el PIN anterior ya no abre");
    Type("5678#");
    CHECK(Safe_State() == SAFE_OPEN, "el PIN nuevo abre");

    /* B cancela el cambio */
    Type("A");
    Type("B");
    CHECK(Safe_State() == SAFE_OPEN, "B en cambio de PIN cancela y sigue abierta");

    /* SW2 cierra al instante */
    Safe_Sw2(now);
    CHECK(Safe_State() == SAFE_LOCKED, "SW2 cierra al instante");
    Drain();

    /* cierre automatico a los 10 s */
    Type("5678#");
    CHECK(Safe_State() == SAFE_OPEN, "abierta");
    now += 9000U; Safe_Service(now);
    CHECK(Safe_State() == SAFE_OPEN, "sigue abierta a los 9 s");
    Type("7");   /* actividad reinicia el conteo */
    now += 9000U; Safe_Service(now);
    CHECK(Safe_State() == SAFE_OPEN, "la actividad reinicia el conteo");
    now += 1500U; Safe_Service(now);
    CHECK(Safe_State() == SAFE_LOCKED, "se cierra sola a los 10 s sin actividad");
    CHECK(CountEv(SAFE_EV_CLOSE) >= 1, "evento de cierre");

    /* los aciertos reinician el contador de errores */
    Type("0000#");
    CHECK(Safe_Attempts() == 1U, "un error");
    Type("5678#");
    CHECK(Safe_State() == SAFE_OPEN, "abre");
    Type("B");
    Type("0000#");
    CHECK(Safe_Attempts() == 1U, "tras abrir, los intentos empiezan de 0");

    printf("\n%s (%d fallos)\n", fails ? "HAY FALLOS" : "TODO BIEN", fails);
    return fails ? 1 : 0;
}
