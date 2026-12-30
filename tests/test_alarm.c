#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "ui_alarm.h"
#include "labels.h"
#include "app_config.h"

void test_alarm(void) {
    Snapshot s = {.online = 1, .animation = 10, .english = 1};
    AlarmMonitor m = {0};
    SensorData *p = &s.sensors;
    assert(!alarm_update(&m, &s, 0));
    assert(!alarm_update(&m, &s, 2000));
    p->valid = SENSOR_MASK;
    p->temperature_x10 = TEMP_HIGH_X10 - 1;
    assert(!alarm_update(&m, &s, 2100));
    p->temperature_x10++;
    assert(alarm_update(&m, &s, 2200) == HOT);
    p->temperature_x10--;
    assert(alarm_update(&m, &s, 2300) == HOT);
    p->valid &= ~(TEMP_OK | RANGE_OK);
    p->temperature_x10 = TEMP_CLEAR_X10;
    assert(alarm_update(&m, &s, 2400) == HOT);
    assert(alarm_update(&m, &s, 5399) == HOT);
    assert(alarm_update(&m, &s, 5400) == (HOT | TEMP_OK));
    assert(alarm_update(&m, &s, 7400) == (HOT | TEMP_OK | RANGE_OK));
    p->valid |= TEMP_OK;
    assert(alarm_update(&m, &s, 7500) == RANGE_OK);
    p->valid = 0;
    assert(alarm_update(&m, &s, 7600) == RANGE_OK);
    assert(alarm_update(&m, &s, 10600) == SENSOR_MASK);
    s.online = 0;
    assert(!alarm_update(&m, &s, 10700));
    s.online = 1;
    assert(!alarm_update(&m, &s, 20000));
    p->valid = SENSOR_MASK;
    assert(!alarm_update(&m, &s, 25000));

    AlarmStatus a = {ADC_OK, 0};
    assert(alarm_sound(a, 0) && !alarm_sound(a, 100) && alarm_sound(a, 3000));
    a.muted = 1;
    assert(!alarm_sound(a, 0));
    alarm_change(&a, ADC_OK | HOT);
    assert(!a.muted && alarm_sound(a, 200) && !alarm_sound(a, 300));
    a.muted = 1;
    alarm_change(&a, HOT);
    assert(a.muted);
    alarm_change(&a, 0);
    assert(!a.muted && !alarm_sound(a, 0));

    u8 buf[65];
    memset(buf, '.', sizeof buf);
    a.flags = HOT | ADC_OK;
    a.muted = 1;
    s.uptime = 1;
    ui_alarm(&s, a, buf);
    assert(!memcmp(buf + 48, "HIGH TEMP     M ", 16));
    s.uptime = 3;
    ui_alarm(&s, a, buf);
    assert(!memcmp(buf + 48, "FAULT PCF8591 M ", 16));
    s.english = 0;
    ui_alarm(&s, a, buf);
    assert(!memcmp(buf + 48, UI_fault(0), 4) && !memcmp(buf + 62, UI_mute(0), 2));
    assert(buf[47] == '.' && buf[64] == '.');
    for (int i = 0; i < 4; i++) {
        memset(buf, '.', sizeof buf);
        s.online = i != 0;
        s.animation = i == 1 ? 0 : 10;
        s.page = i == 2 ? MENU : HOME;
        s.uptime = i == 3 ? 2 : 1;
        ui_alarm(&s, a, buf);
        assert(buf[48] == '.');
    }
    puts("PASS: alarm timing, hysteresis, recovery, mute, patterns and bilingual LCD");
}
