#include <assert.h>
#include <stdio.h>
#include "protocol_service.h"
#include "sensor_service.h"
#include "relay_service.h"
#include "drv_ds1302.h"
#include "drv_ds18b20.h"
#include "drv_ne555.h"
#include "drv_ultrasonic.h"
#include "drv_pcf8591.h"

/* Deterministic replacement hardware for exercising the real 51 services on a PC. */
static unsigned ranges, temps, clock_writes;
static u8 available = 1;
u8 rtc_read(ClockTime *t) {
    t->hour = 23;
    t->minute = 59;
    t->second = 58;
    return available;
}
void rtc_set(u8 h, u8 m, u8 s) {
    assert(h == 10 && m == 0 && s == 1);
    clock_writes++;
}
u8 temperature_read(short *out) {
    temps++;
    *out = -123;
    return available;
}
u8 distance_read(u16 *out) {
    ranges++;
    *out = 300;
    return available;
}
u8 adc_read(u8 channel, u8 *sample) {
    *sample = channel + 10;
    return available;
}
u16 frequency_read(u16 ms) {
    assert(ms >= 1000);
    return 43210;
}

void test_services(void) {
    SensorData sample = {0}, decoded = {0};
    sensors_poll(&sample, 299);
    assert(!ranges && !temps);
    sensors_poll(&sample, 300);
    assert(ranges == 1 && sample.valid == RANGE_OK);
    sensors_poll(&sample, 1000);
    assert(temps == 1 && ranges == 2 && sample.valid == 31);
    u8 p[SIZE], r[RESPONSE] = {0, 0, 0, 10, 0, 1};
    encode_report(p, &sample, 255, '#', 1);
    assert(p[0] == 0xa6 && p[1] == 255 && p[2] == '#' && p[14] == 159);
    assert(p[6] == 0x85 && p[7] == 0xff && p[8] == 44 && p[9] == 1);
    ReportParser parser = {0};
    assert(!parser_feed(&parser, 0x12));
    assert(!parser_feed(&parser, REPORT));
    parser_reset(&parser);
    for (int i = 0; i < SIZE - 1; i++)
        assert(!parser_feed(&parser, p[i]));
    assert(!parser_feed(&parser, p[CHECK] ^ 1));
    for (int i = 0; i < SIZE - 1; i++)
        assert(!parser_feed(&parser, p[i]));
    const u8 *report = parser_feed(&parser, p[CHECK]);
    assert(report && parser.count == 0);
    decode_sensors(report, &decoded);
    assert(decoded.temperature_x10 == -123 && decoded.range_cm == 300 &&
           decoded.frequency_hz == 43210);
    assert(decoded.light == 11 && decoded.pot == 13 && decoded.time.hour == 23 &&
           decoded.valid == 31);
    encode_response(r, p[SEQ], 1);
    assert(r[0] == 0x6a && valid_response(r, 255) && !valid_response(r, 0));
    assert(r[3] == 10 && r[5] == 1);
    r[6] ^= 1;
    assert(!valid_response(r, 255));
    encode_response(r, 255, 2);
    assert(!valid_response(r, 255));
    sensors_set_fallback(&sample, 10, 0, 1);
    assert(!clock_writes);
    available = 0;
    sensors_poll(&sample, 2000);
    assert(sample.valid == HZ_OK);
    sensors_set_fallback(&sample, 24, 0, 1);
    assert(!clock_writes);
    sensors_set_fallback(&sample, 10, 0, 1);
    assert(clock_writes == 1);
    assert(relay_permitted(1, 65000));
    assert(relay_permitted(1, 4563));
    assert(!relay_permitted(1, 4564));
    assert(!relay_permitted(1, 5500));
    assert(!relay_permitted(0, 5600));
    assert(relay_permitted(1, 5700));
    assert(!relay_permitted(0, 5800));
    puts("PASS: polling, invalid sensors, clock fallback, protocol round trip, timeout and relay "
         "rearm");
}
