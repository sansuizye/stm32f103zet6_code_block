#include "slave_control.h"
#include "bsp_timer.h"
#include "drv_keypad.h"
#include "drv_relay.h"
#include "protocol.h"
#include "bridge_link.h"
#include "relay_service.h"
#include "sensor_service.h"

static __xdata SensorData sensors;
static __xdata u8 report[SIZE], cmd[RESPONSE];
void slave_run(void) {
    u16 now, last = 0;
    u8 online = 0, key = 0, k, seq = 0;
    sensors_sync_rtc(&sensors);
    for (;;) {
        now = millis();
        k = key_event(now);
        if (k && online && !key)
            key = k;
        if ((u16)(now - last) < 100)
            continue;
        last = now;
        sensors_poll(&sensors, now);
        millis();
        encode_report(report, &sensors, ++seq, key, online);
        online = exchange(report, cmd);
        key = 0;
        now = millis();
        relay_write(relay_permitted(online && cmd[ACTION], now));
        if (online)
            sensors_set_fallback(&sensors, cmd[SET_H], cmd[SET_M], cmd[SET_S]);
    }
}
