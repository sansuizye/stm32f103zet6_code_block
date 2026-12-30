#pragma once
#include "model.h"

void step(Session *s, ms_t now, const u8 *frame, const char *pin);
void reply(const Snapshot *v, u8 *r);
