#pragma once
#include "types.h"
enum { RTC_RETRY = 2 };
u8 rtc_read(ClockTime *time);
void rtc_set(u8 hour, u8 minute, u8 second);
