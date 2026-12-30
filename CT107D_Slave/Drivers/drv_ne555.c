#include "drv_ne555.h"
#include "bsp_timer.h"

u16 frequency_read(u16 interval_ms) {
    static u16 previous;
    u16 count = counter0();
    u16 pulses = count - previous;
    previous = count;
    return (u16)((unsigned long)pulses * 1000UL / interval_ms);
}
