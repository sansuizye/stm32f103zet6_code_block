#include "protocol.h"

static void put16(u8 *p, u8 offset, u16 value) {
    p[offset] = (u8)value;
    p[offset + 1] = (u8)(value >> 8);
}
void encode_report(u8 *p, const SensorData *d, u8 seq, u8 key, u8 ack) {
    p[SYNC] = REPORT;
    p[SEQ] = seq;
    p[KEY] = key;
    p[HOUR] = d->time.hour;
    p[MINUTE] = d->time.minute;
    p[SEC] = d->time.second;
    put16(p, TEMP, (u16)d->temperature_x10);
    put16(p, RANGE, d->range_cm);
    put16(p, HZ, d->frequency_hz);
    p[LIGHT] = d->light;
    p[POT] = d->pot;
    p[VALID] = (d->valid & ~ACK_OK) | (ack ? ACK_OK : 0);
    p[CHECK] = checksum(p, CHECK);
}
void decode_sensors(const u8 *p, SensorData *d) {
    d->time.hour = p[HOUR];
    d->time.minute = p[MINUTE];
    d->time.second = p[SEC];
    d->temperature_x10 = (short)WORD_AT(p, TEMP);
    d->range_cm = WORD_AT(p, RANGE);
    d->frequency_hz = WORD_AT(p, HZ);
    d->light = p[LIGHT];
    d->pot = p[POT];
    d->valid = p[VALID] & ~ACK_OK;
}
/* SET_H..SET_S are the fallback clock value supplied by the caller. */
void encode_response(u8 *r, u8 seq, u8 open) {
    r[SYNC] = REPLY;
    r[SEQ] = seq;
    r[ACTION] = open;
    r[END] = checksum(r, END);
}
u8 valid_response(const u8 *r, u8 seq) {
    return r[SYNC] == REPLY && r[SEQ] == seq && r[ACTION] <= 1 && checksum(r, END) == r[END];
}
