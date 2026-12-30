#pragma once
#include "types.h"
#include "crc8.h"

enum {
    SYNC,
    SEQ,
    KEY,
    HOUR,
    MINUTE,
    SEC,
    TEMP,
    RANGE = 8,
    HZ = 10,
    LIGHT = 12,
    POT,
    VALID,
    CHECK,
    SIZE
};
enum { ACTION = 2, SET_H = 3, SET_M, SET_S };
#define ACK_OK 0x80
#define REPORT 0xA6
#define REPLY 0x6A
#define WORD_AT(p, i) ((u16)((p)[i] | ((u16)(p)[(i) + 1] << 8)))
enum { END = 6, RESPONSE = 7 };

void encode_report(u8 *p, const SensorData *d, u8 seq, u8 key, u8 ack);
void decode_sensors(const u8 *p, SensorData *d);
u8 valid_response(const u8 *r, u8 seq);
void encode_response(u8 *r, u8 seq, u8 open);
