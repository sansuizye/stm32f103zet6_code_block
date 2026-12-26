#pragma once
#include "labels.h"

/* Coordinates in ST7920 half-width bytes. Keep each write inside one row. */
static void put(u8 *row,int col,const char *text){
    while(*text && col<16)row[col++]=(u8)*text++;
}
static void value(u8 *row,int end,int x){
    unsigned v=x<0?(unsigned)-x:(unsigned)x;
    do{row[end--]='0'+v%10;v/=10;}while(v);
    if(x<0)row[end]='-';
}
static void tenths(u8 *row,int end,int x){
    int a=x<0?-x:x;
    row[end]='0'+a%10;
    row[end-1]='.';
    value(row,end-2,a/10);
    if(x<0)row[end-(a>=1000?5:a>=100?4:3)]='-';
}
static void bar(u8 *row,int percent){
    row[0]='[';row[11]=']';
    for(int i=0;i<10;i++)row[i+1]=i<(percent+5)/10?'=':'.';
    value(row,14,percent);row[15]='%';
}
static void menu(const Snapshot *s,u8 *line){
    u8 en=s->english;
    put(line,0,s->bank?UI_menu2(en):UI_menu1(en));
    put(line+16,0,s->bank?UI_c(en):UI_a(en));
    put(line+32,0,s->bank?UI_d(en):UI_b(en));
    put(line+48,0,UI_exit(en));
}
static void detail(const Snapshot *s,u8 line[64]){
    const u8 *p=s->raw;
    u8 *a=line+16,*b=line+32,*nav=line+48;
    u8 en=s->english;
    put(nav,0,UI_nav(en));
    switch(s->page){
    case DOOR:
        put(line,0,UI_door(en));
        put(a,0,UI_pass(en));value(a,7,s->opens);
        put(a,8,UI_fail(en));value(a,15,s->errors);
        put(b,0,UI_block(en));
        value(b,15,s->blocks);
        return;
    case CLOCK_PAGE:{
        unsigned t=s->uptime;
        put(line,0,UI_clock(en));put(a,0,UI_time(en));
        put(a,8,"--:--:--");
        if(p[VALID]&RTC_OK){
            number(a,9,2,p[HOUR]);number(a,12,2,p[MINUTE]);number(a,15,2,p[SEC]);
        }
        put(b,0,UI_up(en));
        value(b,7,(int)((t/3600)%10000));b[8]='h';
        number(b,10,2,(t/60)%60);b[11]='m';
        number(b,13,2,t%60);b[14]='s';
        return;
    }
    case LINK_PAGE:
        put(line,0,UI_uart(en));put(a,0,UI_rx(en));value(a,15,(int)s->frames);
        put(b,0,UI_seq(en));value(b,6,p[SEQ]);
        put(b,8,UI_lost(en));value(b,15,s->interruptions);
        return;
    case THERMAL:put(line,0,UI_temp(en));break;
    case SONAR:put(line,0,UI_range(en));break;
    case OSC:put(line,0,UI_freq(en));break;
    case LDR:put(line,0,UI_light(en));break;
    case KNOB:put(line,0,UI_pot(en));break;
    default:return;
    }
    static const u8 valid[]={TEMP_OK,RANGE_OK,HZ_OK,ADC_OK,ADC_OK};
    int idx=s->page-THERMAL;
    const Limits *l=&s->limits[idx];
    put(nav,0,s->history?UI_live(en):UI_extra(en));
    if(s->history){
        if(!l->seen){put(a,0,UI_invalid(en));return;}
        put(a,0,UI_low(en));put(b,0,UI_high(en));
        const char *unit=s->page==THERMAL?"C":s->page==SONAR?"cm":s->page==OSC?"Hz":"ADC";
        put(a,13,unit);put(b,13,unit);
        if(s->page==THERMAL){tenths(a,11,l->low);tenths(b,11,l->high);}
        else{value(a,11,l->low);value(b,11,l->high);}
        return;
    }
    if(!(p[VALID]&valid[idx])){
        put(a,0,s->page==SONAR?UI_echo(en):UI_invalid(en));
        return;
    }
    if(s->page==THERMAL){
        int t=(short)WORD_AT(p,TEMP);
        put(a,0,UI_current(en));tenths(a,12,t);a[14]='C';
        put(b,0,UI_fahr(en));tenths(b,12,320+(9*t+(t<0?-2:2))/5);b[14]='F';
    }else if(s->page==SONAR){
        int d=WORD_AT(p,RANGE);
        put(a,0,UI_current(en));value(a,11,d);put(a,13,"cm");
        bar(b,d>=400?100:(d+2)/4);
    }else if(s->page==OSC){
        int hz=WORD_AT(p,HZ);
        put(a,0,UI_current(en));value(a,11,hz);put(a,13,"Hz");
        if(hz){put(b,0,UI_period(en));value(b,12,(1000000+hz/2)/hz);put(b,14,"us");}
        else put(b,0,UI_zero(en));
    }else{
        int raw=p[s->page==LDR?LIGHT:POT];
        int mv=(raw*5000+127)/255;
        put(a,0,"ADC");value(a,6,raw);put(a,8,"~");
        a[10]='0'+mv/1000;a[11]='.';number(a,14,3,mv%1000);a[15]='V';
        bar(b,(raw*100+127)/255);
    }
}
