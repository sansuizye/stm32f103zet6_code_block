#include "ui_menu.h"
#include "ui_text.h"
#include "labels.h"

void menu(const Snapshot *s, u8 *line) {
    u8 en = s->english;
    put(line, 0, s->bank ? UI_menu2(en) : UI_menu1(en));
    put(line + 16, 0, s->bank ? UI_c(en) : UI_a(en));
    put(line + 32, 0, s->bank ? UI_d(en) : UI_b(en));
    put(line + 48, 0, UI_exit(en));
}
