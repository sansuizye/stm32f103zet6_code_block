#include "board.h"
#include <string.h>

static void number(u8 *line,int end,int width,u16 v){
    while(width--){line[end--]='0'+v%10;v/=10;}
}
#define TWO(t,i) ((t[i]-'0')*10+t[i+1]-'0')
void screen(void *arg){
    (void)arg;
    Snapshot s;
    u8 r[RESPONSE]={REPLY};
    u8 *line=r+TEXT,*p=s.raw,*v=s.view;
    r[SET_H]=TWO(__TIME__,0);r[SET_M]=TWO(__TIME__,3);r[SET_S]=TWO(__TIME__,6);
    for(;;){
        xQueueReceive(screens,&s,portMAX_DELAY);
        r[SEQ]=p[SEQ];r[ACTION]=v[ACTION]==OPEN;
        memset(line,' ',64);
        if(s.animation<10){
            memcpy(line,"  SMART ACCESS",14);
            memcpy(line+16," F103 + CT107D",14);
            line[32]='[';line[47]=']';
            memset(line+33,'=',s.animation*14/9);
        }else{
            if(v[ACTION]==READY){
                memcpy(line,"PIN:______  # OK",16);
                memset(line+4,'*',v[COUNT]);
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
                if(line[26]=='0')line[26]=' ';
            }
            if(p[VALID]&RANGE_OK)number(line,36,3,WORD_AT(p,RANGE));
            if(p[VALID]&HZ_OK)number(line,45,5,WORD_AT(p,HZ));
            if(p[VALID]&ADC_OK){number(line,54,3,p[LIGHT]);number(line,62,3,p[POT]);}
        }
        xQueueOverwrite(commands,r);
    }
}
