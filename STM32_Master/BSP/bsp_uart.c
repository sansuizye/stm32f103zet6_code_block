#include "bsp_uart.h"
#include "stm32f1xx.h"

#define SERIAL_PORT USART1
#define SERIAL_BAUD 38400UL
static UartRxHandler receiver;
void bsp_uart_init(UartRxHandler on_byte) {
    receiver = on_byte;
    RCC->APB2ENR |= RCC_APB2ENR_IOPAEN | RCC_APB2ENR_USART1EN;
    GPIOA->CRH = (GPIOA->CRH & ~0xff0UL) | 0x4a0UL; /* PA9 TX, PA10 RX */
    SERIAL_PORT->BRR = (SystemCoreClock + SERIAL_BAUD / 2) / SERIAL_BAUD;
    NVIC_SetPriority(USART1_IRQn, 6);
    NVIC_EnableIRQ(USART1_IRQn);
    SERIAL_PORT->CR1 = USART_CR1_UE | USART_CR1_TE | USART_CR1_RE | USART_CR1_RXNEIE;
}

void bsp_uart_irq(void) {
    uint32_t sr = SERIAL_PORT->SR;
    u8 byte = SERIAL_PORT->DR;
    if ((sr & USART_SR_RXNE) && !(sr & 15) && receiver)
        receiver(byte);
}
void bsp_uart_write(const u8 *data, u8 len) {
    while (len--) {
        while (!(SERIAL_PORT->SR & USART_SR_TXE)) {
        }
        SERIAL_PORT->DR = *data++;
    }
}
