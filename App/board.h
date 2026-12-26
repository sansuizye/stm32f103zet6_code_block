#pragma once
#include "stm32f1xx.h"
#include "FreeRTOS.h"
#include "task.h"
#include "queue.h"
#include "link.h"
#define ACCESS_PIN "123456"
#define SERIAL_PORT USART1
#define SERIAL_BAUD 38400UL
typedef struct {
    u8 raw[SIZE];
    u8 view[5];
    u8 animation;
} Snapshot;
extern QueueHandle_t screens,commands;
void screen(void *arg);
