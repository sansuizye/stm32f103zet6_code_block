#include "ui_home.h"
#include "ui_boot.h"
#include "ui_text.h"
#include "ui_menu.h"
#include "ui_sensor.h"
#include "labels.h"

#include <string.h>
void format_panel(const Snapshot *s, u8 line[64]) {
    const SensorData *p = &s->sensors;
    const LockView *v = &s->view;
    memset(line, ' ', 64);
    if (s->animation < 10) {
        ui_boot(line, s->animation);
        return;
    }
    if (!s->online) {
        memcpy(line, "OFFLINE   LOCKED", 16);
        memcpy(line + 16, "Check CT107D", 12);
        memcpy(line + 32, "UART 38400 8N1", 14);
        return;
    }
    if (v->mode == READY && s->page != HOME) {
        if (s->page == MENU)
            menu(s, line);
        else
            detail(s, line);
        return;
    }
    if (v->mode == READY) {
        memcpy(line, "PIN:______  # OK", 16);
        memset(line + 4, '*', v->count);
        if (!v->count)
            put(line, 11, UI_hint(s->english));
    } else if (v->mode == WRONG)
        memcpy(line, "WRONG PIN", 9);
    else {
        memcpy(line, v->mode == OPEN ? "UNLOCKED     00s" : "LOCKOUT      00s", 16);
        number(line, 14, 2, v->left);
    }
    memcpy(line + 16,
           "--:--:--  ---.-C"
           "D:---cm  -----Hz"
           "LDR:---  POT:---",
           48);
    if (p->valid & RTC_OK) {
        number(line, 17, 2, p->time.hour);
        number(line, 20, 2, p->time.minute);
        number(line, 23, 2, p->time.second);
    }
    if (p->valid & TEMP_OK) {
        int temp = p->temperature_x10;
        if (temp < 0) {
            line[25] = '-';
            temp = -temp;
        }
        number(line, 28, 3, temp / 10);
        number(line, 30, 1, temp % 10);
        if (line[26] == '0') {
            line[26] = line[25];
            line[25] = ' ';
        }
    }
    if (p->valid & RANGE_OK)
        number(line, 36, 3, p->range_cm);
    if (p->valid & HZ_OK)
        number(line, 45, 5, p->frequency_hz);
    if (p->valid & ADC_OK) {
        number(line, 54, 3, p->light);
        number(line, 63, 3, p->pot);
    }
}
