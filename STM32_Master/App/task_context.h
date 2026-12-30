#pragma once
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"

typedef struct {
    QueueHandle_t rx, reports, commands, screens;
} Channels;
void serial_task(void *arg);
void access_task(void *arg);
void output_task(void *arg);
void screen(void *arg);
