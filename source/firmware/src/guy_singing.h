/* SPDX-License-Identifier: GPL-3.0-only
 * Live variations from the two engines below. MIKU-FM1 by Michael A. Perry
 * (f320f42), The Verbalizer by Chip Gracey, Parallax and Dan Ray (f4c422f).
 * Full notices: licenses/MIKU-LICENSE.txt and VERBALIZER-LICENSE.txt. */
#include "guy_vowels.h"
typedef struct {
    int32_t engine,shape,lp,prev,air,dc,frac,last,out,notch,odd,co[18],x[6],y[6];
    uint32_t noise,ph,pn;
} Throat;
static Throat throat;
static void sing28(const Singer *s,int th,int n,uint32_t step,int g0,int dg)
{
    Throat *v=&throat;
    int e=s->engine,tract=e==3||e==4,first=e!=v->engine,amp=SW.a[0],hiss=SW.hiss;
    int32_t *c=v->co,*x=v->x,*y=v->y;
    if(first){*v=(Throat){.engine=e,.noise=103377};}
    if(tract){
        for(int j=0;j<4;j++){
            int k=(j<3?SW.f[j]:3680)*1024/20000;
            c[2*j]=SIN[(k+256)&1023]*16122>>15;c[2*j+1]=SIN[k&1023]*16122>>15;
        }
        step=((step>>8)*441u/200u)<<8;
    }else{
        static const uint8_t shapes[17]={1,9,7,2,0,4,12,16,11,8,6,7,7,8,8,2,1};
        if(n<17)v->shape=shapes[n];
        int base=(clampi((th-115)>>6,0,4)*42+v->shape)*18;
        for(int k=0;k<18;k++){
            int d=fv_vow[base+k]*16-c[k];c[k]+=first?d:d>>5;
        }
    }
    int blend=e==2?256:e==5?clampi(256-SW.t,0,256):0;
    for(int i=0;i<32;i++){
        uint32_t z=v->noise;
        int a;
        if(tract){
            v->frac+=200;
            if(v->frac>=441){
                v->frac-=441;v->last=v->out;
                for(int j=0;j<3;j++){
                    uint32_t q=z&0x80061000u;q^=q>>16;q^=q>>8;q^=q>>4;
                    z=z<<1|((0x6996u>>(q&15))&1);
                }
                v->ph+=step;if(v->ph<step)v->odd^=1;
                int u=((tract_pulse[v->ph>>22]+14600)*amp>>15)+(((int32_t)z>>23)*amp>>14),w=0;
                if(v->odd)u=u*(256-s->fry)>>8;
                for(int j=0;j<4;j++){
                    int r=clampi(u+x[j],-55000,55000),b=clampi(w+y[j],-55000,55000);
                    u=x[j]=(r*c[2*j]-b*c[2*j+1])>>14;
                    w=y[j]=(r*c[2*j]+b*c[2*j+1])>>14;
                }
                int raw=u+v->notch;v->notch=n>=10&&n<=12?-(u>>1):0;
                v->pn+=((int32_t)z>>3)+((int32_t)z>>4)+(uint32_t)SW.hf*214748u;
                v->dc+=raw-(v->dc>>6);
                v->out=raw-(v->dc>>6)+(e==4?0:SIN[v->pn>>22]*hiss>>9);
            }
            a=v->last+(v->out-v->last)*v->frac/441;
            if(e==4){
                if(!(i&3)){nz=noise(nz);SW.hold=(int32_t)nz>>17;}
                a+=((SIN[SW.pn>>22]*SW.hold>>15)*hiss)>>8;SW.pn+=(uint32_t)SW.hf*HZ;
            }
            a=a*149>>8;
        }else{
            v->ph+=step;int q=v->ph>>24,r=v->ph>>16&255;
            int p=fv_glot[q]+((fv_glot[q+1]-fv_glot[q])*r>>8);
            int soft=fv_glot2[q]+((fv_glot2[q+1]-fv_glot2[q])*r>>8);
            int src=(p+((soft-p)*blend>>8))>>2;
            z=noise(z);
            int air=((int32_t)z>>16)*(p<0?-p:p)>>15;
            v->lp+=((src+((src-v->prev)*(blend?12:23)>>6)-v->lp)*(blend?21600:25800))>>15;
            v->prev=src;int u=v->lp+((air-v->air)*9>>9);v->air=air;
            int sum=0;
            for(int j=0,k=0;j<6;j++,k+=3){
                int r=((c[k]>>4)*u+(c[k+1]>>4)*x[j]+(c[k+2]>>4)*y[j])>>14;
                y[j]=x[j];x[j]=clampi(r,-32767,32767);sum+=x[j];
            }
            a=(((sum*amp)>>7)+(((int32_t)z>>16)*hiss>>10))*(e==2?197:132)>>8;
        }
        v->noise=z;
        int sample=clampi(a,-32767,32767)*(g0+((dg*i)>>5))>>15;
        bus[i].l+=sample;bus[i].r+=sample;bus[i].wet+=sample>>3;bus[i].ech+=sample>>2;
    }
}
