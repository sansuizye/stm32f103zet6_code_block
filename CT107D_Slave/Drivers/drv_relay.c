#include "drv_relay.h"
#include "bsp_gpio.h"

void relay_write(u8 enabled) { latch(0xa0, enabled ? 0x10 : 0); }
