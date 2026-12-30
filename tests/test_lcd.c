/* Mock only GPIO and delays. Check bytes shifted by the actual ST7920 driver. */
#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "bsp_lcd_bus.h"
#include "drv_st7920.h"

static u8 bytes[256], bits, selected, level;
static unsigned count;
void lcd_bus_init(void) { count = 0; }
void wait_ms(unsigned ms) { (void)ms; }
void wait_us(unsigned us) { (void)us; }
void lcd_reset_high(void) {}
void lcd_data(u8 v) { level = !!v; }
void lcd_select(u8 active) {
    assert(active != selected);
    if (active)
        bits = 0;
    else
        assert(bits == 24);
    selected = active;
}
void lcd_clock(u8 high) {
    assert(selected && count < sizeof(bytes));
    if (high) {
        bytes[count] = (u8)((bytes[count] << 1) | level);
        if (++bits % 8 == 0)
            count++;
    }
}
static void check(unsigned offset, u8 sync, u8 x) {
    assert(bytes[offset] == sync);
    assert(bytes[offset + 1] == (x & 0xf0));
    assert(bytes[offset + 2] == (u8)(x << 4));
}
void test_lcd(void) {
    u8 line[64];
    const u8 addr[] = {0x80, 0x90, 0x88, 0x98};
    memset(line, ' ', 64);
    lcd_init();
    assert(count == 15);
    check(0, 0xf8, 0x30);
    check(9, 0xf8, 1);
    count = 0;
    lcd_render(line);
    assert(count == 204);
    for (unsigned i = 0; i < 4; i++)
        check(51 * i, 0xf8, addr[i]);
    count = 0;
    lcd_render(line);
    assert(!count);
    line[63] = '7';
    lcd_render(line);
    assert(count == 51);
    check(0, 0xf8, 0x98);
    check(48, 0xfa, '7');
    puts("PASS: ST7920 serial encoding, DDRAM row order and partial refresh");
}
