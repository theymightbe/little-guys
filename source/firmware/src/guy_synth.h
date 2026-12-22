/* SPDX-License-Identifier: GPL-3.0-only */
/* Little guy: the synth (2-operator FM voices with a second voice beside them, drums, an echo in time, a small reverb, a
 * limiter) and the song player. A port of Part 1 of the browser prototype; port/golden.json has the exact results it must give.
 * Integers only. synth_audio() runs in the audio interrupt, n is a multiple of 32. synth_init() first. */
#ifndef GUY_SYNTH_H
#define GUY_SYNTH_H
#include <stdint.h>
#include "guy_words.h"
#include "guy_tables.h"                              /* SIN[1024], INC[128]: made by tables.py */
#ifndef GUY_POOL
#define GUY_POOL
#endif

#define NVOICE 24
#define MAXEV 1800
/* LEAD..SNARE are what a song event can name. GLASS..SHIMMER: his voice at each age (as an adult it is LEAD).
 * MY_VOICE..: the same six as this one creature has them, how he talks, the old singer who drops by. Then more drums */
enum { LEAD, PAD, BASS, BELL, SHAKE, BLIP, KICK, SNARE, GLASS, TOY, WHISTLE, BRASS, SHIMMER,
    MY_VOICE, MY_TALK = MY_VOICE + 6, GUEST_VOICE, CLAP, RIM, TOM, CRASH,
    KAZOO, ORGAN, STEEL, THEREMIN, SQUEEZE, GUITAR, SQUARE, NPATCH=44 };      /* the band's sounds from the tournament; and what three of the new kinds of song are played on */
#define MATE BLIP                                    /* in a song, voice 5 is the second singer: him, or his guest if the loudness is odd */
static const uint8_t AGE_VOICE[6] = { GLASS, TOY, WHISTLE, BRASS, LEAD, SHIMMER };   /* by age: egg, baby, youth, teen, adult, ultimate */
#define HAT_OPEN 62                                  /* a SHAKE on this note is an open hat */

static inline int32_t clampi(int32_t v, int32_t a, int32_t b) { return v < a ? a : v > b ? b : v; }
static inline int32_t idiv(int32_t a, int32_t b) { return b ? a / b : 0; }
static inline int32_t c16(int32_t v) { return v > 32767 ? 32767 : v < -32768 ? -32768 : v; }
static int32_t isqrt(int32_t n)
{
    int32_t r = 0, b = 1 << 14;
    while (b > n) b >>= 2;
    while (b) { if (n >= r + b) { n -= r + b; r = (r >> 1) + b; } else r >>= 1; b >>= 2; }
    return r;
}

#define GENES 5
typedef struct { uint8_t n, shiny, path[10], special; } Guy;  /* who he has been, and in path[5..9] his genes: 12 base bytes plus form at byte 85 */
#include "guy_styles.h"
typedef struct {
    uint8_t key, mode, bars, lift, theme;            /* lift: the two-bar cell where the key goes up, 0 = never */
    uint8_t solo, style, swing, form, loop;                      /* solo: the cell he leaves empty for you, 0 = none (a kept song) */
    uint8_t ages[32];                                /* whose voice LEAD is, for each two-bar cell; + 8: it is your part */
    uint16_t heir;
    uint8_t room, options;
    uint8_t inst, cup, wins[3], dream, met, duel;    /* inst: 1 kazoo, 2 organ, 3 steel drum, 4 theremin. cup: 1 to 3, the one he won. wins: how often each level has been won, ever. dream: what he wanted, met: and got. duel: a round at the tournament, 1 to 3 */
    uint16_t beat, n;
    uint32_t vox;                                    /* which voice he sang with, 0 = the one he was born with; from bit 16: 1 to 3, one he won */
    uint32_t no;
    char title[24];
    Guy guy;
    Layout cut;                                      /* form over 12: its layout with parts taken out, see set_form */
    uint32_t ev[MAXEV];
} Song;

/* a song event: tick 10 | note 7 | length 6 | voice 3 | loudness 6. A tick is a sixteenth. */
#define EV_TICK(e) ((e) >> 22)
#define EV_NOTE(e) (((e) >> 15) & 127u)
#define EV_DUR(e) (((e) >> 9) & 63u)
#define EV_VOICE(e) (((e) >> 6) & 7u)
#define EV_VEL(e) ((e) & 63u)
/* a mark in a song with your beat: a hat with no loudness. Which of the ten drums play from there on (10 bits), and how much softer (3 bits) */
#define IS_MARK(e) (EV_VOICE(e) == SHAKE && !EV_VEL(e) && EV_TICK(e) != 1023u)
#include "guy_layout.h"

/* r: ratio Q8, ix: mod depth, id: its decay Q15, at: attack step, de: decay Q15, su: sustain Q23, re: release Q15,
 * g: gain Q15, w: reverb send Q15
 * k: 0 tone, 1 hiss, 2 snare, 3 falls like a kick | l2, r2, dt: a second voice beside it: loudness, ratio (256 = the same
 * note), how far off (1/4096) | fb: the modulator bends itself | vb, vs: vibrato and its speed, once a note has settled
 * sc: it slides up into the note | e: echo | wd: how far left and right | wb: slow swell */
typedef struct { int32_t r, ix, id, at, de, su, re, g, w, k, l2, r2, dt, fb, vb, vs, sc, e, wd, wb; } Patch;
#define TONE(...) .r2 = 256, .vs = 4, __VA_ARGS__
static const Patch PATCH0[NPATCH] = {
    [LEAD] = { 256, 9000, 32700, 700000, 32738, 2600000, 32620, 9000, 15000, TONE(.l2 = 150, .dt = 13, .fb = 4000, .vb = 36, .sc = 70, .e = 90, .wd = 70) },
    [PAD] = { 257, 4200, 32760, 17000, 32750, 6500000, 32715, 2300, 17000, TONE(.l2 = 256, .dt = 19, .wd = 110, .wb = 90, .e = 20) },
    [BASS] = { 256, 9500, 32715, 600000, 32742, 3000000, 32560, 7600, 4000, .r2 = 128, .vs = 4, .l2 = 100, .fb = 9000 },
    [BELL] = { 1024, 4200, 32650, 2000000, 32712, 0, 32690, 3600, 19000, TONE(.l2 = 90, .dt = 11, .e = 110, .wd = 90) },
    [SHAKE] = { 256, 0, 32000, 4000000, 32000, 0, 32000, 4400, 3000, TONE(.k = 1) },
    [BLIP] = { 512, 5000, 32400, 2000000, 32420, 0, 32400, 2600, 6000, TONE(.k = 0) },
    [KICK] = { 512, 5000, 31000, 5000000, 32560, 0, 32400, 17000, 1200, TONE(.k = 3) },
    [SNARE] = { 256, 26000, 32300, 5000000, 32440, 0, 32300, 14000, 7000, TONE(.k = 2) },
    [GLASS] = { 896, 6000, 32650, 3000000, 32706, 0, 32690, 9000, 20000, TONE(.l2 = 110, .dt = 9, .e = 110, .wd = 90) },
    [TOY] = { 1024, 9000, 32300, 5000000, 32690, 0, 32500, 12500, 9000, .r2 = 512, .vs = 4, .l2 = 80, .e = 60, .wd = 60 },
    [WHISTLE] = { 512, 10000, 32766, 400000, 32750, 5200000, 32500, 7000, 9000, .r2 = 512, .vs = 4, .l2 = 70, .vb = 56, .sc = 50, .e = 90, .wd = 50 },
    [BRASS] = { 256, 32000, 32748, 1200000, 32750, 4200000, 32450, 9200, 6000, TONE(.l2 = 200, .dt = 16, .fb = 7000, .vb = 26, .sc = 130, .e = 60, .wd = 80) },
    [SHIMMER] = { 771, 10000, 32757, 150000, 32755, 5500000, 32735, 5000, 24000, TONE(.l2 = 256, .dt = 24, .vb = 20, .e = 120, .wd = 120, .wb = 60) },
    [CLAP] = { 256, 0, 32000, 5000000, 32330, 0, 32300, 9000, 11000, TONE(.k = 1, .wd = 60, .e = 30) },
    [RIM] = { 896, 14000, 31500, 8000000, 32300, 0, 32200, 9000, 7000, TONE(.e = 40) },
    [TOM] = { 384, 4000, 32000, 5000000, 32640, 0, 32500, 13000, 6000, TONE(.k = 3) },
    [CRASH] = { 256, 0, 32000, 3000000, 32752, 0, 32740, 5200, 12000, TONE(.k = 1, .wd = 110) },
    [KAZOO] = { 256, 24000, 32767, 1400000, 32755, 5200000, 32450, 12800, 5000, .r2 = 512, .vs = 4, .l2 = 120, .dt = 9, .fb = 13000, .vb = 44, .sc = 120, .e = 40 },
    [ORGAN] = { 512, 2600, 32767, 1600000, 32755, 7600000, 32450, 2300, 17000, .r2 = 512, .vs = 4, .l2 = 210, .dt = 6, .wb = 50, .wd = 70 },
    [STEEL] = { 517, 7600, 32560, 6000000, 32722, 0, 32700, 6200, 13000, .r2 = 512, .vs = 4, .l2 = 130, .dt = 12, .wd = 90, .e = 40 },
    [THEREMIN] = { 256, 1700, 32767, 70000, 32762, 7400000, 32730, 6400, 20000, TONE(.vb = 150, .sc = 420, .e = 100, .wd = 30) },
    [SQUEEZE] = { 257, 9500, 32767, 420000, 32755, 6200000, 32500, 2300, 9000, TONE(.l2 = 230, .dt = 26, .fb = 6000, .wd = 60) },
    [GUITAR] = { 256, 30000, 32764, 4000000, 32754, 3600000, 32500, 3900, 7000, .r2 = 128, .vs = 4, .l2 = 170, .dt = 8, .fb = 15000, .wd = 80 },
    [SQUARE] = { 512, 10500, 32767, 7000000, 32690, 2200000, 32200, 5200, 1500, TONE(.e = 50) },
#include "guy_patch28.h"
};
static Patch PATCH[NPATCH];                          /* as they sound now: loudness evened out, and his own ones */

/* ---------- he sings words: three sines at the resonances of a throat start again at every beat of the note he is on; hisses are a
 * sine shaken by noise. No recordings. PH: three resonances (Hz), how loud each is, the hiss (Hz, loudness), how long (ms, 0 = as long
 * as there is), 1 if it stops the air first ---------- */
#define NVOWEL 10                                    /* the first ten sounds in PH */
#define HZ 97392                                     /* a hertz as a step of a 32-bit circle */
#define MSF 44                                       /* frames in a millisecond */
static struct {
    volatile uint8_t on;                             /* 1 = singing, 2 = fading away */
    int32_t n, i, left, g;
    uint32_t ph, p1, p2, p3, pn;
    int32_t inc, f[3], a[3], hiss, hf, hold;
    int32_t who, want, t, sc, am, hc, hx;            /* who: 0 him, 1 his guest */
    uint32_t nth, odd, ph2, p4, p5;
    uint8_t seg[24], shut[24];
    int32_t len[24];
} SW = { .f = { 500, 1500, 2500 }, .hf = 4000 };

static Singer VOX[2], vox_now[2];                    /* what the audio interrupt sings with, and what the main loop knows: him, and whoever drops by */
/* his genes: five numbers, -100..100. All 0 = the voices as written above */
static int32_t gene(const Guy *g, int i) { return g->n > GENES ? 0 : (int8_t)g->path[5 + i]; }
static int32_t slower(int32_t x, int32_t k) { return 32768 - (((32768 - x) * (256 + k)) >> 8); }
static void bend(const Patch *P, const int8_t *a, Patch *to)   /* brightness, how fast it dulls, attack, length, colour */
{
    *to = *P;
    if (!(a[0] | a[1] | a[2] | a[3] | a[4])) return;
    to->vb = (P->vb * (256 + a[1] * 2)) >> 8; to->vs = 4 + a[3] / 60; to->sc = (P->sc * (256 + a[2] * 5 / 2)) >> 8;   /* how he wobbles and slides is his own too */
    to->ix = (P->ix * (256 + a[0])) >> 8; if (to->ix > 40000) to->ix = 40000;
    to->id = slower(P->id, a[1]);
    to->at = (P->at >> 8) * (256 + (a[2] < 0 ? a[2] * 3 / 2 : a[2])); to->de = slower(P->de, -a[3]); to->re = slower(P->re, -a[3]);
    if (P->r == 256 && a[4] > 70) to->r = 512; else if (P->r == 256 && a[4] < -70) to->r = 768;
    if (P->r % 256 == 0) to->r += a[4] / 34;                   /* a hair off: a slow shimmer, never out of tune */
}
static void tune_voice(const int8_t *a)
{
    for (int i = 0; i < 6; i++) bend(&PATCH[AGE_VOICE[i]], a, &PATCH[MY_VOICE + i]);
    bend(&PATCH[BLIP], a, &PATCH[MY_TALK]); PATCH[MY_TALK].r = a[1] > 33 ? 256 : a[1] < -33 ? 768 : 512;
}
static void synth_init(void)
{
    for (int i = 0; i < NPATCH; i++) if (PATCH0[i].g) {
        PATCH[i] = PATCH0[i];
        if(i<32) PATCH[i].g = idiv(PATCH[i].g * 256, isqrt(65536 + PATCH[i].l2 * PATCH[i].l2));
    }
    for (int i = 0; i < 6; i++) PATCH[MY_VOICE + i] = PATCH[AGE_VOICE[i]];
    PATCH[MY_TALK] = PATCH[BLIP]; PATCH[GUEST_VOICE] = PATCH[LEAD];
    VOX[0] = VOX[1] = vox_now[0] = vox_now[1] = SINGERS[0];
}

#include "guy_instruments.h"
typedef struct {
    Instrument ins;
    uint8_t on, p, note, stage;
    int32_t env, mi, g, left, amp, id, wait;         /* left: frames until it lets go, -1 = held by a key */
    int32_t lm, t, sc, l, r;                         /* the modulator's last, blocks so far, what is left of the slide, pan */
    uint32_t ph, mp, inc, minc, ph2, inc2;
} Voice;
static Voice V[NVOICE];
static int32_t duck;                                 /* the chords make way for the kick */

#include "guy_notes.h"
static void play_note(int p, int note, int vel, int32_t left, int32_t id, int32_t wait,int role)
{
    Voice *v = &V[0];
    int32_t bs = 0x7fffffff;
    for (int i = 0; i < NVOICE; i++) {
        if (!V[i].on) { v = &V[i]; break; }
        int32_t s = (V[i].stage == 2 ? 0 : 1 << 24) + V[i].env;
        if (s < bs) { bs = s; v = &V[i]; }
    }
    if(v->ins.model)drop_model(v);
    if(p>=64){
        if(start_model(v,0,p,note,vel,left)){v->id=id;v->wait=wait;}
        return;
    }
    if(role&&start_model(v,role,p,note,vel,left))return;
    const Patch *P = &PATCH[p];
    const int32_t side = p == BELL || p == TOM ? (note % 5 - 2) * 34 : 0;            /* bells and toms are spread out */
    v->on = 1; v->p = (uint8_t)p; v->note = (uint8_t)note; v->stage = 0;
    v->env = 0; v->ph = 0; v->mp = 0; v->amp = 0; v->ph2 = 0; v->lm = 0; v->t = 0; v->sc = P->sc;
    v->inc = INC[note];
    v->minc = (INC[note] >> 8) * (uint32_t)P->r;
    v->inc2 = (INC[note] >> 8) * (uint32_t)P->r2; v->inc2 += (v->inc2 >> 12) * (uint32_t)P->dt;
    v->mi = (P->ix * vel) >> 6; v->g = (P->g * vel) >> 6;
    v->left = left; v->id = id; v->wait = wait;
    v->l = 128 - side; v->r = 128 + side;
    if (P->k == 3) { v->inc = INC[note + (p == KICK ? 31 : 9)]; if (p == KICK) duck = 256; }   /* it falls from here to its note: the thump */
}

static void voice_on(int p,int note,int vel,int32_t left,int32_t id,int32_t wait)
{ play_note(p,note,vel,left,id,wait,0); }
static void voice_off(int32_t id)
{
    for (int i = 0; i < NVOICE; i++) {
        Voice *v = &V[i];
        if (!v->on || v->left != -1 || v->id != id) continue;
        if (v->wait > 0) v->left = 9000;             /* a tapped strum still finishes */
        else { v->stage = 2; v->left = 0; }
    }
}

/* 65,536 voices: a number is one of the twenty kinds, its throat, pitch and shakes a little its own, and one in two has borrowed something
 * from another kind. */
#define VOICE28 0x400000u
static void voice_from(uint32_t n, Singer *out)
{
    const uint32_t modern=n&VOICE28, won = (n >> 16)&3u;                    /* 1 to 3: a voice from the tournament */
    n &= 0xFFFFu;
    static const uint8_t legacy[4]={0,30,20,32};
    const uint32_t count=modern?N_BORN:20;
    Singer to = SINGERS[won ? (modern ? N_BORN-1+won : legacy[won]) : n%count];
    if(!modern)to.engine=0;
    if (won || n >= count) {
        uint32_t h = n * 0x9E3779B1u;
#define VR(m) (h ^= h << 13, h ^= h >> 17, h ^= h << 5, (int32_t)(h % (m)))
        if (!h) h = 1;
        to.th = clampi((to.th * (226 + VR(61u))) >> 8, 150, 470); to.lo = clampi(to.lo - 3 + VR(7u), 31, 66);
        to.vd = (to.vd * (170 + VR(173u))) >> 8; to.vs = (to.vs * (206 + VR(101u))) >> 8; to.ts = (to.ts * (206 + VR(101u))) >> 8;
        if (!modern && VR(2u)) {
            const Singer *o = &SINGERS[VR(20)];
            switch (VR(8u)) {
            case 0: to.br = o->br; to.vo = o->vo; break;
            case 1: to.tw = o->tw; break;
            case 2: to.tr = o->tr; to.ts = o->ts; to.sq = o->sq; break;
            case 3: to.say = o->say; to.nsay = o->nsay; break;
            case 4: to.fry = o->fry; to.cr = o->cr; break;
            case 5: to.vd = o->vd; to.vs = o->vs; break;
            case 6: to.sc = o->sc; to.gl = o->gl; break;
            default: to.hop = o->hop; break;
            }
        }
#undef VR
    }
    *out = to;
}
static uint32_t voice_no(const Guy *g)               /* the one he was born with */
{
    static const uint8_t AT[8] = { 0, 1, 2, 5, 6, 7, 8, 9 };
    uint32_t h = 7;
    for (int i = 0; i < 8; i++) h = (h * 31u + g->path[AT[i]]) & 0xFFFFu;
    return h | ((g->shiny & 2) && (g->path[4] & 128) ? (uint32_t)(g->path[4] >> 5 & 3) << 16 : 0u);
}
/* the four knobs at the right, for nobody to explain: his voice | how big he is | wobble | crunchy one way, far away the other. Written by
 * the main loop; the interrupt reads the last three */
#define TWISTMAX 8
static volatile int32_t twist[4];
static uint32_t toy_t;
static int32_t sway, tone = 256, crunch_n, crunch_l, crunch_r;

/* sing syllables from..to-1 of syl on one note, in `frames`. only: just the vowel, carried on */
static void utter(const Syl *syl, int from, int to, int only, int note, int32_t frames, int32_t vel, int who)
{
    const Singer *const S = &VOX[who];
    SW.who = who;
    while (note > S->lo + 12) note -= 12;
    while (note < S->lo) note += 12;
    if (S->hop==1 && (SW.nth++ & 1u)) note += 12;
    const int32_t each = idiv(frames, to - from);
    int32_t n = 0;
    for (int s = from; s < to; s++) {
        const Syl *P = &syl[s];
        const int32_t at = n, most = each * 3 / 5;
        int first = 0;
        int32_t fixed = 0, rest = each;
        while (first < P->n && P->p[first] >= NVOWEL) first++;
        for (int k = 0; k < P->n && n < 22; k++) {
            const int p = P->p[k];
            if (only && k != first && p >= NVOWEL) continue;
            if (PH[p][9]) { SW.seg[n] = (uint8_t)p; SW.shut[n] = 1; SW.len[n++] = 42 * MSF; fixed += 42 * MSF; }
            SW.seg[n] = (uint8_t)p; SW.shut[n] = 0; SW.len[n] = k == first ? -1 : (p < NVOWEL ? 90 : PH[p][8]) * MSF;
            if (k != first) fixed += SW.len[n];
            n++;
        }
        const int32_t z = fixed > most ? idiv(most * 256, fixed) : 256;
        for (int32_t k = at; k < n; k++) if (SW.len[k] >= 0) { SW.len[k] = (SW.len[k] * z) >> 8; rest -= SW.len[k]; }
        for (int32_t k = at; k < n; k++) if (SW.len[k] < 0) SW.len[k] = rest;
    }
    SW.n = n; SW.i = 0; SW.left = SW.len[0]; SW.want = (int32_t)INC[note];
    if (!SW.on || !S->gl) SW.inc = SW.want;
    const int32_t g = (vel * 430 * S->lv) >> 8;
    SW.g = g < 32000 ? g : 32000;
    if (!only) { SW.sc = S->sc; SW.t = 0; }
    SW.on = 1;
}
static void hush_words(void) { if (SW.on) { if (SW.i < 1) SW.i = 1; SW.n = SW.i; SW.left = 0; } }

/* which notes of a song carry words: two of his parts and his guest's (nonsense), his own tune (a verse), the quiet theme and the last chorus (the title), the last slow line (a
 * coda), and goodbye. Worked out from the song, so old ones sing the same again */
typedef struct { uint16_t t; uint8_t note, d, part, from, to, only, who; } Sung;
static Sung sung_on[7 * 32 + 1];
static int32_t nsung, sung_at;
static Syl lyric[6][8];                              /* verse, title, coda, goodbye, his nonsense, his guest's */
static int lyric_add(Syl *to, int n, const Syl *s, int k) { for (int i = 0; i < k && n < 8; i++) to[n++] = s[i]; return n; }

/* ---------- the song player ---------- */
static struct { const Song *song; int32_t i, drum_i, tf; volatile int32_t tick, frac; volatile uint8_t on, done, mute, join; uint32_t mask; int32_t soft; } seq;   /* mute: you are playing in the gap he left, so he keeps quiet there. join: he comes in exactly where your loop ends */
static volatile uint8_t jam_on;                      /* he is answering you: his own tune steps back */
#ifndef GUY_ON_EVENT
#define GUY_ON_EVENT(e) ((void)0)                    /* called in the audio interrupt */
#endif
/* the twelve buttons are a drum kit, and so are the keys while he wants a beat. The ten drums: kick, snare, hat, open hat, clap, rim, high
 * tom, low tom, crash, and him saying "uh". Voice, note, loudness, how many sixteenths */
#define NDRUM 10
static const uint8_t DRUMS[NDRUM][4] = { { KICK, 36, 52, 4 }, { SNARE, 55, 44, 3 }, { SHAKE, 60, 28, 1 }, { SHAKE, HAT_OPEN, 28, 2 }, { SNARE, 62, 44, 3 },
    { SNARE, 70, 32, 3 }, { KICK, 52, 42, 3 }, { KICK, 43, 46, 3 }, { SHAKE, 63, 36, 16 }, { SNARE, 71, 50, 3 } };
static volatile int32_t uh_note = 48;                /* what note he says it on: his home */
static void strike(int v, int n, int vel, int32_t frames)   /* in the audio interrupt */
{
    static const Syl UH = { 1, { UH_SOUND } };
    if (v == SNARE && n == 71) { if (SW.on != 1) utter(&UH, 0, 1, 0, uh_note, frames < 9000 ? frames : 9000, vel, 0); return; }
    const int p = v == SNARE ? (n == 62 ? CLAP : n == 70 ? RIM : v) : v == KICK && n > 40 ? TOM : v == SHAKE && n == 63 ? CRASH : v;
    if(seq.on&&!seq.join&&!seq.song->loop&&band28&&!fast_waltz){
        int key=p==KICK?0:p==SNARE?1:p==SHAKE?(n==HAT_OPEN?3:2):p==CLAP?4:p==RIM?5:p==TOM?(n==52?6:7):8;
        play_note(p,key,vel,frames,-1,0,4);return;
    }
    if (p == CLAP) for (int i = 1; i < 3; i++) voice_on(CLAP, n, vel >> 1, 700, -1, i * 448);
    voice_on(p, n, vel, frames, -1, 0);
}
/* your two bars, round and round. grid: a bit for each drum, for each sixteenth. skip: you just struck it yourself, so not twice (only the
 * interrupt touches it, but for a new loop). fired: counts every stroke, for the eyes */
static struct { volatile int32_t tick, frac, wait, lap; int32_t tf; volatile uint8_t on, last, click, fired[NDRUM]; volatile uint16_t grid[32]; uint16_t skip[32]; } dl = { .tf = 6000 };
static void drum_run(void)                           /* 32 frames */
{
    if (dl.wait > 0) { dl.wait = dl.wait - 32; return; }
    const int32_t t = dl.tick;
    if (dl.frac == 0) {
        const uint32_t m = (uint32_t)dl.grid[t] & ~(uint32_t)dl.skip[t];
        dl.skip[t] = 0;
        for (int d = 0; d < NDRUM; d++) if (m >> d & 1u) { dl.fired[d] = (uint8_t)(dl.fired[d] + 1u); strike(DRUMS[d][0], DRUMS[d][1], DRUMS[d][2] + (t & 7 ? 0 : 5), DRUMS[d][3] * dl.tf); }
        if (dl.click && !(t & 3)) voice_on(RIM, 70, t & 15 ? 13 : 20, 700, -1, 0);
    }
    const int32_t f = dl.frac + 32;
    if (f < dl.tf) { dl.frac = f; return; }
    dl.frac = 0;
    if (t < 31) { dl.tick = t + 1; return; }
    dl.tick = 0; dl.lap = dl.lap + 1;
    if (dl.last) dl.on = 0;
}
typedef struct { int32_t tick, frac, wait, lap; } LoopAt;
static LoopAt loop_at(void)                          /* where the loop is, for the main loop: all four from the same moment */
{
    LoopAt a;
    do { a.tick = dl.tick; a.frac = dl.frac; a.wait = dl.wait; a.lap = dl.lap; } while (a.tick != dl.tick || a.frac != dl.frac || a.wait != dl.wait || a.lap != dl.lap);
    return a;
}
static int32_t step_len(void) { return (dl.tf + 31) & ~31; }   /* frames: a sixteenth */
static int32_t loop_left(void) { const LoopAt a = loop_at(); return a.wait + (32 - a.tick) * step_len() - a.frac; }   /* and to the end of this lap */
#define EL 12600                                     /* the echo: one line at half rate (25 KB, pool) */
static int32_t elen = 7000;

static int32_t tick_frames(const Song *s, int32_t tick)
{
    const int32_t base = s->beat * 11025 / 1000, over = s->duel ? 0 : tick - (s->bars - 4) * 16;
    if (s->loop == 1) return base;                             /* a 1.1.1 song: straight to the end */
    if (s->loop == 2 && tick < 32) return base;                /* your loop rolls into the song without a seam */
    const Layout *l=layout_of(s); if(l)return style_tick(s,tick,base,over,l);
    if (over > 0) return base + ((base * over) >> 8);          /* he slows down at the end */
    return s->swing ? base + ((base * (tick & 1 ? -s->swing : s->swing)) >> 8) : base;   /* swing: long, short, long, short */
}
static int lyric_title(const char *s)                /* how many syllables; 0 = it has a word from before he could speak */
{
    int n = 0;
    for (;;) {
        int w = 0, k = 0;
        for (; w < N_SPELL; w++) { const char *a = SPELL[w].word; for (k = 0; a[k] && a[k] == s[k]; k++) {} if (!a[k] && (!s[k] || s[k] == ' ')) break; }
        if (w == N_SPELL) return 0;
        n = lyric_add(lyric[1], n, SPELL[w].s, SPELL[w].n); s += k;
        if (!*s++) return n;
    }
}
static void words_for(const Song *s)
{
    const int n = s->bars >> 1, lot = n == 24;
    uint32_t h = 7;
    nsung = sung_at = 0;
    if (s->duel) {                                             /* the voice round at the tournament: each in his own nonsense */
        int at[2] = { 0, 0 };
        if (s->duel != 3) return;
        lyric_add(lyric[4], 0, vox_now[0].say, vox_now[0].nsay); lyric_add(lyric[5], 0, vox_now[1].say, vox_now[1].nsay);
        for (int i = 0; i < s->n && nsung < (int32_t)(sizeof sung_on / sizeof *sung_on); i++) {
            const uint32_t e = s->ev[i];
            const int w = EV_VOICE(e) == LEAD ? 0 : EV_VOICE(e) == MATE ? 1 : 2;
            if (w > 1) continue;
            const int k = at[w]++ % vox_now[w].nsay;
            sung_on[nsung++] = (Sung){ (uint16_t)EV_TICK(e), (uint8_t)EV_NOTE(e), (uint8_t)EV_DUR(e), (uint8_t)(4 + w), (uint8_t)k, (uint8_t)(k + 1), 0, (uint8_t)w };
        }
        return;
    }
    const Layout *layout=layout_of(s);
    if (layout ? n!=layout->n : n != 21 && n != 24 && !(s->form >> 4)) return;
    uint8_t left[21];
    const int nleft = !layout && s->form ? plain_cells(s->form >> 4, left) : 0;      /* a short one: which cells it still has */
    for (const char *c = s->title; *c; c++) h = (h * 31u + (uint8_t)*c) & 0xFFFFu;
    lyric_add(lyric[0], 0, VERSE[h % N_VERSE], 4); lyric_add(lyric[2], 0, CODA[(h >> 4) % N_CODA], 4); lyric_add(lyric[3], 0, GOODBYE, 2);
    const int title = lyric_title(s->title);
    lyric_add(lyric[4], 0, vox_now[0].say, vox_now[0].nsay); lyric_add(lyric[5], 0, vox_now[1].say, vox_now[1].nsay);
    static const uint8_t COMES[2][3] = { { 16, 18, 0 }, { 18, 19, 21 } };
    int visit = 0;                                             /* where his guest sings */
    for (int c = 0; c < 2 + lot && !visit; c++) {
        int k = 0;
        for (int i = 0; i < s->n; i++) k += (int)(EV_TICK(s->ev[i]) >> 5) == cell_at(left, nleft, COMES[lot][c]) && EV_VOICE(s->ev[i]) == MATE && (EV_VEL(s->ev[i]) & 1u);
        if (k > 2 && !(nleft && COMES[lot][c] == 18)) visit = COMES[lot][c];      /* in a short song that cell has the title */
    }
    /* cell, words, how many, whose notes: 0 his tune, 1 his second part, 2 his guest; then 1 if it is only nonsense, round and round */
    struct { int cell, part, S, mate, scat; } parts[7] = { { 2, 4, vox_now[0].nsay, 0, 1 }, { 5, 4, vox_now[0].nsay, 0, 1 }, { 9, 0, 4, 0, 0 }, { lot ? 12 : 11, 1, title, 0, 0 },
        { visit, 5, visit ? vox_now[1].nsay : 0, 2, 1 }, { lot ? 21 : 18, 1, title, 1, 0 }, { nleft ? 19 : n - 2, 2, 4, 0, 0 } };
    if (nleft) for (int p = 0; p < 7; p++) parts[p].cell = cell_at(left, nleft, parts[p].cell);
    if(layout){
        int first=find_cell(layout,"abcr",0,0),last=find_cell(layout,"TH",layout->mark,1);
        parts[0].cell=first; parts[1].cell=find_cell(layout,"abcr",first+1,0);
        parts[2].cell=find_cell(layout,"h",0,0); parts[3].cell=find_cell(layout,"s",0,0);
        parts[4].cell=-1; parts[4].S=vox_now[1].nsay;
        parts[5].cell=last; parts[6].cell=find_cell(layout,"vq",0,1);
        uint8_t cnt[32]={0};
        for(int j=0;j<s->n;j++){
            uint32_t e=s->ev[j]; int q=EV_TICK(e)>>5;
            if(q<n&&EV_VOICE(e)==MATE&&(e&1)&&++cnt[q]>2){if(q!=last)parts[4].cell=q;break;}
        }
    }
    for (int p = 0; p < 7; p++) {
        const int S = parts[p].S, at = nsung, mate = parts[p].mate;
        if (!S) continue;
        for (int i = 0; i < s->n; i++) {
            const uint32_t e = s->ev[i], l = EV_VEL(e), v = EV_VOICE(e);
            if ((int)(EV_TICK(e) >> 5) != parts[p].cell) continue;
            if (mate == 2 ? v != MATE || !(l & 1u) : mate ? v != MATE || (l & 1u) || l <= 30 : v != LEAD || l <= 30) continue;
            if (nsung > at && sung_on[nsung - 1].t == EV_TICK(e)) continue;
            sung_on[nsung++] = (Sung){ (uint16_t)EV_TICK(e), (uint8_t)EV_NOTE(e), (uint8_t)EV_DUR(e), (uint8_t)parts[p].part, 0, 0, 0, (uint8_t)(mate >> 1) };
        }
        const int N = nsung - at, whole = N >= S ? N / S * S : 0;
        for (int i = 0; i < N; i++) {
            Sung *q = &sung_on[at + i];
            if (i + 1 < N) q->d = (uint8_t)(q[1].t - q->t); else if (q->d < 4) q->d = 4;
            if (parts[p].scat) { if (q->d > 12) q->d = 12; q->from = (uint8_t)(i % S); q->to = (uint8_t)(q->from + 1); }
            else if (!whole) { q->from = (uint8_t)(i * S / N); q->to = (uint8_t)((i + 1) * S / N); }
            else if (i < whole) { q->from = (uint8_t)(i % S); q->to = (uint8_t)(q->from + 1); }
            else { q->from = (uint8_t)(S - 1); q->to = (uint8_t)S; q->only = 1; }
        }
    }
    if(layout)for(int i=1;i<nsung;i++){
        Sung x=sung_on[i];int j=i;while(j && sung_on[j-1].t>x.t){sung_on[j]=sung_on[j-1];j--;}sung_on[j]=x;
    }
    const int fin=layout?layout->fin:0,bye=fin>16?fin:16;
    const uint32_t z = (uint32_t)(s->bars - 2) * 16u;
    for (int i = 0; i < s->n; i++) if (EV_TICK(s->ev[i]) == z+fin && EV_VOICE(s->ev[i]) == LEAD) { sung_on[nsung++] = (Sung){ (uint16_t)(z + bye), (uint8_t)EV_NOTE(s->ev[i]), 14, 3, 0, 2, 0, 0 }; break; }
}
static void seq_cue(const Song *s, int join)         /* while seq.on is 0 */
{
    seq.join = (uint8_t)join; uh_note = 48 + s->key;
    if (!join) SW.on = 0;
    cue_band(s);
    words_for(s);
    const int32_t three = s->beat * 11025 / 1000 * 3 / 2;
    seq.song = s; seq.i = seq.drum_i = 0; seq.mask = 1023; seq.soft = 0; seq.tick = 0; seq.frac = 0; seq.done = 0; seq.mute = 0;
    elen = three < EL ? three : EL;                            /* three sixteenths, at half rate */
}
static void seq_start(const Song *s) { seq.on = 0; seq_cue(s, 0); seq.on = 1; }
static void seq_stop(void)
{
    seq.on = 0; hush_words();
    for (int i = 0; i < NVOICE; i++) if (V[i].on && V[i].left > 0) { V[i].stage = 2; V[i].left = 0; }
}
static int played_on(const Song *s, int v, uint32_t cell)      /* what a part of a song is played on */
{
    if (v == LEAD) { const int a = s->ages[cell & 31u]; return !(a & 8) && (s->inst == 1 || s->inst == 4) ? (s->inst == 1 ? KAZOO : THEREMIN) : MY_VOICE + (a & 7); }
    const Layout *l=layout_of(s); if(l && v>=PAD && v<=BELL)return style_patch(s,v,cell,l);
    if (v == PAD) return s->inst == 2 ? ORGAN : s->style == 5 ? SQUEEZE : s->style == 7 ? GUITAR : PAD;
    return v == BELL ? (s->inst == 3 ? STEEL : s->style == 8 ? SQUARE : BELL) : v;
}
static void seq_run(void)
{
    const Song *s = seq.song;
    const int32_t tick = seq.tick;
    if (!seq.frac) seq.tf = tick_frames(s, tick); /* once per tick, not every 32 frames */
    const int32_t tf = seq.tf;
    int word = 0;
    if (seq.frac == 0) {
        if (!tick) SW.nth = 0;
        while (sung_at < nsung && sung_on[sung_at].t < tick) sung_at++;
        if (sung_at < nsung && sung_on[sung_at].t == tick) { const Sung *q = &sung_on[sung_at++]; utter(lyric[q->part], q->from, q->to, q->only, q->note, q->d * tf, 48, q->who); word = 1; }
    }
    if (seq.frac == 0) while (seq.i < s->n && (int32_t)EV_TICK(s->ev[seq.i]) <= tick) {
        const uint32_t e = s->ev[seq.i++], cell = EV_TICK(e) >> 5;
        const int v = (int)EV_VOICE(e), n = (int)EV_NOTE(e), vel = (int)EV_VEL(e);
        if (v == LEAD && seq.mute && s->solo && cell - s->solo < 2u) continue;
        if (IS_MARK(e)) { seq.mask = EV_NOTE(e) | (EV_DUR(e) & 7u) << 7; seq.soft = (int32_t)(EV_DUR(e) >> 3); continue; }
        const int p = v == MATE ? (vel & 1 ? GUEST_VOICE : MY_VOICE + (s->ages[31] & 7)) : played_on(s, v, cell);
        if (v == SNARE || v == KICK || v == SHAKE) strike(v, n, vel, (int32_t)EV_DUR(e) * tf);
        else play_note(p, n, (word && (v == LEAD || v == MATE)) || (jam_on && v == LEAD) ? vel >> 1 : vel, (int32_t)EV_DUR(e) * tf, -1, 0, v>=PAD&&v<=BELL?v:0);   /* the words are in front, the tune under them */
        GUY_ON_EVENT(e);
    }
    /* A recorded kit occupies only the first two bars in the event list.
     * Repeat just those drums, keeping the song tail free for releases. */
    if (s->loop && !seq.frac && tick >= 32 && tick < s->bars * 16) {
        const uint32_t t = tick & 31;
        if (!t) seq.drum_i = 0;
        while (seq.drum_i < s->n && EV_TICK(s->ev[seq.drum_i]) <= t) {
            uint32_t e = s->ev[seq.drum_i++];
            int v = EV_VOICE(e);
            if ((v != KICK && v != SNARE && v != SHAKE) || IS_MARK(e)) continue;
            if (s->loop == 2) {
                int d = 0;
                while (d < NDRUM && (DRUMS[d][0] != v || DRUMS[d][1] != EV_NOTE(e))) d++;
                if (d == NDRUM || !(seq.mask >> d & 1u)) continue;
            }
            const int vel = (int)EV_VEL(e) - seq.soft * 2;
            strike(v, EV_NOTE(e), vel > 6 ? vel : 6, EV_DUR(e) * tf);
            GUY_ON_EVENT(e | ((uint32_t)(tick - t) << 22));
        }
    }
    const int32_t f = seq.frac + 32;
    seq.frac = f < tf ? f : 0;
    if (f >= tf) { seq.tick = tick + 1; if (tick + 1 >= s->bars * 16 + 8) { seq.on = 0; seq.done = 1; } }
}

/* ---------- the sound ---------- */
#define RL0 1801
#define RL1 2467
#define RL2 3187
#define RL3 3923
static int16_t rb0[RL0] GUY_POOL, rb1[RL1] GUY_POOL, rb2[RL2] GUY_POOL, rb3[RL3] GUY_POOL, eb[EL] GUY_POOL;
static int16_t ap1[223], ap2[367];
static int32_t rp0, rp1, rp2, rp3, rd0, rd1, rd2, rd3, a1, a2, lim = 4096;
static int32_t ep, elp, e1, e2;
static uint32_t nz = 12345;
static struct { int32_t l, r, wet, ech; } bus[32];             /* side by side, so a voice needs one pointer; l and r become the mix */

static inline uint32_t noise(uint32_t z) { z ^= z << 13; z ^= z >> 17; z ^= z << 5; return z; }

#include "guy_models.h"
static void render_voice(Voice *v)
{
    const Patch *P = &PATCH[v->p];
    const int32_t w = P->w, e = P->e;
    if (v->left > 0) { v->left -= 32; if (v->left <= 0) { v->left = 0; v->stage = 2; } }
    if (v->stage == 0) { v->env += P->at; if (v->env >= 8388607) { v->env = 8388607; v->stage = 1; } }
    else if (v->stage == 1) v->env = P->su + ((((v->env - P->su) >> 8) * (v->p == SHAKE && v->note == HAT_OPEN ? 32600 : P->de)) >> 7);
    else v->env = ((v->env >> 8) * (fast_waltz&&P->re>32300?32300:P->re)) >> 7;
    v->mi = (v->mi * P->id) >> 15; v->t++;
    int32_t want = ((v->env >> 8) * v->g) >> 15;
    if (v->p == PAD) want -= (want * duck) >> 9;               /* half of it, for a moment */
    const int32_t a0 = v->amp, da = want - a0;
    v->amp = want;
    int32_t amp = a0 * 32;                                     /* glides there over the 32 frames */
    if (P->k == 1) {
        int32_t last = (int32_t)v->ph;
        uint32_t z = nz;
        const int32_t wide = P->wd != 0;
        for (int i = 0; i < 32; i++) {
            z = noise(z);
            const int32_t x = (int32_t)z >> 17, s = ((x - last) * (amp >> 5)) >> 15;
            last = x; amp += da; bus[i].l += s; bus[i].r += wide & i ? -s : s; bus[i].wet += (s * w) >> 15; bus[i].ech += (s * e) >> 8;
        }
        nz = z; v->ph = (uint32_t)last;
    } else if (P->k == 2) {                          /* noise, and a drum skin under it that dies sooner (mi) */
        uint32_t ph = v->ph, z = nz;
        const uint32_t inc = v->inc;
        const int32_t mi = v->mi;
        for (int i = 0; i < 32; i++) {
            z = noise(z);
            const int32_t s = ((((int32_t)z >> 17) + ((SIN[ph >> 22] * mi) >> 15)) * (amp >> 5)) >> 15;
            bus[i].l += s; bus[i].r += s; bus[i].wet += (s * w) >> 15; ph += inc; amp += da;
        }
        nz = z; v->ph = ph;
    } else {
        if (P->k == 3) v->inc = INC[v->note] + ((v->inc - INC[v->note]) >> 8) * 247u;
        /* once a block: slide into the note, then vibrato, easing in after a fifth of a second */
        int32_t bent = P->k ? 0 : sway, mi = v->mi;
        if (v->sc) { bent = -v->sc; v->sc = (v->sc * 246) >> 8; }
        if (P->vb && v->t > 260) { const int32_t in = v->t - 260; bent += (((SIN[(v->t * P->vs) & 1023] * P->vb) >> 15) * (in < 256 ? in : 256)) >> 8; }
        if (P->wb) mi += (((SIN[(v->t + (v->note << 5)) & 1023] * P->wb) >> 15) * mi) >> 8;
        if (tone != 256 && !P->k) { mi = (mi * tone) >> 8; if (mi > 60000) mi = 60000; }
        const uint32_t inc = v->inc + (v->inc >> 12) * (uint32_t)bent, minc = v->minc + (v->minc >> 12) * (uint32_t)bent;
        const int32_t fb = P->fb;
        uint32_t ph = v->ph, mp = v->mp;
        int32_t lm = v->lm;
        if (P->l2) {
            const int32_t wl = P->wd >> 1, g2 = P->l2, l1 = (v->l * (128 + wl)) >> 7, r1 = (v->r * (128 - wl)) >> 7,
                l2 = (((v->l * (128 - wl)) >> 7) * g2) >> 8, r2 = (((v->r * (128 + wl)) >> 7) * g2) >> 8;
            const uint32_t inc2 = v->inc2 + (v->inc2 >> 12) * (uint32_t)bent;
            uint32_t p2 = v->ph2;
            for (int i = 0; i < 32; i++) {
                lm = SIN[(mp + (uint32_t)(lm * fb)) >> 22];
                const uint32_t m = (uint32_t)((lm * mi) >> 15) << 16;
                const int32_t a = amp >> 5, x = (SIN[(ph + m) >> 22] * a) >> 15, y = (SIN[(p2 + m) >> 22] * a) >> 15, s = x + ((y * g2) >> 8);
                bus[i].l += (x * l1 + y * l2) >> 7; bus[i].r += (x * r1 + y * r2) >> 7; bus[i].wet += (s * w) >> 15; bus[i].ech += (s * e) >> 8;
                amp += da; ph += inc; p2 += inc2; mp += minc;
            }
            v->ph2 = p2;
        } else {
            const int32_t l = v->l, r = v->r;
            for (int i = 0; i < 32; i++) {
                lm = SIN[(mp + (uint32_t)(lm * fb)) >> 22];
                const int32_t x = (SIN[(ph + ((uint32_t)((lm * mi) >> 15) << 16)) >> 22] * (amp >> 5)) >> 15;
                bus[i].l += (x * l) >> 7; bus[i].r += (x * r) >> 7; bus[i].wet += (x * w) >> 15; bus[i].ech += (x * e) >> 8;
                amp += da; ph += inc; mp += minc;
            }
        }
        v->ph = ph; v->mp = mp; v->lm = lm;
    }
    if (v->env < 6000 && (v->stage == 2 || (v->stage == 1 && P->su == 0))) v->on = 0;
}

static int32_t ease(int32_t d, int32_t step) { return step ? step : d > 0 ? 1 : d < 0 ? -1 : 0; }
#include "guy_singing.h"
static void sing_block(void)                         /* 32 frames, added to the mix */
{
    if (!SW.on) return;
    while (SW.left <= 0) {
        if (++SW.i >= SW.n) { SW.on = SW.a[0] + SW.a[1] + SW.hiss > 6 ? 2 : 0; SW.i = SW.n; break; }
        SW.left += SW.len[SW.i];
    }
    SW.left -= 32;
    const int gone = SW.i >= SW.n, shut = gone ? 1 : SW.shut[SW.i];
    const int16_t *H = PH[SW.seg[gone ? SW.n - 1 : SW.i]];
    if (gone) SW.left = 0;
    const Singer *const S = &VOX[SW.who];
    const int32_t big = twist[1], th = (S->th * (256 + big * (big > 0 ? 14 : 11))) >> 8;
    for (int k = 0; k < 3; k++) {
        if (H[k]) { const int32_t d = ((H[k] * th) >> 8) - SW.f[k]; SW.f[k] += ease(d, d >> S->sl); }
        const int32_t d = (gone ? 0 : ((shut ? (k ? 0 : H[3] >> 2) : H[3 + k]) * S->vo) >> 8) - SW.a[k];
        SW.a[k] += ease(d, (d * 3) >> 4);
    }
    const int32_t air = H[6] ? 0 : S->br, dh = (shut ? 0 : H[7] > air ? H[7] : air) - SW.hiss;
    SW.hiss += ease(dh, dh >> 1);
    if (H[6]) SW.hf = H[6]; else if (S->br) SW.hf = SW.f[1] + 500;
    SW.t++;
    if (S->gl) SW.inc += (SW.want - SW.inc) >> S->gl;
    SW.sc = (SW.sc * 248) >> 8;
    const int32_t bent = sway - SW.sc + ((((SIN[((SW.t * S->vs) >> 4) & 1023] * S->vd) >> 15) * (SW.t < 256 ? SW.t : 256)) >> 8), step = (SW.inc + (SW.inc >> 12) * bent)*(S->hop==2&&SW.t>96&&SW.t<178?2:1);
    const int32_t lfo = SIN[((SW.t * S->ts) >> 4) & 1023], less = !S->tr ? 0 : S->sq ? (lfo < 0 ? S->tr : 0) : ((32767 - lfo) * S->tr) >> 16;
    const int32_t g0 = SW.am, dg = ((SW.g * (256 - less)) >> 8) - g0;
    SW.am = g0 + dg;
    if(S->engine){sing28(S,th,SW.seg[gone?SW.n-1:SW.i],step,g0,dg);return;}
    throat.engine=0;
    const uint32_t i1 = (uint32_t)SW.f[0] * HZ, i2 = (uint32_t)SW.f[1] * HZ, i3 = (uint32_t)SW.f[2] * HZ, ih = (uint32_t)SW.hf * HZ, inc = (uint32_t)step, inc2 = (uint32_t)(step >> 8) * (uint32_t)S->tw;
    const int32_t b0 = SW.a[0], b1 = SW.a[1], b2 = SW.a[2], hiss = SW.hiss, weak = 256 - S->fry, cr = S->cr;
    const int two = S->tw != 0;                                /* a second throat */
    uint32_t ph = SW.ph, p1 = SW.p1, p2 = SW.p2, p3 = SW.p3, pn = SW.pn, odd = SW.odd, ph2 = SW.ph2, p4 = SW.p4, p5 = SW.p5;
    for (int i = 0; i < 32; i++) {
        const uint32_t q = ph + inc;
        if (q < ph) { p1 = p2 = p3 = 0; odd ^= 1u; }           /* the throat is struck again */
        ph = q;
        int32_t x = (SIN[p1 >> 22] * b0 + SIN[p2 >> 22] * b1 + SIN[p3 >> 22] * b2) >> 9;
        x = (x * ((int32_t)(65535u - (q >> 16)) >> 1)) >> 15;
        p1 += i1; p2 += i2; p3 += i3;
        if (odd) x = (x * weak) >> 8;
        if (two) {
            const uint32_t q2 = ph2 + inc2;
            if (q2 < ph2) p4 = p5 = 0;
            ph2 = q2;
            const int32_t y = (SIN[p4 >> 22] * b0 + SIN[p5 >> 22] * b1) >> 9;
            x = (x * 3 >> 2) + ((y * ((int32_t)(65535u - (q2 >> 16)) >> 1)) >> 16); p4 += i1; p5 += i2;
        }
        if (hiss > 0) {
            if (!(i & 3)) { nz = noise(nz); SW.hold = (int32_t)nz >> 17; }
            x += (((SIN[pn >> 22] * SW.hold) >> 15) * hiss) >> 8; pn += ih;
        }
        if (cr) { if (++SW.hc >= cr) { SW.hc = 0; SW.hx = x; } else x = SW.hx; }
        const int32_t s = (x * (g0 + ((dg * i) >> 5))) >> 15;
        bus[i].l += s; bus[i].r += s; bus[i].wet += s >> 3; bus[i].ech += s >> 2;
    }
    SW.ph = ph; SW.p1 = p1; SW.p2 = p2; SW.p3 = p3; SW.pn = pn; SW.odd = odd; SW.ph2 = ph2; SW.p4 = p4; SW.p5 = p5;
}

static void echo_line(int32_t back)                          /* heard left after two sixteenths and right after three; duller every time round */
{
    const int32_t len = elen, third = len * 2 / 3;
    int32_t far = ep - len, near = ep - third;
    if (far < 0) far += EL;
    if (near < 0) near += EL;
    for (int i = 0; i < 32; i += 2) {
        const int32_t f = eb[far], g = eb[near];
        elp += ((f - elp) * 15000) >> 15;
        eb[ep] = (int16_t)c16(((bus[i].ech + bus[i + 1].ech) >> 1) + ((elp * back) >> 15));
        if (++ep == EL) ep = 0;
        if (++far == EL) far = 0;
        if (++near == EL) near = 0;
        bus[i].l += (g + e1) >> 1; bus[i + 1].l += g; bus[i].r += (f + e2) >> 1; bus[i + 1].r += f;
        bus[i].wet += f >> 3; bus[i + 1].wet += f >> 3; e1 = g; e2 = f;
    }
}

static void reverb(void)
{
    for (int i = 0; i < 32; i++) {
        int32_t x = c16(bus[i].wet), d, y;
        d = ap1[a1]; y = c16(d - (x >> 1)); ap1[a1] = (int16_t)c16(x + (y >> 1)); if (++a1 == 223) a1 = 0; x = y;
        d = ap2[a2]; y = c16(d - (x >> 1)); ap2[a2] = (int16_t)c16(x + (y >> 1)); if (++a2 == 367) a2 = 0; x = y >> 1;
        rd0 += ((rb0[rp0] - rd0) * 18000) >> 15;
        rd1 += ((rb1[rp1] - rd1) * 18000) >> 15;
        rd2 += ((rb2[rp2] - rd2) * 18000) >> 15;
        rd3 += ((rb3[rp3] - rd3) * 18000) >> 15;
        int32_t p = rd0 + rd1, q = rd0 - rd1, r = rd2 + rd3, t = rd2 - rd3;
        rb0[rp0] = (int16_t)c16(x + (((p + r) * 14000) >> 15)); if (++rp0 == RL0) rp0 = 0;
        rb1[rp1] = (int16_t)c16(x + (((q + t) * 14000) >> 15)); if (++rp1 == RL1) rp1 = 0;
        rb2[rp2] = (int16_t)c16(x + (((p - r) * 14000) >> 15)); if (++rp2 == RL2) rp2 = 0;
        rb3[rp3] = (int16_t)c16(x + (((q - t) * 14000) >> 15)); if (++rp3 == RL3) rp3 = 0;
        bus[i].l = ((bus[i].l + rd0 + rd2) * 12) >> 4; bus[i].r = ((bus[i].r + rd1 + rd3) * 12) >> 4;
    }
}

/* adds n frames to out, L R L R */
static void synth_audio(int32_t *out, uint32_t n)
{
    for (uint32_t b = 0; b < n; b += 32) {
        const int looping = dl.on;
        if (looping) drum_run();
        if (seq.on && !(seq.join && looping)) { seq.join = 0; seq_run(); }
        for (int i = 0; i < 32; i++) bus[i].l = bus[i].r = bus[i].ech = bus[i].wet = 0;
        duck = (duck * 251) >> 8;
        const int32_t big = twist[1], wob = twist[2], last = twist[3], grit = -last, far = last > 0 ? last : 0;
        tone = 256 + big * (big > 0 ? 44 : 27); toy_t++;
        sway = wob ? (SIN[((toy_t * (wob < 0 ? 89u : 11u)) >> 4) & 1023] * (wob < 0 ? -wob * 13 : wob * 24)) >> 15 : 0;      /* nervous one way, seasick the other */
        for (int i = 0; i < NVOICE; i++) {
            if (!V[i].on) continue;
            if (V[i].wait > 0) { V[i].wait -= 32; continue; }
            if(V[i].ins.model)render_model(&V[i],big);else render_voice(&V[i]);
        }
        sing_block();
        if (far) for (int i = 0; i < 32; i++) { const int32_t m = ((bus[i].l + bus[i].r) * far) >> 6; bus[i].ech += m; bus[i].wet += m; }
        echo_line(13000 + far * 1100);
        reverb();
        if (grit > 0) {                              /* crunchy: each sample held for a while, and rounded */
            static const uint8_t HOLDS[TWISTMAX + 1] = { 1, 2, 3, 4, 5, 6, 8, 10, 13 };
            const int32_t h = HOLDS[grit], half = 1 << (1 + grit), mask = -(half * 2);
            for (int i = 0; i < 32; i++) {
                if (++crunch_n >= h) { crunch_n = 0; crunch_l = (bus[i].l + half) & mask; crunch_r = (bus[i].r + half) & mask; }
                bus[i].l = crunch_l; bus[i].r = crunch_r;
            }
        }
        /* the limiter: drops at once when a fistful of keys is too loud, comes back slowly */
        int32_t top = 1;
        for (int i = 0; i < 32; i++) {
            int32_t l = bus[i].l < 0 ? -bus[i].l : bus[i].l, r = bus[i].r < 0 ? -bus[i].r : bus[i].r;
            if (l > top) top = l;
            if (r > top) top = r;
        }
        int32_t want = top > 29000 ? 29000 * 4096 / top : 4096, g0 = lim;
        /* Only new bands: cap the starting gain when the old ramp would clip. */
        if(band28 && top>32400 && (uint32_t)top*g0>32400u*4096)g0=32400*4096/top;
        int32_t back = g0 + ((4096 - g0) >> 9) + 1;
        int32_t dg = (want < back ? want : back) - g0;
        lim = g0 + dg;
        for (int i = 0; i < 32; i++) {
            int32_t g = g0 + ((dg * (i + 1)) >> 5);
            *out++ += c16((bus[i].l * g) >> 12);
            *out++ += c16((bus[i].r * g) >> 12);
        }
    }
}
#endif
