#pragma once
#include "types.h"

typedef void (*UartRxHandler)(u8 byte);
void bsp_uart_init(UartRxHandler on_byte);
void bsp_uart_irq(void);
void bsp_uart_write(const u8 *data, u8 len);
