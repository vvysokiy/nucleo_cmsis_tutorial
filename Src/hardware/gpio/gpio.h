#ifndef HARDWARE_GPIO_H
#define HARDWARE_GPIO_H

#include "stm32f401xe.h"

typedef enum {
  GPIO_MODE_INPUT = 0,
  GPIO_MODE_AF = 2,
  GPIO_MODE_ANALOG = 3,
} GpioMode_t;

typedef enum {
  GPIO_PUPDR_PULL_UP = 1,
} GpioPull_t;

void gpioSetMode(GPIO_TypeDef *port, uint8_t pin, GpioMode_t mode);
void gpioSetPull(GPIO_TypeDef *port, uint8_t pin, GpioPull_t pull);
void gpioSetAF(GPIO_TypeDef *port, uint8_t pin, uint8_t af);
void gpioSetOTYPER (GPIO_TypeDef *port, uint8_t pin);
void gpioWrite(GPIO_TypeDef *port, uint8_t pin, uint8_t val);
uint8_t gpioRead(GPIO_TypeDef *port, uint8_t pin);

#endif /* HARDWARE_GPIO_H */