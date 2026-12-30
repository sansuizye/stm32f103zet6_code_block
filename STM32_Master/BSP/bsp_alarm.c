#include "bsp_alarm.h"
#include "stm32f1xx.h"

#define LED (1u << 5)
#define BEEP (1u << 8)
#define KEY0 (1u << 4)

void alarm_outputs(u8 fault_led, u8 hot_led, u8 sound) {
    GPIOB->BSRR = (fault_led ? LED << 16 : LED) | (sound ? BEEP : BEEP << 16);
    GPIOE->BSRR = hot_led ? LED << 16 : LED;
}

void alarm_io_init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_IOPBEN | RCC_APB2ENR_IOPEEN;
    (void)RCC->APB2ENR;
    alarm_outputs(0, 0, 0);
    GPIOE->BSRR = KEY0;
    GPIOB->CRL = (GPIOB->CRL & ~(15u << 20)) | (2u << 20);
    GPIOB->CRH = (GPIOB->CRH & ~15u) | 2u;
    GPIOE->CRL = (GPIOE->CRL & ~(255u << 16)) | (0x28u << 16);
}

u8 silence_pressed(void) { return !(GPIOE->IDR & KEY0); }
