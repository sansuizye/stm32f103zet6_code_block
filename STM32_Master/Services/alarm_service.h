#pragma once
#include "model.h"

enum { SENSOR_MASK = RTC_OK | TEMP_OK | RANGE_OK | HZ_OK | ADC_OK, HOT = 32 };
typedef struct {
    ms_t since[5];
    u8 pending, active;
} AlarmMonitor;
typedef struct {
    u8 flags, muted;
} AlarmStatus;

u8 alarm_update(AlarmMonitor *m, const Snapshot *s, ms_t now);
void alarm_change(AlarmStatus *a, u8 flags);
u8 alarm_sound(AlarmStatus a, unsigned elapsed_ms);
