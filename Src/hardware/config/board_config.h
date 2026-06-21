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
// PA4 - IN4
#define JOY_Y_PORT         GPIOA
#define JOY_Y_PIN          4
#define JOY_Y_ADC_CH       4

/* --- NE555P --- */
// PA8 - AF1 - TIM1_CH1
#define NE555P_PORT        GPIOA
#define NE555P_PIN         8
#define NE555P_AF          1
#define NE555P_TIM         TIM1
#define NE555P_TIM_CH      TIM_CH_1
#define NE555P_TIM_IR      TIM1_CC_IRQn

#endif /* HARDWARE_BOARD_CONFIG_H */