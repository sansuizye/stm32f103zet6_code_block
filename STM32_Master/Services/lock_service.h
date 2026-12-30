#pragma once
#include "types.h"

typedef unsigned long long ms_t;
typedef struct {
    char digits[6];
    u8 n, failures, mode;
    ms_t until, last;
} Lock;

enum { READY, OPEN, WRONG, BLOCK };
typedef struct {
    u8 mode, count, left;
} LockView;
void clear_pin(Lock *l);
void process(Lock *l, u8 key, ms_t now, const char *pin, LockView *out);
