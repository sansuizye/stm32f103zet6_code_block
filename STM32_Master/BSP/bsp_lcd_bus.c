#include "bsp_lcd_bus.h"
#include "FreeRTOS.h"
#include "task.h"

/* Xuanwu P1 connector. PSB strapped low. Only Display writes this bus. */
#define CS (1u << 0)
#define SID (1u << 1)
#define SCLK (1u << 2)
#define RST (1u << 3)
void wait_us(unsigned us) {
    uint32_t start = DWT->CYCCNT;
    while ((uint32_t)(DWT->CYCCNT - start) < us * (configCPU_CLOCK_HZ / 1000000u)) {
    }
}

void lcd_bus_init(void) {
    RCC->APB2ENR |= RCC_APB2ENR_IOPCEN;
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
    GPIOC->BRR = CS | SID | SCLK | RST;
    GPIOC->CRL = (GPIOC->CRL & 0xffff0000u) | 0x2222u;
}
void lcd_reset_high(void) { GPIOC->BSRR = RST; }
void lcd_select(u8 v) { GPIOC->BSRR = v ? CS : (CS << 16); }
void lcd_clock(u8 v) { GPIOC->BSRR = v ? SCLK : (SCLK << 16); }
void lcd_data(u8 v) { GPIOC->BSRR = v ? SID : (SID << 16); }
void wait_ms(unsigned ms) { vTaskDelay(pdMS_TO_TICKS(ms)); }
