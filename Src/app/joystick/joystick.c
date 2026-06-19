#include "joystick.h"
#include <stdio.h>
#include <stdlib.h>

#include "adc.h"
#include "board_config.h"
#include "gpio.h"

void joystickInit(void) {
  gpioSetMode(JOY_BTN_PORT, JOY_BTN_PIN, GPIO_MODE_INPUT);
  gpioSetPull(JOY_BTN_PORT, JOY_BTN_PIN, GPIO_PUPDR_PULL_UP);
  gpioSetMode(JOY_X_PORT, JOY_X_PIN, GPIO_MODE_ANALOG);
  gpioSetMode(JOY_Y_PORT, JOY_Y_PIN, GPIO_MODE_ANALOG);

  adcSetSampleTime(JOY_X_ADC_CH);
  adcSetSampleTime(JOY_Y_ADC_CH);
}

static uint8_t calcAngle(uint16_t position) {
  return (position + 1) * 180 / 4096;
}

static uint16_t x = 0;
static uint16_t y = 0;
static uint8_t angleX = 0;
static uint8_t angleY = 0;

JoystickValue_t joystickRead(void) {
  uint16_t newX = adcReadChannelAveraged(JOY_X_ADC_CH, 8);
  uint16_t newY = adcReadChannelAveraged(JOY_Y_ADC_CH, 8);

  if (abs(x - newX) > 5) {
    x = newX;
    angleX = calcAngle(x);

    printf("x: %d\n", x);
    printf("angleX: %d\n", angleX);
  }

  if (abs(y - newY) > 5) {
    y = newY;
    angleY = calcAngle(y);

    printf("y: %d\n", y);
    printf("angleY: %d\n", angleY);
  }

  return (JoystickValue_t){x, y, angleX, angleY};
}
