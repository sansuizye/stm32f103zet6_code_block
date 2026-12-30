#include "bsp_gpio.h"
#include "pins.h"

void latch(u8 sel, u8 v) {
    P2 &= 0x1f;
    P0 = v;
    P2 |= sel;
    P2 &= 0x1f;
}
void gpio_init(void) {
    CE = 0;
    CLK = 0;
    TX = 0;
    latch(0xa0, 0);
    latch(0x80, 255);
    latch(0xc0, 0);
    latch(0xe0, 255);
}
