#include "drv_ds18b20.h"
#include "pins.h"
#include "bsp_timer.h"

static u8 presence(void) {
    u8 ok;
    DQ = 0;
    delay(460);
    DQ = 1;
    delay(52);
    ok = !DQ;
    delay(390);
    return ok && DQ;
}
static void ow_write(u8 v) {
    u8 i;
    for (i = 0; i < 8; i++) {
        DQ = 0;
        // clang-format off
        __asm
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        __endasm;
        // clang-format on
        if (v & 1) {
            DQ = 1;
            delay(60);
        } else {
            delay(56);
            DQ = 1;
        }
        delay(5);
        v >>= 1;
    }
}
static u8 ow_read(void) {
    u8 i, x = 0;
    for (i = 0; i < 8; i++) {
        DQ = 0;
        // clang-format off
        __asm
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        __endasm;
        // clang-format on
        DQ = 1;
        // clang-format off
        __asm
        push ar7
        mov r7,#28
00001$: djnz r7,00001$
        pop ar7
        __endasm;
        // clang-format on
        x = (x >> 1) | (DQ ? 128 : 0);
        delay(55);
    }
    return x;
}
/* Read the previous conversion and start a new one without blocking 750 ms. */
u8 temperature_read(short *out) {
    static u8 started;
    u8 i, j, c = 0, x;
    u16 raw = 0;
    u8 valid = 0;
    if (started && presence()) {
        ow_write(0xcc);
        ow_write(0xbe);
        for (i = 0; i < 9; i++) {
            x = ow_read();
            if (!i)
                raw = x;
            if (i == 1)
                raw |= (u16)x << 8;
            c ^= x;
            for (j = 0; j < 8; j++)
                c = (c >> 1) ^ ((c & 1) ? 0x8c : 0);
        }
        if (!c && (short)raw >= -880 && (short)raw <= 2000) {
            *out = ((short)raw * 10) / 16;
            valid = 1;
        }
    }
    started = presence();
    if (started) {
        ow_write(0xcc);
        ow_write(0x44);
    }
    return valid;
}
