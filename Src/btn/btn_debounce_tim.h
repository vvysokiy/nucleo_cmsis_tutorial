#ifndef BTN_DEBOUNCE_TIM_H
#define BTN_DEBOUNCE_TIM_H

#include <stdbool.h>

void btnDebounceTimInit(void);
void btnDebounceTimStart(void);
bool btnDebounceTimIsRunning(void);

#endif