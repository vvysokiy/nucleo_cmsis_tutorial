#include "usart_dma_rx.h"
#include <stdio.h>

/* ---- кольцевой буфер и состояние ---- */ 
#define DMA_RXQ_SIZE     512
#define RX_MASK          (DMA_RXQ_SIZE - 1)
static volatile uint8_t  rxq[DMA_RXQ_SIZE];
static volatile uint16_t rxHead;                   // пишет ISR
static volatile uint16_t rxTail;                   // читает main

void initUsartDmaRX(void) {
  USART2->CR1 |= USART_CR1_RXNEIE;                 // прерывание по "принят байт"
  NVIC_SetPriority(USART2_IRQn, 6); // ниже критичных, но это короткая ISR
  NVIC_EnableIRQ(USART2_IRQn);                // разрешить вектор
}

void USART2_IRQHandler(void) {
  if (USART2->SR & USART_SR_ORE) {                 // overrun: сбросить (read SR + read DR), байт потерян
      (void)USART2->DR;                            // SR уже прочитан выше → пара снимает ORE
      return;
  }

  if (USART2->SR & USART_SR_RXNE) {
      uint8_t byteData = (uint8_t)USART2->DR;      // чтение снимает RXNE
      uint16_t next = (rxHead + 1) & RX_MASK;
      if (next != rxTail) {                        // есть место — кладём
          rxq[rxHead] = byteData;
          rxHead = next;
      }
      // буфер полон → байт отбрасываем (или считаем drop-счётчик)
  }
}

int usartRxGet(uint8_t *out) {                     // consumer: вернуть 1 и байт, если есть данные; иначе 0
  if (rxHead == rxTail) return 0;                  // пусто
  *out = rxq[rxTail];
  rxTail = (rxTail + 1) & RX_MASK;
  return 1;
}
