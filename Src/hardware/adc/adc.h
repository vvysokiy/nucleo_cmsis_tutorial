#ifndef HARDWARE_ADC_H
#define HARDWARE_ADC_H

#include "stm32f401xe.h"

void adcInit(void);
uint16_t adcRead(uint8_t channel);
uint16_t adcReadAvr(uint8_t channelIndex);

#endif /* HARDWARE_ADC_H */