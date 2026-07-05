#include "gpio.h"

void gpioSetMode(GPIO_TypeDef *port, uint8_t pin, GpioMode_t mode) {
  /**
   * MODER занимает 2 бита, поэтому берем значение пина
   * и умножаем на 2. Так получаем позицию из 2х бит под
   * поле MODER нужного пина
   */
  uint32_t shift = (uint32_t)pin * 2U;
  // Затираем значение
  port->MODER &= ~(0b11U << shift);
  // Устанавливаем значение
  port->MODER |= ((uint32_t)mode & 0b11U) << shift;
}

void gpioSetPull(GPIO_TypeDef *port, uint8_t pin, GpioPull_t pull) {
  /**
   * PUPDR занимает 2 бита, поэтому берем значение пина
   * и умножаем на 2. Так получаем позицию из 2х бит под
   * поле PUPDR нужного пина
   */
  uint32_t shift = (uint32_t)pin * 2U;
  // Затираем значение
  port->PUPDR &= ~(0b11U << shift);
  port->PUPDR |= ((uint32_t)pull & 0b11U) << shift;
}

void gpioSetAF (GPIO_TypeDef *port, uint8_t pin, uint8_t af) {
  uint8_t afrIndex = pin / 8;
  uint32_t shiftIndex = (uint32_t)pin % 8;
  uint32_t shift = shiftIndex * 4U;

  port->AFR[afrIndex] &= ~(0b1111U << shift);
  uint32_t safeAfValue = (uint32_t)af & 0b1111U;
  port->AFR[afrIndex] |= safeAfValue << shift;
}

void gpioSetOTYPER (GPIO_TypeDef *port, uint8_t pin, GpioOTYPER_t value) {
  if (value == GPIO_OTYPER_OPEN_DRAIN)
    port->OTYPER |= (1U << pin);
  else
    port->OTYPER &= ~(1U << pin);
}

void gpioSetBSRR(GPIO_TypeDef *port, uint8_t pin, bool state) {
  if (state) {
      port->BSRR = 0b1U << pin;
  } else {
      port->BSRR = 0b1U << (pin + 16);
  }
}
