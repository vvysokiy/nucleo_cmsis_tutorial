#include "sys_tick_config.h"
#include "iwdg.h"

uint32_t SystemCoreClock = 84000000U; // 84MHz

void systemTickConfiguration() {
    // 1 ms при 84 MHz
    if (SysTick_Config(SystemCoreClock / 1000U)) {
        // ошибка: период слишком большой для 24 бит
    }
}

volatile uint32_t systick_ms;

void SysTick_Handler(void) {
    systick_ms++;
}

void delayMs(uint32_t ms) {
    uint32_t start = systick_ms;

    while (systick_ms - start < ms) {
      iwdgRefresh();
      __WFI();
    }
}