#pragma once
#include "protocol.h"

typedef struct {
    u8 frame[SIZE], count;
} ReportParser;
/* The returned frame is valid until the parser is fed again. */
const u8 *parser_feed(ReportParser *parser, u8 byte);
void parser_reset(ReportParser *parser);
