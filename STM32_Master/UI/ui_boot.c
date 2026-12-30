#include "ui_boot.h"

#include <string.h>
void ui_boot(u8 *line, u8 animation) {
    memcpy(line, "  SMART ACCESS", 14);
    memcpy(line + 16, " F103 + CT107D", 14);
    line[32] = '[';
    line[47] = ']';
    memset(line + 33, '=', animation * 14 / 9);
}
