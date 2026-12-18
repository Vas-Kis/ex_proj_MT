/*
 * Проєкт 20. Електронний секундомір із керуванням через TM1638.
 * PSoC 4000S, PSoC Creator 4.4.
 *
 * Timer (TCPWM) - переривання кожні 10 мс, рахує соті частки секунди.
 * SysTick       - тік 1 мс для опитування кнопок і оновлення дисплея.
 *
 * Кнопки: S1 - старт/продовжити, S2 - пауза, S3 - скидання (лише в паузі),
 *         S4 - проміжний час (лише під час відліку), S5 - перегляд проміжних (у паузі).
 * LED:    LED1 - готовий, LED2 - відлік, LED3 - пауза, LED4 - на дисплеї проміжний час,
 *         LED5..LED8 - кількість збережених проміжних, усі блимають - переповнення.
 */
#include "project.h"
#include "tm1638.h"

#define MAX_TIME_CS     (599999u)   /* 99:59.99 у сотих частках секунди */
#define MAX_LAPS        (4u)

#define KEY_POLL_MS     (10u)       /* період опитування кнопок */
#define DISPLAY_MS      (20u)       /* період оновлення дисплея */
#define DEBOUNCE_COUNT  (3u)        /* 3 однакові зчитування x 10 мс = 30 мс */
#define LAP_SHOW_MS     (3000u)     /* скільки показувати проміжний час під час відліку */
#define MESSAGE_MS      (1000u)     /* скільки показувати напис FULL */
#define BLINK_MS        (250u)      /* період блимання LED при переповненні */

#define BTN_START       (0x01u)     /* S1 */
#define BTN_PAUSE       (0x02u)     /* S2 */
#define BTN_RESET       (0x04u)     /* S3 */
#define BTN_LAP         (0x08u)     /* S4 */
#define BTN_VIEW        (0x10u)     /* S5 */

#define STATE_READY     (0u)
#define STATE_RUN       (1u)
#define STATE_PAUSE     (2u)
#define STATE_OVERFLOW  (3u)

#define LED_READY       (0x01u)
#define LED_RUN         (0x02u)
#define LED_PAUSE       (0x04u)
#define LED_LAP         (0x08u)

#define SEG_BLANK       (0x00u)
#define SEG_DP          (0x80u)
#define SEG_E           (0x79u)
#define SEG_L           (0x38u)
#define SEG_F           (0x71u)
#define SEG_U           (0x3Eu)

/* Коди цифр 0..9 для семисегментного індикатора*/
const uint8 digitCode[10] = {0x3Fu, 0x06u, 0x5Bu, 0x4Fu, 0x66u,
                             0x6Du, 0x7Du, 0x07u, 0x7Fu, 0x6Fu};

volatile uint32 timeCs = 0u;        /* час секундоміра, соті частки секунди */
volatile uint8  timerRunning = 0u;  /* 1 - секундомір рахує */
volatile uint8  overflowFlag = 0u;  /* 1 - досягнуто 99:59.99 */
volatile uint32 msTicks = 0u;       /* мілісекунди від старту програми */

uint8  state = STATE_READY;
uint32 laps[MAX_LAPS];
uint8  lapCount = 0u;
uint8  lapIndex = 0u;               /* який проміжний час показуємо */
uint8  showLap = 0u;                /* 1 - на дисплеї проміжний час */
uint32 lapShowStart = 0u;
uint8  showFull = 0u;               /* 1 - на дисплеї напис FULL */
uint32 fullShowStart = 0u;

uint8  stableKeys = 0u;             /* стан кнопок після усунення брязкоту */
uint8  lastRawKeys = 0u;
uint8  sameCount = 0u;

/* Переривання Timer: кожні 10 мс */
CY_ISR(Timer_ISR_Handler)
{
    Timer_ClearInterrupt(Timer_INTR_MASK_TC);

    if (timerRunning != 0u)
    {
        if (timeCs < MAX_TIME_CS)
        {
            timeCs++;
        }
        else
        {
            timerRunning = 0u;
            overflowFlag = 1u;
        }
    }
}

/* Callback SysTick: кожну 1 мс */
void SysTick_Callback(void)
{
    msTicks++;
}

/*
 * Опитати кнопки та усунути брязкіт.
 * Повертає маску кнопок, які щойно натиснули (подія "натискання").
 */
uint8 Buttons_GetPressed(void)
{
    uint8 raw;
    uint8 pressed = 0u;

    raw = TM1638_ReadButtons();

    /* 0xFF - "натиснуті всі 8 кнопок": так буває при обриві DIO (лінію тягне підтяжка) */
    if (raw == 0xFFu)
    {
        raw = 0u;
    }

    if (raw == lastRawKeys)
    {
        if (sameCount < DEBOUNCE_COUNT)
        {
            sameCount++;
        }
    }
    else
    {
        lastRawKeys = raw;
        sameCount = 0u;
    }

    if ((sameCount >= DEBOUNCE_COUNT) && (raw != stableKeys))
    {
        pressed = raw & (uint8)(~stableKeys);   /* біти, що змінилися з 0 на 1 */
        stableKeys = raw;
    }

    return pressed;
}

/* Показати час у форматі "ab MM.SS.cc", де a, b - перші дві позиції */
void ShowTime(uint32 cs, uint8 first, uint8 second, uint8 leds)
{
    uint8 seg[TM1638_DIGITS];
    uint32 minutes = cs / 6000u;
    uint32 seconds = (cs / 100u) % 60u;
    uint32 hundredths = cs % 100u;

    seg[0] = first;
    seg[1] = second;
    seg[2] = digitCode[minutes / 10u];
    seg[3] = digitCode[minutes % 10u] | SEG_DP;
    seg[4] = digitCode[seconds / 10u];
    seg[5] = digitCode[seconds % 10u] | SEG_DP;
    seg[6] = digitCode[hundredths / 10u];
    seg[7] = digitCode[hundredths % 10u];

    TM1638_WriteAll(seg, leds);
}

/* Світлодіоди LED5..LED8 показують кількість збережених проміжних */
uint8 LapLeds(void)
{
    uint8 leds = 0u;
    uint8 i;

    for (i = 0u; i < lapCount; i++)
    {
        leds = leds | (uint8)(0x10u << i);
    }
    return leds;
}

void StartCounting(void)
{
    Timer_WriteCounter(0u);         /* новий 10-мс інтервал починається з моменту старту */
    timerRunning = 1u;
    showLap = 0u;
    state = STATE_RUN;
}

void ResetStopwatch(void)
{
    timerRunning = 0u;
    timeCs = 0u;
    overflowFlag = 0u;
    lapCount = 0u;
    lapIndex = 0u;
    showLap = 0u;
    showFull = 0u;
    state = STATE_READY;
}

/* Обробка однієї кнопки залежно від стану */
void HandleButton(uint8 button, uint32 now)
{
    switch (state)
    {
        case STATE_READY:
            if (button == BTN_START)
            {
                StartCounting();
            }
            break;

        case STATE_RUN:
            if (button == BTN_PAUSE)
            {
                timerRunning = 0u;
                showLap = 0u;
                state = STATE_PAUSE;
            }
            else if (button == BTN_LAP)
            {
                if (lapCount < MAX_LAPS)
                {
                    laps[lapCount] = timeCs;
                    lapIndex = lapCount;
                    lapCount++;
                    showLap = 1u;
                    lapShowStart = now;
                }
                else
                {
                    showFull = 1u;
                    fullShowStart = now;
                }
            }
            break;

        case STATE_PAUSE:
            if (button == BTN_START)
            {
                StartCounting();
            }
            else if (button == BTN_RESET)
            {
                ResetStopwatch();
            }
            else if ((button == BTN_VIEW) && (lapCount > 0u))
            {
                if (showLap == 0u)
                {
                    showLap = 1u;
                    lapIndex = 0u;
                }
                else
                {
                    lapIndex++;
                    if (lapIndex >= lapCount)
                    {
                        showLap = 0u;       /* після останнього - повертаємось до поточного часу */
                    }
                }
            }
            break;

        case STATE_OVERFLOW:
            if (button == BTN_RESET)
            {
                ResetStopwatch();
            }
            break;

        default:
            ResetStopwatch();
            break;
    }
}

void UpdateDisplay(uint32 now)
{
    uint8 leds;
    uint8 textFull[TM1638_DIGITS] = {SEG_F, SEG_U, SEG_L, SEG_L,
                                     SEG_BLANK, SEG_BLANK, SEG_BLANK, SEG_BLANK};

    if (state == STATE_OVERFLOW)
    {
        if (((now / BLINK_MS) % 2u) == 0u)
        {
            leds = 0xFFu;
        }
        else
        {
            leds = 0x00u;
        }
        ShowTime(MAX_TIME_CS, SEG_E, digitCode[1], leds);   /* "E1 99.59.99" */
        return;
    }

    if (state == STATE_READY)
    {
        leds = LED_READY;
    }
    else if (state == STATE_RUN)
    {
        leds = LED_RUN;
    }
    else
    {
        leds = LED_PAUSE;
    }
    leds = leds | LapLeds();

    if (showFull != 0u)
    {
        TM1638_WriteAll(textFull, leds);
    }
    else if (showLap != 0u)
    {
        ShowTime(laps[lapIndex], SEG_L, digitCode[lapIndex + 1u], leds | LED_LAP);
    }
    else
    {
        ShowTime(timeCs, SEG_BLANK, SEG_BLANK, leds);
    }
}

int main(void)
{
    uint32 now;
    uint32 lastKeyTime = 0u;
    uint32 lastDisplayTime = 0u;
    uint8 pressed;

    CyGlobalIntEnable;

    TM1638_Init(3u);

    isr_Timer_StartEx(Timer_ISR_Handler);
    Timer_Start();

    CySysTickStart();                           /* за замовчуванням тік 1 мс */
    CySysTickSetCallback(0u, SysTick_Callback);

    for (;;)
    {
        now = msTicks;

        if (overflowFlag != 0u)
        {
            overflowFlag = 0u;
            showLap = 0u;
            showFull = 0u;
            state = STATE_OVERFLOW;
        }

        if ((now - lastKeyTime) >= KEY_POLL_MS)
        {
            lastKeyTime = now;
            pressed = Buttons_GetPressed();

            /* реагуємо лише на одну кнопку; одночасне натискання кількох ігноруємо */
            if ((pressed == BTN_START) || (pressed == BTN_PAUSE) || (pressed == BTN_RESET) ||
                (pressed == BTN_LAP) || (pressed == BTN_VIEW))
            {
                HandleButton(pressed, now);
            }
        }

        if ((showLap != 0u) && (state == STATE_RUN) && ((now - lapShowStart) >= LAP_SHOW_MS))
        {
            showLap = 0u;
        }
        if ((showFull != 0u) && ((now - fullShowStart) >= MESSAGE_MS))
        {
            showFull = 0u;
        }

        if ((now - lastDisplayTime) >= DISPLAY_MS)
        {
            lastDisplayTime = now;
            UpdateDisplay(now);
        }
    }
}