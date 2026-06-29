#ifndef HARDWARE_OLED_H
#define HARDWARE_OLED_H

#include "stm32f401xe.h"

void oledInit(void);
void oledFlush(void);
void oledClear(void);
void oledChar(uint8_t x, uint8_t page, char c);
void oledString(uint8_t x, uint8_t page, const char *s);

#endif /* HARDWARE_OLED_H */