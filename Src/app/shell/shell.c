#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "sys_tick_config.h"
#include "shell.h"
#include "board_led.h"
#include "usart_dma_rx.h"
#include "servo.h"

typedef void (*CmdHandler)(int argc, char **argv);   // <- меняем сигнатуру

#define MAX_ARGS 8

typedef struct {
    const char *name;
    CmdHandler  handler;
    const char *help;
} ShellCommand;

#define LINE_MAX         128

static void cmdLed(int argc, char **argv);
static void cmdServo(int argc, char **argv);
static void cmdHelp(int argc, char **argv);
static void cmdReboot(int argc, char **argv);
static void cmdHang(int argc, char **argv);

static const ShellCommand commands[] = {
    { "help",  cmdHelp,  "commands" },
    { "led",   cmdLed,   "led on|off" },
    { "servo", cmdServo, "servo <0..180>" },
    { "reboot",  cmdReboot,  "reboot" },
    { "hang",  cmdHang,  "hang" },
};

static void shellExecute(char *line);

void shellTask(void) {
  static char lineBuf[LINE_MAX];
  static uint16_t lineLen = 0;
  uint8_t byteData;
  while (usartRxGet(&byteData)) {               // выгребаем всё, что накопила ISR
    if (byteData == '\r' || byteData == '\n') {
      if (lineLen > 0) {
        lineBuf[lineLen] = '\0';
        printf("\n");              // перевод строки в эхо
        shellExecute(lineBuf);
        lineLen = 0;
      }
      printf("> ");                  // новое приглашение
    } else if (byteData == '\b' || byteData == 0x7F) {
      if (lineLen > 0) { lineLen--; printf("\b \b"); }  // backspace
    } else if (lineLen < LINE_MAX - 1) {
      lineBuf[lineLen++] = (char)byteData;
      printf("%c", byteData);               // эхо символа (через DMA-TX)
    }
  }
}

static void shellExecute(char *line) {
  char *argv[MAX_ARGS];
  int   argc = 0;
  char *tok = strtok(line, " ");          // strtok режет строку in-place по пробелам
  while (tok && argc < MAX_ARGS) {
    argv[argc++] = tok;
    tok = strtok(NULL, " ");
  }
  if (argc == 0) return;                   // пустая строка
  for (size_t i = 0; i < sizeof(commands)/sizeof(commands[0]); i++) {
    if (strcmp(argv[0], commands[i].name) == 0) {
      commands[i].handler(argc, argv);     // argv[0]=имя, argv[1..]=аргументы
      return;
    }
  }
  printf("unknown command: %s (try 'help')\n", argv[0]);
}

static void cmdLed(int argc, char **argv) {
  if (argc >= 2 && strcmp(argv[1], "on")  == 0) { boardLedState(1); printf("led on\n"); }
  else if (argc >= 2 && strcmp(argv[1], "off") == 0) { boardLedState(0); printf("led off\n"); }
  else printf("usage: led on|off\n");
}

static void cmdServo(int argc, char **argv) {
  if (argc < 2) { printf("usage: servo <0..180> [a2 a3 ...]\n"); return; }

  for (int i = 1; i < argc; i++) {           // каждый аргумент по очереди
    int angle = atoi(argv[i]);
    if (angle < 0 || angle > 180) { printf("skip %d (0..180)\n", angle); continue; }
    servoMove(angle * 2000 / 180);
    printf("servo %d\n", angle);
    if (i < argc - 1) delayMs(300); // пауза, чтобы движение было ВИДНО
  }
}

static void cmdHelp(int argc, char **argv) {
  (void)argc; (void)argv;
  for (size_t i = 0; i < sizeof(commands)/sizeof(commands[0]); i++)
    printf("  %-6s - %s\n", commands[i].name, commands[i].help);
}

static void cmdReboot(int argc, char **argv) {   // программный reset
  (void)argc; (void)argv;
  printf("rebooting...\n");
  NVIC_SystemReset();
}

static void cmdHang(int argc, char **argv) {     // имитация зависания
  (void)argc; (void)argv;
  printf("simulating hang (no refresh)...\n");
  __disable_irq();      // глушим прерывания → main "завис" → IWDG не кормится
  for (;;) {}           // через ~таймаут IWDG произойдёт reset
}