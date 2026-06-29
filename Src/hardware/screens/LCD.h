#ifndef HARDWARE_LCD_H
#define HARDWARE_LCD_H

#include <stdint.h>

void lcdInit(void);
void lcdCmd(uint8_t c);
void lcdData(uint8_t d);
void lcdString(const char *s);
void lcdClear(void);
void lcdSetCursor(uint8_t row, uint8_t col);

#endif /* HARDWARE_LCD_H */