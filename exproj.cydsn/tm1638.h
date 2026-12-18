#ifndef TM1638_H
#define TM1638_H

#include "project.h"

#define TM1638_DIGITS   (8u)

void  TM1638_Init(uint8 brightness);
void  TM1638_SetBrightness(uint8 brightness);
void  TM1638_WriteAll(const uint8 segments[], uint8 leds);
void  TM1638_Clear(void);
uint8 TM1638_ReadButtons(void);

#endif
