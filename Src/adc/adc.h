#ifndef ADC_H
#define ADC_H

#include "stm32f4xx.h"

void init_ADC(void);
uint16_t boardAdcReadAveraged(void);

#endif /* ADC_H */