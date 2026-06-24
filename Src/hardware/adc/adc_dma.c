#include "adc_dma.h"

// ADC1 - DMA2 stream 0 channel 0
void initAdcDma(volatile uint16_t *memAddr, uint16_t ndtr) {
  // Выключаем стрим перед настройкой
  DMA2_Stream0->CR &= ~DMA_SxCR_EN;
  while (DMA2_Stream0->CR & DMA_SxCR_EN) {}

  DMA2->LIFCR = DMA_LIFCR_CTCIF0 | DMA_LIFCR_CHTIF0 | DMA_LIFCR_CTEIF0 |
                DMA_LIFCR_CDMEIF0 | DMA_LIFCR_CFEIF0;

  DMA2_Stream0->PAR = (uint32_t)&ADC1->DR;          // Регист перефирии, откуда читаем
  DMA2_Stream0->M0AR = (uint32_t)memAddr;           // Указатель на переменную, в которую будут писать
  DMA2_Stream0->NDTR = ndtr;                        // Сколько элементов будут писать
  
  DMA2_Stream0->CR = 0;                             // Обнуляем все
  DMA2_Stream0->CR |= 0b00U << DMA_SxCR_DIR_Pos;    // Режим 00: Peripheral-to-memory
  DMA2_Stream0->CR |= 0b000U << DMA_SxCR_CHSEL_Pos; // 000: channel 0 selected
  DMA2_Stream0->CR |= 0b10U << DMA_SxCR_PL_Pos;     // Priority level 10: High
  DMA2_Stream0->CR |= 0b01U << DMA_SxCR_PSIZE_Pos;  // Разрядность регистра чтения
  DMA2_Stream0->CR |= 0b01U << DMA_SxCR_MSIZE_Pos;  // Memory data size
  DMA2_Stream0->CR |= DMA_SxCR_MINC;                // Включаем итерация на msize,
                                                    // чтобы писать не все в первый элемент
  DMA2_Stream0->CR |= DMA_SxCR_CIRC;                // Зацикливаем запись в массив memAddr

  DMA2_Stream0->FCR &= ~DMA_SxFCR_DMDIS;

  DMA2_Stream0->CR |= DMA_SxCR_EN;
}
