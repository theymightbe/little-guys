/* SPDX-License-Identifier: GPL-3.0-only
 * Pick remarks for the sections actually sung. Keep the two gap cells free. */
typedef struct {uint8_t n,i[32];} Choices;
static int remark_ok(const Layout *l,int i)
{
    return i>0&&i<l->n-1&&i!=l->solo&&i!=l->solo+1&&!*G.say[i];
}
static Choices eligible(const Layout *l,const char *keys,int from,int to)
{
    Choices a={0};
    for(int i=from;i<to;i++)if(remark_ok(l,i)&&has_letter(keys,l->k[i]))a.i[a.n++]=i;
    return a;
}
static int one_cell(const Choices *a){return a->n?a->i[rnd(a->n)]:-1;}
static int category(const Choices *a,int n)
{
    Choices z={0};
    for(int i=0;i<n;i++)if(a[i].n)z.i[z.n++]=i;
    return one_cell(&z);
}
static void style_remarks(const Song *s,const Layout *l)
{
    const char **o=G.say;
    uint8_t beats[32]={0};Guy who;
    int guest=guest_of(s,&who),m=l->mark,n=l->n;
    const Style *y=styles+s->style-9;
    for(int j=0;j<s->n;j++){
        uint32_t e=s->ev[j];int v=EV_VOICE(e);
        if(v==KICK||v==SNARE||v==SHAKE)beats[EV_TICK(e)>>5]=1;
    }
    if(FACT.beat)for(int j=0;j<n;j++)beats[j]=FACT.kinds[j]!='N';
    Choices a=eligible(l,"12AB",1,m);
    int i=one_cell(&a);
    if(i>=0)o[i]=TRUE_OF(YOURS,yours_when,&C.st[l->k[i]=='2'||l->k[i]=='B']);
    const char *why=rnd(2)?TRUE_OF(LIKEWHY,likewhy_when,&C.st[FACT.th]):"";
    a=eligible(l,"TUx",1,m);
    const char *line=FACT.score<25&&rnd(2)?PICK(MEAGER):*why?why:PICK(LOVED);
    if(a.n)o[a.i[0]]=line;
    Choices opts[4]={{.n=0}};
    for(i=1;i<m;i++)if(remark_ok(l,i)){
        const Texture *x=y->tex+l->x[i];int k=l->k[i];
        if(has_letter("abcr",k)&&FACT.way[i]>=0)opts[0].i[opts[0].n++]=i;
        if(k=='y')opts[1].i[opts[1].n++]=i;
        if(has_letter("TH12AB",k)&&(x->part[0]||x->part[2]))opts[2].i[opts[2].n++]=i;
    }
    int kind=category(opts,3);
    if(kind>=0){
        i=one_cell(opts+kind);
        if(kind==0)o[i]=PICK_IN(ANSWER,FACT.way[i]);
        else if(kind==1)o[i]=FACT.game==5?PLAYED[1]:FACT.game?PICK(PLAYED):PICK_IN(ECHOED,FACT.copy==5?2:FACT.copy>2?1:0);
        else o[i]=FACT.beat&&beats[i]?PICK(YOURBEAT):BANDS[s->style];
    }
    if(!guest){
        opts[0].n=0;
        for(i=2;i<n-1;i++)if(remark_ok(l,i)&&l->k[i]=='o'&&!beats[i])opts[0].i[opts[0].n++]=i;
        opts[1]=eligible(l,"tu",1,n-1);opts[2]=eligible(l,"w",1,n-1);
        if(FACT.lift&&remark_ok(l,FACT.lift+1))opts[3].i[opts[3].n++]=FACT.lift+1;
        kind=category(opts,4);
        if(kind>=0){
            i=one_cell(opts+kind);
            o[i]=kind==0?PICK(SOFT):kind==1?PICK(TURNS):kind==2?(rnd(2)?PICK(DOUBLE):PICK(GRAND)):PICK(HIGHER);
        }
    }
}
