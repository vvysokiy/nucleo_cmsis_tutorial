#include "spi.h"

#include "gpio.h"
#include "stm32f401xe.h"

static void spiCR(SPI_TypeDef *spi) {
  spi->CR1 = 0;
  /* MCU работает в режиме мастера */
  spi->CR1 |= SPI_CR1_MSTR;
  /*
    Настройка частоты SPI
    BR=010 → /8 → 10.5 МГц при APB2=84 МГц
  */
  spi->CR1 |= 0b010U << SPI_CR1_BR_Pos;
  /*
    CPOL=0, CPHA=0 — выбираем режим SPI Mode 0
    (оба устройства ILI9341 и RC522 работают в этом режиме)
  */
  // spi->CR1 &= ~(SPI_CR1_CPOL | SPI_CR1_CPHA);
  /*
    LSBFIRST=0 про последовательно отправляемых битов. При отправке 0xAE
    будет отправляться как 10101110 или как 01110101
  */
  // spi->CR1 &= ~(SPI_CR1_LSBFIRST);
  /*
    NSS/CS управляем вручную через GPIO (программное управление),
    поэтому включаем SSM/SSI
  */
  spi->CR1 |= SPI_CR1_SSM | SPI_CR1_SSI;
  /*
    DFF - передача по 8 или 16 бит за раз
    Выбираем 8, т.к. экран на таком работает
  */
  // spi->CR1 &= ~(SPI_CR1_DFF);
  /* Включаем SPI */
  spi->CR1 |= SPI_CR1_SPE;
}

static void spiGpioInit(const SpiBusConfig_t *cfg) {
  gpioSetMode(cfg->sck_port, cfg->sck_pin, GPIO_MODE_AF);
  gpioSetAF(cfg->sck_port, cfg->sck_pin, cfg->sck_af);
  gpioSetOTYPER(cfg->sck_port, cfg->sck_pin, GPIO_OTYPER_PUSH_PULL);
  cfg->sck_port->OSPEEDR |= 0b11 << (cfg->sck_pin * 2U);

  gpioSetMode(cfg->miso_port, cfg->miso_pin, GPIO_MODE_AF);
  gpioSetAF(cfg->miso_port, cfg->miso_pin, cfg->miso_af);
  gpioSetOTYPER(cfg->miso_port, cfg->miso_pin, GPIO_OTYPER_PUSH_PULL);
  cfg->miso_port->OSPEEDR |= 0b11 << (cfg->miso_pin * 2U);

  gpioSetMode(cfg->mosi_port, cfg->mosi_pin, GPIO_MODE_AF);
  gpioSetAF(cfg->mosi_port, cfg->mosi_pin, cfg->mosi_af);
  gpioSetOTYPER(cfg->mosi_port, cfg->mosi_pin, GPIO_OTYPER_PUSH_PULL);
  cfg->mosi_port->OSPEEDR |= 0b11 << (cfg->mosi_pin * 2U);
}

void spiInit(const SpiBusConfig_t *cfg) {
  spiGpioInit(cfg);
  spiCR(cfg->spi);
}

uint8_t spiTransfer(SPI_TypeDef *spi, uint8_t tx) {
  while (!(spi->SR & SPI_SR_TXE)) {}         // буфер передачи пуст?
  *(volatile uint8_t *)&spi->DR = tx;        // 8-битная запись (важно!)
  while (!(spi->SR & SPI_SR_RXNE)) {}        // пришёл ответный байт?
  return *(volatile uint8_t *)&spi->DR;      // читаем (и сбрасываем RXNE)
}

void spiWrite(SPI_TypeDef *spi, const uint8_t *data, uint32_t len) {
  for (uint32_t i = 0; i < len; i++) spiTransfer(spi, data[i]);
}
