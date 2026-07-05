#include "rgb.h"

#include <stdio.h>
#include "config.h"
#include "gpio.h"
#include "tim.h"

void rgbInit(void) {
  gpioSetMode(RGB_RED_PORT, RGB_RED_PIN, GPIO_MODE_AF);
  gpioSetAF(RGB_RED_PORT, RGB_RED_PIN, RGB_RED_AF);

  gpioSetMode(RGB_GREEN_PORT, RGB_GREEN_PIN, GPIO_MODE_AF);
  gpioSetAF(RGB_GREEN_PORT, RGB_GREEN_PIN, RGB_GREEN_AF);

  gpioSetMode(RGB_BLUE_PORT, RGB_BLUE_PIN, GPIO_MODE_AF);
  gpioSetAF(RGB_BLUE_PORT, RGB_BLUE_PIN, RGB_BLUE_AF);

  timConfigOutputCompare(RGB_TIM, RGB_RED_TIM_CH, 10);
  timConfigOutputCompare(RGB_TIM, RGB_GREEN_TIM_CH, 10);
  timConfigOutputCompare(RGB_TIM, RGB_BLUE_TIM_CH, 10);

  timSetTiming(RGB_TIM, 84, 1000);
  timStart(RGB_TIM);
}

typedef enum {
  CH_RED,
  CH_GREEN,
  CH_BLUE,
  CH_LENGTH,
} RgbChannel_t;

volatile static RgbChannel_t rgbStateValue = CH_RED;
static uint16_t channelBrightness[CH_LENGTH] = {0, 0, 0};

void nextState(void) {
  rgbStateValue = (rgbStateValue + 1) % CH_LENGTH;

  printf("Voltage: %d\n", rgbStateValue);
}

static void changeBrightnessRegisters(void) {
  timSetPwmValue(RGB_TIM, RGB_RED_TIM_CH, channelBrightness[CH_RED]);
  timSetPwmValue(RGB_TIM, RGB_GREEN_TIM_CH, channelBrightness[CH_GREEN]);
  timSetPwmValue(RGB_TIM, RGB_BLUE_TIM_CH, channelBrightness[CH_BLUE]);
}

void changeBrightness(uint16_t newBrightness) {
  channelBrightness[rgbStateValue] = newBrightness;
  changeBrightnessRegisters();
}
