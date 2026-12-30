#include "ui_text.h"

void number(u8 *line, int end, int width, u16 v) {
    while (width--) {
        line[end--] = '0' + v % 10;
        v /= 10;
    }
}

void put(u8 *row, int col, const char *text) {
    while (*text && col < 16)
        row[col++] = (u8)*text++;
}
