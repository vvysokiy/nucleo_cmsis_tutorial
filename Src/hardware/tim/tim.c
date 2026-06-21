#include "tim.h"

void timSetTiming(TIM_TypeDef *tim, uint16_t psc, uint16_t arr) {
  tim->PSC = psc - 1;
  tim->ARR = arr - 1;
}

void timStart(TIM_TypeDef *tim) {
  tim->EGR |= TIM_EGR_UG;
  tim->CR1 |= TIM_CR1_CEN;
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

typedef struct {
  volatile uint32_t *CCMR;
  uint32_t CCMR_shift;
  uint32_t CCER_shift;
} Registers_t;

static Registers_t timRegistersByChannel(TIM_TypeDef *tim,
                                         TimChannel_t channel) {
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
    ccmr = &tim->CCMR1;
  }

  return (Registers_t){
      ccmr,
      CCMR_shift,
      CCER_shift,
  };
}

/* PWM mode 1 + preload */
void timConfigOutputCompare(TIM_TypeDef *tim, TimChannel_t channel,
                            uint32_t startValue) {
  Registers_t config = timRegistersByChannel(tim, channel);
  uint32_t timCCMR = *config.CCMR;
  uint32_t CCMR_shift = config.CCMR_shift;
  uint32_t CCER_shift = config.CCER_shift;

  // capture/compare mode устанавливаем на output для PWM
  uint32_t CCxS_shift = CCMR_shift + 0U;
  timCCMR &= ~(0b11U << CCxS_shift);
  // Output compare mode устанавливаем на PWM mode 1
  uint32_t OCxM_shift = (CCMR_shift + 4U);
  timCCMR &= ~(0b111U << OCxM_shift);
  timCCMR |= 0b110U << OCxM_shift;
  // Включаем preload
  uint32_t OCxPE_shift = (CCMR_shift + 3U);
  timCCMR |= 0b1U << OCxPE_shift;
  *config.CCMR = timCCMR;

  // Включаем выход канала на ногу, с которой он связан
  tim->CCER |= 0b1U << CCER_shift;
  // preload ARR
  tim->CR1 |= TIM_CR1_ARPE;
  // Задаем стартовое значение ШИМ
  timSetPwmValue(tim, channel, startValue);
}

void timConfigInputCapture(TIM_TypeDef *tim, TimChannel_t channel, uint8_t timIR) {
  Registers_t config = timRegistersByChannel(tim, channel);
  uint32_t timCCMR = *config.CCMR;
  uint32_t CCMR_shift = config.CCMR_shift;
  uint32_t CCER_shift = config.CCER_shift;

  // Канал 1 устанавливаем на input - TI1 (нарастающий фронт = период)
  uint32_t CCxS_shift_channel_1 = CCMR_shift + 0U;
  timCCMR &= ~(0b11U << CCxS_shift_channel_1);
  timCCMR |= 0b01U << CCxS_shift_channel_1;

  // Канал 2 устанавливаем на input - TI1 (спадающий фронт = ширина импульса)
  uint32_t CCxS_shift_channel_2 = CCMR_shift + 8U;
  timCCMR &= ~(0b11U << CCxS_shift_channel_2);
  timCCMR |= 0b10U << CCxS_shift_channel_2;

  *config.CCMR = timCCMR;

  // фронты каналов: IC1 — нарастающий (CC1P=0), IC2 — спадающий (CC2P=1)
  tim->CCER &= ~TIM_CCER_CC1P;
  tim->CCER |= TIM_CCER_CC2P;

  // Настройка сброса таймер на приход восходящего сигнала
  tim->SMCR &= ~TIM_SMCR_TS;
  tim->SMCR |= 0b101U << TIM_SMCR_TS_Pos; // TS=101: триггер = TI1FP1
                                          // (таймер 1, по фронту канала 1)
  tim->SMCR &= ~TIM_SMCR_SMS;
  tim->SMCR |= 0b100U << TIM_SMCR_SMS_Pos; // SMS=100: Reset mode

  // Включаем вход канала на ногу, с которой он связан
  uint32_t CCxE_shift_channel_1 = CCER_shift + 0U;
  uint32_t CCxE_shift_channel_2 = CCER_shift + 4U;
  tim->CCER |= 0b1U << CCxE_shift_channel_1;
  tim->CCER |= 0b1U << CCxE_shift_channel_2;

  // Включение прерывание на замер полного периода (1 канал)
  tim->DIER |= TIM_DIER_CC1IE;

  NVIC_EnableIRQ(timIR); 
}

bool timInputCaptureValueIsReady(TIM_TypeDef *tim) {
  return tim->SR & TIM_SR_CC1IF;
}
