#ifndef HARDWARE_ADC_H
#define HARDWARE_ADC_H

#include "stm32f401xe.h"

void adcInit(void);
void adcSetSampleTime(uint8_t channel);
uint16_t adcReadChannel(uint8_t channel);
uint16_t adcReadChannelAveraged(uint8_t channel, uint8_t avr);

#endif /* HARDWARE_ADC_H */