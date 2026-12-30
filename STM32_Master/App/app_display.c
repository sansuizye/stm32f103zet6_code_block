#include "task_context.h"
#include "ui_home.h"
#include "ui_alarm.h"
#include "drv_st7920.h"

void screen(void *arg) {
    Channels *q = arg;
    Snapshot s;
    u8 line[64];
    lcd_init();
    for (;;) {
        xQueueReceive(q->screens, &s, portMAX_DELAY);
        format_panel(&s, line);
        ui_alarm(&s, alarm_read(q), line);
        lcd_render(line);
        vTaskDelay(pdMS_TO_TICKS(25));
    }
}
