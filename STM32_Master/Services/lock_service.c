#include "lock_service.h"

#include <string.h>
void clear_pin(Lock *l) {
    memset(l->digits, 0, 6);
    l->n = 0;
}
void process(Lock *l, u8 key, ms_t now, const char *pin, LockView *out) {
    if (now >= l->until)
        l->mode = READY;
    if (now - l->last >= 15000)
        clear_pin(l);
    if (key && l->mode == READY) {
        l->last = now;
        if (key >= '0' && key <= '9' && l->n < 6)
            l->digits[l->n++] = key;
        if (key == '*' && l->n)
            l->digits[--l->n] = 0;
        if (key == '#' && l->n == 6) {
            if (!memcmp(l->digits, pin, 6)) {
                l->mode = OPEN;
                l->until = now + 5000;
                l->failures = 0;
            } else if (++l->failures >= 3) {
                l->mode = BLOCK;
                l->until = now + 30000;
                l->failures = 0;
            } else {
                l->mode = WRONG;
                l->until = now + 1200;
            }
            clear_pin(l);
        }
    }
    out->mode = l->mode;
    out->count = l->n;
    out->left = l->mode == READY ? 0 : (u8)((l->until - now + 999) / 1000);
}
