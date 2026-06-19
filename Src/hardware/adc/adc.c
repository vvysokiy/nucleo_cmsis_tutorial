#include "adc.h"
#include "sys_tick_config.h"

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
}

void adcInit(void) {
  setPrescale();
  resetControlRegisters();
  // Слушаем всегда только один канал
  ADC1->SQR1 &= ~ADC_SQR1_L; // 0 => 1 канал
  adcStart();
}

void adcSetSampleTime(uint8_t channel) {
  volatile uint32_t *smpr;
  uint32_t shift;

  if (channel < 10U) {
    smpr  = &ADC1->SMPR2;          // каналы 0..9
    shift = (uint32_t)channel * 3U;
  } else {
    smpr  = &ADC1->SMPR1;          // каналы 10..18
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

uint16_t adcReadChannel(uint8_t channel) {
  ADC1->SQR3 &= ~ADC_SQR3_SQ1;
  ADC1->SQR3 |= ((uint32_t)channel & 0b11111U);

  ADC1->CR2 |= ADC_CR2_SWSTART; // старт
  while (!(ADC1->SR & ADC_SR_EOC)) {} // ждём EOC (End Of Conversion — флаг "конец преобразования" устанавливается, когда ADC завершил преобразование и результат готов)
  return (uint16_t)ADC1->DR; // чтение сбрасывает EOC
}

uint16_t adcReadChannelAveraged(uint8_t channel, uint8_t avr) {
    uint32_t acc = 0;
    for (int i = 0; i < avr; i++) {
        acc += adcReadChannel(channel);
    }
    return (uint16_t)(acc / avr);
}
