#include "drv_keypad.h"
#include "pins.h"
#include "bsp_timer.h"

static u8 scan(void) {
    u8 k = 0, n = 0;
#define CHECK_COL(c, a, b, d, e)                                                                   \
    do {                                                                                           \
        c = 0;                                                                                     \
        delay(8);                                                                                  \
        if (!P3_0) {                                                                               \
            k = a;                                                                                 \
            n++;                                                                                   \
        }                                                                                          \
        if (!P3_1) {                                                                               \
            k = b;                                                                                 \
            n++;                                                                                   \
        }                                                                                          \
        if (!P3_2) {                                                                               \
            k = d;                                                                                 \
            n++;                                                                                   \
        }                                                                                          \
        if (!P3_3) {                                                                               \
            k = e;                                                                                 \
            n++;                                                                                   \
        }                                                                                          \
        c = 1;                                                                                     \
        delay(5);                                                                                  \
    } while (0);
    CHECK_COL(COL1, '1', '4', '7', '*')
    CHECK_COL(COL2, '2', '5', '8', '0')
    CHECK_COL(COL3, '3', '6', '9', '#')
    return n > 1 ? 255 : k;
}
u8 key_event(u16 now) {
    static u8 candidate, armed;
    static u16 since;
    u8 k = scan();
    if (k != candidate) {
        candidate = k;
        since = now;
    }
    if ((u16)(now - since) >= 18) {
        if (!k)
            armed = 1;
        else if (armed) {
            armed = 0;
            return k == 255 ? 0 : k;
        }
    }
    return 0;
}
