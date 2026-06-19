#ifndef APP_JOYSTICK_H
#define APP_JOYSTICK_H

#include <stdint.h>

typedef struct {
  uint16_t x;
  uint16_t y;
  uint8_t angleX;
  uint8_t angleY;
} JoystickValue_t;

void joystickInit(void);
JoystickValue_t joystickRead(void);

#endif /* APP_JOYSTICK_H */