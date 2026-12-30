/* Run against either the original b823e5d headers or the current portable modules.
 * Hash bytes, not C structs: 64 LCD bytes + 7 response bytes per scheduler step. */
#include <stdio.h>
#ifdef _WIN32
#include <fcntl.h>
#include <io.h>
#endif
#ifdef BASELINE
#include "panel.h"
#else
#include "app_access.h"
#include "protocol.h"
#include "ui_home.h"
#endif

int main(void) {
#ifdef _WIN32
    _setmode(_fileno(stdout), _O_BINARY);
#endif
    Session s = {0};
    u8 p[SIZE] = {REPORT}, r[RESPONSE] = {0, 0, 0, 12, 34, 56}, line[64];
    const char sequence[] = "123456#";
    const char menu_keys[] = "*1#39#9#9#9#9#*9#876543210";
    const char wrong[] = "111111#";
    for (unsigned long i = 0; i < 24000; i++) {
        unsigned long f = i / 10, n = f % 800;
        u8 key = 0;
        if (n >= 20 && n < 27)
            key = sequence[n - 20];
        if (n >= 85 && n < 85 + sizeof(menu_keys) - 1)
            key = menu_keys[n - 85];
        if (n >= 130 && n < 190 && (n - 130) % 20 < 7)
            key = wrong[(n - 130) % 20];
        if (n >= 500 && n < 507)
            key = sequence[n - 500];
        if (n == 550 || n == 551)
            key = '1';
        if (i % 10 == 0) {
            p[SEQ] += (n == 580 ? 2 : 1);
            p[KEY] = key;
            p[HOUR] = (f / 3600) % 24;
            p[MINUTE] = (f / 60) % 60;
            p[SEC] = f % 60;
            short temp = (short)(f % 1801) - 550;
            p[TEMP] = (u8)temp;
            p[TEMP + 1] = (u16)temp >> 8;
            p[RANGE] = f % 401;
            p[RANGE + 1] = (f % 401) >> 8;
            p[HZ] = f * 97;
            p[HZ + 1] = (f * 97) >> 8;
            p[LIGHT] = f * 67;
            p[POT] = f * 13;
            p[VALID] = (n == 540 ? 0 : 128) | (n % 11 ? 31 : 0);
            p[CHECK] = checksum(p, CHECK);
        }
        const u8 *in = (i % 10 || (n >= 510 && n < 530)) ? NULL : p;
        step(&s, 10ULL * i, in, "123456");
        format_panel(&s.snap, line);
        reply(&s.snap, r);
        fwrite(line, 1, 64, stdout);
        fwrite(r, 1, RESPONSE, stdout);
    }
    return ferror(stdout) ? 1 : 0;
}
