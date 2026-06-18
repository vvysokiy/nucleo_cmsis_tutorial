#include "btn_debounce_tim.h"
#include "stm32f401xe.h"

#define TIM2_CLK_HZ     84000000U
#define TIM2_TICK_HZ    10000U   /* 10 kHz → 0.1 ms */
#define TIM2_TICKS(ms)  ((uint32_t)(ms) * TIM2_TICK_HZ / 1000U)

#define BTN_DEBOUNCE_MS 200U

void btnDebounceTimInit(void) {
    RCC->APB1ENR |= RCC_APB1ENR_TIM2EN;

    TIM2->CR1  = 0;
    TIM2->PSC  = (TIM2_CLK_HZ / TIM2_TICK_HZ) - 1U;  /* 8399 */
    TIM2->ARR  = TIM2_TICKS(BTN_DEBOUNCE_MS) - 1U;    /* 1999 */
    TIM2->EGR  = TIM_EGR_UG;
    TIM2->CNT  = 0;
    TIM2->SR   = 0;
    // TIM2->DIER = TIM_DIER_UIE;
    TIM2->CR1  = TIM_CR1_OPM;   /* one-pulse: один период и стоп */

    // NVIC_SetPriority(TIM2_IRQn, 15);
    // NVIC_EnableIRQ(TIM2_IRQn);
}

void btnDebounceTimStart(void) {
    TIM2->SR   = 0;
    TIM2->CNT  = 0;
    TIM2->CR1 |= TIM_CR1_CEN;
}

bool btnDebounceTimIsRunning(void) {
    return (TIM2->CR1 & TIM_CR1_CEN) != 0;
}