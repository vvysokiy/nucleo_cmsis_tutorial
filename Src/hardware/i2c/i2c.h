#ifndef HARDWARE_I2C_H
#define HARDWARE_I2C_H

#include "stm32f401xe.h"

typedef struct {
  GPIO_TypeDef *scl_port;
  uint8_t       scl_pin;
  uint8_t       scl_af;
  GPIO_TypeDef *sda_port;
  uint8_t       sda_pin;
  uint8_t       sda_af;
} I2cBusConfig_t;

void i2cInit(I2C_TypeDef *port);
void i2cGpioInit(const I2cBusConfig_t *cfg);
void i2cWrite(I2C_TypeDef *port, uint8_t addr7, const uint8_t *data,
              uint32_t len);
void i2cScan(I2C_TypeDef *port);

#endif /* HARDWARE_I2C_H */