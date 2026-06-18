#ifndef RGB_H
#define RGB_H

#include "stm32f401xe.h"

void rgbInit(void);
void nextState(void);
void changeBrightness(uint16_t newBrightness);

#endif /* RGB_H */