#include <stdint.h>
#include <stdbool.h>

#include "fsl_device_registers.h"
#include "fsl_clock.h"
#include "fsl_reset.h"
#include "fsl_gpio.h"
#include "fsl_ctimer.h"
#include "fsl_common.h"

#include "app_config.h"
#include "app_time.h"
#include "buzzer_app.h"

typedef struct
{
    uint16_t freqHz;     /* 0 = silencio */
    uint16_t durMs;
} note_t;

/* Todas las notas quedan cerca de la resonancia tipica de un buzzer pasivo (2.5 a 3.8 kHz).
   Los sonidos se distinguen por ritmo y duracion, no por tonos graves que suenan muy bajo. */
static const note_t k_key[]   = { { 3000U, 50U } };
static const note_t k_open[]  = { { 2500U, 100U }, { 3000U, 100U }, { 3500U, 100U }, { 3800U, 300U } };
static const note_t k_wrong[] = { { 2500U, 250U }, { 0U, 80U }, { 2500U, 250U }, { 0U, 80U }, { 2500U, 250U } };
static const note_t k_alarm[] = { { 2700U, 200U }, { 3800U, 200U } };
static const note_t k_close[] = { { 3800U, 120U }, { 3000U, 120U }, { 2500U, 250U } };
static const note_t k_saved[] = { { 3000U, 100U }, { 0U, 50U }, { 3800U, 250U } };

#define COUNT_OF(a) ((uint32_t)(sizeof(a) / sizeof((a)[0])))

static const note_t *s_seq = 0;
static uint32_t      s_len = 0U;
static uint32_t      s_idx = 0U;
static bool          s_loop = false;
static bool          s_playing = false;
static uint32_t      s_noteStart = 0U;

static volatile uint32_t s_half = 250U;    /* medio periodo en us */

/* CTIMER1 cuenta a 1 MHz. Cada coincidencia conmuta el pin y programa la siguiente. */
void CTIMER1_IRQHandler(void)
{
    uint32_t flags = CTIMER_GetStatusFlags(APP_BUZ_TIMER);

    if ((flags & (uint32_t)kCTIMER_Match0Flag) != 0U)
    {
        CTIMER_ClearStatusFlags(APP_BUZ_TIMER, (uint32_t)kCTIMER_Match0Flag);
        GPIO_PortToggle(APP_BUZ_GPIO, (1UL << APP_BUZ_PIN));
        APP_BUZ_TIMER->MR[0] = APP_BUZ_TIMER->MR[0] + s_half;
    }
    SDK_ISR_EXIT_BARRIER;
}

static void ToneOff(void)
{
    CTIMER_DisableInterrupts(APP_BUZ_TIMER, (uint32_t)kCTIMER_Match0InterruptEnable);
    GPIO_PinWrite(APP_BUZ_GPIO, APP_BUZ_PIN, 0U);
}

static void ToneOn(uint32_t freqHz)
{
    s_half = 500000U / freqHz;
    APP_BUZ_TIMER->MR[0] = APP_BUZ_TIMER->TC + s_half;
    CTIMER_ClearStatusFlags(APP_BUZ_TIMER, (uint32_t)kCTIMER_Match0Flag);
    CTIMER_EnableInterrupts(APP_BUZ_TIMER, (uint32_t)kCTIMER_Match0InterruptEnable);
}

static void StartNote(uint32_t nowMs)
{
    const note_t *n = &s_seq[s_idx];

    s_noteStart = nowMs;
    if (n->freqHz == 0U)
    {
        ToneOff();
    }
    else
    {
        ToneOn(n->freqHz);
    }
}

void Buzzer_Init(void)
{
    gpio_pin_config_t cfg;
    ctimer_config_t tcfg;

    CLOCK_EnableClock(kCLOCK_GatePORT4);
    CLOCK_EnableClock(kCLOCK_GateGPIO4);
    RESET_ReleasePeripheralReset(kPORT4_RST_SHIFT_RSTn);
    RESET_ReleasePeripheralReset(kGPIO4_RST_SHIFT_RSTn);

    APP_BUZ_PORT->PCR[APP_BUZ_PIN] = PORT_PCR_MUX(0U);
    cfg.pinDirection = kGPIO_DigitalOutput;
    cfg.outputLogic = 0U;
    GPIO_PinInit(APP_BUZ_GPIO, APP_BUZ_PIN, &cfg);

    /* CTIMER1: contador libre a 1 MHz (96 MHz / 96) */
    CLOCK_SetClockDiv(kCLOCK_DivCTIMER1, 1U);
    CLOCK_AttachClk(kFRO_HF_to_CTIMER1);
    RESET_ReleasePeripheralReset(kCTIMER1_RST_SHIFT_RSTn);

    CTIMER_GetDefaultConfig(&tcfg);
    tcfg.prescale = (96000000U / 1000000U) - 1U;
    CTIMER_Init(APP_BUZ_TIMER, &tcfg);

    CTIMER_DisableInterrupts(APP_BUZ_TIMER, (uint32_t)kCTIMER_Match0InterruptEnable);
    NVIC_ClearPendingIRQ(CTIMER1_IRQn);
    EnableIRQ(CTIMER1_IRQn);
    CTIMER_StartTimer(APP_BUZ_TIMER);

    s_playing = false;
}

void Buzzer_Play(buzzer_sound_t sound, uint32_t nowMs)
{
    switch (sound)
    {
    case BUZ_KEY:   s_seq = k_key;   s_len = COUNT_OF(k_key);   s_loop = false; break;
    case BUZ_OPEN:  s_seq = k_open;  s_len = COUNT_OF(k_open);  s_loop = false; break;
    case BUZ_WRONG: s_seq = k_wrong; s_len = COUNT_OF(k_wrong); s_loop = false; break;
    case BUZ_ALARM: s_seq = k_alarm; s_len = COUNT_OF(k_alarm); s_loop = true;  break;
    case BUZ_CLOSE: s_seq = k_close; s_len = COUNT_OF(k_close); s_loop = false; break;
    default:        s_seq = k_saved; s_len = COUNT_OF(k_saved); s_loop = false; break;
    }
    s_idx = 0U;
    s_playing = true;
    StartNote(nowMs);
}

void Buzzer_Stop(void)
{
    s_playing = false;
    ToneOff();
}

bool Buzzer_IsPlaying(void)
{
    return s_playing;
}

void Buzzer_Service(uint32_t nowMs)
{
    if (!s_playing)
    {
        return;
    }
    if (Time_Elapsed(nowMs, s_noteStart) < s_seq[s_idx].durMs)
    {
        return;
    }
    s_idx++;
    if (s_idx >= s_len)
    {
        if (s_loop)
        {
            s_idx = 0U;
        }
        else
        {
            Buzzer_Stop();
            return;
        }
    }
    StartNote(nowMs);
}
