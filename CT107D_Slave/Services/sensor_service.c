#include "sensor_service.h"
#include "drv_ds1302.h"
#include "drv_ds18b20.h"
#include "drv_ne555.h"
#include "drv_pcf8591.h"
#include "drv_ultrasonic.h"

static void mark(SensorData *v, u8 flag, u8 valid) {
    if (valid)
        v->valid |= flag;
    else
        v->valid &= ~flag;
}
void sensors_sync_rtc(SensorData *v) {
    u8 status = rtc_read(&v->time);
    if (status != RTC_RETRY)
        mark(v, RTC_OK, status);
}
void sensors_set_fallback(SensorData *v, u8 h, u8 m, u8 s) {
    if (!(v->valid & RTC_OK) && h < 24 && m < 60 && s < 60) {
        rtc_set(h, m, s);
        sensors_sync_rtc(v);
    }
}
void sensors_poll(SensorData *v, u16 now) {
    static u16 slow, range_at;
    u16 dt = now - slow;
    if (dt >= 1000) {
        slow = now;
        v->frequency_hz = frequency_read(dt);
        v->valid |= HZ_OK;
        sensors_sync_rtc(v);
        mark(v, TEMP_OK, temperature_read(&v->temperature_x10));
        mark(v, ADC_OK, adc_read(1, &v->light) && adc_read(3, &v->pot));
    }
    if ((u16)(now - range_at) >= 300) {
        range_at = now;
        mark(v, RANGE_OK, distance_read(&v->range_cm));
    }
}
