#include "board.h"
#include "panel.h"

void screen(void *arg){
    (void)arg;
    Snapshot s;
    u8 line[64];
    lcd_init();
    for(;;){
        xQueueReceive(screens,&s,portMAX_DELAY);
        format_panel(&s,line);
        lcd_render(line);
        vTaskDelay(pdMS_TO_TICKS(25));
    }
}
