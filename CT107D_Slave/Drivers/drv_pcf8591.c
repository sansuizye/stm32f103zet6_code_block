#include "drv_pcf8591.h"
#include "pins.h"
#include "bsp_timer.h"

static void stop_i2c(void) {
    SDA = 0;
    delay(4);
    SCL = 1;
    delay(4);
    SDA = 1;
    delay(4);
}
static void start_i2c(void) {
    SDA = 1;
    SCL = 1;
    delay(4);
    SDA = 0;
    delay(4);
    SCL = 0;
}
static u8 send_i2c(u8 x) {
    u8 i, ack;
    for (i = 0; i < 8; i++) {
        SDA = (x & 128) != 0;
        x <<= 1;
        delay(4);
        SCL = 1;
        delay(4);
        SCL = 0;
    }
    SDA = 1;
    delay(4);
    SCL = 1;
    delay(4);
    ack = !SDA;
    SCL = 0;
    return ack;
}
static u8 read_i2c(u8 last) {
    u8 i, x = 0;
    SDA = 1;
    for (i = 0; i < 8; i++) {
        delay(4);
        SCL = 1;
        delay(4);
        x = (x << 1) | SDA;
        SCL = 0;
    }
    SDA = last;
    delay(4);
    SCL = 1;
    delay(4);
    SCL = 0;
    return x;
}
u8 adc_read(u8 ch, u8 *sample) {
    u8 ok = 0;
    start_i2c();
    if (send_i2c(0x90) && send_i2c(ch)) {
        start_i2c();
        if (send_i2c(0x91)) {
            read_i2c(0);
            *sample = read_i2c(1);
            ok = 1;
        }
    }
    stop_i2c();
    return ok;
}
