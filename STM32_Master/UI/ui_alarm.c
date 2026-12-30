#include "ui_alarm.h"
#include "ui_text.h"
#include "labels.h"
#include <string.h>

void ui_alarm(const Snapshot *s, AlarmStatus a, u8 line[64]) {
    if (!a.flags || !s->online || s->animation < 10 || s->page != HOME || !(s->uptime & 1))
        return;
    static const char *const names[] = {"DS1302", "DS18B20", "SONAR", "NE555", "PCF8591"};
    u8 *row = line + 48;
    unsigned count = 0;
    for (unsigned i = 0; i < 6; i++)
        count += (a.flags >> i) & 1;
    if (!count)
        return;
    unsigned index = (s->uptime / 2) % count;
    memset(row, ' ', 16);
    for (int i = 5; i >= 0; i--) {
        if (!(a.flags & (1u << i)) || index-- != 0)
            continue;
        if (i == 5)
            put(row, 0, UI_hot(s->english));
        else if ((1u << i) == RANGE_OK)
            put(row, 0, UI_noecho(s->english));
        else {
            put(row, 0, UI_fault(s->english));
            put(row, 6, names[i]);
        }
        if (a.muted)
            put(row, 14, UI_mute(s->english));
        return;
    }
}
