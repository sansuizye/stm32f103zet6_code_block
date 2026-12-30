#pragma once
#include "lock_service.h"

enum Page { HOME, DOOR, CLOCK_PAGE, THERMAL, SONAR, OSC, LDR, KNOB, LINK_PAGE, MENU };
typedef struct {
    int low, high;
    u8 seen;
} Limits;
typedef struct {
    SensorData sensors;
    LockView view;
    u8 seq, online, animation;
    u8 page, bank, english, history;
    u16 opens, errors, blocks, interruptions;
    unsigned uptime, frames;
    Limits limits[5]; /* THERMAL through KNOB, valid measurements only */
} Snapshot;

typedef struct {
    Lock lock;
    Snapshot snap;
    ms_t last_rx, last_key;
} Session;
