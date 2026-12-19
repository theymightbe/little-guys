/* SPDX-License-Identifier: GPL-3.0-only
 * 32-sample blocks. Phase, modulation and noise wrap as unsigned words. */
#include "guy_offworld.h"
static int32_t model_bus[32];
static void render_model(Voice *v,int colour)
{
    Instrument *m=&v->ins;const Tone28 *p=m->p;
    int f=m->model,*o=model_bus,env=v->env>>8;
    if(v->left>0){v->left-=32;if(v->left<=0){v->left=0;v->stage=2;}}
    int t=++v->t;
    uint32_t inc=v->inc+(v->inc>>12)*(f==8?0:sway);
    if(f==10)env=world_block(v,o,inc,colour);
    else{
        if(!v->stage){env+=m->at;if(env>=32767){env=32767;v->stage=1;}}
        else if(v->stage==1)env=m->su+(((env-m->su)*m->de)>>15);
        else env=env*m->re>>15;
        v->env=env*256;
        uint32_t ph=v->ph,ph2=v->ph2,mp=v->mp,z=m->z;
        int x=m->x,y=m->y,a=m->a,b=m->b,sw=m->sw;
        m->sw=(sw*(32768-(f==8?1300+m->kit->snap*9:p->rate*5)))>>15;
        if(f==1){
            int16_t *line=delay28[m->slot];
            int mask=m->mask,u=m->u,w=m->w,q=m->q,fill=m->fill;
            for(int i=0;i<32;i++){
                if(!(i&mask)){
                    y=x;
                    if(fill){
                        z=noise(z);
                        x=(SIN[ph2>>22]>>1)+(((int32_t)z>>17)*b>>8)+(((int32_t)ph2>>17)*p->colour>>9);
                        ph2+=m->ds;fill--;
                    }else{
                        int j=(u-m->len)&511,s=line[j];
                        int raw=s+(((line[(j-1)&511]-s)*m->frac)>>8);
                        x=((raw+(((w-raw)*a)>>8))*(32768-p->rate*3)+16384)>>15;w=raw;
                    }
                    line[u]=(int16_t)x;u=(u+1)&511;q=x-y;
                }
                o[i]=mask?y+((q*((i&mask)+1))>>m->shift):x;
            }
            m->u=u;m->w=w;m->q=q;m->fill=fill;
        }else if(f==2){
            int brass=p->type==1,rise=brass?clampi(t*640,0,32767):32767;
            int k=clampi(a+(int)(inc>>20)+((((b*sw)>>15)*rise)>>15)+colour*6,12,190);
            uint32_t second=inc+(inc>>12)*(8+(p->colour>>4));
            int res=80+p->colour;
            for(int i=0;i<32;i++){
                int src=brass?((int32_t)ph>>18)+((int32_t)ph2>>18):p->type==2?((int)(ph>>24)<p->colour+36?15700:-15700)-(p->colour-92)*122:(int32_t)ph>>17;
                int h=clampi(src-y-((x*res)>>8),-32767,32767);
                x=clampi(x+((h*k)>>8),-32767,32767);y=clampi(y+((x*k)>>8),-32767,32767);
                o[i]=y;ph+=inc;ph2+=second;
            }
        }else if(f==3){
            int mix=clampi(128+(SIN[((t*p->rate)>>4)&1023]>>8)+colour*5,0,256);
            int bright=clampi(288-(int)(inc>>20),0,256);
            for(int i=0;i<32;i++){
                int j=ph>>24,s=waves28[a*256+j],h=s+(((waves28[b*256+j]-s)*mix)>>8),sine=SIN[ph>>22];
                o[i]=sine+(((h-sine)*bright)>>8);ph+=inc;
            }
        }else if(f==4){
            int low=inc>>12,q1=low*a<117000000?(sw*(85+(p->colour>>1)))>>8:0,q2=low*b<117000000?(sw*sw)>>16:0;
            for(int i=0;i<32;i++){
                o[i]=(SIN[ph>>22]>>1)+((SIN[ph2>>22]*q1+SIN[mp>>22]*q2)>>16);
                ph+=inc;ph2+=x;mp+=y;
            }
        }else if(f==5||f==9){
            int k=f==9?3:3+p->type,h1=inc<1020000000?(f==9?49:a):0;
            int h2=(inc>>4)*k<125000000?(f==9?sw>>9:(b*(32768-(sw>>1)))>>15):0;
            for(int i=0;i<32;i++){
                o[i]=(SIN[ph>>22]*143+SIN[(ph>>21)&1023]*h1+SIN[(ph*k)>>22]*h2)>>8;
                ph+=inc;
            }
        }else if(f==6){
            int ratio=clampi(a+((b*sw)>>15)+colour*22,256,2048);
            uint32_t sync=(inc>>8)*clampi(ratio,0,1790000000/(int)(inc>>8));
            for(int i=0;i<32;i++){
                int s=(SIN[ph2>>22]>>1)+(SIN[ph>>22]>>2);
                x+=((s-x)*p->colour)>>8;o[i]=x;
                ph+=inc;ph2=ph<inc?0:ph2+sync;
            }
        }else if(f==7){
            int air=b+(sw>>8),k=clampi(24+(inc>>20),27,200);
            int vib=(SIN[((t*p->rate)>>3)&1023]*clampi(t,0,200))>>18;
            uint32_t step=inc+(inc>>12)*vib;
            for(int i=0;i<32;i++){
                z=noise(z);
                x+=((((int32_t)z>>16)-x)*k)>>8;y+=((x-y)*16)>>8;
                o[i]=(SIN[ph>>22]>>1)+((SIN[(ph>>21)&1023]*a+(x-y)*air)>>8);
                ph+=step;
            }
        }else{
            const Kit28 *kit=m->kit;
            int d=m->key,click=sw*kit->snap>>15,skin=d==0||d==6||d==7;
            uint32_t step=inc+(inc>>9)*((sw*y)>>15),met=(inc>>8)*(d==8?319:383);
            int clap=d==4&&t<54?((t-1)%18<9?256:35):200;
            for(int i=0;i<32;i++){
                z=noise(z);
                int nz0=(int32_t)z>>16,h=nz0-x;x+=h*a>>8;
                int sine=SIN[ph>>22];
                if(skin){
                    int r=(int)(ph>>15)-65536,tri=32767-(r<0?-r:r);
                    o[i]=((sine*(192-kit->body)+tri*kit->body)>>8)+(h*click>>10);
                }else if(d==1||d==4){
                    int body=d==1?69+(kit->body>>1):12;
                    o[i]=(((nz0-(x>>1))*clap)>>8)+((sine*body)>>8);
                }else if(d==5)o[i]=(sine>>1)+(SIN[ph2>>22]>>2)+(h*click>>10);
                else{
                    int metal=(int32_t)(ph^ph2^mp)>>17;
                    o[i]=(h*(140-(b>>1))+metal*b)>>8;
                }
                ph+=step;ph2+=met;mp+=(inc>>8)*217;
            }
        }
        v->ph=ph;v->ph2=ph2;v->mp=mp;m->z=z;m->x=x;m->y=y;
    }
    int start=v->amp,g=(((env*v->g)>>15)*(512-(m->role==PAD?duck:0)))>>9,dg=g-start;
    v->amp=g;
    for(int i=0;i<32;i++){
        int s=(o[i]*(start+((dg*i)>>5)))>>15;
        bus[i].l+=s;bus[i].r+=s;bus[i].wet+=s*m->room>>8;bus[i].ech+=s*m->room>>10;
    }
    if((v->stage==2||(v->stage==1&&!m->su))&&env<24){v->on=0;drop_model(v);}
}
