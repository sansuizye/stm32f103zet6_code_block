#pragma once
#include "control.h"

enum Page { HOME, DOOR, CLOCK_PAGE, THERMAL, SONAR, OSC, LDR, KNOB, LINK_PAGE, MENU };
typedef struct {int low,high; u8 seen;} Limits;
typedef struct {
    u8 raw[SIZE],view[5],online,animation;
    u8 page,bank,english,history;
    u16 opens,errors,blocks,interruptions;
    unsigned uptime,frames;
    Limits limits[5]; /* THERMAL through KNOB, valid measurements only */
} Snapshot;

typedef struct {
    Lock lock;
    Snapshot snap;
    ms_t last_rx,last_key;
} Session;

static inline void increment(u16 *v){
    if(*v<9999)(*v)++;
}
static inline void observe(Limits *l,int x){
    if(!l->seen || x<l->low)l->low=x;
    if(!l->seen || x>l->high)l->high=x;
    l->seen=1;
}
static inline void record(Snapshot *v,const u8 *f){
    if(v->frames<99999999u)v->frames++;
    if(f[VALID]&TEMP_OK)observe(&v->limits[0],(short)WORD_AT(f,TEMP));
    if(f[VALID]&RANGE_OK)observe(&v->limits[1],WORD_AT(f,RANGE));
    if(f[VALID]&HZ_OK)observe(&v->limits[2],WORD_AT(f,HZ));
    if(f[VALID]&ADC_OK){
        observe(&v->limits[3],f[LIGHT]);
        observe(&v->limits[4],f[POT]);
    }
}
static inline void disconnect(Session *s){
    if(s->snap.online)increment(&s->snap.interruptions);
    clear_pin(&s->lock);
    if(s->lock.mode==OPEN)s->lock.mode=READY;
    s->snap.online=0;
    s->snap.page=HOME;
    memset(s->snap.raw,0,SIZE);
}

/* Menu events are consumed here; no navigation key can become a PIN digit. */
static inline u8 route(Session *s,ms_t now,u8 key){
    Snapshot *v=&s->snap;
    if(v->page!=HOME && now-s->last_key>=60000){
        v->page=HOME;
        return 0;
    }
    if(!key)return 0;
    s->last_key=now;
    if(v->page==HOME){
        if(key!='*' || s->lock.n)return key;
        v->page=MENU;v->bank=0;
    }else if(key=='0'){
        v->page=HOME;
    }else if(key>='1' && key<='8'){
        v->page=key-'0';v->history=0;
    }else if(v->page==MENU){
        if(key=='#')v->bank^=1;
        if(key=='9')v->english^=1;
        if(key=='*')v->page=HOME;
    }else if(key=='*'){
        v->bank=v->page>4;
        v->page=MENU;
    }else if(key=='#'){
        v->page=v->page==LINK_PAGE?DOOR:v->page+1;
        v->history=0;
    }else if(key=='9' && v->page>=THERMAL && v->page<=KNOB){
        v->history^=1;
    }
    return 0;
}

static inline void step(Session *s,ms_t now,const u8 *frame,const char *pin){
    Snapshot *v=&s->snap;
    u8 key=frame?frame[KEY]:0;
    if(now-s->last_rx>=300)disconnect(s);
    if(frame){
        if(!(frame[VALID]&128) || (v->online && frame[SEQ]!=(u8)(v->raw[SEQ]+1))){
            disconnect(s);
        }else v->online=1;
        memcpy(v->raw,frame,SIZE);
        record(v,frame);
        s->last_rx=now;
    }
    v->uptime=(unsigned)(now/1000);
    v->animation=now>=1200?10:(u8)(now/120);
    if(!v->online || v->animation<10 || s->lock.mode!=READY)key=0;
    else key=route(s,now,key);
    u8 old=s->lock.mode;
    process(&s->lock,key,now,pin,v->view);
    if(old!=s->lock.mode){
        if(s->lock.mode==OPEN)increment(&v->opens);
        if(s->lock.mode==WRONG || s->lock.mode==BLOCK)increment(&v->errors);
        if(s->lock.mode==BLOCK)increment(&v->blocks);
    }
}
static inline void reply(const Snapshot *v,u8 *r){
    r[SYNC]=REPLY;r[SEQ]=v->raw[SEQ];
    r[ACTION]=v->online && v->page==HOME && v->view[ACTION]==OPEN;
    r[END]=checksum(r,END);
}
