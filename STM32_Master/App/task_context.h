#pragma once
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "semphr.h"
#include "alarm_service.h"

typedef struct {
    QueueHandle_t rx, reports, commands, screens;
    SemaphoreHandle_t alarm_lock, alarm_changed;
    AlarmStatus alarm;
} Channels;
void alarm_task(void *arg);
void alarm_publish(Channels *q, u8 flags);
AlarmStatus alarm_read(Channels *q);
void serial_task(void *arg);
void access_task(void *arg);
void output_task(void *arg);
void screen(void *arg);
