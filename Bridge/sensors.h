static void rtc_write(u8 v){
    u8 i;
    for(i=0;i<8;i++){
        IO=v&1; v>>=1; delay(2); CLK=1; delay(2); CLK=0;
    }
}
static u8 rtc_reg(u8 addr,u8 v){
    u8 i;
    CE=1; delay(3); rtc_write(addr);
    if(addr&1){
        IO=1; v=0;
        for(i=0;i<8;i++){
            delay(2); v=(v>>1)|(IO?128:0);
            CLK=1; delay(2); CLK=0;
        }
    }else rtc_write(v);
    CE=0; IO=1; delay(3); return v;
}
static u8 bcd(u8 x){return (x/10)*16+x%10;}
static u8 dec(u8 x){return (x>>4)*10+(x&15);}
static void rtc(void){
    u8 s=rtc_reg(0x81,0);
    p[MINUTE]=dec(rtc_reg(0x83,0));
    p[HOUR]=dec(rtc_reg(0x85,0));
    if(s!=rtc_reg(0x81,0)) return;
    p[SEC]=dec(s);
    if(p[SEC]<60 && p[MINUTE]<60 && p[HOUR]<24) p[VALID]|=RTC_OK;
    else p[VALID]&=~RTC_OK;
}
static void set_clock(void){
    rtc_reg(0x8e,0); rtc_reg(0x80,0x80);
    rtc_reg(0x84,bcd(r[SET_H])); rtc_reg(0x82,bcd(r[SET_M]));
    rtc_reg(0x80,bcd(r[SET_S])); rtc_reg(0x8e,128);
}
static void stop_i2c(void){
    SDA=0; delay(4); SCL=1; delay(4); SDA=1; delay(4);
}
static void start_i2c(void){
    SDA=1; SCL=1; delay(4); SDA=0; delay(4); SCL=0;
}
static u8 send_i2c(u8 x){
    u8 i,ack;
    for(i=0;i<8;i++){
        SDA=(x&128)!=0; x<<=1; delay(4); SCL=1; delay(4); SCL=0;
    }
    SDA=1; delay(4); SCL=1; delay(4); ack=!SDA; SCL=0;return ack;
}
static u8 read_i2c(u8 last){
    u8 i,x=0;
    SDA=1;
    for(i=0;i<8;i++){
        delay(4); SCL=1; delay(4); x=(x<<1)|SDA; SCL=0;
    }
    SDA=last; delay(4); SCL=1; delay(4); SCL=0; return x;
}
static u8 adc(u8 ch,u8 index){
    u8 ok=0;
    start_i2c();
    if(send_i2c(0x90) && send_i2c(ch)){
        start_i2c();
        if(send_i2c(0x91)){
            read_i2c(0); p[index]=read_i2c(1);ok=1;
        }
    }
    stop_i2c();return ok;
}
static u8 presence(void){
    u8 ok;
    DQ=0;delay(460);DQ=1;delay(52);ok=!DQ;delay(390);return ok && DQ;
}
static void ow_write(u8 v){
    u8 i;
    for(i=0;i<8;i++){
        DQ=0;
        __asm
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        __endasm;
        if(v&1){DQ=1;delay(60);}
        else{delay(56);DQ=1;}
        delay(5);v>>=1;
    }
}
static u8 ow_read(void){
    u8 i,x=0;
    for(i=0;i<8;i++){
        DQ=0;
        __asm
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        nop
        __endasm;
        DQ=1;
        __asm
        push ar7
        mov r7,#28
00001$: djnz r7,00001$
        pop ar7
        __endasm;
        x=(x>>1)|(DQ?128:0); delay(55);
    }
    return x;
}
/* Read the previous conversion and start a new one without blocking 750 ms. */
static void temperature(void){
    static u8 started;
    u8 i,j,c=0,x;
    u16 raw=0;
    p[VALID]&=~TEMP_OK;
    if(started && presence()){
        ow_write(0xcc);ow_write(0xbe);
        for(i=0;i<9;i++){
            x=ow_read();
            if(!i)raw=x;
            if(i==1)raw|=(u16)x<<8;
            c^=x;
            for(j=0;j<8;j++) c=(c>>1)^((c&1)?0x8c:0);
        }
        if(!c && (short)raw>=-880 && (short)raw<=2000){
            put16(TEMP,((short)raw*10)/16); p[VALID]|=TEMP_OK;
        }
    }
    started=presence();
    if(started){ow_write(0xcc);ow_write(0x44);}
}
/* Timer1 runs at 921600 Hz. One 40 kHz cycle is about 23 ticks. */
static void distance(void){
    u16 t,d;
    u8 i;
    p[VALID]&=~RANGE_OK;
    u8 a=TL1;
    for(i=0;i<8;i++){
        TX=1;while((u8)(TL1-a)<11){}
        TX=0;while((u8)(TL1-a)<23){} a+=23;
    }
    t=ticks();
    while(RX && (u16)(ticks()-t)<23000){}
    d=ticks()-t;
    if(d>100 && d<23000){
        put16(RANGE,(d+120)/54);p[VALID]|=RANGE_OK;
    }
}
static void measure(void){
    static u16 previous,old_count,slow,range_at;
    u16 dt=now-previous,cnt;
    u8 h,l;
    if(dt>=1000){
        do{h=TH0;l=TL0;}while(h!=TH0);
        cnt=((u16)h<<8)|l;
        put16(HZ,(u16)(((unsigned long)(u16)(cnt-old_count)*1000UL)/dt));
        old_count=cnt;previous=now;p[VALID]|=HZ_OK;
    }
    if((u16)(now-slow)>=1000){
        slow=now;rtc();temperature();
        if(adc(1,LIGHT)&&adc(3,POT)) p[VALID]|=ADC_OK;
        else p[VALID]&=~ADC_OK;
    }
    if((u16)(now-range_at)>=300){range_at=now;distance();}
}



