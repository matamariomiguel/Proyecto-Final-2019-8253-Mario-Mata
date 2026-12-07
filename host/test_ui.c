#include <stdio.h>
#include "../Programa/Caja-Fuerte-2019-8253/source/safe_logic.h"
#include "../Programa/Caja-Fuerte-2019-8253/source/safe_ui.h"

static uint32_t now = 0U;
static void Type(const char *s) { while (*s) { Safe_Key(*s++, now); now += 50U; Safe_Service(now); } }
static void Show(const char *t)
{
    char a[17], b[17]; uint8_t r[8]; int i, j;
    SafeUi_Lcd(now, a, b); SafeUi_Icon(now, r);
    printf("--- %s\n[%-16s]\n[%-16s]\n", t, a, b);
    for (i = 0; i < 8; i++) { for (j = 7; j >= 0; j--) putchar(((r[i] >> j) & 1) ? '#' : '.'); putchar('\n'); }
}
int main(void)
{
    Safe_Init(0);
    Show("bloqueada"); Type("12"); Show("bloqueada, 2 digitos");
    Type("9#"); Type("1111#"); Show("tras 1 error");
    Type("1111#"); Type("2222#"); Show("alarma (X visible)");
    now += 250; Show("alarma 250 ms despues (parpadeo)");
    now += 15000; Safe_Service(now); Type("1234#"); Show("abierta");
    Type("A"); Type("56"); Show("cambio de PIN, 2 digitos");
    return 0;
}
