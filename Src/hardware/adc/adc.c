#include "adc.h"

#include "stm32f401xe.h"
#include <stdint.h>
#include "board_config.h"
#include "adc_dma.h"

/*
Частота шины 84MHz
Максимальная частота для ADC - 36MHz
84 / 4 = 21MHz
Выбираем предделитель 4
*/
static void setPrescale(void) {
  ADC->CCR &= ~ADC_CCR_ADCPRE;
  ADC->CCR |= 0b01U << ADC_CCR_ADCPRE_Pos; // Предделитель 4
}

static void resetControlRegisters(void) {
  ADC1->CR1 = 0;
  ADC1->CR2 = 0;
}

static void adcStart(void) {
  // включить ADC
  ADC1->CR2 |= ADC_CR2_ADON;
  for (uint16_t i = 0; i < (SystemCoreClock / 200000U); i++) {
    __NOP();
  }
  ADC1->CR2 |= ADC_CR2_SWSTART;
}

static void enableChannel(uint8_t idx0, uint8_t channel) {
  volatile uint32_t *SQRx;
  uint8_t group = idx0 / 6U; // 0:SQR3, 1:SQR2, 2:SQR1
  uint8_t shift = (idx0 % 6U) * 5U;
  switch (group) {
  case 0:
    SQRx = &ADC1->SQR3; // SQ1..SQ6
    break;
  case 1:
    SQRx = &ADC1->SQR2; // SQ7..SQ12
    break;
  case 2:
    SQRx = &ADC1->SQR1; // SQ13..SQ16
    break;
  default:
    SQRx = &ADC1->SQR3; // SQ1..SQ6
  }

  uint32_t newSQRxRegisterValue = *SQRx;

  newSQRxRegisterValue &= ~(0b11111U << shift);
  newSQRxRegisterValue |= channel << shift;

  *SQRx = newSQRxRegisterValue;
}

static void adcSetSampleTime(uint8_t channel) {
  volatile uint32_t *smpr;
  uint32_t shift;

  if (channel < 10U) {
    smpr = &ADC1->SMPR2; // каналы 0..9
    shift = (uint32_t)channel * 3U;
  } else {
    smpr = &ADC1->SMPR1; // каналы 10..18
    shift = (uint32_t)(channel - 10U) * 3U;
  }

  /**
   * Зададим время измерений.
   *
   * 1 такт = 1 / 21MHz = 1 / 21 000 000 ≈ 0.048 мкс
   * T_изм (тактов) = T_sample + T_SAR, где:
   *     T_sample - заряд конденсатора для тактирования в тактах
   *     T_SAR - количество шагов DAC для подбора значения, равного входному
   * T_изм (тактов) = 480 + 12 = 492
   */
  uint32_t channelRegister = *smpr;
  channelRegister &= ~(0b111U << shift);
  channelRegister |= 0b111U << shift; // 0b111: 480 cycles
  *smpr = channelRegister;
}

static void enableChannels(const uint8_t *channels) {
  ADC1->CR1 |= ADC_CR1_SCAN; // Последовательно слушаем каналы
  ADC1->SQR1 &= ~ADC_SQR1_L;
  ADC1->SQR1 |= (uint32_t)(ADC_CH_COUNT - 1U) << ADC_SQR1_L_Pos;
  for (uint8_t i = 0; i < ADC_CH_COUNT; i++) {
    enableChannel(i, channels[i]);
  }
}

#define ADC_CHANNELS_DATA_LENGTH  ADC_CH_COUNT * ADC_CH_AVR_COUNT

static volatile uint16_t channelsData[ADC_CHANNELS_DATA_LENGTH] = {};

static void enableDMA(void) {
  ADC1->CR2 |= ADC_CR2_DMA;  // Включаем DMA (после преобразования АЦП формирует запрос к DMA)
  ADC1->CR2 |= ADC_CR2_DDS;  // Разрешает перезапись через DMA 
  ADC1->CR2 |= ADC_CR2_CONT; // ADC конвертирует бесконечно по кругу (а не однократное чтение)

  initAdcDma(channelsData, (uint16_t)(ADC_CHANNELS_DATA_LENGTH));
}

void adcInit(void) {
  uint8_t channels[ADC_CH_COUNT] = ADC_CH_CONFIG;
  setPrescale();
  resetControlRegisters();

  for (uint8_t i = 0; i < ADC_CH_COUNT; i++)
    adcSetSampleTime(channels[i]);

  enableChannels(channels);
  enableDMA();

  adcStart();
}

uint16_t adcRead(uint8_t channelIndex) {
  return channelsData[channelIndex];
}

uint16_t adcReadAvr(uint8_t channelIndex) {
  uint32_t acc = 0;
  for (int i = 0; i < ADC_CH_AVR_COUNT; i++) {
    acc += adcRead(channelIndex + i * ADC_CH_COUNT);
  }
  return (uint16_t)(acc / ADC_CH_AVR_COUNT);
}
