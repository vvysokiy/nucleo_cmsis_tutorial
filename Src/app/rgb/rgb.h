#ifndef APP_RGB_H
#define APP_RGB_H

#include <stdint.h>

void rgbInit(void);
void nextState(void);
void changeBrightness(uint16_t newBrightness);

#endif /* APP_RGB_H */