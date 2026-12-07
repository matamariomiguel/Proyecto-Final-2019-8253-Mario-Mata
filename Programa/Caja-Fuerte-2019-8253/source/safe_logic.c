#include <string.h>

#include "safe_logic.h"
#include "app_params.h"

#define EV_Q_SIZE 16U

static safe_state_t s_state = SAFE_LOCKED;
static char         s_pin[APP_PIN_LEN + 1U] = APP_PIN_DEFAULT;
static char         s_entry[APP_PIN_LEN + 1U];
static uint32_t     s_len = 0U;
static uint32_t     s_attempts = 0U;
static uint32_t     s_alarmStart = 0U;
static uint32_t     s_lastAct = 0U;

static safe_event_t s_q[EV_Q_SIZE];
static uint32_t     s_qHead = 0U;
static uint32_t     s_qCount = 0U;

static void Push(safe_event_t ev)
{
    if (s_qCount < EV_Q_SIZE)
    {
        s_q[(s_qHead + s_qCount) % EV_Q_SIZE] = ev;
        s_qCount++;
    }
}

static void ClearEntry(void)
{
    s_len = 0U;
    memset(s_entry, 0, sizeof(s_entry));
}

static void GoLocked(void)
{
    s_state = SAFE_LOCKED;
    ClearEntry();
}

void Safe_Init(uint32_t nowMs)
{
    (void)strcpy(s_pin, APP_PIN_DEFAULT);
    s_attempts = 0U;
    s_alarmStart = 0U;
    s_lastAct = nowMs;
    s_qHead = 0U;
    s_qCount = 0U;
    GoLocked();
}

static void AddDigit(char k)
{
    if (s_len < APP_PIN_LEN)
    {
        s_entry[s_len] = k;
        s_len++;
        s_entry[s_len] = '\0';
        Push(SAFE_EV_KEY);
    }
}

static void KeyLocked(char k, uint32_t nowMs)
{
    if ((k >= '0') && (k <= '9'))
    {
        AddDigit(k);
    }
    else if (k == '*')
    {
        ClearEntry();
        Push(SAFE_EV_CLEAR);
    }
    else if (k == '#')
    {
        bool good = (s_len == APP_PIN_LEN) && (strcmp(s_entry, s_pin) == 0);

        ClearEntry();
        if (good)
        {
            s_attempts = 0U;
            s_state = SAFE_OPEN;
            s_lastAct = nowMs;
            Push(SAFE_EV_OPEN);
        }
        else
        {
            s_attempts++;
            if (s_attempts >= APP_MAX_ATTEMPTS)
            {
                s_state = SAFE_ALARM;
                s_alarmStart = nowMs;
                Push(SAFE_EV_ALARM_START);
            }
            else
            {
                Push(SAFE_EV_WRONG);
            }
        }
    }
    else
    {
        /* A, B, C, D: sin efecto con la caja cerrada */
    }
}

static void KeyOpen(char k, uint32_t nowMs)
{
    s_lastAct = nowMs;
    if (k == 'A')
    {
        ClearEntry();
        s_state = SAFE_CHANGE;
        Push(SAFE_EV_CHANGE_START);
    }
    else if (k == 'B')
    {
        GoLocked();
        Push(SAFE_EV_CLOSE);
    }
    else
    {
        /* otras teclas solo cuentan como actividad */
    }
}

static void KeyChange(char k, uint32_t nowMs)
{
    s_lastAct = nowMs;
    if ((k >= '0') && (k <= '9'))
    {
        AddDigit(k);
    }
    else if (k == '*')
    {
        ClearEntry();
        Push(SAFE_EV_CLEAR);
    }
    else if (k == '#')
    {
        if (s_len == APP_PIN_LEN)
        {
            (void)strcpy(s_pin, s_entry);
            ClearEntry();
            s_state = SAFE_OPEN;
            Push(SAFE_EV_PIN_SAVED);
        }
        else
        {
            Push(SAFE_EV_INVALID);
        }
    }
    else if (k == 'B')
    {
        ClearEntry();
        s_state = SAFE_OPEN;
        Push(SAFE_EV_CHANGE_CANCEL);
    }
    else
    {
        /* A, C, D: sin efecto */
    }
}

void Safe_Key(char key, uint32_t nowMs)
{
    switch (s_state)
    {
    case SAFE_LOCKED: KeyLocked(key, nowMs); break;
    case SAFE_OPEN:   KeyOpen(key, nowMs);   break;
    case SAFE_CHANGE: KeyChange(key, nowMs); break;
    default:          break;   /* ALARM: las teclas se ignoran */
    }
}

void Safe_Sw2(uint32_t nowMs)
{
    (void)nowMs;
    if ((s_state == SAFE_OPEN) || (s_state == SAFE_CHANGE))
    {
        GoLocked();
        Push(SAFE_EV_CLOSE);
    }
}

void Safe_Service(uint32_t nowMs)
{
    if (s_state == SAFE_ALARM)
    {
        if ((uint32_t)(nowMs - s_alarmStart) >= APP_ALARM_MS)
        {
            s_attempts = 0U;
            GoLocked();
            Push(SAFE_EV_ALARM_END);
        }
    }
    else if ((s_state == SAFE_OPEN) || (s_state == SAFE_CHANGE))
    {
        if ((uint32_t)(nowMs - s_lastAct) >= APP_AUTOCLOSE_MS)
        {
            GoLocked();
            Push(SAFE_EV_CLOSE);
        }
    }
    else
    {
        /* bloqueada: nada que hacer */
    }
}

bool Safe_TakeEvent(safe_event_t *ev)
{
    if (s_qCount == 0U)
    {
        return false;
    }
    *ev = s_q[s_qHead];
    s_qHead = (s_qHead + 1U) % EV_Q_SIZE;
    s_qCount--;
    return true;
}

safe_state_t Safe_State(void) { return s_state; }
uint32_t Safe_EntryLen(void)  { return s_len; }
uint32_t Safe_Attempts(void)  { return s_attempts; }

const char *Safe_StateName(void)
{
    switch (s_state)
    {
    case SAFE_LOCKED: return "BLOQUEADA";
    case SAFE_OPEN:   return "ABIERTA";
    case SAFE_CHANGE: return "CAMBIO PIN";
    default:          return "ALARMA";
    }
}

static uint32_t LeftS(uint32_t total, uint32_t elapsed)
{
    uint32_t left;

    if (elapsed >= total)
    {
        return 0U;
    }
    left = total - elapsed;
    return (left + 999U) / 1000U;
}

uint32_t Safe_AlarmLeftS(uint32_t nowMs)
{
    return (s_state == SAFE_ALARM) ? LeftS(APP_ALARM_MS, (uint32_t)(nowMs - s_alarmStart)) : 0U;
}

uint32_t Safe_OpenLeftS(uint32_t nowMs)
{
    return ((s_state == SAFE_OPEN) || (s_state == SAFE_CHANGE)) ? LeftS(APP_AUTOCLOSE_MS, (uint32_t)(nowMs - s_lastAct)) : 0U;
}
