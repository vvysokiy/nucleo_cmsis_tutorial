#ifndef HARDWARE_GPIO_H
#define HARDWARE_GPIO_H

#include "stm32f401xe.h"
#include <stdbool.h>

typedef enum {
  GPIO_MODE_INPUT = 0,
  GPIO_MODE_OUTPUT = 1,
  GPIO_MODE_AF = 2,
  GPIO_MODE_ANALOG = 3,
} GpioMode_t;

typedef enum {
  GPIO_PUPDR_PULL_UP = 1,
} GpioPull_t;

typedef enum {
  GPIO_OTYPER_PUSH_PULL = 0,
  GPIO_OTYPER_OPEN_DRAIN = 1,
} GpioOTYPER_t;

void gpioSetMode(GPIO_TypeDef *port, uint8_t pin, GpioMode_t mode);
void gpioSetPull(GPIO_TypeDef *port, uint8_t pin, GpioPull_t pull);
void gpioSetAF(GPIO_TypeDef *port, uint8_t pin, uint8_t af);
void gpioSetOTYPER (GPIO_TypeDef *port, uint8_t pin, GpioOTYPER_t value);
void gpioSetBSRR(GPIO_TypeDef *port, uint8_t pin, bool state);
uint8_t gpioRead(GPIO_TypeDef *port, uint8_t pin);

#endif /* HARDWARE_GPIO_H */