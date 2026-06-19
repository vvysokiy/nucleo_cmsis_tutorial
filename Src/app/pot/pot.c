#include "pot.h"
#include <stdlib.h>
#include <stdio.h>

#include "adc.h"
#include "board_config.h"
#include "gpio.h"

void potInit(void) {
  gpioSetMode(POT_PORT, POT_PIN, GPIO_MODE_ANALOG);
  adcSetSampleTime(POT_ADC_CH);
}

static uint16_t code = 0;
static uint16_t duty = 0;

uint16_t potRead(void) {
  uint16_t newValue = adcReadChannelAveraged(POT_ADC_CH, 16);
  if (abs(newValue - code) > 10) {
    code = newValue;
    printf("newValue: %d\n", newValue);
    uint32_t mv =
        (uint32_t)code * 3250U / 4095U; // 3250 — VREF показание мультиметра
    printf("Voltage: %lu.%03lu V (code=%u)\n", mv / 1000U, mv % 1000U, code);

    duty = (uint32_t)code * (TIM3->ARR + 1) / 4096U; // 0..999
  }
  return duty;
}