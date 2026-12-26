#pragma once
#include "link.h"
#include <string.h>
typedef unsigned long long ms_t;
typedef struct {
    char digits[6];
    u8 n, failures, mode;
    ms_t until,last;
} Lock;
static inline void clear_pin(Lock *l){
    memset(l->digits,0,6);
    l->n=0;
}
static inline void process(Lock *l,u8 key,ms_t now,const char *pin,u8 *out){
    if(now>=l->until) l->mode=READY;
    if(now-l->last>=15000) clear_pin(l);
    if(key && l->mode==READY){
        l->last=now;
        if(key>='0' && key<='9' && l->n<6) l->digits[l->n++]=key;
        if(key=='*' && l->n) l->digits[--l->n]=0;
        if(key=='#' && l->n==6){
            if(!memcmp(l->digits,pin,6)){
                l->mode=OPEN; l->until=now+5000; l->failures=0;
            }else if(++l->failures>=3){
                l->mode=BLOCK; l->until=now+30000; l->failures=0;
            }else{
                l->mode=WRONG; l->until=now+1200;
            }
            clear_pin(l);
        }
    }
    out[ACTION]=l->mode;
    out[COUNT]=l->n;
    out[LEFT]=l->mode==READY?0:(u8)((l->until-now+999)/1000);
}
