#include "board_led.h"

#include "config.h"
#include "gpio.h"

void boardLedInit(void) {
    gpioSetMode(BOARD_LED_PORT, BOARD_LED_PIN, GPIO_MODE_OUTPUT);
}

void boardLedState(bool state) {
  gpioSetBSRR(BOARD_LED_PORT, BOARD_LED_PIN, state);
}
