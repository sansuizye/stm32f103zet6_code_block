#include "bridge_link.h"
#include "bsp_uart.h"
#include "bsp_timer.h"
#include "protocol.h"

u8 exchange(const u8 *p, u8 *r) {
    u8 i = 0, v;
    u16 t;
    if (!uart_write(p, SIZE))
        return 0;
    millis();
    t = ticks();
    while ((u16)(ticks() - t) < 38000) {
        if (uart_try_read(&v)) {
            if (i || v == REPLY)
                r[i++] = v;
            if (i == RESPONSE)
                return valid_response(r, p[SEQ]);
        }
    }
    return 0;
}
