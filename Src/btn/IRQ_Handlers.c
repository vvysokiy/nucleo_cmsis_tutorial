#include "stm32f401xe.h"
#include "board_led.h"
#include "board_btn.h"
#include "btn_debounce_tim.h"
#include <stdio.h>

void EXTI15_10_IRQHandler() {
    printf("EXTI15_10_IRQHandler \n");
    if (EXTI->PR & EXTI_PR_PR13) {
        EXTI->PR = EXTI_PR_PR13;
        printf("EXTI15_10_IRQHandler EXTI->PR & EXTI_PR_PR13 \n");
        if (!btnDebounceTimIsRunning()) {
            printf("EXTI15_10_IRQHandler !btnDebounceTimIsRunning \n");
            btnDebounceTimStart();
        }
    }
}

void TIM2_IRQHandler(void) {
    printf("TIM2_IRQHandler\n");
    if (TIM2->SR & TIM_SR_UIF) {
        TIM2->SR &= ~TIM_SR_UIF;
        boardBtnState = !boardBtnState;
        printf("TIM2_IRQHandler boardBtnState: %d\n", boardBtnState);
    }
    if (boardBtnState) {
        printf("boardBtnState: %d\n", boardBtnState);
        boardLedState(true);
    } else {
        boardLedState(false);
        printf("boardBtnState: %d\n", boardBtnState);
    }
}