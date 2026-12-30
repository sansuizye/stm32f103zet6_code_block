#include "app_menu.h"

/* Menu events are consumed here; no navigation key can become a PIN digit. */
u8 route(Session *s, ms_t now, u8 key) {
    Snapshot *v = &s->snap;
    if (v->page != HOME && now - s->last_key >= 60000) {
        v->page = HOME;
        return 0;
    }
    if (!key)
        return 0;
    s->last_key = now;
    if (v->page == HOME) {
        if (key != '*' || s->lock.n)
            return key;
        v->page = MENU;
        v->bank = 0;
    } else if (key == '0') {
        v->page = HOME;
    } else if (key >= '1' && key <= '8') {
        v->page = key - '0';
        v->history = 0;
    } else if (v->page == MENU) {
        if (key == '#')
            v->bank ^= 1;
        if (key == '9')
            v->english ^= 1;
        if (key == '*')
            v->page = HOME;
    } else if (key == '*') {
        v->bank = v->page > 4;
        v->page = MENU;
    } else if (key == '#') {
        v->page = v->page == LINK_PAGE ? DOOR : v->page + 1;
        v->history = 0;
    } else if (key == '9' && v->page >= THERMAL && v->page <= KNOB) {
        v->history ^= 1;
    }
    return 0;
}
