/* SPDX-License-Identifier: GPL-3.0-only */
static const int unlock30[]={1, 4, 9, 16, 30, 50, 80, 120};
static const char *const title30[]={"finish my song", "let us talk", "hide and seek", "musical statues", "bedtime", "the conductor", "remember me?", "the wrong note", "family reunion"};
static const int emblem30[]={7175, 15887, 7967, 4094, 1016, 1016, 2044, 3870, 1548, 224, 2546, 7671, 16383, 8191, 8191, 4094, 4094, 2044, 504, 252, 1086, 3646, 8062, 4092, 2040, 1008, 448};

static Guy visitors30[3];
static void clear30(void){R30=(Round30){.kind=0};}
static int held30(void){for(int i=0;i<G.nheld;i++)if(G.held[i].p)return 1;return 0;}
static int heldLights30(void){int m=0;for(int i=0;i<G.nheld;i++)if(G.held[i].p)m|=wb(G.held[i].w);return m;}
static void hush30(void){hush_text();}
static int opts30(void){return options29;}
static int size30(void){return G.nlist;}
static void keep30(int w){if(G.ngot<G.tune.n)G.got[G.ngot++]=(uint8_t)w;}
static void pet30(int j,int x,int z,int pose,int up,int foot){
    stand(j<0?&G.guy:&visitors30[j],x,&(Pose){.z=z,.pose=pose,.up=up,.foot=foot});
}
static void phrase30(int j,int key);
static void read30(int i,int j){
    const Song *s=i<G.nlist && shelf_load(G.list_slot[i])?&shelf_song:0;
    prepare29(s); visitors30[j]=I29.pet; phrase30(j,s?s->key:0);
}

// Move a remembered melody into this visit's key. Use the nearest playable white key.
static void phrase30(int j,int key){
  int n=0;
  for(int t=0;t<32 && n<8;t++)if(I29.note[t]){
    int goal=I29.note[t]+G.key-key, best=100, w=0;
    while(goal<deg_pitch(G.key,G.mode,0))goal+=12;
    while(goal>deg_pitch(G.key,G.mode,15))goal-=12;
    for(int i=0;i<16;i++){
      int d=absi(goal-deg_pitch(G.key,G.mode,i));
      if(d<best){best=d;w=i;}
    }
    R30.seq[j*8+n++]=w;
  }
  if(!n)n=1;
  for(int i=n;i<8;i++)R30.seq[j*8+i]=R30.seq[j*8+i%n];
}
// Shared by the browser and FM-1. One teen challenge per visit.
// 1 finish, 2 conversation, 3 seek, 4 statues, 5 bedtime,
// 6 conductor, 7 remember, 8 wrong note. 9 is a non-playing encore.
static int choice30(int n){
  int count=0;
  for(int i=0;i<8;i++){
    if(n==unlock30[i])return i+1;
    if(n>unlock30[i])count++;
  }
  if(!count || !(n&1))return 0;
  return 1+idiv(n,2)%count;
}
static void start30(int k,int now){
  clear30();
  R30.kind=k; R30.at=now+650; R30.last=now-1000; R30.until=now+32000;
  R30.speed=R30.force=R30.mood=4; R30.dist=16;
  if(k==9){
    for(int i=0;i<3;i++)read30(i+1,i);
    return;
  }
  G.game=6; set_game(now); hush30(); go(COPY,now);
  R30.target=rnd(16);
  for(int i=0;i<8;i++)R30.seq[i]=G.tune.k[i%G.tune.n];
  if(k==1){R30.demo=3;R30.goal=2;}
  if(k==2){R30.goal=6;}
  if(k==3){R30.goal=2;}
  if(k==4){R30.goal=4;R30.at=now+700;}
  if(k==5){R30.goal=5;}
  if(k==6){R30.goal=4;}
  if(k==7){
    R30.demo=4; R30.goal=4;
    read30(rnd(size30()),0);
  }
  if(k==8){
    int b=0;
    for(int i=1;i<G.npast;i++)if(G.past[i].n>G.past[b].n)b=i;
    R30.demo=clampi(G.past[b].n,3,6);R30.goal=1;
    for(int i=0;i<R30.demo;i++)R30.seq[i]=G.past[b].k[i%G.past[b].n];
    R30.target=rnd(R30.demo);
  }
}
static int begin30(int now){
  int k=choice30(G.total);
  if(!k || (k==7 && !size30()))return 0;
  start30(k,now);
  return 1;
}
static int reunion30(int now){
  if(G.total<=0 || G.total%50 || size30()<4)return 0;
  start30(9,now); return 1;
}
static void finish30(int now){
  int k=R30.kind; R30.kind=0;
  if(k==9){new_visit();go(ASLEEP,now);return;}
  settle_game(clampi(1+idiv(R30.good*4,R30.goal)-R30.bad,1,5),now);
}
static void done30(int now){
  R30.end=now+780;
}
static void turn30(int i,int d){
  if(R30.kind!=6 || !d || R30.end)return;
  int v=i%3;
  if(!v)R30.force=clampi(R30.force+d,0,8);
  if(v==1)R30.speed=clampi(R30.speed+d,0,8);
  if(v==2)R30.mood=clampi(R30.mood+d,0,8);
  if(!(R30.used>>v&1)){R30.good++;R30.used|=1<<v;}
}
static void sound30(int w,int v,int level,int now){
  snd_on(v,deg_pitch(G.key,G.mode,w),level,11200,-2,0);
  if(now>=R30.off)R30.lit=0;
  R30.lit|=wb(w); R30.off=now+245;
}
static int hint30(void){
  int k=R30.kind;
  if(R30.end || R30.demo || k==9 || (k==4 && !R30.dance))return 0;
  if(k==1)return R30.good ? wb(0)|wb(7)|wb(14) : wb(2)|wb(4)|wb(9)|wb(11);
  if(k==7)return R30.bad || !(opts30()&16) ? wb(R30.seq[R30.good]) : 0;
  if(k==8){
    if(R30.bad>=2)return wb(R30.seq[R30.target]);
    int mask=0;
    for(int i=0;i<R30.count;i++)mask|=wb(R30.seq[i]);
    return mask;
  }
  if(k==3)return 0;
  int m=0;
  for(int i=0;i<16;i++)if(((G.mode?93:55)>>(i%7))&1)m|=wb(i);
  return m;
}
static void press30(int w,int now){
  int k=R30.kind;
  if(R30.end || R30.demo || k==9)return;
  if(k==4){
    if(R30.dance){R30.played=1;keep30(w);}
    else if(R30.beat)R30.miss=1;
    return;
  }
  if(k==6){if(!(R30.used&8)){R30.used|=8;R30.good++;}keep30(w);return;}
  if(k==3){
    int d=absi(w-R30.target);
    R30.warm=d<R30.dist?1:d>R30.dist?-1:0; R30.dist=d;
    R30.used|=1<<w; R30.bad=clampi(idiv(R30.tries++,5),0,3);
    snd_on(MY_TALK,78-d*2,46,4200,-2,0);
    if(!d){
      keep30(w);R30.good++;
      if(R30.good==2)done30(now);
      else{
        // He takes three audible steps to a second hiding place.
        int dir=w<8?1:-1;
        R30.target=w;
        for(int i=0;i<3;i++){R30.target+=dir*(1+rnd(2));R30.seq[i]=R30.target;}
        R30.demo=3;R30.count=0;R30.at=now+350;R30.dist=16;R30.warm=0;
      }
    }
    return;
  }
  if(k==2){
    R30.seq[R30.good%3]=w; R30.good++; keep30(w);
    if(!(R30.good%3)){
      R30.demo=3;R30.count=0;R30.at=now+400;
      for(int i=0;i<3;i++)R30.seq[i]=clampi(R30.seq[i]+(R30.good==3?2:-2),0,15);
      if(R30.good==6)R30.seq[2]=7;
    }
    return;
  }
  if(k==5){
    if(now-R30.last>=650 && !held30()){R30.good++;keep30(w);R30.miss=0;}
    else R30.miss=1;
    R30.last=now;
  }else{
    int ok=k==1?(hint30()&wb(w)):w==R30.seq[k==7?R30.good:R30.target];
    if(ok){R30.good++;keep30(w);R30.miss=0;}
    else {R30.bad++;R30.miss=1;R30.last=now;}
  }
  if(R30.good>=R30.goal)done30(now);
}
static void step30(int now){
  int k=R30.kind;
  if(R30.end){if(now>=R30.end)finish30(now);return;}
  if(now>=R30.until){finish30(now);return;}
  if(now<R30.at)return;
  if(R30.demo){
    int i=R30.count;
    if(i==R30.demo){
      R30.count=R30.demo; R30.demo=0;
      if(k==2 && R30.good==6)done30(now);
      return;
    }
    int w=R30.seq[i];
    if(k==8 && i==R30.target)w+=w<14?2:-2;
    sound30(w,live29(),47,now);R30.count++;R30.at=now+435;return;
  }
  if(k==4){
    if(!R30.dance){
      if(R30.beat){
        if(R30.played && !R30.miss)R30.good++;
        if(R30.beat==4){done30(now);return;}
      }
      R30.played=0;R30.miss=0;R30.beat++;R30.dance=1;R30.at=now+1650+rnd(800);R30.next=now;
    }else{R30.dance=0;R30.at=now+1250;R30.next=now+280;}
  }else if(k==6){
    int i=R30.beat++;
    if(i==32){done30(now);return;}
    int w=clampi(R30.seq[i%8]+(R30.mood-4),0,15);
    sound30(w,R30.mood<3?PAD:R30.mood>5?BELL:live29(),25+R30.force*4,now);
    if(!(i%4))snd_on(BASS,deg_pitch(G.key,G.mode,w%7)-12,32+R30.force*3,14600,-2,0);
    if(R30.force>0 && !(i%2))snd_on(i%4?SNARE:KICK,60,18+R30.force*5,3900,-2,0);
    if(R30.force>5)sound30(w>12?w-2:w+2,BELL,24,now);
    R30.at=now+420-29*R30.speed;
  }else if(k==9){
    int i=R30.beat++;
    if(i==24){done30(now);return;}
    for(int j=0;j<3;j++)if(i>=8*j){
      int w=R30.seq[j*8+i%8];
      if(i>=20)w=7+j*2;
      if(i<21 || i==23)sound30(w,j==0?BELL:j==1?PAD:live29(),38,now);
    }
    if(!(i%4))snd_on(KICK,60,42,3500,-2,0);
    R30.at=now+300;
  }
}
static void dance30(int now){
  if(R30.kind!=4 || R30.end || !R30.beat || now<R30.next)return;
  if(R30.dance){snd_on(R30.played?SNARE:KICK,60,34,3000,-2,0);R30.next=now+360;}
  else if(held30())R30.miss=1;
}
static void lights30(int now){
  int on=heldLights30()|(now<R30.off?R30.lit:0);
  led_on=on; led_dim=hint30()&~on; led_pads=0; led_pad_dim=1<<10;
}
static void evolve30(void){
  int n=0, chords=0, blues=0;
  for(int j=0;j<G.npast;j++){
    for(int i=0;i<G.past[j].n;i++){
      int w=G.past[j].k[i]%7;
      n++; if(G.past[j].s[i])chords++;
      if(w==2 || w==6)blues++;
    }
  }
  int form=G.nhits>=24?1:n>=8 && n==chords?2:G.mode && n>=10 && blues*2>=n?3:0;
  if(form){G.guy.n=5; G.guy.special=form;}
}
// Render on top of the player's own room.
static void draw30(int now){
  int k=R30.kind, singing=now<R30.off, pulse=isin(idiv(now,2))*8>>15;
  int blink=now-R30.last<600 && R30.miss;
  const char *label=title30[k-1];
  const char *tip="play the lit keys";
  if(k==1)tip=R30.good?"bring it home":"pick an ending";
  if(k==2)tip="play three notes";
  if(k==3)tip=!R30.tries?"find my key":R30.dist<=1?"so close":R30.warm>0?"warmer":R30.warm<0?"colder":"try again";
  if(k==4)tip=!R30.beat?"get ready":R30.dance?"play while i dance":R30.miss?"oops":"freeze";
  if(k==5)tip=blink?"slower please":now-R30.last<650?"int it ring":"one soft note";
  if(k==6)tip=(R30.used&7)!=7?"turn knobs 1 2 3":"play along";
  if(k==7)tip="play it back";
  if(k==8)tip="fix my wrong note";
  if(k==9)tip="our family song";
  if(R30.demo)tip=k==8?"spot the wrong note":k==2?"my turn":k==3?"follow my steps":"listen";
  if(R30.end)tip=k==9?"see you soon":k==5?"zzz":k==3?"you found me":"thanks";
  if(k==9){
    for(int j=0;j<3;j++)pet30(j,42+j*78,104,R30.beat>j*8?17:2,R30.beat>j*8?8+pulse:0,182);
    for(int j=0;j<9;j++)sparkle(16+j*26,72+(idiv(now,26)+31*j)%42,2+j%4);
  }else{
    int pose=R30.end?1:singing?17:blink?5:0, up=singing?8:0;
    if(k==3 && !R30.end){pose=R30.warm>0?17:R30.warm<0?5:3;up=clampi(14-R30.dist,0,14);}
    if(k==4 && !R30.end){pose=R30.dance?49:0;up=R30.dance?10+pulse:0;}
    if(k==5){pose=blink?5:R30.end||now%1700<150+R30.good*300?2:0;up=3+(pulse>>2);}
    if(k==6)up=8+pulse;
    pet30(k==7?0:-1,120,k==7?112:k==6?132:154,pose,up,k==6?154:k==3 && !R30.end?197:183);
    if(k==3 && !R30.end)box(65,156,110,30,INK);
    if(k==3 && !R30.end)rect(69,166,clampi(16-R30.dist,0,16)*6,7,R30.dist<4?RED:0xff4c);
    if(k==5 && R30.good>1)text_mid("z z z",74);
    if(k==6){
      for(int i=0;i<3;i++){
        int x=22+68*i, v=!i?R30.force:i==1?R30.speed:R30.mood;
        rect(x,164,60,13,INK);rect(x+2,167,7*v,7,(R30.used>>i)&1?0xff4c:CREAM);
      }
    }
  }
  box(7,6,226,52,INK);
  big(12,label,2);text_mid(tip,35);
  box(7,194,226,38,INK);
  if(k==6)text_mid("power  speed  mood",197);
  else if(k==9)text_mid("together again",197);
  else if(R30.end)text_mid(R30.good==R30.goal && !R30.bad?"perfect":"well played",197);
  else if(k==4)text_mid(R30.dance?"dance":"hands off",197);
  else if(k==5)text_mid("slow and gentle",197);
  else if(k==8)text_mid("one key to fix it",197);
  else if(k==3)text_mid("listen to my voice",197);
  else text_mid(R30.demo?"my turn":"your turn",197);
  int fraction=k==9?idiv(R30.beat*200,24):k==6?idiv(R30.beat*200,32):idiv(R30.good*200,R30.goal);
  rect(20,218,200,5,0x632d);rect(20,218,clampi(fraction,0,200),5,0xff4c);
}
static void crest30(int form,int x,int y,int z){
  if(!form)return;
  int u=clampi(idiv(z,80),1,3);
  // A floating pair of sticks, a triad crown, or a blue crescent.
  for(int r=0;r<9;r++)for(int c=0;c<13;c++){
    int bit=1<<c, row=(form-1)*9+r;
    if(emblem30[row]&bit)rect(x+(c-6)*u,y+(r-11)*u,u,u,INK);
  }
  for(int r=1;r<8;r++)for(int c=1;c<12;c++){
    int bit=1<<c,row=(form-1)*9+r;
    if(emblem30[row]&bit && emblem30[row-1]&bit && emblem30[row+1]&bit && emblem30[row]&(bit<<1) && emblem30[row]&(bit>>1))
      rect(x+(c-6)*u,y+(r-11)*u,u,u,form==1?RED:form==2?0xff4c:0x55bf);
  }
}
