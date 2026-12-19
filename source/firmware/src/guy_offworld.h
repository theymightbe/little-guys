/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 swtdr34mz (OFFWORLD). Fixed point Vavepets adaptation of
 * its dsp/engine.c. See licenses/OFFWORLD-LICENSE.txt.
 * This Source Code Form is subject to the terms of the Mozilla Public
 * License, v. 2.0. If a copy of the MPL was not distributed with this
 * file, You can obtain one at https://mozilla.org/MPL/2.0/. */
static inline int edge_saw(uint32_t ph,uint32_t inc,int inv)
{
    int s=(int)(ph>>17)-16384;
    if(ph<inc){int a=4096-(int)(((ph>>12)*inv)>>14);s+=a*a>>10;}
    else if(~ph<inc){int a=4096-(int)(((~ph>>12)*inv)>>14);s-=a*a>>10;}
    return s;
}
static int world_block(Voice *v,int32_t *o,uint32_t step,int colour)
{
    static const int powers[17]={4096,4277,4467,4664,4871,5087,5312,5547,5793,6049,6317,6597,6889,7194,7512,7845,8192};
    Instrument *m=&v->ins;const World *p=worlds+m->p->world;
    if(v->stage==2)v->env-=(v->env>>8)*p->ar>>7;
    else if(!v->stage){
        v->env+=(((10905190-v->env)>>8)*p->aa)>>7;
        if(v->env>=8388607){v->env=8388607;v->stage=1;}
    }else v->env+=(((7549747-v->env)>>8)*20)>>7;
    if(v->stage==2)m->ef-=(m->ef>>8)*p->fr>>7;
    else if(!m->sf){
        m->ef+=(((10905190-m->ef)>>8)*p->fa)>>7;
        if(m->ef>=8388607){m->ef=8388607;m->sf=1;}
    }else m->ef+=((p->fs-(m->ef>>8))*p->fd)>>7;
    uint32_t z=m->z=noise(m->z);
    if(z<6442451||v->t==1)m->target=((int32_t)(z*0x45d9f3bu)>>16)*p->wander;
    m->drift+=((m->target-m->drift)*98)>>15;
    int vib=v->t>600?(SIN[(v->t*4)&1023]*clampi(v->t-600,0,1000))>>21:0;
    int drift=(m->drift>>11)+vib,d=p->det*8;
    uint32_t i1=step+(((int32_t)(step>>12)*(drift-d)*19)>>7);
    uint32_t i2=m->freq2+(((int32_t)(m->freq2>>12)*(drift+d)*19)>>7);
    if(i2>1932735283u)i2=1932735283u;
    int inv1=67108864/(i1>>12),inv2=67108864/(i2>>12);
    int octave=(m->key-60)*256/24+(((m->ef>>8)*m->depth)>>15)+colour*24;
    int part=octave&255,j=part>>4;
    int ratio=powers[j]+(((powers[j+1]-powers[j])*(part&15))>>4);
    int hz=clampi((p->cut*ratio)>>clampi(12-(octave>>8),0,30),30,15000);
    int a=hz*131072/44100,k=a>>8,r=a&255;
    int sn=SIN[k]+(((SIN[k+1]-SIN[k])*r)>>8),cs=SIN[k+256]+(((SIN[k+257]-SIN[k+256])*r)>>8);
    int g=sn*8192/cs;
    int a1=67108864/(8192+((g*(g+11551))>>13)),a2=(g*a1)>>13,a3=(g*a2)>>13;
    int b1=67108864/(8192+((g*(g+p->res))>>13)),b2=(g*b1)>>13,b3=(g*b2)>>13;
    int co[6]={a1,a2,a3,b1,b2,b3},delta[6];int16_t *c=m->c;
    for(int i=0;i<6;i++){if(v->t==1)c[i]=co[i];delta[i]=co[i]-c[i];}
    uint32_t ph=v->ph,q=v->ph2,sub=v->mp;
    int x=m->x,y=m->y,u=m->u,w=m->w;
    for(int i=0;i<32;i++){
        int h=i+1,second=edge_saw(q,i2,inv2);
        if(p->pw)second=(second-edge_saw(q+2362232013u,i2,inv2))>>1;
        int input=(edge_saw(ph,i1,inv1)+((second*p->level)>>8)+((SIN[sub>>22]*p->sub)>>9))>>1;
        ph+=i1;q+=i2;sub+=i1>>1;
        int ca=c[0]+((delta[0]*h)>>5),cb=c[1]+((delta[1]*h)>>5),cc=c[2]+((delta[2]*h)>>5);
        int cd=c[3]+((delta[3]*h)>>5),ce=c[4]+((delta[4]*h)>>5),cf=c[5]+((delta[5]*h)>>5);
        int diff=input-y,mid=(ca*x+cb*diff+4096)>>13,low=y+((cb*x+cc*diff+4096)>>13);
        x=clampi(mid*2-x,-32767,32767);y=clampi(low*2-y,-32767,32767);
        int diff2=low-w,mid2=(cd*u+ce*diff2+4096)>>13,out=w+((ce*u+cf*diff2+4096)>>13);
        u=clampi(mid2*2-u,-32767,32767);w=clampi(out*2-w,-32767,32767);
        o[i]=clampi(out*2,-32767,32767);
    }
    v->ph=ph;v->ph2=q;v->mp=sub;m->x=x;m->y=y;m->u=u;m->w=w;
    for(int i=0;i<6;i++)c[i]=co[i];
    return v->env>>8;
}
