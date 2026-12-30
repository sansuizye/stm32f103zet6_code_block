#pragma once
typedef unsigned char u8;
typedef unsigned short u16;

typedef struct {
    u8 hour, minute, second;
} ClockTime;
typedef struct {
    ClockTime time;
    short temperature_x10;
    u16 range_cm, frequency_hz;
    u8 light, pot, valid;
} SensorData;
enum { RTC_OK = 1, TEMP_OK = 2, RANGE_OK = 4, HZ_OK = 8, ADC_OK = 16 };
