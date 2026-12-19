/* SPDX-License-Identifier: GPL-3.0-only */
static void count29(const char *prefix, int n, const char *suffix, int y)
{
    char buf[40],digits[12];int i=11;
    digits[i]=0;
    do{digits[--i]=(char)('0'+n%10);n/=10;}while(n);
    int end=str_add(buf,0,sizeof buf,prefix,'@',digits+i);
    str_add(buf,end,sizeof buf,suffix,0,0); text_mid(buf,y);
}
static void progress29(int32_t now)
{
    const int n=G.total,i=n/10;
    if(n>0 && n<=500 && n%10==0 && now-F.grew_at<8500){
        char a[32];str_add(a,0,sizeof a,"new in @",'@',i%5==0?"every room":roomNames[(i-1)%5]);
        box(7,45,226,49,INK);text_mid(a,51);text_mid(gift29[i-1],72);
    }
}
static void draw_menu29(int32_t now)
{
    static const char *const labels[]={"harmony","keys","intro","newbie","progress","reset"};
    static const char *const intros[]={"music","quiet","skip"};
    const char *values[]={options29&1?"off":"on",options29&2?"classic":"evolving",intros[(options29>>2)&3],options29&16?"off":"on","view","open"};
    rect(0,0,240,240,INK);
    if(menu29<6){
        big(10,"options",3);
        for(int i=0;i<6;i++){
            int y=44+i*24, c=i==menu29?INK:CREAM;
            if(i==menu29)box(6,y-4,228,23,i==5?RED:0xff4c);
            text_n(14,y,labels[i],100,c);text_n(228-text_px(values[i]),y,values[i],100,c);
        }
        text_mid("play to select",191);
    }else if(menu29==6){
        big(10,"progress",3);
        const int n=G.total,next=n/10;int prizes=0;
        for(int i=0;i<3;i++)prizes+=mini(G.wins[i],N_PRIZES[i]);
        count29("@",n," songs",46);count29("language @",understood(n)/10," of 100",67);
        rect(18,88,204,6,0x632d);rect(18,88,understood(n)*204/1000,6,0xff4c);
        count29("@",prizes," of 55 prizes",98);count29("@",mini(next,50)," of 50 gifts",116);
        int games=6;for(int j=0;j<10;j++)games+=n>=unlock30[j];count29("@",games," of 16 games",134);
        if(next>=50)text_mid("all gifts found",153);
        else{count29("at @  ",(next+1)*10,gift29[next],153);text_mid(next%5==4?"every room":roomNames[next%5],174);}
        text_mid("play to return",195);
    }else{
        big(13,"reset",3);
        if(menu29==8)text_mid("reset failed",83);
        else{
            text_mid("erase all songs",57);text_mid("and progress?",79);text_mid("hold rec for 2s",120);
            rect(18,147,204,14,0x632d);
            if(reset_at29>=0)rect(18,147,clampi((now-reset_at29)*204/2000,0,204),14,RED);
        }
        text_mid("play to return",191);
    }
    text_mid("save to close",216);
}
