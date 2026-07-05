#ifndef DRIVERS_TFT_H
#define DRIVERS_TFT_H

#include <stdint.h>

#define TFT_WIDTH        240U
#define TFT_HEIGHT       320U

#define TFT_COLOR_BLACK  0x0000U
#define TFT_COLOR_WHITE  0xFFFFU
#define TFT_COLOR_RED    0xF800U

void tftInit(void);
void tftFillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void tftChar(uint16_t x, uint16_t y, char c, uint16_t fg, uint16_t bg, uint8_t scale);
void tftString(uint16_t x, uint16_t y, const char *s, uint16_t fg, uint16_t bg,
               uint8_t scale);

#endif /* DRIVERS_TFT_H */