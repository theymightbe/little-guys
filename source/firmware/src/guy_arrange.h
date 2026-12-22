/* SPDX-License-Identifier: GPL-3.0-only
 * Arrangement engine, translated from song-lab/compose.js. Only the current
 * melody and harmony are writable. All layouts and patterns live in flash. */
static uint8_t recent_styles[3];
static int pick_style(Song *g,const Extra *x,int lively)
{
    uint8_t prizes[48],weights[NBAND];
    int n=owned(3,x->wins,prizes);
    g->inst=x->fresh[0]==3?x->fresh[1]:n&&rnd(3)?prizes[rnd(n)]:0;
    if(x->fresh[0]==2)return x->fresh[1];
    n=owned(2,x->wins,prizes);
    if(n && (int)rnd(100)<12+n*6)return prizes[rnd(n)];
    int play=g->beat,total=0;
    for(int i=9;i<NBAND;i++){
        const int16_t *p=styles[i-9].pick;
        int w=p[0]+(play>=p[1]&&play<=p[2]?6:-mini(9,mini(absi(play-p[1]),absi(play-p[2]))/12));
        if(p[3]>=0)w+=p[3]==C.mode?4:-5;
        if(p[4]>=0)w+=p[4]==!!x->groove?3:-3;
        if(p[5]>=0)w+=p[5]==lively?3:-1;
        if(p[6]&&(C.st[0].shaped||C.st[1].shaped||C.st[2].shaped))w+=3;
        w=maxi(1,w);
        weights[i]=recent_styles[0]==i||(x->groove&&styles[i-9].feel==2)?0:(recent_styles[1]==i||recent_styles[2]==i?w>>2:w);
        total+=weights[i];
    }
    int r=rnd(total);
    for(int i=9;i<NBAND;i++){if(r<weights[i])return i;r-=weights[i];}
    return 9;
}
static int lasts(Song *g)                               /* seconds */
{
    /* Keep the frame-to-second conversion explicit. Folding the 86-second
     * test makes the JL compiler emit a constant in the reserved ROM range. */
    static const volatile int frames_per_second=44100;
    int d=0;
    g->bars=layout_of(g)->n*2;
    for(int t=0;t<g->bars*16;t++)d+=tick_frames(g,t);
    return d/frames_per_second;
}
static const Layout *choose_layout(Song *g)
{
    int best=1,off=9999,n=0,prev=0;
    uint8_t fits[12];
    for(int i=0;i<3;i++)for(int j=0;j<4;j++){
        set_form(g,1+i*4+j);
        const Layout *l=layout_of(g);
        if(j&&l->n==prev)break;
        prev=l->n;
        int d=lasts(g);
        if(d>=86&&d<=128)fits[n++]=g->form;
        if(absi(d-106)<off){best=g->form;off=absi(d-106);}
    }
    set_form(g,n?fits[rnd(n)]:best);
    for(int cut=1;cut<12&&lasts(g)+g->beat*2/1000>LONGEST;cut++)set_form(g,(g->form&15)+cut*16); /* and two beats to ring */
    return layout_of(g);
}
enum { KEEP_TUNE=1,HARMONIZE=2,SECOND=4 };
static void add_line(const Style *y,const Motif *o,int cell,int flags,int repeat)
{
    int last=-1,start=C.nmel;
    for(int pass=0;pass<(repeat=='q'?3:repeat?2:1);pass++)for(int j=0;j<o->n;j++){
        const Nt *q=o->x+j;
        int t=q->t,d=q->d,p=q->p;
        if(repeat=='q'){
            if(j>=4||t>=10)break;
            d=mini(d,10-t);t+=pass*11;
        }else if(repeat){
            if(t>=16)break;
            d=mini(d,16-t);t+=pass*16;
            if(pass&&repeat=='S')p=c_pit(c_deg(p)-1);
        }
        if(y->feel==2)t=(t&~7)+y->tm[t&7];
        t=maxi(t,last+1);if(t>=32 || C.nmel>=640)break;
        last=t;
        while(p>84)p-=12;
        while(p<57)p+=12;
        C.line[C.nmel++]=(ThemeNote){cell*32+t,d,p,p,flags&SECOND?0:q->c,flags};
    }
    for(int i=start;i<C.nmel;i++){
        ThemeNote *m=C.line+i;
        int room=(i+1<C.nmel?C.line[i+1].t:cell*32+32)-m->t;
        m->d=y->art==2?mini(room,8):clampi(m->d,1,y->art==1?mini(2,room):room);
    }
}
static void make_lines(Song *g,const Style *y,const Layout *l,int th,int other)
{
    const Motif *theme=&C.mot[th];
    C.turned=*theme;
    Nt *last=&C.turned.x[theme->n-1];
    last->p=c_pit((c_deg(last->p)+3)/7*7);
    C.nmel=0;
    int exact=0;
    for(int i=0;i<l->n;i++){
        int k=l->k[i],age=0,f=0,repeat=0;
        const Motif *o=0,*w=0;
        FACT.way[i]=-1;
        C.exact[i]=i&&exact<2&&(k=='1'+th||has_letter("TU",k));exact+=C.exact[i];
        if(k>='1'&&k<='3'){o=&C.mot[k-'1'];age=o->age;}
        if(k>='A'&&k<='C'){o=&C.mot[k-'A'];age=o->age;f=HARMONIZE;}
        if(k>='a'&&k<='c'){o=c_reply(&C.mot[k-'a']);FACT.way[i]=FACT.last_way;}
        if(has_letter("THUwnxSq",k)){
            o=k=='H'?&C.turned:theme;age=theme->age;
            if(k=='T'||k=='H')f=HARMONIZE;
            if(k=='w')w=&C.mot[other];
            if(k=='n')w=c_half(theme,16,&C.part);
            if(has_letter("xSq",k))repeat=k;
        }
        if(k=='h')o=&C.his;
        if(k=='y'){o=&C.yours;age=3;}
        if(k=='j'){o=&C.his;age=3;f=HARMONIZE;}
        if(k=='s'||k=='v'){o=c_slow(theme);f=KEEP_TUNE;}
        if(k=='o')o=c_slow(&C.mot[th?0:1]);
        if(k=='t'||k=='u'){
            const Motif *p=&C.mot[k=='u'];
            o=c_half(p,0,&C.part);age=p->age;
            w=c_half(c_reply(o),16,&C.part2);FACT.way[i]=FACT.last_way;
        }
        if(k=='g')o=c_half(c_reply(theme),16,&C.part);
        if(k=='e'||k=='r'){o=c_reply(theme);FACT.way[i]=FACT.last_way;}
        if(age){g->ages[i]=age|8;f|=KEEP_TUNE;}
        if(o)add_line(y,o,i,f,repeat);
        if(w)add_line(y,w,i,SECOND,0);
    }
}
static int chord_fit(const ThemeNote *q,int r,int major)
{
    int pc=q->p%12,w=mini(q->d,8)+(q->t%8?0:3);
    int mask=(1<<c_tone(r,0))|(1<<(major?(c_tone(r,0)+4)%12:c_tone(r,1)))|(1<<c_tone(r,2));
    return w*((mask>>pc&1)?2:(mask>>((pc+11)%12)&1)?-3:-1);
}
static int prog_at(const Style *y,const Progression *p,int rot,int j,int H,int per)
{
    int from=y->cyc0*per;
    return j>=H-per?0:j<from?y->pre[C.mode]:p->v[(j-from+rot)%p->n];
}
static int nearest_root(const Style *y,int pc)
{
    int result=0,dist=99;
    for(int i=0;i<y->nch[C.mode];i++){
        int r=y->ch[C.mode][i],d=absi(pc-c_tone(r,0));
        d=mini(d,12-d);if(d<dist){dist=d;result=r;}
    }
    return result;
}
static int cadence(const Style *y,int j,int H){return j<H-y->ncad?-1:y->cad[j-H+y->ncad];}
static void roots_for(const Style *y,const Layout *l,int H)
{
    int per=32/y->hs;
    for(int j=0;j<H;j++)C.harm[j]=(Harmony){0};
    for(int i=0;i<C.nmel;i++){
        ThemeNote *m=C.line+i;
        Harmony *h=&C.harm[m->t/y->hs];
        if(m->c&&!h->shape){h->shape=m->c;h->pc=m->p%12;}
    }
    if(y->np[C.mode]){
        int most=-2147483647,win=0,turn=0;
        for(int k=0;k<y->np[C.mode];k++){
            const Progression *p=&y->prog[C.mode][k];
            for(int rot=0;rot<(y->rot?p->n:1);rot++){
                int score=rnd(120);
                for(int i=0;i<C.nmel;i++){
                    ThemeNote *q=C.line+i;if(q->f&SECOND)continue;
                    int v=prog_at(y,p,rot,q->t/y->hs,H,per);
                    score+=chord_fit(q,v&7,v&8)*(y->bend&&C.exact[q->t>>5]?4:1);
                }
                if(score>most){most=score;win=k;turn=rot;}
            }
        }
        for(int j=0;j<H;j++){
            int v=prog_at(y,&y->prog[C.mode][win],turn,j,H,per);
            C.harm[j].r=v&7;C.harm[j].flag=v>>3;
        }
    }else if(!y->drone){
        const int8_t *ch=y->ch[C.mode];
        int n=y->nch[C.mode],sc[6]={0},ns[6],winner=0,begin=0;
        for(int j=0;j<H;j++){
            int end=begin,cad=cadence(y,j,H);
            while(end<C.nmel && (C.line[end].t>>5)<=j/per)end++;
            Harmony *h=C.harm+j;
            int said=h->shape?nearest_root(y,h->pc):-1;
            for(int b=0;b<n;b++){
                int r=ch[b],s=said==r?100000:0;
                for(int i=begin;i<end;i++){
                    ThemeNote *q=C.line+i;
                    if(q->t/y->hs==j && !((q->f&SECOND)&&l->k[q->t>>5]=='w'))s+=chord_fit(q,r,0);
                }
                if(cad>=0)s+=(cad&7)==r?3000:0;
                else{
                    if(j>=H-per||!j)s+=r?0:900;
                    else if(j>=H-per-(per+1)/2)s+=r==3||r==(C.mode?6:4)?400:0;
                    if(j*y->hs%128==32&&!r)s+=8;
                }
                if(j){
                    int high=-2147483647;
                    for(int a=0;a<n;a++){
                        int v=sc[a]+c_move(ch[a],r);
                        if(v>high){high=v;C.prev[j][b]=a;}
                    }
                    s+=high+(int)rnd(4);
                }
                ns[b]=s;
            }
            for(int i=0;i<n;i++)sc[i]=ns[i];
            if((j+1)%per==0)begin=end;
        }
        for(int i=1;i<n;i++)if(sc[i]>sc[winner])winner=i;
        for(int j=H-1;j>=0;j--){C.harm[j].r=ch[winner];if(j)winner=C.prev[j][winner];}
    }
    for(int j=0;j<H;j++){
        int v=cadence(y,j,H);
        if(v>=0){C.harm[j].r=v&7;C.harm[j].flag=C.mode?v>>3:0;}
    }
}
static int rubs(int p,int held){return (held>>((p+1)%12)|held>>((p+11)%12))&1;}
static void voice_chords(const Style *y,int H)
{
    uint8_t prev[4]={y->reg+4,y->reg+7,y->reg+11,0};
    int np=3;
    for(int j=0;j<H;j++){
        Harmony *h=&C.harm[j];uint8_t *T=h->T;
        int r=h->r;
        if(h->shape){
            h->n=SHAPE_N[h->shape];
            for(int i=0;i<h->n;i++)T[i]=(h->pc+SHAPE[h->shape][i])%12;
        }else{
            h->n=3;
            for(int i=0;i<3;i++)T[i]=c_tone(r,i);
            if((h->flag&1)||(y->pic&&C.mode&&j>=H-32/y->hs))T[1]=(T[0]+4)%12;
            int sv=h->flag&2?2:y->sev;
            if(sv){
                int maj=(T[1]-T[0]+12)%12==4,six=(T[0]+(maj?9:8))%12;
                int want=sv==1?c_tone(r,3):(T[0]+(sv==2?10:maj?9:10))%12;
                int held=0;
                for(int i=0;i<C.nmel;i++){
                    ThemeNote *q=C.line+i;int p=q->p%12;
                    if(q->t/y->hs==j&&!(q->f&SECOND)&&q->d>=2&&(!y->bend||C.exact[q->t>>5]||p==T[0]||p==T[1]||p==T[2]))held|=1<<p;
                }
                if(!rubs(want,held))T[h->n++]=want;
                else if(maj&&want!=six&&!rubs(six,held))T[h->n++]=six;
            }
        }
        uint8_t v[4],p[4];int k=0;
        for(int i=0;i<h->n;i++){h->mask|=1<<T[i];if(h->n<=4||i!=2)p[k++]=T[i];}
        int low=c_up(y->reg-5,T[0]);
        if(y->voic==1){h->nv=3;h->v[0]=low;h->v[1]=low+7;h->v[2]=low+12;continue;}
        int off=y->voic==2 && k>3;
        k-=off;h->nv=k;
        int best=9999;
        for(int i=0;i<(y->voic==3?1:k);i++){
            int cost=0;
            for(int b=0;b<k;b++){
                v[b]=c_up(b?v[b-1]:y->voic==3?y->reg-5:y->reg,p[off+(i+b)%k]);
                cost+=absi(v[b]-(b<np?prev[b]:prev[np-1]+4));
            }
            if(cost<best){best=cost;for(int b=0;b<k;b++)h->v[b]=v[b];}
        }
        np=k;for(int b=0;b<k;b++)prev[b]=h->v[b];
    }
}
/* The first 1800 events use the song itself. Until sorting, we can borrow
 * the packing buffer, then 400 additional words in the shared pool. */
static uint32_t extra_events[400] GUY_POOL;
static uint32_t *event_slot(Song *g,int i)
{
    if(i<MAXEV)return g->ev+i;
    if(i<MAXEV*2)return spare+i-MAXEV;
    return extra_events+i-MAXEV*2;
}
static struct { Song *g; const Style *y; const Layout *l; int soft,H; } score28;
static void put_note(int t,int note,int d,int v,int l)
{
    Song *g=score28.g;
    if(g->n>=4000||t<0||t>=g->bars*16)return;
    if(v<=BELL||v==MATE){
        while(note>102)note-=12;
        while(note<31)note+=12;
        if(C.lift_at&&t>=C.lift_at)note+=LIFT;
    }
    int fade=score28.y->fade,left=g->bars*16-t;
    if(fade&&v!=LEAD&&v!=MATE&&left<=fade*32)l=maxi(4,l*(left+24)/(fade*32+24));
    int vol=l*score28.soft>>8;
    if(v==MATE)vol=(vol&~1)|(l&1);
    *event_slot(g,g->n++)=ev_make(t,note,d,v,vol);
}
static void thin_song(Song *g, const uint16_t *mine, const char *kinds)
{
    const uint32_t dice = guy_rs;                              /* the same fills when they are counted and when they go in */
    const int budget = MAXEV - 102 - player_drums(0, mine) - beat_plan(0, mine, kinds, g->bars >> 1);
    guy_rs = dice;
    for(int pass=0;pass<10&&g->n>budget;pass++){
        int k=0,n=0;
        for(int i=0;i<g->n;i++){
            uint32_t e=*event_slot(g,i);int v=EV_VOICE(e),l=EV_VEL(e);
            if(pass==0 ? v==SHAKE&&(EV_TICK(e)&1) : pass==1 ? v==SNARE&&l<18 :
               (v==PAD||v==BELL||v==SHAKE)&&l<(pass<6?22+(pass-2)*6:99)&&!(k++&1))continue;
            *event_slot(g,n++)=e;
        }
        g->n=n;
    }
    /* Extremely dense input: keep the earliest backing events in stable tick order. */
    if(g->n>budget){
        for(int i=0;i<1024;i++)tick_at[i]=0;
        for(int i=0;i<g->n;i++)tick_at[EV_TICK(*event_slot(g,i))]++;
        int limit=0,left=budget;
        while(left>tick_at[limit])left-=tick_at[limit++];
        int kept=0;
        for(int i=0;i<g->n;i++){
            uint32_t e=*event_slot(g,i);int t=EV_TICK(e);
            if(t<limit||(t==limit&&left-->0))g->ev[kept++]=e;
        }
        g->n=kept;
    }
    player_drums(g, mine); beat_plan(g, mine, kinds, g->bars >> 1);
    song_sort(g);
}
static void melody28(const Extra *x,int th)
{
    const Style *y=score28.y;const Layout *l=score28.l;
    int style=score28.g->style;
    for(int a=0;a<C.nmel;a++){
        ThemeNote *q=C.line+a;
        int t=q->t,i=t>>5,k=l->k[i],late=i>=l->mark,d=q->d;
        const Texture *z=y->tex+l->x[i];
        int mask=C.harm[t/y->hs].mask;
        int on=y->feel==2?(t&7)%3==0&&(t&7)<7:t%4==0;
        int p=q->p;
        if(q->f&SECOND){put_note(t,on?c_settle(p,mask,0):p,d,MATE,k=='w'?38:46);continue;}
        if(!(q->f&KEEP_TUNE)&&on&&d>=3)p=c_settle(p,mask,0);
        if(y->bend&&d>=2&&!C.exact[i]&&!(mask>>(p%12)&1)&&rubs(p%12,mask))p=c_settle(p,mask,0);
        put_note(t,p,d,LEAD,(z->lv?z->lv:48)+(t%16?0:6)-(int)rnd(5));
        if(q->c&&k!='v'&&d>=2){
            put_note(t,c_settle(p,mask,3),d,LEAD,24);
            if(!z->part[0])for(int j=0;j<mini(SHAPE_N[q->c],4);j++)put_note(t,53+(p%12+7)%12+SHAPE[q->c][j],maxi(d,4),PAD,20);
        }
        if(z->dbl||(late&&x->copy>=4&&y->nolift)){
            int up=z->dbl==2?0:12,room=a+1<C.nmel&&!(q[1].f&SECOND)&&q[1].t>>5==i?q[1].t-t:32-(t&31);
            int orn=y->orn&&!(t%8)&&room>=2,dv=z->dv?z->dv:24;
            put_note(t,p+up,orn?1:d,BELL,dv);
            if(orn){put_note(t+1,c_pit(c_deg(q->q)+1)+up,1,BELL,dv-6);if(room>=3)put_note(t+2,q->q+up,1,BELL,dv-4);}
        }
        if(style==26&&x->guest&&late&&k=='r')put_note(t,p-12,d,MATE,47);
        if(!(q->f&HARMONIZE))continue;
        int duo=y->duo?y->duo:2,up=c_pit(c_deg(q->q)+duo),other=d>=3&&duo%7?c_settle(up,mask,0):up;
        put_note(t,other==p?up:other,d,MATE,late?42:40);
        if(x->copy==5&&late)put_note(t,c_pit(c_deg(q->q)+4),d,MATE,26);
        if(x->guest&&late&&style!=26)put_note(t,y->duo==-7?c_pit(c_deg(q->q)-3):p-12,d,MATE,39);
    }
    if(l->k[0]=='i'){
        put_note(0,x->pick<65?x->pick+12:x->pick,8,BELL,46);
        for(int j=0;j<mini(C.mot[th].n,3);j++){
            int p=C.mot[th].x[j].p;put_note(8+j*8,p+(p<76?12:0),8,BELL,40);
        }
    }
}
static int in_scale(int p){return index_of(C.S,7,(p-C.key+120)%12)>=0;}
static int bass_pitch(int j,int k)
{
    Harmony *h=C.harm+j;uint8_t *t=h->T;
    int r=c_up(41,t[0]),n=c_up(41,C.harm[mini(score28.H-1,j+1)].T[0]);
    switch(k){
    case 0:return r;case 1:return r+7>54?r-5:r+7;case 2:return r+12;
    case 3:return r+(t[1]-t[0]+12)%12;case 4:return r+(in_scale(r+9)?9:8);
    case 5:return r+(h->n>3?(t[3]-t[0]+12)%12:10);case 6:return n-1;
    case 7:return n+(in_scale(n+1)?1:2);case 8:return n;
    case 9:return r+(in_scale(r+1)?1:2);case 10:return r+7;
    case 11:return r<43?r:r-12;case 12:return r+5;default:return n-(in_scale(n-1)?1:2);
    }
}
static void drum28(int d,int t,int vol){put_note(t,DRUMS[d][1],DRUMS[d][3],DRUMS[d][0],clampi(vol,6,60));}
static void play_texture(int i,const uint16_t *mine)
{
    const Style *y=score28.y;const Layout *l=score28.l;
    int ix=l->x[i],t0=i*32,last=i==l->n-1;
    const Texture *x=y->tex+ix;
    const Pattern *lick=last?y->tag[C.mode]:l->k[i]=='k'?y->lick[C.mode]:0;
    for(int a=0;a<3;a++){
        const Pattern *part=x->part[a];if(!part||(a==1&&lick))continue;
        uint8_t *pick=&C.choice[ix][a];
        if(!*pick)*pick=part->n==1?1:1+rnd(part->n);
        const int8_t *p=part->p[*pick-1];
        for(int o=0;o<32;o+=p[0])for(int j=0;j<p[1];j++){
            const int8_t *e=p+2+6*j;int t=t0+o+e[0];
            if(a==2){put_note(t,bass_pitch(mini(score28.H-1,t/y->hs),e[1]),e[2],BASS,e[3]);continue;}
            Harmony *h=C.harm+mini(score28.H-1,t/y->hs+e[5]);
            for(int b=0;b<4;b++)if(e[1]>>b&1){
                int note=b<h->nv?h->v[b]:h->v[b-h->nv]+12;
                put_note(t,note+12*e[4],e[2],a?BELL:PAD,e[3]-(b?(int)rnd(3):0));
            }
        }
    }
    if(lick){
        const int8_t *p=lick->p[last?0:rnd(lick->n)];
        for(int j=0;j<p[1];j++){
            const int8_t *e=p+2+6*j;int t=t0+e[0],pc=p[0]?C.harm[mini(score28.H-1,t/y->hs)].T[0]:C.key;
            put_note(t,c_up(67,pc)+e[1],e[2],BELL,e[3]);
            if(last&&y->tagb)put_note(t,c_up(41,pc)+(e[1]+120)%12,e[2],BASS,e[3]+14);
        }
    }
    if (mine) return; /* your beat, see beat_plan */
    int turn=!last&&l->x[i+1]!=ix&&y->fill&&x->nd?26:99;
    for(int j=0;j<x->nd;j++){
        const Stroke *s=x->dr+j;
        for(int t=0;t<32&&t<turn;t++){
            int h=s->p[t%s->len]-48;
            if(h>0&&h<10)drum28(s->d,t0+t,4+h*6+(s->d==2?(int)rnd(4):0));
        }
    }
    if(turn<99){
        int f=y->fill,t=t0+24;
        if(f==1){
            const uint8_t *fill=FILLS[rnd(N_FILLS)];
            for(int q=2;q<8;q++)for(int d=1;d<=7;d+=d==1?5:1)if(fill[q]>>d&1)drum28(d,t+q,32+q*2);
        }else if(f==2){for(int q=2;q<8;q++)drum28(1,t+q,16+q*5);}
        else if(f==4){for(int q=0;q<7;q++)if(q!=3)drum28(q<3?6:7,t+q,30+q*3);}
        else if(f==5)drum28(9,t+4,50);
    }
    if(x->cr&&(!i||l->x[i-1]!=ix||(C.lift_at&&t0==C.lift_at)))drum28(8,t0,36);
}
static void arrange(Song *g,const Extra *x,int th,int other,int bs)
{
    FACT.style=g->style;const Style *y=styles+g->style-9;
    const Layout *l=choose_layout(g);
    g->bars=2*l->n;g->solo=l->solo;g->lift=x->copy>=4&&!y->nolift?l->mark:0;
    g->theme=th;g->swing=y->feel==1?85:y->sw;g->cup=0;g->n=0;
    C.lift_at=g->lift*32;C.bars=g->bars;
    FACT.th=th;FACT.score=bs;FACT.copy=x->copy;FACT.game=x->game;FACT.beat=!!x->groove;FACT.lift=g->lift;FACT.lot=0;
    for(int i=0;i<32;i++)g->ages[i]=x->own;
    for(int i=0;i<12;i++)for(int j=0;j<3;j++)C.choice[i][j]=0;
    score28.g=g;score28.l=l;score28.y=y;score28.soft=256-maxi(0,720-g->beat)*3/20;score28.H=l->n*32/y->hs;
    make_lines(g,y,l,th,other);
    roots_for(y,l,score28.H);
    voice_chords(y,score28.H);
    melody28(x,th);
    for(int i=0;i<l->n;i++)play_texture(i,x->groove);
    int fin=c_deg(c_settle(C.mot[th].x[0].p,1u<<C.key,0));
    for(int j=0;j<y->nc;j++){
        const int8_t *q=y->close[j];int t=(l->n-1)*32+q[0],d=j+1<y->nc?y->close[j+1][0]-q[0]:24;
        put_note(t,c_pit(fin+q[1]),d,LEAD,46);
        put_note(t,c_pit(fin+(y->pic&&C.mode&&q[2]==2?4:q[2])),d,MATE,34);
    }
    for(int i=0;i<l->n;i++){
        int k=l->k[i];
        FACT.kinds[i]=!i?'F':i==l->n-1?'Z':has_letter("so",k)?'N':has_letter("TH",k)||(i>=l->mark&&has_letter("UwnSx",k))?'F':
            has_letter("tu",k)?'C':has_letter("ghvq",k)?'L':'M';
    }
    thin_song(g,x->groove,FACT.kinds);
}
