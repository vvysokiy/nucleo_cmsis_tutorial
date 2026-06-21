#ifndef HARDWARE_TIM_H
#define HARDWARE_TIM_H

#include "stm32f401xe.h"
#include <stdbool.h>

typedef enum {
  TIM_CH_1,
  TIM_CH_2,
  TIM_CH_3,
  TIM_CH_4,
} TimChannel_t;

void timSetTiming(TIM_TypeDef *tim, uint16_t psc, uint16_t arr);
void timSetPwmValue(TIM_TypeDef *tim, TimChannel_t channel, uint32_t value);
void timConfigOutputCompare(TIM_TypeDef *tim, TimChannel_t channel, uint32_t startValue);
void timConfigInputCapture(TIM_TypeDef *tim, TimChannel_t channel, uint8_t timIR);
void timStart(TIM_TypeDef *tim);
bool timInputCaptureValueIsReady(TIM_TypeDef *tim);

#endif /* HARDWARE_TIM_H */