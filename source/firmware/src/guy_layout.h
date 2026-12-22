/* SPDX-License-Identifier: GPL-3.0-only */
static const Layout *layout_of(const Song *s)
{
    if(s->style<9 || s->style>=NBAND || !s->form || s->duel) return 0;
    if(s->form>12)return s->cut.n?&s->cut:0;
    return &layouts[layout_ids[(s->style-9)*12+s->form-1]];
}
static int has_letter(const char *keys, char k)
{
    while(*keys) if(*keys++==k) return 1;
    return 0;
}
/* A slow song has parts taken out, so none lasts over three minutes. form: 16 * how many cells went, on top of 1 to 12.
 * What goes first: the band alone, then extras and repeats, second phrases, then his answers. What stays: the beginning, a phrase
 * of yours, a theme, your gap and his reply, the last chorus, the end. The short layout lives in its song: the interrupt reads it. */
#define LONGEST 170
static void set_form(Song *s,int form)
{
    s->form=form;s->cut.n=0;
    int base=form&15,cut=form>>4;
    if(s->style<9||s->style>=NBAND||!cut||!base||base>12)return;
    static const char *const CUTS[16]={"k-","nSxr","wo","jy","u","t","3CB","A","bc","2","HU","a","s","TH","vq","h"};
    static const struct{char k[7];uint8_t late,back;}KEEP[3]={{"12AB3C",0,0},{"TUH",0,0},{"TH",1,1}};
    const Layout *l=&layouts[layout_ids[(s->style-9)*12+base-1]];
    uint32_t stay=1u|1u<<(l->n-1),gone=0;
    for(int j=0;j<3;j++){
        int at=-1,any=0;
        for(int i=0;i<l->n;i++)if((i>=l->mark)==KEEP[j].late&&has_letter(KEEP[j].k,l->k[i])){
            any|=stay>>i&1;if(at<0||KEEP[j].back)at=i;
        }
        if(at>=0&&!any)stay|=1u<<at;
    }
    for(int i=0;i<l->n;i++)if(has_letter("ge",l->k[i]))stay|=1u<<i;
    for(int j=0;j<16;j++)for(int i=l->n-1;i>0&&cut;i--)
        if(!((stay|gone)>>i&1)&&has_letter(CUTS[j],l->k[i])){gone|=1u<<i;cut--;}
    Layout *o=&s->cut;
    int n=0;
    o->mark=o->solo=0;o->fin=l->fin;
    for(int i=0;i<32;i++){o->k[i]=0;o->x[i]=0;}
    for(int i=0;i<l->n;i++)if(!(gone>>i&1)){
        if(i>=l->mark&&!o->mark)o->mark=n;
        if(l->k[i]=='g'&&!o->solo)o->solo=n;
        o->k[n]=l->k[i];o->x[n++]=l->x[i];
    }
    o->n=n;
}
/* the old kinds, 0 to 8: 21 cells when slow, and these go, in this order. -> how many are left, and which */
static int plain_cells(int cut,uint8_t *left)
{
    static const uint8_t GONE[11]={13,12,10,5,6,2,16,3,11,8,19};
    int n=0;
    for(int i=0;i<21;i++){
        int k=0;
        while(k<11&&k<cut&&GONE[k]!=i)k++;
        if(k==11||k==cut)left[n++]=i;
    }
    return n;
}
static int cell_at(const uint8_t *left,int n,int c)       /* where a cell went, -1 = out. n 0: nothing was taken out */
{
    if(!n)return c;
    for(int i=0;i<n;i++)if(left[i]==c)return i;
    return -1;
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
    if(y->acc && !s->loop && tick>from && span>0) b-=base*y->acc*clampi(tick-from,0,span)/(span*256);
    if(over>0 && y->rit) b+=b*over*y->rit>>8;
    if(s->loop==2 && y->feel==2)return b;
    if(s->loop==2 && y->feel==1)return b*((tick&3)<2?7:5)/6; /* a light shuffle: half way to three on a beat */
    if(y->feel==1)return b*((tick&3)<2?4:2)/3;
    if(y->feel==2){int q=tick&7;return b*((q==0||q==3||q>5)?4:2)/3;}
    return b+((b*(tick&1?-s->swing:s->swing))>>8);
}
static int style_patch(const Song *s,int v,int cell,const Layout *l)
{
    const Style *y=styles+s->style-9;
    const Texture *x=y->tex+l->x[cell&31];
    const int8_t *p=y->pat[((s->form&15)-1)>>2];
    if(v==PAD)return s->inst==2?ORGAN:x->ip?x->ip:p[0];
    if(v==BASS)return x->ia?x->ia:p[1];
    return s->inst==3?STEEL:x->ib?x->ib:p[2];
}
