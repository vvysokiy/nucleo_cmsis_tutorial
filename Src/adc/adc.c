#include "adc.h"
#include <stdio.h>

#define PA0_ANALOG  (GPIO_MODER_MODER0_0 | GPIO_MODER_MODER0_1)

/*
Частота шины 84MHz
Максимальная частота для ADC - 36MHz
84 / 4 = 21MHz
Выбираем предделитель 4
*/
static void setADCPrescale(void) {
    ADC->CCR &= ~ADC_CCR_ADCPRE;
    ADC->CCR |= ADC_CCR_ADCPRE_0;
}

#define ADC1_SAMPLING_480  ADC_SMPR2_SMP0

static void setupADC1(void) {
    // Ресетим все
    ADC1->CR1 = 0;
    ADC1->CR2 = 0;

    /**
     * Зададим время измерений.
     *
     * 1 такт = 1 / 21MHz = 1 / 21 000 000 ≈ 0.048 мкс
     * T_изм (тактов) = T_sample + T_SAR, где:
     *     T_sample - заряд конденсатора для тактирования в тактах
     *     T_SAR - количество шагов DAC для подбора значения, равного входному
     * T_изм (тактов) = 480 + 12 = 492
     */
    // Задаем семплирование
    ADC1->SMPR2 &= ~ADC_SMPR2_SMP0;
    ADC1->SMPR2 |= ADC1_SAMPLING_480;

    // Включаем ADC слушать один канал IN0 (связан с PA0)
    ADC1->SQR1 &= ~ADC_SQR1_L;
    ADC1->SQR3 &= ~ADC_SQR3_SQ1;

    // включить ADC
    ADC1->CR2 |= ADC_CR2_ADON;
    for (uint16_t i = 0; i < (SystemCoreClock / 200000U); i++) {
        __NOP();
    }
}

void init_ADC(void) {
    SET_BIT(RCC->APB2ENR, RCC_APB2ENR_ADC1EN);
    MODIFY_REG(GPIOA->MODER, GPIO_MODER_MODER0, PA0_ANALOG);

    setADCPrescale();
    setupADC1();
}

static uint16_t adcReadRaw(void) {
    ADC1->CR2 |= ADC_CR2_SWSTART; // старт
    while (!READ_BIT(ADC1->SR, ADC_SR_EOC)) {} // ждём EOC (End Of Conversion — флаг "конец преобразования" устанавливается, когда ADC завершил преобразование и результат готов)
    return (uint16_t)ADC1->DR; // чтение сбрасывает EOC
}

#define ADC_AVG_N 16

uint16_t boardAdcReadAveraged(void) {
    uint32_t acc = 0;
    for (int i = 0; i < ADC_AVG_N; i++) {
        acc += adcReadRaw();
    }
    return (uint16_t)(acc / ADC_AVG_N);
}
