#include <assert.h>
#include <stdio.h>
#include "panel.h"
#include "menu.h"
static Lock lock;
static u8 v[5];
static void feed(const char *s,ms_t now){
    do{process(&lock,*s,now,"123456",v);}while(*s && *++s);
}
static void integration(void){
    Session s={0};
    u8 p[SIZE]={REPORT,249},line[64],cmd[RESPONSE]={0};
    assert(SIZE==16 && RESPONSE==7);
    step(&s,0,NULL,"123456");
    format_panel(&s.snap,line);
    assert(!memcmp(line,"  SMART ACCESS",14));
    step(&s,1200,NULL,"123456");
    format_panel(&s.snap,line);
    assert(!memcmp(line,"OFFLINE   LOCKED",16));
    p[VALID]=128|ADC_OK|TEMP_OK;
    p[LIGHT]=8;p[POT]=150;
    p[TEMP]=0x85;p[TEMP+1]=255;
    const char *events="129*3456#";
    for(int i=0;i<9;i++){
        p[SEQ]++;p[KEY]=events[i];
        step(&s,1300+i*100,p,"123456");
        reply(&s.snap,cmd);
        assert(cmd[SEQ]==p[SEQ] && cmd[END]==checksum(cmd,END));
        assert(cmd[ACTION]==(i==8));
    }
    format_panel(&s.snap,line);
    assert(!memcmp(line,"UNLOCKED     05s",16));
    assert(!memcmp(line+48,"LDR:008  POT:150",16));
    assert(!memcmp(line+26,"-12.3C",6));
    step(&s,2400,NULL,"123456");
    assert(!s.snap.online && s.lock.mode==READY);
    p[SEQ]++;p[KEY]=0;
    step(&s,2500,p,"123456");
    reply(&s.snap,cmd);
    assert(!cmd[ACTION] && s.snap.online);
    p[SEQ]++;p[KEY]='1';
    step(&s,2600,p,"123456");assert(s.lock.n==1);
    p[SEQ]+=2;
    step(&s,2700,p,"123456");assert(!s.lock.n && !s.snap.online);
    p[SEQ]++;p[VALID]=0;
    step(&s,2800,p,"123456");assert(!s.lock.n && !s.snap.online);
    puts("PASS: boot, offline, keypad, sequence wrap/gap, 7-byte reply, display, reconnect");
}
int main(void){
    integration();
    menus();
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
