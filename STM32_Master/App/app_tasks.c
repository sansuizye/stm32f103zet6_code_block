#include "app_tasks.h"
#include "task_context.h"
#include "model.h"
#include "protocol.h"

void app_start(void) {
    static Channels channels;
    Channels *q = &channels;
    q->rx = xQueueCreate(64, 1);
    q->reports = xQueueCreate(4, SIZE);
    q->screens = xQueueCreate(1, sizeof(Snapshot));
    q->commands = xQueueCreate(1, RESPONSE);
    q->alarm_lock = xSemaphoreCreateMutex();
    q->alarm_changed = xSemaphoreCreateBinary();
    if (!q->alarm_lock || !q->alarm_changed)
        fault();
    if (!q->rx || !q->reports || !q->screens || !q->commands)
        fault();
    if (xTaskCreate(serial_task, "Receive", 256, q, 5, NULL) != pdPASS)
        fault();
    if (xTaskCreate(access_task, "Access", 384, q, 4, NULL) != pdPASS)
        fault();
    if (xTaskCreate(output_task, "Transmit", 256, q, 3, NULL) != pdPASS)
        fault();
    if (xTaskCreate(alarm_task, "Alarm", 256, q, 2, NULL) != pdPASS)
        fault();
    if (xTaskCreate(screen, "Display", 512, q, 1, NULL) != pdPASS)
        fault();
    vTaskStartScheduler();
    fault();
}
