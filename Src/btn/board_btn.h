#ifndef BOARD_BTN_H
#define BOARD_BTN_H

#include "stm32f401xe.h"

extern volatile uint8_t boardBtnState;

typedef void (*ButtonClick_t)(void);

void boardBtnInit(void);

#endif /* BOARD_BTN_H */