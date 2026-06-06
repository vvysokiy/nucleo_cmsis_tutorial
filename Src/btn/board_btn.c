#include "board_btn.h"
#include "btn_debounce_tim.h"

void boardBtnInit() {
    GPIOC->MODER &= ~GPIO_MODER_MODER13;

    GPIOC->PUPDR &= ~GPIO_PUPDR_PUPD13;
    GPIOC->PUPDR |= GPIO_PUPDR_PUPDR13_0;
    /* Для 12 порта вести на PC*/
    SYSCFG->EXTICR[3] &= ~SYSCFG_EXTICR4_EXTI13;
    SYSCFG->EXTICR[3] |= SYSCFG_EXTICR4_EXTI13_PC;

    EXTI->IMR |= EXTI_IMR_MR13; // Разрешить прерывание 13 порта
    // Настроить прерывание 13 порта на срез
    EXTI->FTSR |= EXTI_FTSR_TR13;

    EXTI->PR = EXTI_PR_PR13;
    // Разрешить прерывание в NVIC
    NVIC_EnableIRQ(EXTI15_10_IRQn);

    btnDebounceTimInit();
}



volatile uint8_t boardBtnState = 0;

BtnConfig_t boardBtn = {
    .value          = 0,
    .state          = 0,
    .state_since_ms = 0,
};
