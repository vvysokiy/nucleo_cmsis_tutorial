#include "board_btn.h"
#include "board_led.h"
#include "btn_debounce_tim.h"
// #include "pc0_btn.h"
#include "rgb.h"
#include "stm32f401xe.h"
#include <stdio.h>

void EXTI15_10_IRQHandler(void) { // B1 (PC13)
  printf("EXTI15_10\n");
  if (EXTI->PR & EXTI_PR_PR13) {
    EXTI->PR = EXTI_PR_PR13;
    if (!btnDebounceTimIsRunning()) {
      boardBtnState = !boardBtnState;
      boardLedState(boardBtnState);
      printf("B1 -> LED %d\n", boardBtnState);
      btnDebounceTimStart();
    }
  }
}
void EXTI0_IRQHandler(void) { // новая кнопка (PC0)
  printf("EXTI0\n");
  if (EXTI->PR & EXTI_PR_PR0) {
    EXTI->PR = EXTI_PR_PR0;
    if (!btnDebounceTimIsRunning()) {
      printf("EXTI0 Debounce\n");
      nextState();
      btnDebounceTimStart();
    }
  }
}

// void TIM2_IRQHandler(void) {
//   if (TIM2->SR & TIM_SR_UIF) {
//     TIM2->SR &= ~TIM_SR_UIF; // окно дребезга закрылось, и всё
//   }
// }

// void TIM2_IRQHandler(void) {
//   if (TIM2->SR & TIM_SR_UIF) {
//       TIM2->SR &= ~TIM_SR_UIF;
//       /* B1 (PC13), активна низким → если всё ещё нажата, toggle LED */
//       if ((GPIOC->IDR & GPIO_IDR_ID13) == 0) {
//           boardBtnState = !boardBtnState;
//           boardLedState(boardBtnState);
//           printf("B1 -> LED %d\n", boardBtnState);
//       }
//       /* PC0, активна низким → событие для RGB */
//       if ((GPIOC->IDR & GPIO_IDR_ID0) == 0) {
//           // pc0BtnState = !pc0BtnState;
//           nextState();
//           // printf("PC0 -> pc0BtnState %d\n", pc0BtnState);
//       }
//   }
// }
