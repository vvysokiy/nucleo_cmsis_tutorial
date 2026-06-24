#ifndef HARDWARE_ADC_DMA_H
#define HARDWARE_ADC_DMA_H

#include "stm32f401xe.h"

void initAdcDma(volatile uint16_t *memAddr, uint16_t ndtr);

#endif /* HARDWARE_ADC_DMA_H */