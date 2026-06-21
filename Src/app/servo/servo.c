#include "servo.h"

#include "board_config.h"
#include "gpio.h"
#include "tim.h"

void servoInit(void) {
  gpioSetMode(SERVO_PORT, SERVO_PIN, GPIO_MODE_AF);
  gpioSetAF(SERVO_PORT, SERVO_PIN, SERVO_AF);
  /**
   * Настройка таймера:
   * PSC = 84 - 1     (1 мкс на тик)
   * ARR = 20000 - 1  (20 мс = 50 Гц)
   */
  timSetTiming(SERVO_TIM, 84, 20000);
  timConfigOutputCompare(SERVO_TIM, SERVO_TIM_CH, 1500);
  timStart(SERVO_TIM);
}

void servoMove(uint16_t position) {
  if (position > 2000) position = 2000;
  timSetPwmValue(SERVO_TIM, SERVO_TIM_CH, position + 500);
}
