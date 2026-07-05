#ifndef BOARD_CONFIG_H
#define BOARD_CONFIG_H

#include "stm32f401xe.h"
#include "tim.h"

/* --- BOARD_LED --- */
// PA5
#define BOARD_LED_PORT             GPIOA
#define BOARD_LED_PIN              5

/* --- RGB --- */
#define RGB_TIM                    TIM3
// PC6 - AF2 - TIM3_CH1
#define RGB_RED_PORT               GPIOC
#define RGB_RED_PIN                6
#define RGB_RED_AF                 2
#define RGB_RED_TIM_CH             TIM_CH_1
// PC8 - AF2 - TIM3_CH3
#define RGB_GREEN_PORT             GPIOC
#define RGB_GREEN_PIN              8
#define RGB_GREEN_AF               2
#define RGB_GREEN_TIM_CH           TIM_CH_3
// PC9 - AF2 - TIM3_CH4
#define RGB_BLUE_PORT              GPIOC
#define RGB_BLUE_PIN               9
#define RGB_BLUE_AF                2
#define RGB_BLUE_TIM_CH            TIM_CH_4

/* --- POT --- */
// PA0 - IN0
#define POT_PORT                   GPIOA
#define POT_PIN                    0
#define POT_ADC_CH                 0
#define POT_ADC_CH_INDEX           0

/* --- Серво + джойстик --- */
// PB7 - AF2 - TIM4_CH1
#define SERVO_PORT                 GPIOB
#define SERVO_PIN                  7
#define SERVO_AF                   2
#define SERVO_TIM                  TIM4
#define SERVO_TIM_CH               TIM_CH_2
// PC1 - EXTI1
#define JOY_BTN_PORT               GPIOC
#define JOY_BTN_PIN                1
// PA1 - IN1
#define JOY_X_PORT                 GPIOA
#define JOY_X_PIN                  1
#define JOY_X_ADC_CH               1
#define JOY_X_ADC_CH_INDEX         1
// PA4 - IN4
#define JOY_Y_PORT                 GPIOA
#define JOY_Y_PIN                  4
#define JOY_Y_ADC_CH               4
#define JOY_Y_ADC_CH_INDEX         2

/* --- NE555P --- */
// PA8 - AF1 - TIM1_CH1
#define NE555P_PORT                GPIOA
#define NE555P_PIN                 8
#define NE555P_AF                  1
#define NE555P_TIM                 TIM1
#define NE555P_TIM_CH              TIM_CH_1
#define NE555P_TIM_IR              TIM1_CC_IRQn

/* --- DRIVERS_I2C  --- */
#define DRIVER_LCD_I2C_ADDR        0x27
#define DRIVER_OLED_I2C_ADDR       0x3C

/* --- DRIVERS_TFT  --- */
#define DRIVER_TFT_LED_PORT        GPIOB
#define DRIVER_TFT_LED_PIN         10
#define DRIVER_TFT_RESET_PORT      GPIOA
#define DRIVER_TFT_RESET_PIN       9
#define DRIVER_TFT_DC_PORT         GPIOA
#define DRIVER_TFT_DC_PIN          10
#define DRIVER_TFT_CS_PORT         GPIOB
#define DRIVER_TFT_CS_PIN          6

/* --- HARDWARE_SPI  --- */
#define SPI_PORT                   SPI1
// PA5 (SCK) - AF5
#define SPI_SCK_PORT               GPIOA
#define SPI_SCK_PIN                5
#define SPI_SCK_AF                 5
// PA6 (MISO) - AF5
#define SPI_MISO_PORT              GPIOA
#define SPI_MISO_PIN               6
#define SPI_MISO_AF                5
// PA7 (MOSI) - AF5
#define SPI_MOSI_PORT              GPIOA
#define SPI_MOSI_PIN               7
#define SPI_MOSI_AF                5
#define SPI_CONFIG {          \
  .spi       = SPI_PORT,      \
  .sck_port  = SPI_SCK_PORT,  \
  .sck_pin   = SPI_SCK_PIN,   \
  .sck_af    = SPI_SCK_AF,    \
  .miso_port = SPI_MISO_PORT, \
  .miso_pin  = SPI_MISO_PIN,  \
  .miso_af   = SPI_MISO_AF,   \
  .mosi_port = SPI_MOSI_PORT, \
  .mosi_pin  = SPI_MOSI_PIN,  \
  .mosi_af   = SPI_MOSI_AF,   \
}

/* --- HARDWARE_I2S  --- */
#define I2C_PORT                   I2C1
// PB8 (SCL) - AF4
#define I2C_SCL_PORT               GPIOB
#define I2C_SCL_PIN                8
#define I2C_SCL_AF                 4
// PB9 (SDA) - AF4
#define I2C_SDA_PORT               GPIOB
#define I2C_SDA_PIN                9
#define I2C_SDA_AF                 4
#define I2C_CONFIG {        \
  .i2s      = I2C_PORT,     \
  .scl_port = I2C_SCL_PORT, \
  .scl_pin  = I2C_SCL_PIN,  \
  .scl_af   = I2C_SCL_AF,   \
  .sda_port = I2C_SDA_PORT, \
  .sda_pin  = I2C_SDA_PIN,  \
  .sda_af   = I2C_SDA_AF,   \
}

/* --- HARDWARE_ADC  --- */
#define ADC_CH_COUNT               3
#define ADC_CH_AVR_COUNT           1
#define ADC_CH_CONFIG      {             \
  [POT_ADC_CH_INDEX]   = POT_ADC_CH,     \
  [JOY_X_ADC_CH_INDEX] = JOY_X_ADC_CH,   \
  [JOY_Y_ADC_CH_INDEX] = JOY_Y_ADC_CH    \
}

/* --- HARDWARE_UART  --- */
// PA2 = USART2_TX, PA3 = USART2_RX, AF7
#define USART_TX_PORT               GPIOA
#define USART_TX_PIN                2
#define USART_TX_AF                 7
#define USART_RX_PORT               GPIOA
#define USART_RX_PIN                3
#define USART_RX_AF                 7
#define USART_BAUDRATE              115200U
#define USART_PCLK1                 42000000U

#endif /* BOARD_CONFIG_H */