#ifndef PC0_BTN_H
#define PC0_BTN_H

#include "stm32f401xe.h"

// extern volatile uint8_t pc0BtnState;

// // typedef void (*ButtonClick_t)(void);

// typedef struct {
//     uint8_t       value;
//     uint8_t       state;
//     uint32_t      state_since_ms;
//     // ButtonClick_t callback;
// } pc0BtnConfig_t;

void pc0BtnInit(void);

#endif /* PC0_BTN_H */