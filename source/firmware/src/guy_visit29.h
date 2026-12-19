/* SPDX-License-Identifier: GPL-3.0-only */
/* Keyboard tone is stable for the duration of a phrase. It uses no game RNG. */
static int menu29=-1,partner29;
static int32_t reset_at29=-1;
static int live29(void)
{
    const int age=G.guy.n,egg=who_of(&G.guy)&16383;
    if(options29&2)return MY_VOICE+age;
    int family=(egg+age*3)%7,colour=egg*17+(egg>>5)+age*7;
    if(G.npast&&age>=2){
        const Study *f=G.study+G.npast-1;
        family=f->shaped||f->together?2:f->avg>=550||f->hold>=950?6:f->avg&&f->avg<235?0:
               f->leaps>=2?5:f->pos>=9?3:f->pos<=4?1:4;
        colour+=(f->hash&65535)+f->pos*7+f->range*3;
    }
    return 64+family*24+colour%24;
}
static void release29(void)
{
    if(partner29>0)snd_off(-29);
    partner29=0;
}
static void join29(int32_t now)
{
    if(G.st!=HEAR || (options29&1) || G.guy.n<2 || G.shape || G.hold || G.nheld!=1 || partner29)return;
    const Held *h=G.held;
    if(h->idx<0||h->shape||now-h->at<260)return;
    partner29=deg_pitch(G.key,G.mode,h->w+2);
    snd_on(MY_VOICE+G.guy.n,partner29,21,-1,-29,0);
    F.mouth=200;
}
static void option29(int d)
{
    if(!d || menu29<0 || menu29>3)return;
    if(menu29<2)options29^=1<<menu29;
    if(menu29==2)options29=(options29&19)|(((((options29>>2)&3)+(d>0?1:2))%3)<<2);
    if(menu29==3)options29^=16;
}
static void select29(void)
{
    reset_at29=-1;
    if(menu29<4)option29(1);
    else if(menu29<6)menu29+=2;
    else menu29=menu29==6?4:5;
}
/* Entering Reset never arms the hold. Only a new REC press can do that. */
static void hold29(int pressed,int32_t now)
{
    if(menu29!=7||!pressed)reset_at29=-1;
    else if(reset_at29<0)reset_at29=now;
}
static void game_boot(uint32_t s);
static void reset29(int32_t now)
{
    if(menu29!=7 || reset_at29<0 || now-reset_at29<2000)return;
    reset_at29=-1;
    /* Write only recognised game saves, newest last. Never touch an unrelated slot. */
    while(G.nlist){
        const int slot=G.list_slot[G.nlist-1];
        for(int i=0;i<SONG_MAX;i++)PACKED[i]=0;
        GUY_HUSH();
        const int ok=GUY_SAVE(slot,PACKED);
        GUY_UNHUSH();
        if(!ok||shelf_load(slot)){menu29=8;return;}
        shelf_drop(slot);
    }
    G.wins[0]=G.wins[1]=G.wins[2]=G.sel=0;
    for(int i=0;i<NSAID;i++)said[i]=0;
    /* Avoid reinitialising the audio interrupt on an already-running unit. */
    G.loaded=G.fresh[0]=-1; G.room=options29=0; F.grew_at=-9999;
    seed((uint32_t)now^0x198529u); G.heir=rnd(1u<<14); G.game=(uint8_t)rnd(6);
    new_visit();tend();menu29=-1;G.st=ASLEEP;G.since=now;
}
