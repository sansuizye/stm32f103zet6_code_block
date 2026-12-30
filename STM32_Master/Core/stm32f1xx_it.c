#include "FreeRTOS.h"
#include "task.h"
#include "bsp_uart.h"

void fault(void) {
    __disable_irq();
    for (;;) {
    } /* The bridge releases the relay on missing replies. */
}
void HardFault_Handler(void) { fault(); }
void vApplicationStackOverflowHook(TaskHandle_t t, char *name) {
    (void)t;
    (void)name;
    fault();
}
void vApplicationMallocFailedHook(void) { fault(); }

void USART1_IRQHandler(void) { bsp_uart_irq(); }
