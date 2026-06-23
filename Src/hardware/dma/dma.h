#ifndef HARDWARE_DMA_H
#define HARDWARE_DMA_H

#include "stm32f401xe.h"

void initDMA_ADC(volatile uint16_t *memAddr, uint16_t ndtr);
void initDMA_USART_TX(void);

#endif /* HARDWARE_DMA_H */