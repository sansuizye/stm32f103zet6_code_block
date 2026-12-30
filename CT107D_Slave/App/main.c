#include "bsp_gpio.h"
#include "bsp_timer.h"
#include "bsp_uart.h"
#include "slave_control.h"

void main(void) {
    gpio_init();
    timer_init();
    uart_init();
    slave_run();
}
