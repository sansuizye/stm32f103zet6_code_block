#include "app_access.h"
#include "protocol.h"
#include "app_menu.h"
#include "statistics.h"

#include <string.h>
static inline void disconnect(Session *s) {
    if (s->snap.online)
        increment(&s->snap.interruptions);
    clear_pin(&s->lock);
    if (s->lock.mode == OPEN)
        s->lock.mode = READY;
    s->snap.online = 0;
    s->snap.page = HOME;
    memset(&s->snap.sensors, 0, sizeof(s->snap.sensors));
    s->snap.seq = 0;
}

void step(Session *s, ms_t now, const u8 *frame, const char *pin) {
    Snapshot *v = &s->snap;
    u8 key = frame ? frame[KEY] : 0;
    if (now - s->last_rx >= 300)
        disconnect(s);
    if (frame) {
        if (!(frame[VALID] & ACK_OK) || (v->online && frame[SEQ] != (u8)(v->seq + 1))) {
            disconnect(s);
        } else
            v->online = 1;
        v->seq = frame[SEQ];
        decode_sensors(frame, &v->sensors);
        record(v, &v->sensors);
        s->last_rx = now;
    }
    v->uptime = (unsigned)(now / 1000);
    v->animation = now >= 1200 ? 10 : (u8)(now / 120);
    if (!v->online || v->animation < 10 || s->lock.mode != READY)
        key = 0;
    else
        key = route(s, now, key);
    u8 old = s->lock.mode;
    process(&s->lock, key, now, pin, &v->view);
    if (old != s->lock.mode) {
        if (s->lock.mode == OPEN)
            increment(&v->opens);
        if (s->lock.mode == WRONG || s->lock.mode == BLOCK)
            increment(&v->errors);
        if (s->lock.mode == BLOCK)
            increment(&v->blocks);
    }
}

void reply(const Snapshot *v, u8 *r) {
    encode_response(r, v->seq, v->online && v->page == HOME && v->view.mode == OPEN);
}
