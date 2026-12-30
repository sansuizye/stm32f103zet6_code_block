#include "relay_service.h"

/* Once the local deadline expires, require a low command before rearming. */
u8 relay_permitted(u8 request, u16 now) {
    static u8 state;
    static u16 opened;
    if (!request)
        state = 0;
    else if (!state) {
        state = 1;
        opened = now;
    } else if ((u16)(now - opened) >= 5100)
        state = 2;
    return state == 1;
}
