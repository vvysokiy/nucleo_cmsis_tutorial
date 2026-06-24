#include "usart.h"
#include "board_config.h"
#include "gpio.h"
#include "stm32f401xe.h"

#include "usart_dma_rx.h"
#include "usart_dma_tx.h"

void boardUsartInit(void) {
  gpioSetMode(USART_TX_PORT, USART_TX_PIN, GPIO_MODE_AF);
  gpioSetAF(USART_TX_PORT, USART_TX_PIN, USART_TX_AF);
  gpioSetMode(USART_RX_PORT, USART_RX_PIN, GPIO_MODE_AF);
  gpioSetAF(USART_RX_PORT, USART_RX_PIN, USART_RX_AF);

  USART2->CR1 = 0;
  USART2->BRR = (USART_PCLK1 + (USART_BAUDRATE / 2U)) / USART_BAUDRATE;
  USART2->CR3 |= USART_CR3_DMAT;

  initUsartDmaTX();
  initUsartDmaRX();

  USART2->CR1 |= USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}
