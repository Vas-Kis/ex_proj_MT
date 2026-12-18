/*
 * Драйвер TM1638 (модуль LED&KEY) на звичайних GPIO.
 * Написано за datasheet TM1638 (Titan Micro Electronics).
 * Виводи у TopDesign: Pin_STB, Pin_CLK - Strong Drive, Pin_DIO - Resistive Pull Up.
 */
#include "tm1638.h"

#define TM1638_CMD_DATA_WRITE   (0x40u)   /* запис даних, автоінкремент адреси */
#define TM1638_CMD_DATA_READ    (0x42u)   /* читання кнопок */
#define TM1638_CMD_ADDRESS      (0xC0u)   /* адреса 0x00 */
#define TM1638_CMD_DISPLAY_ON   (0x88u)   /* дисплей увімкнено + яскравість 0..7 */

/* Передати один байт, молодшим бітом уперед */
static void TM1638_WriteByte(uint8 data)
{
    uint8 i;

    for (i = 0u; i < 8u; i++)
    {
        Pin_CLK_Write(0u);
        if ((data & 0x01u) != 0u)
        {
            Pin_DIO_Write(1u);
        }
        else
        {
            Pin_DIO_Write(0u);
        }
        CyDelayUs(10u);
        Pin_CLK_Write(1u);      /* TM1638 забирає біт по наростаючому фронту CLK */
        CyDelayUs(10u);
        data = data >> 1;
    }
}

/* Прийняти один байт, молодшим бітом уперед */
static uint8 TM1638_ReadByte(void)
{
    uint8 i;
    uint8 data = 0u;

    for (i = 0u; i < 8u; i++)
    {
        Pin_CLK_Write(0u);      /* по спадаючому фронту TM1638 виставляє біт */
        CyDelayUs(10u);
        Pin_CLK_Write(1u);
        CyDelayUs(10u);
        if (Pin_DIO_Read() != 0u)
        {
            data = data | (uint8)(1u << i);
        }
    }
    return data;
}

/* Окрема команда: STB=0, байт, STB=1 */
static void TM1638_SendCommand(uint8 cmd)
{
    Pin_STB_Write(0u);    TM1638_WriteByte(cmd);
    Pin_STB_Write(1u);
    CyDelayUs(10u);
}

void TM1638_Init(uint8 brightness)
{
    Pin_STB_Write(1u);
    Pin_CLK_Write(1u);
    Pin_DIO_Write(1u);
    CyDelay(10u);               /* даємо модулю увімкнутися після подачі живлення */

    TM1638_SetBrightness(brightness);
    TM1638_Clear();
}

void TM1638_SetBrightness(uint8 brightness)
{
    if (brightness > 7u)
    {
        brightness = 7u;
    }
    TM1638_SendCommand(TM1638_CMD_DISPLAY_ON | brightness);
}

/*
 * Записати всі 16 комірок пам'яті TM1638.
 * Парні адреси (0, 2, ... 14) - сегменти цифр 1..8,
 * непарні адреси (1, 3, ... 15) - світлодіоди LED1..LED8 (біт 0).
 * leds: біт 0 - LED1, ..., біт 7 - LED8.
 */
void TM1638_WriteAll(const uint8 segments[], uint8 leds)
{
    uint8 i;

    TM1638_SendCommand(TM1638_CMD_DATA_WRITE);

    Pin_STB_Write(0u);
    TM1638_WriteByte(TM1638_CMD_ADDRESS);
    for (i = 0u; i < TM1638_DIGITS; i++)
    {
        TM1638_WriteByte(segments[i]);
        TM1638_WriteByte((uint8)((leds >> i) & 0x01u));
    }
    Pin_STB_Write(1u);
}

void TM1638_Clear(void)
{
    uint8 empty[TM1638_DIGITS] = {0u, 0u, 0u, 0u, 0u, 0u, 0u, 0u};

    TM1638_WriteAll(empty, 0u);
}

/*
 * Прочитати 8 кнопок S1..S8.
 * Результат: біт 0 - S1, ..., біт 7 - S8 (1 = натиснута).
 */
uint8 TM1638_ReadButtons(void)
{
    uint8 i;
    uint8 buttons = 0u;

    Pin_STB_Write(0u);
    TM1638_WriteByte(TM1638_CMD_DATA_READ);

    Pin_DIO_Write(1u);          /* відпускаємо DIO: тепер лінією керує TM1638 */
    CyDelayUs(2u);              /* пауза Twait >= 2 мкс за datasheet */

    for (i = 0u; i < 4u; i++)
    {
        buttons = buttons | (uint8)(TM1638_ReadByte() << i);
    }

    Pin_STB_Write(1u);
    return buttons;
}
