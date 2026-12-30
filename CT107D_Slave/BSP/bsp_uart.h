#pragma once
#include "types.h"
void uart_init(void);
u8 uart_write(const u8 *src, u8 length);
u8 uart_try_read(u8 *byte);
