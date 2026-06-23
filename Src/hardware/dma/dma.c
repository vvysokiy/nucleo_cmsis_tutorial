#include "dma.h"
#include "stm32f401xe.h"

// ADC1 - DMA2 stream 0 channel 0
void initDMA_ADC(volatile uint16_t *memAddr, uint16_t ndtr) {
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

// USART2_TX - DMA1 Stream6 Channel4
void initDMA_USART_TX(void) {
  NVIC_EnableIRQ(DMA1_Stream6_IRQn);
  NVIC_SetPriority(DMA1_Stream6_IRQn, 5);
}

static void sendDMA_USART_TX(volatile uint8_t *memAddr, uint16_t ndtr) {
  // Выключаем стрим перед настройкой
  DMA1_Stream6->CR &= ~DMA_SxCR_EN;
  while (DMA1_Stream6->CR & DMA_SxCR_EN) {}

  DMA1->HIFCR = DMA_HIFCR_CTCIF6 | DMA_HIFCR_CHTIF6 | DMA_HIFCR_CTEIF6 |
                DMA_HIFCR_CDMEIF6 | DMA_HIFCR_CFEIF6;

  DMA1_Stream6->PAR = (uint32_t)&USART2->DR;        // Регист перефирии, куда пишем
  DMA1_Stream6->M0AR = (uint32_t)memAddr;           // Указатель на переменную, из которуй будут писать
  DMA1_Stream6->NDTR = ndtr;                        // Сколько элементов будет в memAddr

  DMA1_Stream6->CR = 0;                             // Обнуляем все
  DMA1_Stream6->CR |= 0b01U << DMA_SxCR_DIR_Pos;    // Режим 01: Memory-to-peripheral
  DMA1_Stream6->CR |= 0b100U << DMA_SxCR_CHSEL_Pos; // 100: channel 4 selected
  DMA1_Stream6->CR |= 0b00U << DMA_SxCR_PL_Pos;     // Priority level 00: Low
  DMA1_Stream6->CR |= 0b00U << DMA_SxCR_PSIZE_Pos;  // Разрядность регистра чтения
  DMA1_Stream6->CR |= 0b00U << DMA_SxCR_MSIZE_Pos;  // Memory data size
  DMA1_Stream6->CR |= DMA_SxCR_MINC;                // Включаем итерация на msize,
                                                    // чтобы писать не все в первый элемент
  DMA1_Stream6->CR |= DMA_SxCR_TCIE;               // прерывание по завершению куска

  DMA1_Stream6->FCR &= ~DMA_SxFCR_DMDIS;

  DMA1_Stream6->CR |= DMA_SxCR_EN;
}

// ---- кольцевой буфер и состояние ----
#define DMA_TXQ_SIZE 512
static volatile uint8_t txq[DMA_TXQ_SIZE];
static volatile uint16_t txHead;   // куда пишет _write (producer)
static volatile uint16_t txTail;   // откуда читает DMA (consumer)
static volatile uint8_t txBusy;    // идёт ли DMA-передача
static volatile uint16_t txDmaLen; // длина куска "в полёте"

// ---- запуск передачи (зовётся и из _write, и из ISR) ----
static void txTryStart(void) {
  NVIC_DisableIRQ(
      DMA1_Stream6_IRQn); // критическая секция: конкурент — это же ISR
  if (!txBusy && txHead != txTail) {
    uint16_t tail = txTail;
    uint16_t len =
        (txHead > tail)
            ? (txHead - tail)        // непрерывный кусок:
            : (DMA_TXQ_SIZE - tail); // либо до head, либо до конца кольца
    txBusy = 1;
    txDmaLen = len;
    sendDMA_USART_TX((uint8_t *)&txq[tail], len); // настроить + EN + TCIE
  }
  NVIC_EnableIRQ(DMA1_Stream6_IRQn);
}

// ---- прерывание: кусок отправлен, тянем следующий ----
void DMA1_Stream6_IRQHandler(void) {
  if (DMA1->HISR & DMA_HISR_TCIF6) {
      DMA1->HIFCR = DMA_HIFCR_CTCIF6;              // сбросить флаг (иначе ISR зациклится)
      txTail = (txTail + txDmaLen) % DMA_TXQ_SIZE; // сдвинуть хвост на отправленное
      txBusy = 0;
      txTryStart();                                // есть ещё данные / "хвост" кольца? запустить
  }
}

// ---- положить байт в кольцо ----
static void txPush(uint8_t byte) {
  uint16_t next = (txHead + 1) % DMA_TXQ_SIZE;
  while (next == txTail) {}                     // буфер полон: ждём, пока ISR освободит место
  txq[txHead] = byte;
  txHead = next;
}

// ---- неблокирующий _write ----
int _write(int file, char *ptr, int len) {
  (void)file;
  for (int i = 0; i < len; i++) {
      if (ptr[i] == '\n') txPush('\r');        // конвертация \n -> \r\n "бесплатно"
      txPush((uint8_t)ptr[i]);
  }
  txTryStart();                                 // пнуть DMA, если он спал
  return len;                                   // возврат мгновенный — main не блокируется
}