#ifndef HARDWARE_SPI_H
#define HARDWARE_SPI_H

#include "stm32f401xe.h"

typedef struct {
  SPI_TypeDef  *spi;
  GPIO_TypeDef *sck_port;
  uint8_t       sck_pin;
  uint8_t       sck_af;
  GPIO_TypeDef *miso_port;
  uint8_t       miso_pin;
  uint8_t       miso_af;
  GPIO_TypeDef *mosi_port;
  uint8_t       mosi_pin;
  uint8_t       mosi_af;
} SpiBusConfig_t;

void spiInit(const SpiBusConfig_t *cfg);
uint8_t spiTransfer(SPI_TypeDef *spi, uint8_t tx);
void spiWrite(SPI_TypeDef *spi, const uint8_t *data, uint32_t len);

#endif /* HARDWARE_SPI_H */