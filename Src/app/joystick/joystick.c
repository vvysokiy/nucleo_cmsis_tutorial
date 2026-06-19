#include "joystick.h"

#include "board_config.h"
#include "gpio.h"

void joystickInit(void) {
  gpioSetMode(JOY_BTN_PORT, JOY_BTN_PIN, GPIO_MODE_INPUT);
  gpioSetPull(JOY_BTN_PORT, JOY_BTN_PIN, GPIO_PUPDR_PULL_UP);
  gpioSetMode(JOY_X_PORT, JOY_X_PIN, GPIO_MODE_ANALOG);
  gpioSetMode(JOY_Y_PORT, JOY_Y_PIN, GPIO_MODE_ANALOG);
}
