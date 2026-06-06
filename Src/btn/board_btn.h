#ifndef BOARD_BTN_H
#define BOARD_BTN_H

#include "stm32f401xe.h"

extern volatile uint8_t boardBtnState;

typedef void (*ButtonClick_t)(void);

typedef struct {
    uint8_t       value;
    uint8_t       state;
    uint32_t      state_since_ms;
    // ButtonClick_t callback;
} BtnConfig_t;

void boardBtnInit(void);

#endif /* BOARD_BTN_H */