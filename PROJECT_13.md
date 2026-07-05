# Проект 13 — Снять чёрный ящик: Startup + Linker Script + C runtime

Цель — перестать воспринимать «магию» между подачей питания и первой строкой
`main()` как данность. Ты уже полгода пишешь bare-metal CMSIS, но не разбирал по
косточкам, откуда всё это стартует. Этот проект — «под капотом»: как процессор
попадает в `Reset_Handler`, как раскладываются глобальные переменные, откуда
берётся стек, куда девается `printf`, как включается FPU и зачем нужен линкер-скрипт.

Платформа: NUCLEO-F401RE, SYSCLK 84 МГц, CMSIS + arm-none-eabi-gcc, newlib-nano.

Опирается на **весь** предыдущий bare-metal роадмап (проекты 1–12) — здесь мы не
добавляем новую периферию, а разбираем инфраструктуру, которая всё это время
работала «сама».

> **Новое в этом проекте — не железо, а среда исполнения.** До сих пор ты писал
> прикладной код внутри уже готового «песочного домика». Сейчас разбираем сам
> песочный домик: `startup_stm32f401retx.s`, `STM32F401RETX_FLASH.ld`,
> `SystemInit`, newlib syscalls (`_write`, `_sbrk`), `SCB->CPACR` (FPU). После
> этого проекта ты сможешь **сам** написать startup для нового МК и объяснить
> каждую строчку `.ld`-файла.

---

## 1. Что понадобится

**Железо:** ничего нового. Плата + ST-Link + желательно GDB (`arm-none-eabi-gdb`),
чтобы пошагово посмотреть, что происходит от reset до `main`.

**Уже готово в проекте (это и есть предмет изучения):**
- `Startup/startup_stm32f401retx.s` — таблица векторов + `Reset_Handler`.
- `STM32F401RETX_FLASH.ld` — линкер-скрипт (`MEMORY`, `SECTIONS`, символы).
- `STM32F401RETX_RAM.ld` — альтернативный вариант (загрузка в RAM, ознакомительно).
- `cmake/arm-none-eabi-gcc.cmake` — флаги компилятора и линкера
  (`-mfpu=fpv4-sp-d16 -mfloat-abi=hard`, `--specs=nosys.specs --specs=nano.specs`).
- `Src/sys/syscalls.c` и `Src/sys/sysmem.c` — заглушки newlib (сейчас **закомменчены**
  в `CMakeLists.txt`, потому что стоит `--specs=nosys.specs`; мы это разберём).
- `Src/hardware/config/fpu_config.c` — уже включает FPU в `SCB->CPACR`.
- `Src/hardware/usart/usart_dma_tx.c` — уже содержит **свой** `_write` через DMA
  (именно поэтому `printf` работает). Разберём эту связку.

**Что добавим (или переосмыслим):**
- Прокомментируем `.s` и `.ld` построчно (в отдельной ветке — не ломая рабочий код).
- Подключим свой `syscalls.c` вместо `nosys.specs` и увидим разницу.
- Проведём диагностические эксперименты (уменьшить heap → `malloc` вернёт NULL;
  расписать стек → HardFault; разместить функцию в RAM через `.RamFunc`).
- Разберём `map`-файл и `arm-none-eabi-size` — где сколько заняли flash/RAM.

---

## 2. Карта ресурсов и артефактов

Периферии как таковой нет — весь предмет изучения это инструменты сборки, ядро
Cortex-M4 и память. Но регистры/символы тоже есть.

| Ресурс / артефакт | Что это | Где живёт в проекте |
|-------------------|---------|---------------------|
| `.isr_vector` | секция с таблицей векторов | `startup_stm32f401retx.s` (`g_pfnVectors`) |
| `Reset_Handler` | точка входа после reset | `startup_stm32f401retx.s` |
| `SystemInit()` | ранняя инициализация ядра | CMSIS `system_stm32f4xx.c` (weak) |
| `__libc_init_array` | вызов C++ конструкторов / `__attribute__((constructor))` | newlib |
| `MEMORY {}` | описание регионов flash/RAM | `STM32F401RETX_FLASH.ld` |
| `SECTIONS {}` | раскладка секций по регионам | там же |
| `_estack`, `_sdata`, `_edata`, `_sbss`, `_ebss`, `_sidata`, `_end` | символы линкера | там же |
| `_Min_Heap_Size`, `_Min_Stack_Size` | резерв под heap/stack | там же |
| `SCB->VTOR` | адрес таблицы векторов в runtime | CMSIS `SystemInit()` |
| `SCB->CPACR` (CP10/CP11) | доступ к FPU | `fpu_config.c` |
| `_write`, `_sbrk` | newlib syscalls | `usart_dma_tx.c` (свой `_write`), `sysmem.c` (свой `_sbrk`, закоммечен) |
| `--specs=nano.specs` | использовать newlib-nano | `arm-none-eabi-gcc.cmake` |
| `--specs=nosys.specs` | заглушки для syscalls | `arm-none-eabi-gcc.cmake` |
| `.map` файл | что где легло | генерирует линкер (`-Wl,-Map=…`) |
| `nucleo_cmsis_tutorial.elf` | итоговый ELF со всеми секциями | папка `build/` |

---

## 3. Теория

### 3.0 Словарь сокращений

| Сокр. | Полное имя | Простыми словами |
|-------|-----------|------------------|
| **Reset** | сброс МК | питание подали / кнопка / watchdog / прыжок в 0 |
| **VTOR** | Vector Table Offset Register | адрес, откуда ядро читает таблицу векторов |
| **SP** | Stack Pointer (R13) | указатель вершины стека |
| **PC** | Program Counter (R15) | адрес текущей инструкции |
| **LR** | Link Register (R14) | «куда вернуться» |
| **MSP / PSP** | Main / Process Stack Pointer | 2 варианта SP (MSP — до RTOS/у нас всегда) |
| **`.text`** | code section | машинные инструкции, кладутся во flash |
| **`.rodata`** | read-only data | константы, строковые литералы; во flash |
| **`.data`** | initialised data | глобалы с ненулевой инициализацией: `int x=5;` |
| **`.bss`** | Block Started by Symbol | глобалы, инициализированные нулём (или без инициализатора) |
| **heap** | куча | пул под `malloc`/`free`; растёт вверх |
| **stack** | стек | локальные переменные, адрес возврата; растёт вниз |
| **VMA** | Virtual Memory Address | где переменная **лежит в runtime** (в RAM) |
| **LMA** | Load Memory Address | где переменная **лежит при заливке** (во flash) |
| **`_sidata` / `_sdata` / `_edata`** | символы `.data` | LMA-начало / VMA-начало / VMA-конец `.data` |
| **`_sbss` / `_ebss`** | символы `.bss` | начало / конец `.bss` в RAM |
| **`_estack`** | end of stack | адрес вершины стека (`RAM_END`) |
| **`_end`** | end of `.bss` | начало heap для `_sbrk` |
| **CMSIS** | Cortex Microcontroller Software Interface Standard | «HAL-нижнего уровня»: описания регистров, интринсики |
| **newlib** | libc для embedded | реализация `printf`, `malloc`, `strcpy` и т.п. |
| **newlib-nano** | облегчённая newlib | меньше кода, без `long long` в `printf` по умолчанию |
| **syscall** | системный вызов | «низ» libc, который **обязан** реализовать пользователь (`_write`, `_sbrk`, …) |
| **specs-file** | набор флагов для gcc | «профиль» линковки: `nano.specs`, `nosys.specs` |
| **`.specs`** | формат этих файлов | обычно передаётся как `--specs=<name>.specs` |
| **FPU** | Floating Point Unit | аппаратный сопроцессор для float (у Cortex-M4**F** есть) |
| **CPACR** | Coprocessor Access Control Register | доступ к сопроцессорам CP10/CP11 (FPU) |
| **lazy stacking** | ленивое сохранение FPU-контекста | не сохранять S0-S31 в ISR, пока FPU не понадобился |
| **`.RamFunc`** | секция «код в RAM» | функции, копируемые из flash в RAM для быстрого/безопасного выполнения |
| **map-файл** | отчёт линкера | «какая функция/переменная где легла, сколько заняла» |

### 3.1 Что происходит при подаче питания (reset flow)

Cortex-M — крайне минималистичное ядро: **никакого BIOS, никаких магических
последовательностей**. При любом reset (питание, кнопка, watchdog, `NVIC_SystemReset`)
происходит ровно следующее:

```text
1. Ядро читает 2 слова из адреса 0x0000_0000:
     [0x0000_0000]  → загружает в MSP (начальный указатель стека)
     [0x0000_0004]  → загружает в PC  (адрес Reset_Handler + 1 для thumb)

2. Начинает выполнять инструкции по PC. Всё.
```

Так работают **все** Cortex-M. Значит, самое главное — чтобы **по адресу 0** лежала
правильная таблица векторов. На STM32 адрес 0 «зеркалит» на flash (`0x0800_0000`)
через настройки `BOOT0`/`BOOT1` (у нас `BOOT0 = 0` → boot from main flash memory).

> Именно поэтому в `.ld`-файле первая секция — `.isr_vector`, и она размещается в
> самом начале `FLASH`. Первая же переменная в этой секции — `_estack` (начальный
> SP), вторая — `Reset_Handler` (начальный PC). Больше ничего для «оживления» ядру
> не нужно.

### 3.2 Таблица векторов (`g_pfnVectors`)

Смотрим на `startup_stm32f401retx.s`:

```12:12:Startup/startup_stm32f401retx.s
  .section .isr_vector,"a",%progbits
```

Это метка секции, куда мы кладём массив адресов. Формат ровно как в ARMv7-M
Architecture Reference Manual (B1.5):

| Индекс | Что | Пример у нас |
|--------|-----|--------------|
| 0 | Initial MSP | `_estack` = `0x2001_8000` (конец 96 КБ RAM) |
| 1 | Reset | `Reset_Handler` |
| 2 | NMI | `NMI_Handler` |
| 3 | HardFault | `HardFault_Handler` |
| 4 | MemManage | `MemManage_Handler` |
| 5 | BusFault | `BusFault_Handler` |
| 6 | UsageFault | `UsageFault_Handler` |
| 7–10 | Reserved | `0` |
| 11 | SVCall | `SVC_Handler` |
| 12 | DebugMon | `DebugMon_Handler` |
| 13 | Reserved | `0` |
| 14 | PendSV | `PendSV_Handler` |
| 15 | SysTick | `SysTick_Handler` |
| 16+ | внешние IRQ | `EXTI0_IRQHandler`, `USART2_IRQHandler`, `DMA1_Stream6_IRQHandler`, … |

Обрати внимание на `.weak` в конце файла:

```244:245:Startup/startup_stm32f401retx.s
	.weak	NMI_Handler
	.thumb_set NMI_Handler,Default_Handler
```

Это значит: «если пользователь не определил свою функцию `NMI_Handler` — используй
`Default_Handler` (пустой бесконечный цикл)». Именно поэтому в `usart_dma_tx.c` ты
пишешь просто:

```62:62:Src/hardware/usart/usart_dma_tx.c
void DMA1_Stream6_IRQHandler(void) {
```

и «побеждаешь» `.weak`-заглушку из startup. Никакой явной регистрации не нужно.

### 3.3 `Reset_Handler` построчно

Разберём весь код между reset и `main`:

```57:99:Startup/startup_stm32f401retx.s
Reset_Handler:
  ldr   r0, =_estack
  mov   sp, r0          /* set stack pointer */
  bl  SystemInit

  ldr r0, =_sdata
  ldr r1, =_edata
  ldr r2, =_sidata
  movs r3, #0
  b LoopCopyDataInit
  ...
  bl __libc_init_array
  bl main

LoopForever:
  b LoopForever
```

Пошагово, что тут происходит и **зачем**:

1. **`mov sp, r0` (SP := `_estack`)** — почему это дублирует то, что уже сделало
   ядро при reset (см. 3.1)? На всякий случай / для сценариев, когда в `Reset_Handler`
   попали не через настоящий reset (например, прыжок из bootloader без сброса SP).
2. **`bl SystemInit`** — вызов функции из CMSIS (`system_stm32f4xx.c`). Она:
   - включает FPU (у CMSIS-шаблона тоже стоит установка `CPACR`, но она обусловлена
     макросами `__FPU_PRESENT`/`__FPU_USED` — если в CMakeLists.txt их нет,
     `SystemInit` FPU не тронет, и его надо включать своим `fpuInit()` в `main`);
   - выставляет `SCB->VTOR = FLASH_BASE | VECT_TAB_OFFSET;` (обычно `0x0800_0000`);
   - сбрасывает `RCC` в дефолтное состояние (не все версии это делают).
   > Наш проект помещает `fpuInit()` **в начало `main`** — потому что CMSIS-шаблон
   > `SystemInit` в bare-metal этот шаг иногда пропускает. Это и есть тот случай,
   > когда «чёрный ящик» надо перепроверить (эксперимент 5.5).
3. **Копирование `.data` из flash в RAM.** Инициализированные глобалы
   (`int counter = 42;`) физически лежат в двух местах:
   - во flash — исходное значение (LMA);
   - в RAM — рабочая копия (VMA).
   Стартап-код побайтно (точнее, по 4 байта) копирует из `_sidata` (LMA) в
   диапазон `[_sdata; _edata)` (VMA). Без этого шага `counter` при старте будет
   равен «чему бог послал», а не 42.
4. **Зануление `.bss`.** Всё, что не инициализировано или инициализировано нулём
   (`static int x;`, `int arr[100];`), лежит в `.bss` и должно быть обнулено вручную.
   Тоже цикл `str r3=0, [r2]; r2 += 4;` до `_ebss`. Это требование стандарта C:
   *«all objects with static storage duration are initialized to zero before startup»*.
5. **`bl __libc_init_array`** — newlib вызывает все функции из массива
   `.init_array` (это C++-конструкторы глобальных объектов и функции с
   `__attribute__((constructor))`). В голом C проекте массив пустой — но линкер
   всё равно резервирует секции `.preinit_array` / `.init_array` / `.fini_array`
   (см. `.ld`-файл, строки 105–132).
6. **`bl main`** — прыжок в твой `main()`. Обычная функция, без магии.
7. **`LoopForever: b LoopForever`** — куда попадём, если `main()` вернулся
   (в embedded нормальный `main` — `for(;;)`, но подстраховка есть).

> **Ключевая мысль:** между reset и `main()` — ~40 строк на ассемблере. Всё
> остальное («откуда `printf`?», «кто создал `counter=42`?») — уже прикладная
> тема, а не «магия ядра».

### 3.4 Секции памяти: `.text`, `.rodata`, `.data`, `.bss`, heap, stack

Всё, что компилятор порождает из твоего кода, попадает в одну из **секций**
ELF-файла. Линкер потом раскладывает эти секции по физическим регионам памяти.

| Секция | Что туда | Где живёт | Пример |
|--------|----------|-----------|--------|
| `.text` | код (машинные инструкции) | FLASH | все твои функции |
| `.rodata` | константы, строковые литералы | FLASH | `const uint8_t table[] = {...};`, `"Hello\n"` |
| `.data` | глобалы с ненулевой инициализацией | RAM (копия в FLASH) | `int counter = 42;` |
| `.bss` | глобалы, инициализированные нулём | RAM (обнуляется в startup) | `static uint8_t buf[512];` |
| heap | пул под `malloc` | RAM (от `_end` вверх) | результат `malloc(N)` |
| stack | локальные, адреса возврата | RAM (от `_estack` вниз) | параметры функций, локалы |

Схема памяти STM32F401RE (96 КБ RAM):

```text
0x2001_8000  ┌─────────────────────┐  ← _estack (SP при старте)
             │                     │
             │        STACK        │  растёт ВНИЗ (push уменьшает SP)
             │         ↓           │
             ├─────────────────────┤  ← граница «stack vs heap»
             │                     │     (проверяется в _sbrk)
             │         ↑           │
             │        HEAP         │  растёт ВВЕРХ (malloc двигает _sbrk)
             ├─────────────────────┤  ← _end   (начало heap)
             │        .bss         │
             ├─────────────────────┤  ← _sbss / _ebss
             │        .data        │  ← _sdata / _edata (в RAM)
0x2000_0000  └─────────────────────┘  ← ORIGIN(RAM)

0x0808_0000  ┌─────────────────────┐  ← FLASH_END (512 КБ)
             │        .rodata      │
             │        .text        │
             │        _sidata      │  (LMA .data — образ, копируется в RAM)
             │        vector table │  ← начало FLASH (в 0)
0x0800_0000  └─────────────────────┘  ← ORIGIN(FLASH)
```

`stack` и `heap` живут в одной RAM и растут навстречу друг другу. Если они
столкнутся — переменные затрут друг друга, будет непредсказуемое поведение
(привет, Проект 14 «Fault-обработчики»). У нас в `sysmem.c` явная проверка:

```69:73:Src/sys/sysmem.c
  if (__sbrk_heap_end + incr > max_heap)
  {
    errno = ENOMEM;
    return (void *)-1;
  }
```

где `max_heap = _estack - _Min_Stack_Size`. То есть под стек всегда зарезервировано
`_Min_Stack_Size` (у нас `0x400 = 1024` байт), и `malloc` в этот регион не полезет.

### 3.5 Linker script построчно

Файл `STM32F401RETX_FLASH.ld` — это «инструкция линкеру»: как раскладывать секции
объектных файлов по регионам памяти. Основные блоки:

**`ENTRY(Reset_Handler)`** — какой символ считать точкой входа (кладётся в ELF-заголовок,
используется GDB и симуляторами).

**`MEMORY { ... }`** — описание физических регионов:

```45:49:STM32F401RETX_FLASH.ld
MEMORY
{
  RAM    (xrw)    : ORIGIN = 0x20000000,   LENGTH = 96K
  FLASH    (rx)    : ORIGIN = 0x8000000,   LENGTH = 512K
}
```

Флаги в скобках — атрибуты (для документации / проверок):
- `x` = executable, `r` = readable, `w` = writable.
- RAM у нас `xrw` — код можно и выполнять из RAM (нужно для `.RamFunc`, п. 3.9).
- FLASH — `rx`, писать нельзя (только через `FLASH->CR`, это тема Проекта 18).

**`SECTIONS { ... }`** — как раскладывать секции ELF по этим регионам. Синтаксис:

```
.имя_секции :
{
    ... (что положить сюда) ...
} >РЕГИОН [AT>ВТОРОЙ_РЕГИОН]
```

- `>FLASH` — секция ляжет **и** будет исполняться из FLASH.
- `>RAM AT> FLASH` — секция **живёт в RAM** (VMA), но её **образ хранится во FLASH**
  (LMA) и стартап-код должен скопировать. Ровно так у нас сделано с `.data`:

```137:150:STM32F401RETX_FLASH.ld
  _sidata = LOADADDR(.data);

  .data :
  {
    . = ALIGN(4);
    _sdata = .;
    *(.data)
    *(.data*)
    *(.RamFunc)
    *(.RamFunc*)
    . = ALIGN(4);
    _edata = .;
  } >RAM AT> FLASH
```

Что тут происходит:
- `_sidata = LOADADDR(.data);` — сохранить LMA-адрес (во flash), где лежит образ.
- `_sdata = .;` — точка «сейчас» = начало `.data` в RAM (VMA).
- `*(.data) *(.data*)` — собрать все входные секции `.data*` из всех объектных файлов.
- `*(.RamFunc*)` — сюда же положить функции, помеченные `__attribute__((section(".RamFunc")))`
  (они попадут в RAM, но образ пойдёт из flash).
- `_edata = .;` — конец `.data` в RAM.
- `>RAM AT> FLASH` — VMA в RAM, LMA во flash.

Всё это стартап-код потом использует:

```64:78:Startup/startup_stm32f401retx.s
  ldr r0, =_sdata
  ldr r1, =_edata
  ldr r2, =_sidata
  ...
CopyDataInit:
  ldr r4, [r2, r3]
  str r4, [r0, r3]
```

Идёт побайтовое (пословное) копирование из `_sidata` в `[_sdata; _edata)`.

**Секция `.bss`** — проще: живёт только в RAM, ничего не копировать, только обнулить:

```153:166:STM32F401RETX_FLASH.ld
  .bss :
  {
    _sbss = .;
    __bss_start__ = _sbss;
    *(.bss)
    *(.bss*)
    *(COMMON)
    . = ALIGN(4);
    _ebss = .;
    __bss_end__ = _ebss;
  } >RAM
```

Обрати внимание на `*(COMMON)` — старый C-режим «tentative definitions». Если ты
пишешь `int x;` **в двух `.c`-файлах одновременно**, линкер их сольёт в один — это
исторический артефакт, лучше не пользоваться.

**`._user_heap_stack`** — не настоящая секция, а способ проверить, что оставшейся
RAM хватает под требуемый минимум heap+stack:

```169:177:STM32F401RETX_FLASH.ld
  ._user_heap_stack :
  {
    . = ALIGN(8);
    PROVIDE ( end = . );
    PROVIDE ( _end = . );
    . = . + _Min_Heap_Size;
    . = . + _Min_Stack_Size;
    . = ALIGN(8);
  } >RAM
```

- `PROVIDE(_end = .)` — символ `_end` определяем в точке «конец `.bss`». Именно от
  него растёт heap (см. `sysmem.c:__sbrk_heap_end = &_end`).
- Дальше **резервируем** место под heap и stack (просто двигаем текущий адрес).
  Если это не влезло в RAM — линкер выдаст ошибку `region 'RAM' overflowed`.
  Так мы страхуемся: не «сначала соберётся, потом упадёт в runtime», а «не
  соберётся вообще».

**Символы линкера**. `_sdata`, `_edata`, `_sbss`, `_ebss`, `_sidata`, `_estack`,
`_end`, `_Min_Stack_Size` — это **не переменные C**. У них нет значения — только
**адрес**. В C с ними работают так:

```c
extern uint8_t _end;                 // объявляем «где-то есть символ _end»
uint32_t heap_start = (uint32_t)&_end;   // адрес _end — это и есть значение
```

Именно так и делается в `sysmem.c:55`. Никогда не пиши `uint32_t x = _end;` —
это возьмёт «содержимое по адресу _end», а не сам адрес.

### 3.6 Что делает `__libc_init_array`

Между `bss cleared` и `main()` вызывается `__libc_init_array` из newlib. Она:
1. Вызывает всё из `.preinit_array` (обычно пусто).
2. Вызывает `_init` (пусто для C).
3. Проходит по `.init_array` и вызывает каждую функцию — это C++ конструкторы
   глобалов и функции с `__attribute__((constructor))`.

В нашем `.ld`-файле эти массивы объявлены явно:

```114:122:STM32F401RETX_FLASH.ld
  .init_array (READONLY) :
  {
    . = ALIGN(4);
    PROVIDE_HIDDEN (__init_array_start = .);
    KEEP (*(SORT(.init_array.*)))
    KEEP (*(.init_array*))
    PROVIDE_HIDDEN (__init_array_end = .);
    . = ALIGN(4);
  } >FLASH
```

- `KEEP(...)` — не выбрасывать эту секцию, даже если `--gc-sections` посчитает
  «неиспользуемой» (у нас `--gc-sections` включён в cmake-скрипте).
- `SORT(.init_array.*)` — конструкторы вызывать в порядке приоритетов
  (`__attribute__((constructor(101)))`).
- `PROVIDE_HIDDEN` — символ создать, если не определён, и не экспортировать наружу.

Проверить эксперимент: если в чистом C `void foo(void) __attribute__((constructor))`
поставить `printf("hello\n")` — оно напечатается **до** `main`. Полезно понимать,
как это работает, чтобы потом с FreeRTOS/C++ не удивляться «магии».

### 3.7 C runtime: newlib, newlib-nano, specs-файлы

`printf`, `malloc`, `strcpy`, `sprintf` — это не язык C. Это функции стандартной
библиотеки (libc). У arm-none-eabi-gcc есть две реализации:

- **newlib** (полная) — быстрая, поддерживает `long long` в `printf`, но большая
  (~50–100 КБ добавки к flash).
- **newlib-nano** — облегчённая, ужимает `printf`, экономит RAM. **По умолчанию
  без поддержки `%lld`/`%f`** — их надо явно включать линкер-флагами (`-u _printf_float`).

Выбор — через specs-файлы:

```44:44:cmake/arm-none-eabi-gcc.cmake
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} --specs=nosys.specs --specs=nano.specs")
```

- `--specs=nano.specs` — использовать newlib-nano.
- `--specs=nosys.specs` — подставить **заглушки** для всех syscalls (`_write`,
  `_read`, `_sbrk`, `_exit`, `_close`, …). Заглушки возвращают ошибку.

Что такое **syscalls**? Newlib написана «для юникс-подобной системы»: чтобы
`printf` работал, он под капотом вызывает `write(1, buf, len)` — а `write`
превращается в вызов ядра ОС. У нас нет ОС, значит эту функцию должны предоставить
**мы**. `nosys.specs` кладёт пустышки, чтобы линкер не жаловался, но `printf`
никуда не пойдёт.

Именно поэтому у нас в `usart_dma_tx.c:80` есть:

```80:88:Src/hardware/usart/usart_dma_tx.c
int _write(int file, char *ptr, int len) {
  (void)file;
  for (int i = 0; i < len; i++) {
      if (ptr[i] == '\n') txPush('\r');
      txPush((uint8_t)ptr[i]);
  }
  txTryStart();
  return len;
}
```

Это и есть тот самый «наш syscall», через который `printf` попадает в UART.
Линкер видит два `_write`: один в `libnosys.a` (заглушка), другой — наш в
`usart_dma_tx.o`. Наш **не** `weak`, поэтому побеждает.

**Минимальный набор syscalls, которые может потребовать newlib:**

| Функция | Зачем | У нас реализована? |
|---------|-------|--------------------|
| `_write(fd, buf, len)` | output (`printf`, `puts`) | ✅ в `usart_dma_tx.c` (наша, DMA) |
| `_read(fd, buf, len)` | input (`scanf`, `gets`) | ❌ (заглушка из `nosys.specs`) |
| `_sbrk(incr)` | расширить heap для `malloc` | ❌ активно, но есть готовая в `sysmem.c` |
| `_close/_fstat/_isatty/_lseek/_open` | файловые | ❌ (`nosys.specs`) |
| `_exit(status)` | «умереть» | ❌ (`nosys.specs`) |
| `_kill/_getpid` | процессы | ❌ (`nosys.specs`) |

Если ты попробуешь `malloc(64)` **сейчас** — вернётся `NULL` (или sbrk-заглушка
пошлёт `-1`). Как только подключишь `Src/sys/sysmem.c` — заработает. Это один из
экспериментов.

### 3.8 FPU: включение, hard vs soft float, lazy stacking

STM32F401 — это Cortex-M4**F**: есть аппаратный FPU (VFPv4-SP, single-precision).
Но по умолчанию **FPU отключён**: обращение к его регистрам (S0-S31) вызывает
UsageFault. Нужно включить доступ к сопроцессорам CP10/CP11 в `SCB->CPACR`:

```6:20:Src/hardware/config/fpu_config.c
void fpuInit(void) {
#if (__FPU_USED == 1)
    SCB->CPACR |= (CPACR_CP10_FULL_ACCESS | CPACR_CP11_FULL_ACCESS);
    __DSB();
    __ISB();
#endif
}
```

- `CPACR` — регистр SCB, биты `[23:22]` = CP11, `[21:20]` = CP10. Значение `0b11` =
  «полный доступ». Оба нужно установить одинаково (FPU использует оба
  «сопроцессора»).
- `__DSB()` — Data Synchronization Barrier: дождаться, пока запись в CPACR дойдёт
  до шины.
- `__ISB()` — Instruction Synchronization Barrier: сбросить конвейер, чтобы
  следующая инструкция уже видела включенный FPU.

**Hard-float vs soft-float ABI.** Флаг компилятора:

```25:25:cmake/arm-none-eabi-gcc.cmake
set(TARGET_FLAGS "-mcpu=cortex-m4 -mfpu=fpv4-sp-d16 -mfloat-abi=hard ")
```

- `-mfpu=fpv4-sp-d16` — какой FPU: FPv4, single-precision, 16 double-регистров.
- `-mfloat-abi=hard` — параметры `float`/`double` передавать **в FPU-регистрах**
  (быстро). Альтернативы: `soft` (эмуляция, без FPU-инструкций) и `softfp` (FPU
  используется, но параметры через целочисленные регистры — для совместимости).
- Если у тебя `hard`, то и **вся** libc должна быть скомпилирована с `hard` —
  иначе линкер ругнётся `attribute mismatch`. newlib с `nano.specs` предоставляет
  такой вариант.

**`__FPU_USED` / `__FPU_PRESENT`** — макросы из CMSIS (`stm32f401xe.h` → `core_cm4.h`).
- `__FPU_PRESENT = 1` — «у ядра есть FPU» (для F401 всегда 1).
- `__FPU_USED = 1` — «пользователь использует FPU» (задаётся `-mfloat-abi=hard/softfp`).
Наш `fpuInit` включает FPU только если `__FPU_USED == 1` — иначе смысла нет.

**Lazy stacking.** При входе в ISR ядро автоматически сохраняет R0-R3, R12, LR,
PC, xPSR. Если FPU **используется**, надо ещё сохранить S0-S15 + FPSCR (17 слов —
дорого!). Cortex-M4F умеет делать это **лениво**: место в стеке зарезервировать,
но реально сохранять только если ISR обратится к FPU. Управляется через
`FPU->FPCCR` (флаги `ASPEN`, `LSPEN`). По умолчанию оба включены — оптимальный
режим. Трогать не надо, но полезно **знать**, что это существует, чтобы потом
не удивляться скачкам interrupt latency (± ~12 тактов) в проектах с FreeRTOS.

Проверка «FPU работает»: `printf("%.2f\n", 3.14159f);` — если распечатает
`3.14`, всё ок. Если система зависнет / появится HardFault — FPU не включён
(или newlib-nano не собрана с `_printf_float`).

### 3.9 Функции в RAM (`.RamFunc`) — зачем это

Иногда нужно, чтобы функция **выполнялась из RAM**, а не из flash:
1. **Перепрошивка flash из runtime** (Проект 18 — bootloader): пока `FLASH->CR`
   стирает сектор, чтение из этого же flash невозможно. Значит, функция стирания
   не может лежать во flash — она должна быть уже загружена в RAM.
2. **Скорость.** Flash имеет wait states (у нас `LATENCY_2WS`). RAM — 0 WS.
   Критичная по времени функция (например, обработчик прерывания с очень частым
   входом) может работать быстрее из RAM.
3. **Изоляция.** В некоторых сценариях безопасности код в RAM невидим для внешнего
   считывания через SWD (при определённых настройках RDP).

Как объявить:

```c
__attribute__((section(".RamFunc"), long_call))
void my_ram_func(void) {
    /* этот код будет физически лежать в RAM */
}
```

В `.ld`-файле мы уже видели, что `.RamFunc` идёт в секцию `.data`:

```144:145:STM32F401RETX_FLASH.ld
    *(.RamFunc)
    *(.RamFunc*)
```

То есть **образ** функции лежит во flash (LMA), а при старте стартап-код копирует
её в RAM (VMA — вместе с `.data`). Дальше `PC` прыгает в RAM-адрес.

Модификатор `long_call` (или `far`) нужен, потому что расстояние от «места вызова
во flash» до «функции в RAM» может превысить диапазон короткого `BL` (±16 МБ). На
F4 это обычно не критично (RAM и flash близко), но на некоторых МК — обязательно.

### 3.10 Инструменты анализа: `size`, `nm`, `objdump`, `map`

Собранный ELF (`build/nucleo_cmsis_tutorial.elf`) можно разобрать по секциям
разными утилитами arm-none-eabi:

**`arm-none-eabi-size`** — «сколько занял бинарь»:

```bash
arm-none-eabi-size build/nucleo_cmsis_tutorial.elf
   text	   data	    bss	    dec	    hex	filename
  15234	    108	   2048	  17390	   43ee	nucleo_cmsis_tutorial.elf
```

- `text` = `.text + .rodata + .isr_vector` — всё, что во flash.
- `data` = `.data` (лежит и во flash как образ, и в RAM как копия).
- `bss` = `.bss` — только в RAM.
- **Занято во flash** ≈ `text + data`. **Занято в RAM** ≈ `data + bss` (+ heap/stack
  сверху резерва).

Формат `-A` (по секциям):

```bash
arm-none-eabi-size -A build/nucleo_cmsis_tutorial.elf
```

Даст полный список секций с адресами.

**`arm-none-eabi-nm`** — таблица символов (что где лежит):

```bash
arm-none-eabi-nm --size-sort --print-size --radix=d build/nucleo_cmsis_tutorial.elf | tail -20
```

Покажет топ-функций по размеру. Крайне полезно, когда `.elf` неожиданно раздулся.

**`arm-none-eabi-objdump -d`** — дизассемблер:

```bash
arm-none-eabi-objdump -d build/nucleo_cmsis_tutorial.elf | less
```

Можно посмотреть, во что превратился твой `main()`, увидеть FPU-инструкции
(`vldr`, `vadd.f32`), увидеть, что компилятор соптимизировал.

**`.map`-файл** — уже генерируется линкером:

```45:45:cmake/arm-none-eabi-gcc.cmake
set(CMAKE_EXE_LINKER_FLAGS "${CMAKE_EXE_LINKER_FLAGS} -Wl,-Map=${CMAKE_PROJECT_NAME}.map -Wl,--gc-sections")
```

Найдёшь его как `build/nucleo_cmsis_tutorial.map`. Разделы:
- `Memory Configuration` — что задано в `MEMORY {}`.
- `Linker script and memory map` — какой объектный файл в какой адрес попал.
- `Cross Reference Table` — кто кого вызывает (по функциям).

Читать не построчно (там 50+ КБ), а **искать** конкретное:

```bash
rg "^\s+\.text\." build/nucleo_cmsis_tutorial.map | sort -k3 -n
```

покажет функции в порядке размера.

---

## 4. Пошаговый план работ

Идея: **не переписывать** стартап и `.ld`-файл с нуля (они уже правильные,
STM32CubeIDE-generated). Наша задача — **разобрать их** и **дополнить**
инфраструктуру своими компонентами.

### Шаг 1. Прокомментировать `startup_stm32f401retx.s` построчно

Задача: превратить чужой файл в **свой**. Сделай отдельную ветку
`ring2/13-startup-linker`, скопируй файл, добавь построчные комментарии на
русском (что делает `ldr r0, =_estack`, зачем `bl SystemInit`, что копирует
цикл `CopyDataInit`, что такое `.weak`).

Итог: файл, который ты можешь показать «на пальцах» и объяснить каждую строчку.

### Шаг 2. Прокомментировать `STM32F401RETX_FLASH.ld` построчно

Аналогично: разбор `ENTRY`, `MEMORY`, каждой `SECTIONS`-подсекции, символов,
`AT> FLASH`, `KEEP`, `PROVIDE`. Особое внимание — на `.data` (LMA vs VMA) и
`._user_heap_stack` (резерв под heap+stack).

Итог: разберёшь `map`-файл и увидишь, где именно физически лежит `counter`,
объявленный в `main.c`, где заканчивается heap и начинается stack.

### Шаг 3. Разобрать `SystemInit` (CMSIS)

Файл `system_stm32f4xx.c` идёт с CMSIS-пакетом (у тебя он в `Drivers/CMSIS/…`
или подтягивается CMSIS-заголовками). Найди его, прочитай `SystemInit`. Ответь:
- Что делает с `RCC`?
- Устанавливает ли `SCB->VTOR`?
- Пытается ли включить FPU?

Затем ответь: **зачем нам** свой `fpuInit()` в начале `main`, если `SystemInit`
уже вызывается из `Reset_Handler`? (Ответ: наш `SystemInit` пришёл в форме,
где включение FPU обусловлено `__FPU_USED`, но `SCB->CPACR` мог не быть тронут —
проверь глазами.)

### Шаг 4. Реализовать «свой» `_write` явно и понять, кто побеждает

Сейчас `_write` уже есть в `usart_dma_tx.c`. Проведи эксперимент:
1. Временно **закомментируй** `_write` в `usart_dma_tx.c`.
2. Пересобери. Убедись, что `printf` **перестал** выводить (вывод либо ничего,
   либо крутится в `nosys` заглушке).
3. Верни. Теперь понимаешь: **`printf` → `_write` → твой код → DMA → USART**.

Дополнительно: разберись, что делает `printResetCause()` (из `iwdg.c`) —
это твой первый шаг за `printf` в реальном сценарии.

### Шаг 5. Включить `syscalls.c` и `sysmem.c`

Сейчас в `CMakeLists.txt` они закомменчены:

```32:33:CMakeLists.txt
    # Src/sys/syscalls.c
    # Src/sys/sysmem.c
```

а во флагах стоит `--specs=nosys.specs`. Проведи эксперимент:
1. Раскомментируй `Src/sys/sysmem.c` в `CMakeLists.txt`.
2. Убери `--specs=nosys.specs` из линкер-флагов (`arm-none-eabi-gcc.cmake`,
   строка 44) → оставь только `--specs=nano.specs`.
3. Пересобери. Проверь: `printf` работает (потому что наш `_write` перебивает
   `nano`-заглушку), а `malloc(64)` теперь возвращает **не NULL**.
4. **Внимание про `_write` в `syscalls.c`.** Он там объявлен как `__attribute__((weak))`,
   значит наш «сильный» из `usart_dma_tx.c` победит. Убедись, что консольный вывод
   не поменялся. Если поменялся — ищи, кто определён без `weak`.

### Шаг 6. Разместить функцию в RAM

Создай тестовую функцию:

```c
__attribute__((section(".RamFunc"), long_call, noinline))
uint32_t ramTestSum(uint32_t a, uint32_t b) {
    return a + b;
}
```

Пересобери. Проверь через `nm`:

```bash
arm-none-eabi-nm build/nucleo_cmsis_tutorial.elf | rg ramTestSum
```

Адрес символа должен быть `0x2000_xxxx` (RAM), а не `0x0800_xxxx` (flash).
Вызови её из `main()`, убедись, что работает. Разберись, почему `long_call`.

### Шаг 7. Разобрать `.map`-файл

Открой `build/nucleo_cmsis_tutorial.map`, найди:
- В каком адресе лежит `Reset_Handler`? Должно быть примерно `0x0800_00xx`.
- Где легли `_estack`, `_sdata`, `_sbss`, `_end`?
- Сколько заняла секция `.text`? Сколько `.bss`?
- Кто самая большая функция? (`rg "^\s+\.text\." | awk '{print $2, $3, $4}' | sort -k2 -n`.)

Итог: ты умеешь **читать** `map`-файл и понимаешь, куда девается место.

### Шаг 8. Утилиты `size` / `nm` / `objdump`

Прогони на своём `.elf`:

```bash
arm-none-eabi-size build/nucleo_cmsis_tutorial.elf
arm-none-eabi-size -A build/nucleo_cmsis_tutorial.elf
arm-none-eabi-nm --size-sort --print-size build/nucleo_cmsis_tutorial.elf | tail -30
arm-none-eabi-objdump -h build/nucleo_cmsis_tutorial.elf   # заголовки секций
arm-none-eabi-objdump -d build/nucleo_cmsis_tutorial.elf | rg -A 20 "<main>:"
```

Итог: понимаешь, где сколько заняло, во что превратились твои функции.

### Шаг 9. Пройти GDB-ом от reset до `main`

Собери с `-g3` (у нас `-O0 -g3` в Debug уже стоит). Запусти OpenOCD/ST-LINK GDB
server. В другом терминале:

```bash
arm-none-eabi-gdb build/nucleo_cmsis_tutorial.elf
(gdb) target remote :3333
(gdb) monitor reset halt
(gdb) info registers          # PC = Reset_Handler + 1, MSP = _estack
(gdb) x/16w 0x08000000        # покажи первые 16 слов flash — таблица векторов
(gdb) break Reset_Handler
(gdb) break main
(gdb) continue                # остановился на Reset_Handler
(gdb) stepi                   # пошагово в ассемблере
(gdb) info locals             # (в SystemInit)
(gdb) continue                # долетели до main
(gdb) info registers
```

Итог: ты **своими глазами** видишь reset flow — от векторов через
`CopyDataInit`/`FillZerobss`/`__libc_init_array` до `main`.

---

## 5. Диагностические эксперименты (сломать и починить)

Смысл: понять систему через её **границы**. Каждый эксперимент — на отдельном
коммите, чтобы можно было легко откатить.

### 5.1 «Забыть» скопировать `.data`

Закомментируй в `Reset_Handler` цикл `CopyDataInit`. Пересобери. Создай в `main.c`:

```c
static int counter = 42;
printf("counter=%d\n", counter);
```

Что напечатается? (Скорее всего, **не 42** — а «мусор» из неинициализированной
RAM, обычно `0xFFFFFFFF` или что-то случайное после reset.) Верни цикл — ожидаешь
`42`. Ты только что доказал, зачем нужен этот 6-строчный ассемблерный цикл.

### 5.2 «Забыть» обнулить `.bss`

Аналогично закомментируй цикл `FillZerobss`. Создай:

```c
static uint8_t buf[64];
printf("buf[0]=%u buf[63]=%u\n", buf[0], buf[63]);
```

Ожидаешь не нули, а «мусор». Верни цикл — гарантированные нули. То же самое.

### 5.3 Уменьшить heap и попросить много

В `.ld`-файле уменьши `_Min_Heap_Size = 0x40;` (64 байта). Пересобери.

```c
void *p = malloc(1024);
printf("malloc=%p errno=%d\n", p, errno);
```

Ожидаешь `p = 0` и `errno = ENOMEM`. Это работает благодаря проверке в `_sbrk`
(`sysmem.c`). Верни, увеличь до 8 КБ — теперь `malloc(1024)` вернёт валидный
указатель в RAM.

### 5.4 Уменьшить stack и переполнить

Уменьши `_Min_Stack_Size = 0x100;` (256 байт). Создай рекурсивную функцию:

```c
void recurse(int depth) {
    uint8_t local[64];
    (void)local;
    printf("depth=%d SP=%p\n", depth, __builtin_frame_address(0));
    recurse(depth + 1);
}
```

Через 5–10 итераций получишь HardFault. Это ровно тот случай, для которого мы
делаем Проект 14 «Fault-обработчики + NVIC глубже» — там научимся ловить это
осмысленно, а не как «завис».

### 5.5 Отключить FPU и посмотреть на UsageFault

Закомментируй вызов `fpuInit()` в `main`. Оставь `-mfloat-abi=hard`. Пересобери.

```c
float f = 3.14f;
printf("f=%f\n", f);
```

Что произойдёт? Скорее всего — HardFault на первой FPU-инструкции (`vmov.f32`).
Верни `fpuInit()`. Ты понял, зачем этот трёхстрочный `SCB->CPACR |= ...`.

### 5.6 Разместить конструктор и увидеть, что он вызывается ДО main

```c
__attribute__((constructor))
static void beforeMain(void) {
    /* тут UART ещё не готов, но можно поставить breakpoint */
    volatile int marker = 0xDEADBEEF;
    (void)marker;
}
```

Запусти под GDB, поставь breakpoint на `beforeMain` — он сработает **до** `main`,
между `__libc_init_array` и `bl main`. Это доказывает, что `.init_array` работает.

### 5.7 Заглянуть в `SCB->VTOR`

В самом начале `main` напечатай:

```c
printf("VTOR=0x%08lX\n", (unsigned long)SCB->VTOR);
```

Ожидаешь `0x08000000` (или что задано в `VECT_TAB_OFFSET` внутри CMSIS
`system_stm32f4xx.c`). Это адрес, откуда ядро сейчас читает таблицу векторов при
любом прерывании. Мы вернёмся к `VTOR` в Проекте 18 (Bootloader) — там
приложение переносит `VTOR` в свой смещённый адрес.

---

## 6. Критерии готовности

- [ ] **Reset flow.** На пальцах / на доске рисуешь путь: питание → чтение MSP и PC
  из `0x0000_0000` → `Reset_Handler` → `SystemInit` → копирование `.data` →
  обнуление `.bss` → `__libc_init_array` → `main`. Знаешь, что делает каждый шаг
  и зачем.
- [ ] **Секции.** Знаешь на память таблицу «что в какую секцию»: `int x = 5;` →
  `.data`, `static int y;` → `.bss`, `const char s[] = "hi";` → `.rodata`,
  функция → `.text`, `char *p = malloc(N);` → heap.
- [ ] **Символы линкера.** Знаешь, что `_estack`, `_sdata`, `_end`,
  `_Min_Stack_Size` — это адреса, а не значения; знаешь, где каждый определён в
  `.ld`-файле и кто им пользуется в C-коде.
- [ ] **Map-файл.** Открываешь `nucleo_cmsis_tutorial.map`, находишь `Reset_Handler`,
  `main`, `_estack`, знаешь итоги по flash/RAM.
- [ ] **`printf` без магии.** Объясняешь путь `printf("hi") → _write() (наш) →
  txPush() → DMA1_Stream6 → USART2->DR`. Знаешь, зачем `--specs=nano.specs` и
  чем отличается от `--specs=nosys.specs`.
- [ ] **`malloc`.** Понимаешь, что за ним стоит `_sbrk`, где живёт heap, как
  предотвращается коллизия со стеком. `malloc(N)` работает после подключения
  `sysmem.c`.
- [ ] **FPU.** `printf("%.2f\n", 3.14f)` печатает `3.14`. Знаешь, что за это
  отвечает `SCB->CPACR`, флаги компилятора `-mfpu=fpv4-sp-d16 -mfloat-abi=hard`
  и специальная линковка `_printf_float`.
- [ ] **`.RamFunc`.** Твоя тестовая функция физически лежит в RAM (адрес
  `0x2000_xxxx`), вызывается и возвращает правильный результат.
- [ ] **Инструменты.** Уверенно пользуешься `arm-none-eabi-size`, `nm`, `objdump`;
  можешь ответить «сколько занял flash», «где легла эта функция», «какая функция
  самая большая по объёму `.text`».
- [ ] **Эксперименты сломать/починить.** Провёл 5.1–5.7 (можно не все, но минимум
  5.1, 5.3, 5.5): своими глазами увидел, что происходит без каждого шага стартапа
  или без FPU.
- [ ] **GDB reset flow.** Пошагово в `stepi` прошёл от `Reset_Handler` до `main`,
  посмотрел содержимое таблицы векторов в `0x0800_0000`.

---

## 7. Порядок действий (short-list)

1. Ветка `ring2/13-startup-linker`. Ничего не ломаем в `master`.
2. Читаем и комментируем `Startup/startup_stm32f401retx.s` (Шаг 1).
3. Читаем и комментируем `STM32F401RETX_FLASH.ld` (Шаг 2).
4. Находим и читаем `SystemInit` из CMSIS `system_stm32f4xx.c` (Шаг 3).
5. Эксперимент «убрать `_write`» → пропал `printf` → вернуть (Шаг 4).
6. Подключаем `sysmem.c` (и опционально `syscalls.c`), убираем `nosys.specs`
   (Шаг 5). Проверяем `malloc`.
7. Добавляем тестовую `__attribute__((section(".RamFunc")))` функцию (Шаг 6).
8. Разбираем `.map`-файл, прогоняем `size`/`nm`/`objdump` (Шаги 7–8).
9. Проходим reset flow под GDB (Шаг 9).
10. Проводим 3–5 диагностических экспериментов из раздела 5.
11. Отмечаем каждый пункт из «Критериев готовности».
12. Мёржим ветку.

---

## 8. Что читать

Не всё сразу — по ходу шагов подтягивай нужное.

**Первичные документы:**
- **ARM Cortex-M4 Devices Generic User Guide** (DUI 0553) — раздел «Programmer's
  Model» (регистры), «Exception model» (таблица векторов, приоритеты),
  «Fault handling» (пригодится в Проекте 14).
- **ARMv7-M Architecture Reference Manual** (DDI 0403) — раздел B1 «System Address
  Map», B1.5 «The system address map» (реально понадобится для VTOR/reset flow).
- **RM0368** (STM32F401xE reference manual) — глава «Boot configuration»,
  «Memory organization» (карта адресов), «FPU» (если есть отдельно).
- **DS10086** (datasheet STM32F401RE) — распиновка BOOT0/BOOT1, память.

**Инструментарий:**
- **GNU ld manual** — секции `MEMORY`, `SECTIONS`, `KEEP`, `PROVIDE`, `AT>`,
  `LOADADDR` (первые 20–30 страниц). https://sourceware.org/binutils/docs/ld/
- **Newlib documentation** — syscalls (`_write`, `_sbrk`, `_exit`),
  https://sourceware.org/newlib/libc.html.
- **GCC extensions** — `__attribute__((section))`, `weak`, `constructor`,
  `long_call`. https://gcc.gnu.org/onlinedocs/gcc/Common-Function-Attributes.html.

**Дополнительно (по вкусу):**
- Miro Samek, «Building Bare-Metal ARM Systems with GNU» — старая серия статей,
  но именно про startup + linker.
- ChibiOS / FreeRTOS порты для ARM_CM4F — как **другие** RTOS решают вопрос
  запуска (пригодится в Проекте 15).
- STM32Cube app notes: **AN2606** (system bootloader), **AN4808** (memory
  optimizations) — обзорно, для понимания BOOT-пинов и wait states.

**Что явно НЕ читать сейчас** (это темы следующих проектов):
- Fault handling глубоко — Проект 14.
- MPU — Проект 16.
- Bootloader / IAP / RDP — Проект 18.
- USB descriptor / enumeration — Проект 19.
