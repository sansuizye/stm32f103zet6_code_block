#include "bsp_uart.h"
#include "pins.h"
#include "bsp_timer.h"

/* UART2 on P1.0/1.1, Timer2 at 11059200/(4*72) = 38400 baud. */
void uart_init(void) {
    S2CON = 0x10;
    T2H = 0xff;
    T2L = 0xb8;
    AUXR = 0x14;
}
u8 uart_write(const u8 *src, u8 length) {
    u8 i;
    u16 t;
    S2CON = 0x10;
    for (i = 0; i < length; i++) {
        S2CON &= ~2;
        S2BUF = src[i];
        t = ticks();
        while (!(S2CON & 2))
            if ((u16)(ticks() - t) > 1500)
                return 0;
    }
    return 1;
}
u8 uart_try_read(u8 *byte) {
    if (!(S2CON & 1))
        return 0;
    *byte = S2BUF;
    S2CON &= ~1;
    return 1;
}
