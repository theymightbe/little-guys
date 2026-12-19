/* SPDX-License-Identifier: GPL-3.0-only */
#include "guy_keys29.h"
static Voice *string_owner[4];
static void drop_model(Voice *v)
{
    Instrument *m=&v->ins;
    if(m->model==1&&string_owner[m->slot]==v)string_owner[m->slot]=0;
    m->model=0;
}
static int start_model(Voice *v,int role,int patch,int key,int vel,int frames)
{
    const Tone28 *p=0;const Kit28 *kit=0;
    const int live=role==0 && patch>=64 && patch<64+168;
    if(live)p=tones28+key29[patch-64];
    else if(!band28||role<1||role>4)return 0;
    else if(role==4){
        if(fast_waltz)return 0;
        kit=kits28+band28->kit;
        if(key==2)for(int i=0;i<NVOICE;i++){
            Voice *h=V+i;
            if(h->on&&h->ins.model==8&&h->ins.key==3&&h->ins.kit==kit){h->stage=2;h->ins.re=26000;}
        }
        if(!key)duck=256;
    }else{
        for(int i=0;i<6;i++)if(band28->map[i][0]==patch){p=tones28+band28->map[i][1];break;}
        if(!p)return 0;
    }
    int gain=live?200:band28->volume[role-1];
    if(!live&&fast_waltz)gain=gain*3>>3;
    if(!live&&slow_choir&&role==PAD)gain=188;
    Instrument *m=&v->ins;
    *m=(Instrument){.model=kit?8:p->f,.role=role,.key=key,.sw=32767};
    m->z=(kit?kit->seed:p->seed)^((uint32_t)(key+1)*0x4af0861u);
    v->on=1;v->stage=0;v->id=-1;v->p=patch;v->note=key;
    v->wait=v->env=v->amp=v->ph=v->mp=v->ph2=v->t=0;v->left=frames;
    if(kit){
        m->kit=kit;m->room=kit->room;m->de=kit->parts[key][1];m->re=32150;m->at=32767;
        v->g=((kit->parts[key][2]*vel)>>6)*gain>>8;v->inc=INC[kit->parts[key][0]];
        m->a=kit->bright;m->b=kit->metal;m->y=!key?480+kit->snap*3:key==6||key==7?115:50;
        return 1;
    }
    m->p=p;m->room=p->room;m->at=p->at;m->su=p->su*128;m->re=p->re;m->de=p->de;m->a=p->a;m->b=p->b;
    v->inc=INC[key];v->g=((p->gain*vel)>>6)*gain>>8;
    if(p->f==10){
        const World *w=worlds+p->world;
        m->freq2=INC[clampi(key+w->interval,0,127)];v->ph=m->z;v->ph2=m->z*0x45d9f3bu;
        m->depth=w->depth*(256-((w->bright*(64-vel))>>6))>>8;
        v->g=((p->gain*(141+115*vel/63))>>8)*gain>>8;
    }else if(p->f==1){
        int slot=0;
        while(slot<4&&string_owner[slot]&&string_owner[slot]->on)slot++;
        if(slot==4||key<18||key>103){m->model=9;return 1;}
        string_owner[slot]=v;m->slot=slot;
        uint32_t step=v->inc;
        while(step<8454660&&m->shift<4){step*=2;m->shift++;}
        int period=1073741824u/(step>>10)-p->a;
        m->len=period>>8;m->frac=period&255;m->mask=(1<<m->shift)-1;
        m->fill=m->len+1;m->ds=(1073741824u/m->len)<<2;
    }else if(p->f==4){m->x=(v->inc>>8)*p->a;m->y=(v->inc>>8)*p->b;}
    return 1;
}
