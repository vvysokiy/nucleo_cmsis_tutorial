#ifndef HARDWARE_BOARD_CONFIG_H
#define HARDWARE_BOARD_CONFIG_H

#include "stm32f401xe.h"
#include "tim.h"

/* --- RGB --- */
#define RGB_TIM            TIM3
#define RGB_BTN_PIN        0      /* PC0 / EXTI0 */
// PA0 - IN0
#define POT_PORT           GPIOA
#define POT_PIN            0
#define POT_ADC_CH         0
#define POT_ADC_CH_INDEX   0

/* --- Серво + джойстик --- */
// PB6 - AF2 - TIM4_CH1
#define SERVO_PORT         GPIOB
#define SERVO_PIN          6
#define SERVO_AF           2
#define SERVO_TIM          TIM4
#define SERVO_TIM_CH       TIM_CH_1
// PC1 - EXTI1
#define JOY_BTN_PORT       GPIOC
#define JOY_BTN_PIN        1
// PA1 - IN1
#define JOY_X_PORT         GPIOA
#define JOY_X_PIN          1
#define JOY_X_ADC_CH       1
#define JOY_X_ADC_CH_INDEX 1
// PA4 - IN4
#define JOY_Y_PORT         GPIOA
#define JOY_Y_PIN          4
#define JOY_Y_ADC_CH       4
#define JOY_Y_ADC_CH_INDEX 2

/* --- NE555P --- */
// PA8 - AF1 - TIM1_CH1
#define NE555P_PORT        GPIOA
#define NE555P_PIN         8
#define NE555P_AF          1
#define NE555P_TIM         TIM1
#define NE555P_TIM_CH      TIM_CH_1
#define NE555P_TIM_IR      TIM1_CC_IRQn

/* --- HARDWARE_SCRN  --- */
#define SCRN_I2C_PORT      I2C1
#define SCRN_LCD_I2C_ADDR  0x27
#define SCRN_OLED_I2C_ADDR 0x3C
// PB8 (SCL) - AF4
#define SCRN_I2C_SCL_PORT  GPIOB
#define SCRN_I2C_SCL_PIN   8
#define SCRN_I2C_SCL_AF    4
// PB9 (SDA) - AF4
#define SCRN_I2C_SDA_PORT  GPIOB
#define SCRN_I2C_SDA_PIN   9
#define SCRN_I2C_SDA_AF    4
#define SCRN_I2C_CONFIG { \
  .scl_port = SCRN_I2C_SCL_PORT, \
  .scl_pin  = SCRN_I2C_SCL_PIN,  \
  .scl_af   = SCRN_I2C_SCL_AF,   \
  .sda_port = SCRN_I2C_SDA_PORT, \
  .sda_pin  = SCRN_I2C_SDA_PIN,  \
  .sda_af   = SCRN_I2C_SDA_AF,   \
}

/* --- HARDWARE_ADC  --- */
#define ADC_CH_COUNT       3
#define ADC_CH_AVR_COUNT   1
#define ADC_CH_CONFIG      {             \
  [POT_ADC_CH_INDEX]   = POT_ADC_CH,     \
  [JOY_X_ADC_CH_INDEX] = JOY_X_ADC_CH,   \
  [JOY_Y_ADC_CH_INDEX] = JOY_Y_ADC_CH    \
}

/* --- HARDWARE_UART  --- */
// PA2 = USART2_TX, PA3 = USART2_RX, AF7
#define USART_TX_PORT       GPIOA
#define USART_TX_PIN        2
#define USART_TX_AF         7
#define USART_RX_PORT       GPIOA
#define USART_RX_PIN        3
#define USART_RX_AF         7
#define USART_BAUDRATE      115200U
#define USART_PCLK1         42000000U

#endif /* HARDWARE_BOARD_CONFIG_H */