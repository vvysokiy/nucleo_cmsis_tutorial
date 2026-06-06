#include "sys_clock_config.h"

/**
  * @brief  System Clock Configuration
  *         The system Clock is configured as follow :
  *            System Clock source            = PLL (HSE)
  *            SYSCLK(Hz)                     = 84000000
  *            HCLK(Hz)                       = 84000000
  *            AHB Prescaler                  = 1
  *            APB1 Prescaler                 = 2
  *            APB2 Prescaler                 = 1
  *            HSE Frequency(Hz)              = 8000000
  *            PLL_M                          = 8
  *            PLL_N                          = 336
  *            PLL_P                          = 4
  *            VDD(V)                         = 3.3
  *            Main regulator output voltage  = Scale2 mode
  *            Flash Latency(WS)              = 2
  * @param  None
  * @retval None
  */
void systemClockConfiguration() {
    // Включаем bypass, т.к. на Nucleo-F401RE резонатором выступает ST-LINK (MCO)
    RCC->CR |= RCC_CR_HSEBYP;
    // Включаем HSE и ждём готовности (для Nucleo-F401RE это square wave от ST-LINK MCO)
    RCC->CR |= RCC_CR_HSEON;
    while(!(RCC->CR & RCC_CR_HSERDY)) {
        __NOP();
    }
    // Выбираем HSE как источник системного тактирования, ждём SWS
    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |= RCC_CFGR_SW_HSE;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_HSE) {
        __NOP();
    }
    // Выключаем внутренний генератор HSI (RC 16 МГц)
    RCC->CR &= ~RCC_CR_HSION;
    // Обнуляем поле подстройки HSI (HSITRIM)
    RCC->CR &= ~RCC_CR_HSITRIM;

    /* Настрока PLL */

    // Выключаем PLL на время настройки
    RCC->CR &= ~RCC_CR_PLLON;
    // Делаем HSE источником тактового сигнала для PLL
    RCC->PLLCFGR |= RCC_PLLCFGR_PLLSRC_HSE;

    /*
        Выстявляем частоту через PLL уравнение: SYSCLK = (HSE / M) × N / P
        Где:
        - целевой SYSCLK = 84 МГц
        - HSE = 16 МГц (stm32f401)
        - HSE / M должно быть 0.95–2.1 МГц =>
            - возьмем PLLM=25
        - f_VCO = (HSE/M)×N должно быть в пределах 100–432 МГц =>
            - PLLN = 336
            - делитель P = 4
    */
    RCC->PLLCFGR &= ~RCC_PLLCFGR_PLLM_Msk; // Выставляем нули
    RCC->PLLCFGR |= 8ul << RCC_PLLCFGR_PLLM_Pos;
    RCC->PLLCFGR &= ~RCC_PLLCFGR_PLLN_Msk; // Выставляем нули
    RCC->PLLCFGR |= 336ul << RCC_PLLCFGR_PLLN_Pos;
    RCC->PLLCFGR &= ~RCC_PLLCFGR_PLLP_Msk; // Выставляем нули
    RCC->PLLCFGR |= 1 << RCC_PLLCFGR_PLLP_Pos;

    /*
    До включения PLL:
    Настройка тактов ожидания для Flash памяти
    Для SYSCLK = 84 МГц установим LATENCY = 0010 (Two wait states)
    */
    FLASH->ACR &= ~FLASH_ACR_LATENCY; // Очищаем
    FLASH->ACR |= FLASH_ACR_LATENCY_2WS; // Устанавливаем 2 wait

    /*
    До включения PLL:
    Настройка делителя частоты на шинах HCLK/PCLK1(APB1)/PCLK2(APB2)
    через соответствующие поля HPRE/PPRE1/PPRE2
    */
    RCC->CFGR &= ~(
        RCC_CFGR_HPRE |
        RCC_CFGR_PPRE1 |
        RCC_CFGR_PPRE2);
    RCC->CFGR |=
        RCC_CFGR_HPRE_DIV1 |
        RCC_CFGR_PPRE1_DIV2 |
        RCC_CFGR_PPRE2_DIV1;

    // Включаем PLL после настройки и ждем готовности
    RCC->CR |= RCC_CR_PLLON;
    while(!(RCC->CR & RCC_CR_PLLRDY)) {
        __NOP();
    }

    // Меняем режим с HSE на PLL и ждем готовности
    RCC->CFGR &= ~RCC_CFGR_SW;
    RCC->CFGR |= RCC_CFGR_SW_PLL;
    while ((RCC->CFGR & RCC_CFGR_SWS) != RCC_CFGR_SWS_PLL) {
        __NOP();
    }
}
