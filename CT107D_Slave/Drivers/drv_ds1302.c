#include "drv_ds1302.h"
#include "pins.h"
#include "bsp_timer.h"

static void rtc_write(u8 v) {
    u8 i;
    for (i = 0; i < 8; i++) {
        IO = v & 1;
        v >>= 1;
        delay(2);
        CLK = 1;
        delay(2);
        CLK = 0;
    }
}
static u8 rtc_reg(u8 addr, u8 v) {
    u8 i;
    CE = 1;
    delay(3);
    rtc_write(addr);
    if (addr & 1) {
        IO = 1;
        v = 0;
        for (i = 0; i < 8; i++) {
            delay(2);
            v = (v >> 1) | (IO ? 128 : 0);
            CLK = 1;
            delay(2);
            CLK = 0;
        }
    } else
        rtc_write(v);
    CE = 0;
    IO = 1;
    delay(3);
    return v;
}
static u8 bcd(u8 x) { return (x / 10) * 16 + x % 10; }
static u8 dec(u8 x) { return (x >> 4) * 10 + (x & 15); }

u8 rtc_read(ClockTime *time) {
    u8 s = rtc_reg(0x81, 0);
    u8 m = rtc_reg(0x83, 0);
    u8 h = rtc_reg(0x85, 0);
    if (s != rtc_reg(0x81, 0))
        return RTC_RETRY; /* rollover: retain prior snapshot */
    time->second = dec(s);
    time->minute = dec(m);
    time->hour = dec(h);
    return time->second < 60 && time->minute < 60 && time->hour < 24;
}
void rtc_set(u8 hour, u8 minute, u8 second) {
    rtc_reg(0x8e, 0);
    rtc_reg(0x80, 0x80);
    rtc_reg(0x84, bcd(hour));
    rtc_reg(0x82, bcd(minute));
    rtc_reg(0x80, bcd(second));
    rtc_reg(0x8e, 128);
}
