#include "drv_ultrasonic.h"
#include "pins.h"
#include "bsp_timer.h"

/* Timer1 runs at 921600 Hz. One 40 kHz cycle is about 23 ticks. */
u8 distance_read(u16 *cm) {
    u16 t, d;
    u8 i;
    u8 a = TL1;
    for (i = 0; i < 8; i++) {
        TX = 1;
        while ((u8)(TL1 - a) < 11) {
        }
        TX = 0;
        while ((u8)(TL1 - a) < 23) {
        }
        a += 23;
    }
    t = ticks();
    while (RX && (u16)(ticks() - t) < 23000) {
    }
    d = ticks() - t;
    if (d > 100 && d < 23000) {
        *cm = (d + 120) / 54;
        return 1;
    }
    return 0;
}
