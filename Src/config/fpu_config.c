#include "fpu_config.h"

#define CPACR_CP10_FULL_ACCESS  (3UL << (10U * 2U))
#define CPACR_CP11_FULL_ACCESS  (3UL << (11U * 2U))

void fpuInit(void) {
#if (__FPU_USED == 1)
    /* set CP10 and CP11 Full Access */
    SCB->CPACR |= (CPACR_CP10_FULL_ACCESS | CPACR_CP11_FULL_ACCESS);
    /**
     * Data Synchronization Barrier
     * завершает все предыдущие операции по памяти перед выполнением следующих инструкций
     */
    __DSB();
    /**
     * Instruction Synchronization Barrier
     * сбрасывает конвейер команд, чтобы все изменения настройки процессора вступили в силу немедленно
     */
    __ISB();
#endif
}
