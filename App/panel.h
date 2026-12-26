#pragma once
#include "session.h"

void lcd_init(void);
void lcd_render(const u8 line[64]);

static void number(u8 *line,int end,int width,u16 v){
    while(width--){line[end--]='0'+v%10;v/=10;}
}

#include "pages.h"
static void format_panel(const Snapshot *s,u8 line[64]){
    const u8 *p=s->raw,*v=s->view;
    memset(line,' ',64);
    if(s->animation<10){
        memcpy(line,"  SMART ACCESS",14);
        memcpy(line+16," F103 + CT107D",14);
        line[32]='[';line[47]=']';
        memset(line+33,'=',s->animation*14/9);
        return;
    }
    if(!s->online){
        memcpy(line,"OFFLINE   LOCKED",16);
        memcpy(line+16,"Check CT107D",12);
        memcpy(line+32,"UART 38400 8N1",14);
        return;
    }
    if(v[ACTION]==READY && s->page!=HOME){
        if(s->page==MENU)menu(s,line);
        else detail(s,line);
        return;
    }
    if(v[ACTION]==READY){
        memcpy(line,"PIN:______  # OK",16);
        memset(line+4,'*',v[COUNT]);
        if(!v[COUNT])put(line,11,UI_hint(s->english));
    }else if(v[ACTION]==WRONG)memcpy(line,"WRONG PIN",9);
    else{
        memcpy(line,v[ACTION]==OPEN?"UNLOCKED     00s":"LOCKOUT      00s",16);
        number(line,14,2,v[LEFT]);
    }
    memcpy(line+16,"--:--:--  ---.-C" "D:---cm  -----Hz" "LDR:---  POT:---",48);
    if(p[VALID]&RTC_OK){
        number(line,17,2,p[HOUR]);number(line,20,2,p[MINUTE]);number(line,23,2,p[SEC]);
    }
    if(p[VALID]&TEMP_OK){
        int temp=(short)WORD_AT(p,TEMP);
        if(temp<0){line[25]='-';temp=-temp;}
        number(line,28,3,temp/10);number(line,30,1,temp%10);
        if(line[26]=='0'){line[26]=line[25];line[25]=' ';}
    }
    if(p[VALID]&RANGE_OK)number(line,36,3,WORD_AT(p,RANGE));
    if(p[VALID]&HZ_OK)number(line,45,5,WORD_AT(p,HZ));
    if(p[VALID]&ADC_OK){number(line,54,3,p[LIGHT]);number(line,63,3,p[POT]);}
}
