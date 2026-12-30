#include "task_context.h"
#include "protocol_service.h"
#include "bsp_uart.h"

static QueueHandle_t rx;
static void receive_byte_isr(u8 byte) {
    BaseType_t wake = pdFALSE;
    xQueueSendFromISR(rx, &byte, &wake);
    portYIELD_FROM_ISR(wake);
}
void serial_task(void *arg) {
    Channels *q = arg;
    ReportParser parser = {0};
    u8 byte;
    rx = q->rx;
    bsp_uart_init(receive_byte_isr);
    for (;;) {
        if (!xQueueReceive(rx, &byte, pdMS_TO_TICKS(10))) {
            parser_reset(&parser);
            continue;
        }
        const u8 *frame = parser_feed(&parser, byte);
        if (frame)
            xQueueSend(q->reports, frame, 0);
    }
}
void output_task(void *arg) {
    Channels *q = arg;
    u8 r[RESPONSE];
    for (;;) {
        xQueueReceive(q->commands, r, portMAX_DELAY);
        bsp_uart_write(r, RESPONSE);
    }
}
