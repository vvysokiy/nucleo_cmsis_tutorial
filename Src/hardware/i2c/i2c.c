#include "i2c.h"

#include "gpio.h"
#include <stdio.h>

static void i2cGpioInit(const I2cBusConfig_t *cfg) {
  gpioSetMode(cfg->scl_port, cfg->scl_pin, GPIO_MODE_AF);
  gpioSetAF(cfg->scl_port, cfg->scl_pin, cfg->scl_af);
  gpioSetOTYPER(cfg->scl_port, cfg->scl_pin, GPIO_OTYPER_OPEN_DRAIN);
  cfg->scl_port->OSPEEDR |= 0b11 << (cfg->scl_pin * 2U);

  gpioSetMode(cfg->sda_port, cfg->sda_pin, GPIO_MODE_AF);
  gpioSetAF(cfg->sda_port, cfg->sda_pin, cfg->sda_af);
  gpioSetOTYPER(cfg->sda_port, cfg->sda_pin, GPIO_OTYPER_OPEN_DRAIN);
  cfg->scl_port->OSPEEDR |= 0b11 << (cfg->sda_pin * 2U);
}

static void i2cScan(I2C_TypeDef *port) {
  printf("I2C scan:\n");
  for (uint8_t a = 0x08; a < 0x78; a++) {
    while (port->SR2 & I2C_SR2_BUSY) {
    }
    port->CR1 |= I2C_CR1_START;
    while (!(port->SR1 & I2C_SR1_SB)) {
    }
    port->DR = (uint8_t)(a << 1);
    uint32_t t = 100000;
    while (!(port->SR1 & (I2C_SR1_ADDR | I2C_SR1_AF)) && t)
      t--;
    if (port->SR1 & I2C_SR1_ADDR) {
      (void)port->SR2;
      printf("  found 0x%02X\n", a);
    }
    port->SR1 &= ~I2C_SR1_AF;
    port->CR1 |= I2C_CR1_STOP;
  }
}

void i2cInit(const I2cBusConfig_t *cfg) {
  I2C_TypeDef *port = cfg->i2s;

  i2cGpioInit(cfg);

  // Ресет
  port->CR1 |= I2C_CR1_SWRST;
  port->CR1 &= ~I2C_CR1_SWRST;

  // Тактирование
  // APB1 = 42 МГц. Для стандартного режима I2C 100 кГц:
  // CCR = APB1 / (2 * f_scl) = 42_000_000 / (2 * 100_000) = 210
  // TRISE = APB1[МГц] + 1 = 43
  port->CR2 = 42U;
  port->CCR = 210;
  port->TRISE = 43;
  port->CR1 |= I2C_CR1_PE;

  i2cScan(port);
}

static void i2cStart(I2C_TypeDef *port) {
  port->CR1 |= I2C_CR1_START;
  while (!(port->SR1 & I2C_SR1_SB)) {
  } // дождаться START (SB)
}

static void i2cAddr(I2C_TypeDef *port,
                    uint8_t addr7) { // адрес + бит записи (0)
  port->DR = (uint8_t)(addr7 << 1);
  while (!(port->SR1 & I2C_SR1_ADDR)) {
  } // дождаться ACK на адрес
  (void)port->SR1;
  (void)port->SR2; // чтение SR1+SR2 = сброс ADDR
}

static void i2cWriteByte(I2C_TypeDef *port, uint8_t b) {
  while (!(port->SR1 & I2C_SR1_TXE)) {
  } // регистр данных пуст
  port->DR = b;
  while (!(port->SR1 & I2C_SR1_BTF)) {
  } // байт ушёл (byte transfer finished)
}

static void i2cStop(I2C_TypeDef *port) { port->CR1 |= I2C_CR1_STOP; }

void i2cWrite(I2C_TypeDef *port, uint8_t addr7, const uint8_t *data,
              uint32_t len) {
  while (port->SR2 & I2C_SR2_BUSY) {
  } // шина свободна?
  i2cStart(port);
  i2cAddr(port, addr7);
  for (uint32_t i = 0; i < len; i++)
    i2cWriteByte(port, data[i]);
  i2cStop(port);
}
