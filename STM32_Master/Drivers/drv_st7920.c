#include "drv_st7920.h"
#include "bsp_lcd_bus.h"

#include <string.h>
static void shift(u8 x) {
    for (u8 mask = 128; mask; mask >>= 1) {
        lcd_data(x & mask);
        wait_us(2);
        lcd_clock(1);
        wait_us(2);
        lcd_clock(0);
        wait_us(1);
    }
}
static void send(u8 rs, u8 x) {
    lcd_select(1);
    wait_us(2);
    shift(rs ? 0xfa : 0xf8);
    shift(x & 0xf0);
    shift((u8)(x << 4));
    lcd_select(0);
    wait_us(100);
}
void lcd_init(void) {
    lcd_bus_init();
    wait_ms(50);
    lcd_reset_high();
    wait_ms(60);
    send(0, 0x30);
    wait_ms(5);
    send(0, 0x30);
    send(0, 0x0c);
    send(0, 1);
    wait_ms(4);
    send(0, 6);
}
void lcd_render(const u8 line[64]) {
    static const u8 addr[] = {0x80, 0x90, 0x88, 0x98};
    static u8 prev[64];
    for (u8 row = 0; row < 4; row++) {
        u8 offset = row * 16;
        if (!memcmp(prev + offset, line + offset, 16))
            continue;
        send(0, addr[row]);
        for (u8 j = 0; j < 16; j++)
            send(1, line[offset + j]);
        memcpy(prev + offset, line + offset, 16);
    }
}
