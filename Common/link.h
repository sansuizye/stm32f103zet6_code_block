#ifndef LINK_H
#define LINK_H
typedef unsigned char u8;
typedef unsigned short u16;
enum { SYNC, SEQ, KEY, HOUR, MINUTE, SEC, TEMP, RANGE=8, HZ=10, LIGHT=12, POT, VALID, CHECK, SIZE };
enum { ACTION=2, COUNT, LEFT };
enum { SET_H=3, SET_M, SET_S };
enum { READY, OPEN, WRONG, BLOCK, BOOT };
enum { RTC_OK=1, TEMP_OK=2, RANGE_OK=4, HZ_OK=8, ADC_OK=16 };
#define REPORT 0xA5
#define REPLY 0x5A
#define WORD_AT(p,i) ((u16)((p)[i]|((u16)(p)[(i)+1]<<8)))
enum { TEXT=6, END=70, RESPONSE=71 };
static inline u8 checksum(const u8 *p,u8 len){
    u8 i,b,c=0;
    for(i=0;i<len;i++){
        c^=p[i];
        for(b=0;b<8;b++) c=(c>>1)^((c&1)?0x8c:0);
    }
    return c;
}
#endif


