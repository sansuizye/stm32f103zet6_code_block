static void menus(void){
    Session s={0};
    u8 p[SIZE]={REPORT},cmd[RESPONSE]={0},buf[66]={0};
    u8 *line=buf+1;
    ms_t t=1200;
    p[VALID]=128|31;p[LIGHT]=255;p[POT]=0;p[RANGE]=110;
    p[TEMP]=0xDA;p[TEMP+1]=0xFF; /* -3.8 C */
    buf[0]=buf[65]=0x55;
#define PRESS(c) do { p[KEY]=(c);p[SEQ]++;t+=100;step(&s,t,p,"123456"); \
    format_panel(&s.snap,line);reply(&s.snap,cmd); \
    assert(buf[0]==0x55 && buf[65]==0x55 && !cmd[ACTION]); } while(0)
    PRESS('1');PRESS('*');assert(!s.lock.n && s.snap.page==HOME);
    PRESS('*');assert(s.snap.page==MENU);
    PRESS('#');assert(s.snap.bank==1);
    PRESS('9');assert(s.snap.english);
    PRESS('1');
    for(int i=1;i<=8;i++){
        assert(s.snap.page==i && line[0]=='0'+i);
        if(i==THERMAL)assert(!memcmp(line+25,"-3.8",4));
        if(i==OSC)assert(!memcmp(line+32,"No pulse",8));
        if(i==LDR)assert(!memcmp(line+26,"5.000V",6));
        if(i==KNOB)assert(!memcmp(line+26,"0.000V",6));
        if(i>=3 && i<=7){
            PRESS('9');assert(s.snap.history && !memcmp(line+16,"Min",3));
            PRESS('9');assert(!s.snap.history);
        }
        PRESS('#');
    }
    assert(s.snap.page==DOOR && !s.lock.n);
    PRESS('4');p[VALID]&=~RANGE_OK;p[RANGE]=0;
    PRESS(0);assert(!memcmp(line+16,"No echo",7));
    PRESS('9');assert(s.snap.limits[1].low==110);
    p[TEMP]=0xe2;p[TEMP+1]=4;
    PRESS('3');PRESS('9');
    assert(s.snap.limits[0].high==1250 && s.snap.limits[0].low==-38);
    PRESS('7');PRESS('*');assert(s.snap.bank==1);
    PRESS('9');assert(!s.snap.english);
    for(int i=0;i<600;i++)PRESS(0);
    assert(s.snap.page==HOME);
    PRESS('*');PRESS('5');PRESS('0');assert(s.snap.page==HOME);
    PRESS('*');PRESS('8');step(&s,t+300,NULL,"123456");
    assert(!s.snap.online && s.snap.page==HOME && s.snap.interruptions==1);
    const char *bad="000000#";
    for(int j=0;j<3;j++){
        for(int i=0;i<7;i++)PRESS(bad[i]);
        for(int i=0;i<12;i++)PRESS(0);
    }
    PRESS('*');assert(s.snap.page==HOME && s.lock.mode==BLOCK);
    assert(s.snap.errors==3 && s.snap.blocks==1);
    puts("PASS: 8 pages, navigation, stats, timeout, invalid data, lockout isolation");
#undef PRESS
}
