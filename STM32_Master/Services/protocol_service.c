#include "protocol_service.h"

void parser_reset(ReportParser *parser) { parser->count = 0; }
const u8 *parser_feed(ReportParser *parser, u8 byte) {
    if (!parser->count && byte != REPORT)
        return 0;
    parser->frame[parser->count++] = byte;
    if (parser->count < SIZE)
        return 0;
    parser_reset(parser);
    return checksum(parser->frame, CHECK) == parser->frame[CHECK] ? parser->frame : 0;
}
