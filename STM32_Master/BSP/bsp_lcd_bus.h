#pragma once
#include "types.h"

void lcd_bus_init(void);
void lcd_reset_high(void);
void lcd_select(u8 active);
void lcd_clock(u8 level);
void lcd_data(u8 level);
void wait_us(unsigned us);
void wait_ms(unsigned ms);
