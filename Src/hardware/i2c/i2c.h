#ifndef HARDWARE_I2C_H
#define HARDWARE_I2C_H

#include "stm32f401xe.h"

typedef struct {
  I2C_TypeDef  *i2s;
  GPIO_TypeDef *scl_port;
  uint8_t       scl_pin;
  uint8_t       scl_af;
  GPIO_TypeDef *sda_port;
  uint8_t       sda_pin;
  uint8_t       sda_af;
} I2cBusConfig_t;

void i2cInit(const I2cBusConfig_t *cfg);
void i2cWrite(I2C_TypeDef *port, uint8_t addr7, const uint8_t *data,
              uint32_t len);

#endif /* HARDWARE_I2C_H */