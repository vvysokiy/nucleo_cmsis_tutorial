#include "rgb.h"
#include "stm32f401xe.h"
#include <stdio.h>

void rgbInit(void) {
  // GPIO в режим alternate function (AF2)
  /* PA6 -> AF mode (10) */
  GPIOA->MODER &= ~GPIO_MODER_MODER6;
  GPIOA->MODER |= 0b10 << GPIO_MODER_MODER6_Pos;
  GPIOA->AFR[0] &= ~GPIO_AFRL_AFSEL6;
  GPIOA->AFR[0] |= 0b10 << GPIO_AFRL_AFSEL6_Pos;
  /* PA7 -> AF mode (10) */
  GPIOA->MODER &= ~GPIO_MODER_MODER7;
  GPIOA->MODER |= 0b10 << GPIO_MODER_MODER7_Pos;
  GPIOA->AFR[0] &= ~GPIO_AFRL_AFSEL7;
  GPIOA->AFR[0] |= 0b10 << GPIO_AFRL_AFSEL7_Pos;
  /* PB0 -> AF mode (10) */
  GPIOB->MODER &= ~GPIO_MODER_MODER0;
  GPIOB->MODER |= 0b10 << GPIO_MODER_MODER0_Pos;
  GPIOB->AFR[0] &= ~GPIO_AFRL_AFSEL0;
  GPIOB->AFR[0] |= 0b10 << GPIO_AFRL_AFSEL0_Pos;

  /**
   * Настройка таймера:
   * PSC = 84 - 1 = 83        (в регистр пишем «минус 1»)
   * ARR = 1000 - 1 = 999
   * CCRx = 0 … 999           (0 = выкл, 999 = почти максимум)
   */
  TIM3->PSC = 84 - 1;
  TIM3->ARR = 1000 - 1;

  // Режим PWM на каждом канале
  /* PA6 <-> TIM3_CH1: PWM mode 1 + preload */
  TIM3->CCMR1 &= ~TIM_CCMR1_CC1S;
  TIM3->CCMR1 &= ~TIM_CCMR1_OC1M;
  TIM3->CCMR1 |= 0b110 << TIM_CCMR1_OC1M_Pos;
  TIM3->CCMR1 |= TIM_CCMR1_OC1PE;
  /* PA7 <-> TIM3_CH2: PWM mode 1 + preload */
  TIM3->CCMR1 &= ~TIM_CCMR1_CC2S;
  TIM3->CCMR1 &= ~TIM_CCMR1_OC2M;
  TIM3->CCMR1 |= 0b110 << TIM_CCMR1_OC2M_Pos;
  TIM3->CCMR1 |= TIM_CCMR1_OC2PE;
  /* PB0 <-> TIM3_CH3: PWM mode 1 + preload */
  TIM3->CCMR2 &= ~TIM_CCMR2_CC3S;
  TIM3->CCMR2 &= ~TIM_CCMR2_OC3M;
  TIM3->CCMR2 |= 0b110 << TIM_CCMR2_OC3M_Pos;
  TIM3->CCMR2 |= TIM_CCMR2_OC3PE;

  // Включить выходы каналов
  TIM3->CCER |= TIM_CCER_CC1E | TIM_CCER_CC2E | TIM_CCER_CC3E;

  // ARR (Auto-Reload Register) - «потолок» счёта: досчитав до ARR, счётчик
  // сбрасывается в 0 ARPE - Auto-reload preload enable
  TIM3->CR1 |= TIM_CR1_ARPE; // включение preload для ARR
  TIM3->CCR1 = 0;
  TIM3->CCR2 = 0;
  TIM3->CCR3 = 0;
  TIM3->EGR |= TIM_EGR_UG;
  TIM3->CR1 |= TIM_CR1_CEN; // Запускаем счетчики
}

typedef enum {
  CH_RED,
  CH_GREEN,
  CH_BLUE,
  CH_LENGTH,
} RgbChannel_t;

volatile static RgbChannel_t rgbStateValue = CH_RED;
static uint16_t channelBrightness[CH_LENGTH] = {0, 0, 0};

void nextState(void) {
  rgbStateValue = (rgbStateValue + 1) % CH_LENGTH;

  printf("Voltage: %d\n", rgbStateValue);
}

static void changeBrightnessRegisters(void) {
  TIM3->CCR1 = channelBrightness[CH_RED];
  TIM3->CCR2 = channelBrightness[CH_GREEN];
  TIM3->CCR3 = channelBrightness[CH_BLUE];
}

void changeBrightness(uint16_t newBrightness) {
  channelBrightness[rgbStateValue] = newBrightness;
  changeBrightnessRegisters();
}
