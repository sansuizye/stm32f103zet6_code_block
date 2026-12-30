#include "bsp_timer.h"
#include "pins.h"

/* 11.0592 MHz, T0 external counter, T1 12T free-running.
 * Poll millis at least once per T1 wrap (about 71 ms). */
static u16 now, base;
void timer_init(void) {
    TMOD = 0x15;
    TR1 = 1;
    TR0 = 1;
}
u16 counter0(void) {
    u8 h, l;
    do {
        h = TH0;
        l = TL0;
    } while (h != TH0);
    return ((u16)h << 8) | l;
}
u16 ticks(void) {
    u8 h, l;
    do {
        h = TH1;
        l = TL1;
    } while (h != TH1);
    return ((u16)h << 8) | l;
}
u16 millis(void) {
    u16 t = ticks();
    while ((u16)(t - base) >= 922) {
        base += 922;
        now++;
    }
    return now;
}
void delay(u16 n) {
    u16 t = ticks();
    while ((u16)(ticks() - t) < n) {
    }
}
