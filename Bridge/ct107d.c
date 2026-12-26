#include "board.h"
#include "sensors.h"
#include "display.h"

/* UART2, 38400 8N1, Timer2 = 11059200/(4*72). */
static u8 exchange(void){
    u8 i;
    u16 t;
    p[SEQ]++;p[CHECK]=checksum(p,CHECK);
    S2CON=0x10;
    for(i=0;i<SIZE;i++){
        S2CON&=~2;S2BUF=p[i];t=ticks();
        while(!(S2CON&2))if((u16)(ticks()-t)>1500)return 0;
    }
    update();i=0;t=ticks();
    while((u16)(ticks()-t)<38000){
        if(S2CON&1){
            u8 v=S2BUF;S2CON&=~1;
            if(i || v==REPLY)r[i++]=v;
            if(i==RESPONSE)return r[SEQ]==p[SEQ] && checksum(r,END)==r[END] && r[ACTION]<=1;
        }
    }
    return 0;
}
void main(void){
    u16 last=0,opened=0;
    u8 online=0,relay=0,k;
    init();lcd_init();display(0);
    p[SYNC]=REPORT;rtc();
    for(;;){
        update();
        k=key_event();
        if(k && online && !p[KEY])p[KEY]=k;
        if((u16)(now-last)<100)continue;
        last=now;measure();update();
        if(online)p[VALID]|=128;else p[VALID]&=127;
        online=exchange();update();p[KEY]=0;
        if(online && r[ACTION]){
            if(!relay){opened=now;relay=1;}
            if((u16)(now-opened)>=5100)relay=2;
        }else relay=0;
        latch(0xa0,relay==1?0x10:0);
        if(online && !(p[VALID]&RTC_OK) && r[SET_H]<24 && r[SET_M]<60 && r[SET_S]<60){
            set_clock();rtc();
        }
        display(online);
    }
}
