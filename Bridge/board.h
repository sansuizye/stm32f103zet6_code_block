#include <8052.h>
__sfr __at(0x9a) S2CON;
__sfr __at(0x9b) S2BUF;
#include "link.h"
__sfr __at(0x8e) AUXR;
__sfr __at(0xd6) T2H;
__sfr __at(0xd7) T2L;
__sfr __at(0xc0) P4;
__sbit __at(0xc2) COL2;
__sbit __at(0xc4) COL1;
#define COL3 P3_5
#define DQ P1_4
#define CE P1_3
#define IO P2_3
#define CLK P1_7
#define SDA P2_1
#define SCL P2_0
#define EN P1_2
#define TX P2_2
#define RX P2_4
static __xdata u8 p[SIZE],r[RESPONSE];
static u16 now,base;
static u16 ticks(void){
    u8 h,l;
    do{h=TH1;l=TL1;}while(h!=TH1);
    return ((u16)h<<8)|l;
}
static void update(void){
    u16 t=ticks();
    while((u16)(t-base)>=922){base+=922;now++;}
}
static void delay(u16 n){
    u16 t=ticks();
    while((u16)(ticks()-t)<n){}
}
static void pause_ms(u16 n){
    u16 t=now;
    do{update();}while((u16)(now-t)<n);
}
static void latch(u8 sel,u8 v){
    P2&=0x1f; P0=v; P2|=sel; P2&=0x1f; P2|=0x40; /* LCD PSB high */
}
static void init(void){
    EN=0; CE=0; CLK=0; TX=0;
    latch(0xa0,0); latch(0x80,255); latch(0xc0,0); latch(0xe0,255);
    TMOD=0x15; TR1=1; TR0=1;
    S2CON=0x10; T2H=0xff; T2L=0xb8; AUXR=0x14;
}
static void put16(u8 i,u16 v){p[i]=v;p[i+1]=v>>8;}

static u8 scan(void){
    u8 k=0,n=0;
#define CHECK_COL(c,a,b,d,e) c=0; delay(8); if(!P3_0){k=a;n++;} if(!P3_1){k=b;n++;} if(!P3_2){k=d;n++;} if(!P3_3){k=e;n++;} c=1; delay(5);
    CHECK_COL(COL1,'1','4','7','*')
    CHECK_COL(COL2,'2','5','8','0')
    CHECK_COL(COL3,'3','6','9','#')
    return n>1?255:k;
}
static u8 key_event(void){
    static u8 candidate,armed;
    static u16 since;
    u8 k=scan();
    if(k!=candidate){candidate=k; since=now;}
    if((u16)(now-since)>=18){
        if(!k)armed=1;
        else if(armed){armed=0;return k==255?0:k;}
    }
    return 0;
}
