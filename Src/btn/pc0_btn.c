#include "pc0_btn.h"

// volatile uint8_t pc0BtnState = 0;

// pc0BtnConfig_t pc0Btn = {
//     .value          = 0,
//     .state          = 0,
//     .state_since_ms = 0,
// };

void pc0BtnInit() {
    GPIOC->MODER &= ~GPIO_MODER_MODER0;

    GPIOC->PUPDR &= ~GPIO_PUPDR_PUPD0;
    GPIOC->PUPDR |= 0b01 << GPIO_PUPDR_PUPD0_Pos;
    /* Для 0 порта вести на PC*/
    SYSCFG->EXTICR[0] &= ~SYSCFG_EXTICR1_EXTI0;
    SYSCFG->EXTICR[0] |= SYSCFG_EXTICR1_EXTI0_PC;

    EXTI->IMR |= EXTI_IMR_MR0; // Разрешить прерывание 0 порта
    // Настроить прерывание 0 порта на срез
    EXTI->FTSR |= EXTI_FTSR_TR0;

    EXTI->PR = EXTI_PR_PR0;
    // Разрешить прерывание в NVIC
    NVIC_EnableIRQ(EXTI0_IRQn);
}