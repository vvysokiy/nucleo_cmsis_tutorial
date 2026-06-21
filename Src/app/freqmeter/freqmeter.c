#include "freqmeter.h"

#include "board_config.h"
#include "gpio.h"
#include "tim.h"

void freqmeterInit(void) {
  gpioSetMode(NE555P_PORT, NE555P_PIN, GPIO_MODE_AF);
  gpioSetAF(NE555P_PORT, NE555P_PIN, NE555P_AF);
  /**
   * Настройка таймера:
   * PSC = 84 - 1     (1 мкс на тик)
   * ARR = 0xFFFF     (под слушатель заполняем по максимому)
   */
  timSetTiming(NE555P_TIM, 84, 0xFFFF);
  timConfigInputCapture(NE555P_TIM, NE555P_TIM_CH, NE555P_TIM_IR);
  timStart(NE555P_TIM);
}

volatile uint32_t g_cap_period = 0;   // CCR1, тики (мкс)
volatile uint32_t g_cap_high   = 0;   // CCR2, тики (мкс)
volatile uint8_t  g_cap_ready  = 0;

void TIM1_CC_IRQHandler(void) {
    if (timInputCaptureValueIsReady(NE555P_TIM)) {     // период захвачен
        g_cap_period = NE555P_TIM->CCR1;     // чтение CCR1 сбрасывает CC1IF
        g_cap_high   = NE555P_TIM->CCR2;
        g_cap_ready  = 1;              // только флаг!
    }
}

bool freqmeterRead(uint32_t *freqHz, uint32_t *dutyPct) {
  if (!g_cap_ready) return false;
  g_cap_ready = 0;
  uint32_t period = g_cap_period;
  if (period == 0) return false;
  *freqHz  = 1000000U / period;        // тик = 1 мкс
  *dutyPct = g_cap_high * 100U / period;
  return true;
}