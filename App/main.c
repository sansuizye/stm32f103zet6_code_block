#include "board.h"
#include "control.h"
/* Only the UART ISR writes rx. Each downstream queue holds the newest complete frame. */
static QueueHandle_t rx,reports;
QueueHandle_t screens,commands;

void fault(void){
    __disable_irq();
    for(;;){} /* The bridge releases the relay on missing replies. */
}
void HardFault_Handler(void){fault();}
void vApplicationStackOverflowHook(TaskHandle_t t,char *name){(void)t;(void)name;fault();}
void vApplicationMallocFailedHook(void){fault();}

static void clock_init(void){
    FLASH->ACR=FLASH_ACR_PRFTBE|FLASH_ACR_LATENCY_2;
    RCC->CFGR=RCC_CFGR_PLLMULL16|RCC_CFGR_PPRE1_DIV2;
    RCC->CR|=RCC_CR_PLLON;
    while(!(RCC->CR&RCC_CR_PLLRDY)){}
    RCC->CFGR|=RCC_CFGR_SW_PLL;
    while((RCC->CFGR&RCC_CFGR_SWS)!=RCC_CFGR_SWS_PLL){}
    SystemCoreClockUpdate();
}
static void uart_init(void){
    RCC->APB2ENR|=RCC_APB2ENR_IOPAEN|RCC_APB2ENR_USART1EN;
    GPIOA->CRH=(GPIOA->CRH&~0xff0UL)|0x4a0UL; /* PA9 TX, PA10 RX */
    SERIAL_PORT->BRR=(SystemCoreClock+SERIAL_BAUD/2)/SERIAL_BAUD;
    NVIC_SetPriority(USART1_IRQn,6);
    NVIC_EnableIRQ(USART1_IRQn);
    SERIAL_PORT->CR1=USART_CR1_UE|USART_CR1_TE|USART_CR1_RE|USART_CR1_RXNEIE;
}
void USART1_IRQHandler(void){
    BaseType_t wake=pdFALSE;
    uint32_t sr=SERIAL_PORT->SR;
    u8 b=SERIAL_PORT->DR;
    if((sr&USART_SR_RXNE) && !(sr&15))xQueueSendFromISR(rx,&b,&wake);
    portYIELD_FROM_ISR(wake);
}
static void serial_task(void *arg){
    (void)arg;
    u8 p[SIZE],n=0,b;
    uart_init();
    for(;;){
        if(!xQueueReceive(rx,&b,10)){n=0;continue;}
        if(!n && b!=REPORT)continue;
        p[n++]=b;
        if(n==SIZE){
            if(checksum(p,CHECK)==p[CHECK])xQueueOverwrite(reports,p);
            n=0;
        }
    }
}
static void access_task(void *arg){
    (void)arg;
    Lock state={0};
    Snapshot s={0};
    u8 seq=0;
    TickType_t prev=xTaskGetTickCount();
    ms_t now=0;
    for(;;){
        xQueueReceive(reports,s.raw,portMAX_DELAY);
        TickType_t t=xTaskGetTickCount();
        uint32_t dt=t-prev;prev=t;now+=dt;
        /* Never resume an interrupted PIN entry or an earlier unlock. */
        if(dt>300 || !(s.raw[VALID]&128) || s.raw[SEQ]!=(u8)(seq+1)){
            clear_pin(&state);
            if(state.mode==OPEN)state.mode=READY;
        }
        seq=s.raw[SEQ];
        if(s.animation<10)s.animation++;
        process(&state,s.animation<10?0:s.raw[KEY],now,ACCESS_PIN,s.view);
        xQueueOverwrite(screens,&s);
    }
}
static void output_task(void *arg){
    (void)arg;
    u8 r[RESPONSE];
    for(;;){
        xQueueReceive(commands,r,portMAX_DELAY);
        r[END]=checksum(r,END);
        for(u8 i=0;i<RESPONSE;i++){
            while(!(SERIAL_PORT->SR&USART_SR_TXE)){}
            SERIAL_PORT->DR=r[i];
        }
    }
}
int main(void){
    clock_init();
    rx=xQueueCreate(64,1);reports=xQueueCreate(1,SIZE);
    screens=xQueueCreate(1,sizeof(Snapshot));commands=xQueueCreate(1,RESPONSE);
    configASSERT(rx && reports && screens && commands);
    xTaskCreate(serial_task,"Receive",256,NULL,4,NULL);
    xTaskCreate(access_task,"Access",320,NULL,3,NULL);
    xTaskCreate(screen,"Display",384,NULL,2,NULL);
    xTaskCreate(output_task,"Transmit",256,NULL,1,NULL);
    vTaskStartScheduler();fault();
}

