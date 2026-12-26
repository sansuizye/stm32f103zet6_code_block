#pragma once
#include "control.h"

typedef struct {
    u8 raw[SIZE], view[5];
    u8 online, animation;
} Snapshot;

typedef struct {
    Lock lock;
    Snapshot snap;
    ms_t last_rx;
} Session;

static inline void disconnect(Session *s){
    clear_pin(&s->lock);
    if(s->lock.mode==OPEN)s->lock.mode=READY;
    s->snap.online=0;
    memset(s->snap.raw,0,SIZE);
}

/* Only Access owns this state. now is elapsed time since scheduler start. */
static inline void step(Session *s,ms_t now,const u8 *frame,const char *pin){
    Snapshot *v=&s->snap;
    u8 key=frame?frame[KEY]:0;
    if(now-s->last_rx>=300)disconnect(s);
    if(frame){
        if(!(frame[VALID]&128) || (v->online && frame[SEQ]!=(u8)(v->raw[SEQ]+1))){
            disconnect(s);
        }else v->online=1;
        memcpy(v->raw,frame,SIZE);
        s->last_rx=now;
    }
    v->animation=now>=1200?10:(u8)(now/120);
    if(!v->online || v->animation<10 || s->lock.mode!=READY)key=0;
    process(&s->lock,key,now,pin,v->view);
}

static inline void reply(const Snapshot *v,u8 *r){
    r[SYNC]=REPLY;
    r[SEQ]=v->raw[SEQ];
    r[ACTION]=v->online && v->view[ACTION]==OPEN;
    r[END]=checksum(r,END);
}
