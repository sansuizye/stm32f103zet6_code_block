#pragma once
#include "types.h"
void alarm_io_init(void);
void alarm_outputs(u8 fault_led, u8 hot_led, u8 sound);
u8 silence_pressed(void);
