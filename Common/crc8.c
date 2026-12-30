#include "crc8.h"

u8 checksum(const u8 *p, u8 len) {
    u8 i, b, c = 0;
    for (i = 0; i < len; i++) {
        c ^= p[i];
        for (b = 0; b < 8; b++)
            c = (c >> 1) ^ ((c & 1) ? 0x8c : 0);
    }
    return c;
}
