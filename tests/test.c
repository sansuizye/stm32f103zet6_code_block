#include <assert.h>
#include <stdio.h>
#include "control.h"
static Lock lock;
static u8 v[5];
static void feed(const char *s,ms_t now){
    do{process(&lock,*s,now,"123456",v);}while(*s && *++s);
}
int main(void){
    feed("12*#",0);assert(v[COUNT]==1 && v[ACTION]==READY);
    feed("",15000);assert(!v[COUNT]);
    feed("1234567#",16000);assert(v[ACTION]==OPEN && v[LEFT]==5);
    feed("1",20999);assert(!v[COUNT] && v[LEFT]==1);
    feed("",21000);assert(v[ACTION]==READY);
    feed("000000#",22000);assert(v[ACTION]==WRONG);
    feed("000000#",24000);feed("000000#",26000);
    assert(v[ACTION]==BLOCK && v[LEFT]==30);
    feed("123456#",55999);assert(v[ACTION]==BLOCK);
    feed("123456#",56000);assert(v[ACTION]==OPEN);
    assert(checksum((const u8*)"123456789",9)==0xa1);
    u8 r[RESPONSE]={REPLY,255,1};
    r[END]=checksum(r,END);
    for(int i=0;i<END;i++){
        r[i]^=1;assert(checksum(r,END)!=r[END]);r[i]^=1;
    }
    puts("PASS: PIN, delete, timeout, relock, lockout, recovery, CRC-8/MAXIM");
}
