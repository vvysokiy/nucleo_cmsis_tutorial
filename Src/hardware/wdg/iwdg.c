#include <stdio.h>

#include "iwdg.h"

void iwdgInit(void) {
  /*
  T_timeout = (4 * 2^PR) * (RLR + 1) / f_LSI
  - `PR` (prescaler) — делитель: 0→/4, 1→/8, ... 6→/256.
  - `RLR` — значение перезагрузки счётчика (12 бит, 0..4095).
  - `f_LSI` ≈ 32000 Гц (номинал).
  Пусть T_timeout=1с: `PR=4` (/64), `RLR=499`:
  T_timeout = 64 * 500 / 32000 = 1c
  */

  /*
  IWDG_KR:
  - 5555: включение доступа к регистрам IWDG_PR и IWDG_RLR
  - CCCC: страт watchdog
  - AAAA: покормить
  */
  IWDG->KR = 0xCCCC;   // СТАРТ: запускает счётчик и форсит LSI ON (иначе PVU/RVU не синхронизируются)
  IWDG->KR = 0x5555;   // разрешить доступ к IWDG_PR и IWDG_RLR
  /*
  IWDG_PR:
  000: divider /4
  001: divider /8
  010: divider /16
  011: divider /32
  100: divider /64
  101: divider /128
  110: divider /256
  111: divider /256
  */
  IWDG->PR  = 0b100U;
  IWDG->RLR = 499;
  while (IWDG->SR) {}                 // ждём синхронизации PR и RLR (LSI уже тикает)
  IWDG->KR  = 0xAAAA;                 // refresh (загрузить новый RLR в счётчик)
}

void iwdgRefresh(void) {
  IWDG->KR = 0xAAAA;   // перезагрузить счётчик — «я жив»
}

void printResetCause(void) {
  if      (RCC->CSR & RCC_CSR_IWDGRSTF) printf("Reset cause: IWDG\n");
  else if (RCC->CSR & RCC_CSR_WWDGRSTF) printf("Reset cause: WWDG\n");
  else if (RCC->CSR & RCC_CSR_SFTRSTF)  printf("Reset cause: SOFTWARE\n");
  else if (RCC->CSR & RCC_CSR_PORRSTF)  printf("Reset cause: POWER-ON\n");
  else if (RCC->CSR & RCC_CSR_PINRSTF)  printf("Reset cause: PIN\n");
  else                                  printf("Reset cause: UNKNOWN\n");
  RCC->CSR |= RCC_CSR_RMVF;   // очистить флаги, иначе они «слипнутся» в след. раз
}