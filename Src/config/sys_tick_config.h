#ifndef SYS_TICK_CONFIG_H
#define SYS_TICK_CONFIG_H

#include "stm32f401xe.h"

extern volatile uint32_t systick_ms;

void systemTickConfiguration();
void delayMs(uint32_t ms);

#endif /* SYS_TICK_CONFIG_H */