#include "alarm_service.h"
#include "app_config.h"
#include <string.h>

#if TEMP_CLEAR_X10 >= TEMP_HIGH_X10
#error Temperature recovery must be below the trip point
#endif

u8 alarm_update(AlarmMonitor *m, const Snapshot *s, ms_t now) {
    if (!s->online) {
        memset(m, 0, sizeof(*m));
        return 0;
    }
    for (unsigned i = 0; i < 5; i++) {
        u8 bit = 1u << i;
        if (s->sensors.valid & bit) {
            m->pending &= ~bit;
            m->active &= ~bit;
        } else if (!(m->pending & bit)) {
            m->pending |= bit;
            m->since[i] = now;
        } else if (now - m->since[i] >= (bit == RANGE_OK ? 5000u : 3000u)) {
            m->active |= bit;
        }
    }
    /* Never interpret a failed conversion as a cool reading. */
    if (s->sensors.valid & TEMP_OK) {
        if (s->sensors.temperature_x10 >= TEMP_HIGH_X10)
            m->active |= HOT;
        else if (s->sensors.temperature_x10 <= TEMP_CLEAR_X10)
            m->active &= ~HOT;
    }
    return m->active;
}

void alarm_change(AlarmStatus *a, u8 flags) {
    if (!flags || (flags & ~a->flags))
        a->muted = 0;
    a->flags = flags;
}

u8 alarm_sound(AlarmStatus a, unsigned elapsed_ms) {
    if (!a.flags || a.muted)
        return 0;
    if (a.flags & HOT) {
        unsigned phase = elapsed_ms % 1000;
        return phase < 100 || (phase >= 200 && phase < 300);
    }
    return elapsed_ms % 3000 < 100;
}
