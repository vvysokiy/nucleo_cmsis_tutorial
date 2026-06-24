#ifndef HARDWARE_IWDG_H
#define HARDWARE_IWDG_H

#include "stm32f401xe.h"

void iwdgInit(void);
void iwdgRefresh(void);
void printResetCause(void);

#endif /* HARDWARE_IWDG_H */