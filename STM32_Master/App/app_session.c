#include "task_context.h"
#include "app_access.h"
#include "app_config.h"
#include "protocol.h"

#define TWO(t, i) ((t[i] - '0') * 10 + t[i + 1] - '0')
void access_task(void *arg) {
    Channels *q = arg;
    Session session = {0};
    u8 frame[SIZE], cmd[RESPONSE] = {0};
    TickType_t prev = xTaskGetTickCount();
    ms_t now = 0;
    cmd[SET_H] = TWO(__TIME__, 0);
    cmd[SET_M] = TWO(__TIME__, 3);
    cmd[SET_S] = TWO(__TIME__, 6);
    for (;;) {
        BaseType_t received = xQueueReceive(q->reports, frame, pdMS_TO_TICKS(10));
        TickType_t t = xTaskGetTickCount();
        now += (uint32_t)(t - prev);
        prev = t;
        step(&session, now, received ? frame : NULL, ACCESS_PIN);
        if (received) {
            reply(&session.snap, cmd);
            xQueueOverwrite(q->commands, cmd);
        }
        xQueueOverwrite(q->screens, &session.snap);
    }
}
