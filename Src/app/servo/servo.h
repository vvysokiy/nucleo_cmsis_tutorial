#ifndef APP_SERVO_H
#define APP_SERVO_H

#include <stdint.h>

void servoInit(void);
void servoMove(uint16_t position);

#endif /* APP_SERVO_H */