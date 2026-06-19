#include "tim.h"

void timSetTiming(TIM_TypeDef *tim, uint16_t psc, uint16_t arr) {
  tim->PSC = psc - 1;
  tim->ARR = arr - 1;
}

void timSetPwmValue(TIM_TypeDef *tim, TimChannel_t channel, uint32_t value) {
  volatile uint32_t *ccr;

  switch (channel) {
    case TIM_CH_1:
      ccr = &tim->CCR1;
      break;
    case TIM_CH_2:
      ccr = &tim->CCR2;
      break;
    case TIM_CH_3:
      ccr = &tim->CCR3;
      break;
    case TIM_CH_4:
      ccr = &tim->CCR4;
      break;
    default:
      return;
  }

  *ccr = value;
}

/* PWM mode 1 + preload */
void timConfigPwmChannel(TIM_TypeDef *tim, TimChannel_t channel, uint32_t startValue) {
  volatile uint32_t *ccmr;
  uint32_t CCMR_shift = 0U;
  uint32_t CCER_shift = 0U;

  switch (channel) {
    case TIM_CH_1:
      ccmr = &tim->CCMR1;
      break;
    case TIM_CH_2:
      ccmr = &tim->CCMR1;
      CCMR_shift = 8U;
      CCER_shift = 4U;
      break;
    case TIM_CH_3:
      ccmr = &tim->CCMR2;
      CCER_shift = 8U;
      break;
    case TIM_CH_4:
      ccmr = &tim->CCMR2;
      CCMR_shift = 8U;
      CCER_shift = 12U;
      break;
    default:
      return;
  }

  uint32_t timRegister = *ccmr;
  // capture/compare mode устанавливаем на output для PWM
  uint32_t CCxS_shift = CCMR_shift + 0U;
  timRegister &= ~(0b11U << CCxS_shift);
  // Output compare mode устанавливаем на PWM mode 1
  uint32_t OCxM_shift = (CCMR_shift + 4U);
  timRegister &= ~(0b111U << OCxM_shift);
  timRegister |= 0b110U << OCxM_shift;
  // Включаем preload
  uint32_t OCxPE_shift = (CCMR_shift + 3U);
  timRegister |= 0b1U << OCxPE_shift;
  *ccmr = timRegister;

  // Включаем выход канала на ногу, с которой он связан
  tim->CCER |= 0b1U << CCER_shift;
  // preload ARR
  tim->CR1 |= TIM_CR1_ARPE;
  // Задаем стартовое значение ШИМ
  timSetPwmValue(tim, channel, startValue);
}

void timStart(TIM_TypeDef *tim) {
  tim->EGR |= TIM_EGR_UG;
  // Включаем ШИМ
  tim->CR1  |= TIM_CR1_CEN;
}
