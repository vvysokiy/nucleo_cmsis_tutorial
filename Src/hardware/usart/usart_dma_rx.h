#ifndef HARDWARE_USART_DMA_RX_H
#define HARDWARE_USART_DMA_RX_H

#include "stm32f401xe.h"

void initUsartDmaRX(void);
int usartRxGet(uint8_t *out);

#endif /* HARDWARE_USART_DMA_RX_H */