/* SPDX-License-Identifier: GPL-3.0-only */
#include "guy_styles.h"
static const Layout *layout_of(const Song *s)
{
    if(s->style<9 || s->style>=NBAND || !s->form || s->form>12 || s->duel) return 0;
    return &layouts[layout_ids[(s->style-9)*12+s->form-1]];
}
static int has_letter(const char *keys, char k)
{
    while(*keys) if(*keys++==k) return 1;
    return 0;
}
static int find_cell(const Layout *l,const char *keys,int start,int last)
{
    for(int j=0;j<l->n;j++){
        int i=last?l->n-1-j:j;
        if(i>=start && has_letter(keys,l->k[i])) return i;
    }
    return -1;
}
static int style_tick(const Song *s,int tick,int base,int over,const Layout *l)
{
    const Style *y=styles+s->style-9;
    int b=base,from=s->style==25?0:l->mark*32,span=s->bars*16-from;
    if(y->acc && tick>from && span>0) b-=base*y->acc*clampi(tick-from,0,span)/(span*256);
    if(over>0 && y->rit) b+=b*over*y->rit>>8;
    if(y->feel==1)return b*((tick&3)<2?4:2)/3;
    if(y->feel==2){int q=tick&7;return b*((q==0||q==3||q>5)?4:2)/3;}
    return b+((b*(tick&1?-s->swing:s->swing))>>8);
}
static int style_patch(const Song *s,int v,int cell,const Layout *l)
{
    const Style *y=styles+s->style-9;
    const Texture *x=y->tex+l->x[cell&31];
    const int8_t *p=y->pat[(s->form-1)>>2];
    if(v==PAD)return s->inst==2?ORGAN:x->ip?x->ip:p[0];
    if(v==BASS)return x->ia?x->ia:p[1];
    return s->inst==3?STEEL:x->ib?x->ib:p[2];
}
