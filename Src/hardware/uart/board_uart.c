#include "stm32f401xe.h"
#include "board_uart.h"

void boardUartInit(void) {
    /* PA2 = USART2_TX, PA3 = USART2_RX, AF7 */
    GPIOA->MODER &= ~(GPIO_MODER_MODER2 | GPIO_MODER_MODER3);
    GPIOA->MODER |= (GPIO_MODER_MODER2_1 | GPIO_MODER_MODER3_1);

    GPIOA->AFR[0] &= ~(GPIO_AFRL_AFSEL2 | GPIO_AFRL_AFSEL3);
    GPIOA->AFR[0] |= (7U << GPIO_AFRL_AFSEL2_Pos) | (7U << GPIO_AFRL_AFSEL3_Pos);

    USART2->CR1 = 0;
    USART2->BRR = (BOARD_UART_PCLK1 + (BOARD_UART_BAUDRATE / 2U)) / BOARD_UART_BAUDRATE;
    USART2->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
}

int __io_putchar(int ch) {
    if (ch == '\n') {
        while (!(USART2->SR & USART_SR_TXE)) {}
        USART2->DR = '\r';
    }
    while (!(USART2->SR & USART_SR_TXE)) {}
    USART2->DR = (uint8_t)ch;
    return ch;
}