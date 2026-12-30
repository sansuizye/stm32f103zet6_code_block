#include "task_context.h"
#include "bsp_alarm.h"

void alarm_publish(Channels *q, u8 flags) {
    xSemaphoreTake(q->alarm_lock, portMAX_DELAY);
    alarm_change(&q->alarm, flags);
    xSemaphoreGive(q->alarm_lock);
    xSemaphoreGive(q->alarm_changed);
}

AlarmStatus alarm_read(Channels *q) {
    xSemaphoreTake(q->alarm_lock, portMAX_DELAY);
    AlarmStatus a = q->alarm;
    xSemaphoreGive(q->alarm_lock);
    return a;
}

void alarm_task(void *arg) {
    Channels *q = arg;
    TickType_t start = 0, wait = portMAX_DELAY;
    u8 released = 0, pressed = 0;
    alarm_io_init();
    for (;;) {
        if (xSemaphoreTake(q->alarm_changed, wait) == pdTRUE) {
            start = xTaskGetTickCount();
            released = pressed = 0;
        }
        /* A held key must be released before acknowledging a new alarm. */
        if (!silence_pressed()) {
            released = 1;
            pressed = 0;
        } else if (released && ++pressed >= 3) {
            xSemaphoreTake(q->alarm_lock, portMAX_DELAY);
            if (q->alarm.flags && !uxSemaphoreGetCount(q->alarm_changed))
                q->alarm.muted = 1;
            xSemaphoreGive(q->alarm_lock);
            released = 0;
        }
        AlarmStatus a = alarm_read(q);
        alarm_outputs(a.flags & SENSOR_MASK, a.flags & HOT,
                      alarm_sound(a, xTaskGetTickCount() - start));
        wait = a.flags && !a.muted ? pdMS_TO_TICKS(25) : portMAX_DELAY;
    }
}
