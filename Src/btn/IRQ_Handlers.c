#include "board_btn.h"
#include "board_led.h"
#include "btn_debounce_tim.h"
#include "rgb.h"
#include "stm32f401xe.h"

void EXTI15_10_IRQHandler(void) { // B1 (PC13)
  if (EXTI->PR & EXTI_PR_PR13) {
    EXTI->PR = EXTI_PR_PR13;
    if (!btnDebounceTimIsRunning()) {
      boardBtnState = !boardBtnState;
      boardLedState(boardBtnState);
      btnDebounceTimStart();
    }
  }
}
void EXTI0_IRQHandler(void) { // новая кнопка (PC0)
  if (EXTI->PR & EXTI_PR_PR0) {
    EXTI->PR = EXTI_PR_PR0;
    if (!btnDebounceTimIsRunning()) {
      nextState();
      btnDebounceTimStart();
    }
  }
}
