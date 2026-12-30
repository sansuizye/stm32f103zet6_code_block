#pragma once
#include "types.h"
void sensors_sync_rtc(SensorData *v);
void sensors_poll(SensorData *v, u16 now);
void sensors_set_fallback(SensorData *v, u8 h, u8 m, u8 s);
