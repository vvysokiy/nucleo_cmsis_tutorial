#include "stm32f401xe.h"
#include "board_led.h"

void boardLedInit(void) {
    GPIOA->MODER &= ~GPIO_MODER_MODER5;
    GPIOA->MODER |= 1 << GPIO_MODER_MODER5_Pos;
}

void boardLedState(bool state) {
    if (state) {
        GPIOA->BSRR = GPIO_BSRR_BS5;
    } else {
        GPIOA->BSRR = GPIO_BSRR_BR5;
    }
}
