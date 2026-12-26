#include "board.h"
#include <string.h>

/* Xuanwu P1 connector. PSB strapped low. Only Display writes this bus. */
#define CS   (1u<<0)
#define SID  (1u<<1)
#define SCLK (1u<<2)
#define RST  (1u<<3)
static void wait_us(uint32_t us){
    uint32_t start=DWT->CYCCNT;
    while((uint32_t)(DWT->CYCCNT-start)<us*(configCPU_CLOCK_HZ/1000000u)){}
}
static void shift(u8 x){
    for(u8 mask=128;mask;mask>>=1){
        GPIOC->BSRR=(x&mask)?SID:(SID<<16);
        wait_us(2);
        GPIOC->BSRR=SCLK;
        wait_us(2);
        GPIOC->BRR=SCLK;
        wait_us(1);
    }
}
static void send(u8 rs,u8 x){
    GPIOC->BSRR=CS;
    wait_us(2);
    shift(rs?0xfa:0xf8);
    shift(x&0xf0);
    shift((u8)(x<<4));
    GPIOC->BRR=CS;
    wait_us(100);
}
void lcd_init(void){
    RCC->APB2ENR|=RCC_APB2ENR_IOPCEN;
    CoreDebug->DEMCR|=CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CTRL|=DWT_CTRL_CYCCNTENA_Msk;
    GPIOC->BRR=CS|SID|SCLK|RST;
    GPIOC->CRL=(GPIOC->CRL&0xffff0000u)|0x2222u;
    vTaskDelay(pdMS_TO_TICKS(50));
    GPIOC->BSRR=RST;
    vTaskDelay(pdMS_TO_TICKS(60));
    send(0,0x30);
    vTaskDelay(pdMS_TO_TICKS(5));
    send(0,0x30);
    send(0,0x0c);
    send(0,1);
    vTaskDelay(pdMS_TO_TICKS(4));
    send(0,6);
}
void lcd_render(const u8 line[64]){
    static const u8 addr[]={0x80,0x90,0x88,0x98};
    static u8 prev[64];
    for(u8 row=0;row<4;row++){
        u8 offset=row*16;
        if(!memcmp(prev+offset,line+offset,16))continue;
        send(0,addr[row]);
        for(u8 j=0;j<16;j++)send(1,line[offset+j]);
        memcpy(prev+offset,line+offset,16);
    }
}
