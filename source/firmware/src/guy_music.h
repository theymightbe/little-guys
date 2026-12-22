/* SPDX-License-Identifier: GPL-3.0-only */
/* Little guy: what he hears, how he grows, how he composes, how a song is saved.
 * A port of Part 1 of the browser prototype. The order of the rnd() calls is part of the result: keep it. */
#ifndef GUY_MUSIC_H
#define GUY_MUSIC_H
#include "guy_synth.h"
#include "guy_tunes.h"

#define MAXN 32
#define MAXPH 3                                                /* baby, youth and adult each get one */
#define LIFT 2                                                 /* semitones the last chorus goes up */

static uint32_t guy_rs = 1;
static uint32_t rnd(uint32_t n) { guy_rs ^= guy_rs << 13; guy_rs ^= guy_rs >> 17; guy_rs ^= guy_rs << 5; return guy_rs % n; }
static void seed(uint32_t s) { guy_rs = (s ^ 0x9E3779B9u) * 0x85EBCA6Bu; if (!guy_rs) guy_rs = 1; for (int i = 0; i < 8; i++) rnd(2); }
static inline int32_t mini(int32_t a, int32_t b) { return a < b ? a : b; }
static inline int32_t maxi(int32_t a, int32_t b) { return a > b ? a : b; }
static inline int32_t absi(int32_t a) { return a < 0 ? -a : a; }
#include "guy_looks.h"

/* what can be won at the tournament: PRIZES[level][win] = what, which. what: 0 a hat | 1 something to wear | 2 a kind of song | 3 an
 * instrument | 4 a voice | 5 a head. Every win at a level gives the next one in its row. -> everything of one sort that has been won */
static int owned(int sort, const uint8_t *wins, uint8_t *o)    /* o: room for 48 */
{
    int n = 0;
    for (int l = 0; l < 3; l++) for (int i = 0; i < N_PRIZES[l] && i < wins[l]; i++) if (PRIZES[l][i][0] == sort) o[n++] = PRIZES[l][i][1];
    return n;
}

static const uint8_t SC[2][7] = { { 0, 2, 4, 5, 7, 9, 11 }, { 0, 2, 3, 5, 7, 8, 10 } };
static int32_t mod7(int32_t d) { return ((d % 7) + 7) % 7; }
static int32_t deg_pitch(int key, int mode, int32_t d) { int32_t m = mod7(d); return 48 + key + (d - m) / 7 * 12 + SC[mode][m]; }
/* one | M6 M7 M9 S2 S4 m6 m7 m9 M m: semitones above the white key you press */
static const uint8_t SHAPE_N[11] = { 1, 4, 4, 5, 3, 3, 4, 4, 5, 3, 3 };
static const uint8_t SHAPE[11][5] = { { 0 }, { 0, 4, 7, 9 }, { 0, 4, 7, 11 }, { 0, 4, 7, 11, 14 }, { 0, 2, 7 }, { 0, 5, 7 },
    { 0, 3, 7, 9 }, { 0, 3, 7, 10 }, { 0, 3, 7, 10, 14 }, { 0, 4, 7 }, { 0, 3, 7 } };

/* ---------- what he hears ---------- */
typedef struct { uint8_t n, key, mode, p[MAXN], k[MAXN], s[MAXN]; uint16_t t[MAXN], d[MAXN]; } Phrase;
typedef struct { uint16_t t, d; uint8_t k, s; } Mel;
typedef struct {
    int32_t n, raw, up, down, leaps, max_iv, same, distinct, avg, gap, hold, lo, hi, pos, dir, range, together, shaped, clash, uneven, mode, sure;
    uint32_t hash;
    Mel m[MAXN];                                     /* the tune on top: keys struck together count once, the highest */
} Study;

static void study(const Phrase *ph, Study *f)
{
    uint8_t c[16] = { 0 };
    int32_t n = 0, sum = 0, dev = 0;
    uint32_t h = 0x811C9DC5u;
    uint8_t *raw = (uint8_t *)f;
    for (uint32_t i = 0; i < sizeof *f; i++) raw[i] = 0;
    Mel *m = f->m;
    for (int i = 0; i < ph->n; i++) {
        Mel *l = n ? &m[n - 1] : 0;
        if (l && ph->t[i] - l->t < 45) {
            if (ph->k[i] > l->k) { l->k = ph->k[i]; l->s = ph->s[i]; }
            if (ph->d[i] > l->d) l->d = ph->d[i];
        } else { m[n].t = ph->t[i]; m[n].d = ph->d[i]; m[n].k = ph->k[i]; m[n].s = ph->s[i]; n++; }
    }
    f->n = n; f->raw = ph->n; f->lo = 15; f->together = ph->n - n; f->mode = ph->mode; f->sure = n >= 4;
    if (!n) return;
    for (int i = 0; i < n; i++) {
        const Mel *x = &m[i];
        if (!c[x->k]++) f->distinct++;
        f->same = maxi(f->same, c[x->k]); sum += x->k; if (x->s) f->shaped++;
        f->lo = mini(f->lo, x->k); f->hi = maxi(f->hi, x->k); f->hold = maxi(f->hold, x->d);
        int32_t g = i ? x->t - m[i - 1].t : 0;
        h = (h ^ (uint32_t)(x->k * 31 + x->s * 7 + (g >> 4))) * 16777619u; h ^= h >> 13;
        if (i) {
            int32_t iv = x->k - m[i - 1].k, a = absi(iv);
            if (iv > 0) f->up++;
            if (iv < 0) f->down++;
            if (a >= 4) f->leaps++;
            f->max_iv = maxi(f->max_iv, a); f->gap = maxi(f->gap, g);
        }
    }
    f->hash = h; f->pos = idiv(sum, n); f->dir = m[n - 1].k - m[0].k; f->range = f->hi - f->lo;
    if (n > 1) {
        f->avg = idiv(m[n - 1].t - m[0].t, n - 1);
        for (int i = 1; i < n; i++) dev += absi(m[i].t - m[i - 1].t - f->avg);
        f->uneven = idiv(dev * 100, (n - 1) * (f->avg ? f->avg : 1));
    }
    for (int i = 0; i < ph->n; i++) for (int j = i + 1; j < ph->n; j++) {
        int32_t iv = absi(ph->p[i] - ph->p[j]) % 12;
        if ((iv == 1 || iv == 11) && ph->t[j] + 120 < ph->t[i] + ph->d[i]) f->clash++;
    }
}

/* ---------- how he grows: egg (1), baby, youth, teen, adult, and once in a while an ultimate ---------- */
/* songs from before he was made of parts keep the old creature who sang them: that is all form_of is for */
static int form_of(const Guy *g) { return g->n ? g->path[g->n - 1] : 1; }
static int index_of(const uint8_t *a, int n, int v) { for (int i = 0; i < n; i++) if (a[i] == v) return i; return -1; }
/* the egg settles his body. How you play settles the rest: the same tune to the same egg gives the same nose. path[3] and [4]
 * are what he wears: see guy_looks.h */
static void hatch(Guy *g) { g->n = 1; }
static void grow_youth(Guy *g, const Study *f) { const uint32_t h = f->hash; set_who(g, (who_of(g) & ~(31u << 14)) | ((h ^ h >> 15) & 31u) << 14); g->n = 2; }
static void grow_teen(Guy *g, const Study *f) { const uint32_t h = f->hash; set_who(g, (who_of(g) & ~(31u << 19)) | ((h ^ h >> 13) & 31u) << 19); g->n = 3; }
static void grow_adult(Guy *g) { const uint32_t top = rnd(64); set_who(g, (who_of(g) & 0xFFFFFFu) | top << 24); g->n = 4; }
static void grow_ultimate(Guy *g) { g->n = 5; }
/* in a thousand: 33, up to 200 for a perfect copy and all 20 cookies */
static uint32_t ultimate_odds(int fed, int copy) { return (uint32_t)(33 + maxi(0, idiv(fed * 3, 4) - 6) * 10 + (copy == 5 ? 77 : 0)); }

/* an egg takes each gene from the last singer or from another on the shelf, a little changed; one in four is all its own.
 * a: the newest singer, b: any of them; 0 = the shelf is empty */
static int tame(const Guy *g) { for (int i = 0; i < GENES; i++) if (gene(g, i)) return 1; return 0; }
static void breed(Guy *g, const Guy *a, const Guy *b)
{
    for (int i = 0; i < GENES; i++) {                          /* the dice in this order */
        const Guy *from = rnd(2) ? a : b;
        const int own = !rnd(4);
        const int32_t r = (int32_t)rnd(201) - 100, m = (int32_t)rnd(81) - 40;
        g->path[5 + i] = (uint8_t)(own || !from || !tame(from) ? (r ? r : 1) : clampi(gene(from, i) + m, -100, 100));
    }
}
static void genes_of(const Guy *g, int8_t *a) { for (int i = 0; i < GENES; i++) a[i] = (int8_t)gene(g, i); }

/* ---------- his tune: a twist on your best phrase, 6 white keys, now and then an easy 4 or a hard 8, for you to copy ---------- */
#define MAXTUNE 8
static int make_tune(const Study *f, int key, int mode, Phrase *p)   /* 1 = an old one, as it is: now and then */
{
    if (N_DITTIES[mode] && !rnd(7)) {
        const int i = (int)rnd(N_DITTIES[mode]) + (mode ? N_DITTIES[0] : 0);
        int at = 0;
        p->n = DITTIES[i].n; p->key = (uint8_t)key; p->mode = (uint8_t)mode;
        for (int j = 0; j < p->n; j++) {
            const int k = DITTIES[i].kw[j] & 15, w = DITTIES[i].kw[j] >> 4, g = (w ? w : 4) * 220;
            p->k[j] = (uint8_t)k; p->s[j] = 0; p->p[j] = (uint8_t)deg_pitch(key, mode, k); p->t[j] = (uint16_t)at; p->d[j] = (uint16_t)(g * 3 >> 2); at += g;
        }
        return 1;
    }
    const int luck = (int)rnd(20), n = luck < 3 ? 4 : luck < 6 ? 8 : 6, way = (int)rnd(4), len = f->n;
    int32_t o[MAXTUNE], at = 0, home = 0;
    for (int i = 0; i < n; i++) { const int j = i % len; o[i] = f->m[way == 1 ? len - 1 - j : j].k + i / len * (f->m[0].k < 8 ? 1 : -1) * 2; }   /* 1: yours backwards */
    if (way == 3) { const int8_t *s = SHAPES[rnd(N_SHAPES)]; for (int i = 1; i < n; i++) o[i] = o[i - 1] + s[(i - 1) % 5]; }   /* 3: it starts like yours and goes where tunes go */
    if (way == 2) { const int d = rnd(2) ? 2 : -2; for (int i = n >> 1; i < n; i++) o[i] += d; }              /* 2: the second half moves */
    if (way == 0) { const int32_t a = o[n - 2]; o[n - 2] = o[n - 3] + (rnd(2) ? 1 : -1); o[n - 3] = a; }      /* 0: he gets the end wrong, proudly */
    for (int i = 0; i < n; i++) {
        int32_t k = o[i];
        if (i) { while (k - o[i - 1] > 5) k -= 7; while (o[i - 1] - k > 5) k += 7; }
        while (k < 0) k += 7;
        while (k > 15) k -= 7;
        if (i && k == o[i - 1] && (i < 2 || k == o[i - 2] || len < 3)) { const int32_t r = 1 + (int32_t)rnd(2); k += k < 8 ? r : -r; }   /* not the same key over and over */
        o[i] = k;
    }
    for (int h = 7; h <= 14; h += 7) if (absi(h - o[n - 1]) < absi(home - o[n - 1])) home = h;
    if (home != o[n - 2]) o[n - 1] = home;                     /* and comes home */
    const int q = n == 4 ? 0 : n == 6 ? 1 : 2;
    const uint8_t *r = RHY[q][rnd(N_RHY[q])];
    p->n = (uint8_t)n; p->key = (uint8_t)key; p->mode = (uint8_t)mode;
    for (int i = 0; i < n; i++) {
        const int g = (i < n - 1 ? r[i] : 4) * 220;
        p->k[i] = (uint8_t)o[i]; p->s[i] = 0; p->p[i] = (uint8_t)deg_pitch(key, mode, o[i]); p->t[i] = (uint16_t)at; p->d[i] = (uint16_t)(g * 3 >> 2); at += g;
    }
    return 0;
}
/* how many of his notes (or strokes) you got, in order; a missed one doesn't spoil the rest */
static int got_of(const uint8_t *his, int len, const uint8_t *got, int n)
{
    uint8_t row[MAXTUNE + 1] = { 0 };
    for (int j = 0; j < n; j++) {
        uint8_t diag = 0;
        for (int i = 0; i < len; i++) {
            const uint8_t up = row[i + 1];
            row[i + 1] = his[i] == got[j] ? (uint8_t)(diag + 1) : (uint8_t)maxi(row[i], up);
            diag = up;
        }
    }
    return row[len];
}
static int got_right(const Phrase *p, const uint8_t *got, int n) { return got_of(p->k, p->n, got, n); }
static int copy_bites(int hits, int n) { return hits == n ? 5 : clampi(1 + idiv(hits * 4, n), 1, 4); }

/* ---------- how he composes ---------- */
typedef struct { int16_t t, d, p; uint8_t c; } Nt;             /* c: the chord shape it was played with */
typedef struct { uint8_t n, age; Nt x[16]; } Motif;            /* age: his, when he heard it */
typedef struct { int16_t t, d, p, q; uint8_t c, th, s, duo, mate; } MelN;   /* q: p before it settled on the chord; mate: the second singer has it */
#define MAXCELL 24                                             /* two bars each */
#define MAXMEL (MAXCELL * 16 + 48)
/* his tune, what you played back, how well you copied it (1..5), the note you picked first, his age now, who drops by (or 0), which game it was, the
 * tempo you tapped (or 0), the beat you drummed (or 0), how often each level was won, what he has just won (what, which; or what = -1) */
typedef struct { const Phrase *tune; const uint8_t *got; int ngot, copy, pick, own; const Guy *guest; int game, play; const uint16_t *groove; const uint8_t *wins; const int8_t *fresh; } Extra;
enum { C_THEME = 1, C_YOU = 2, C_DUO = 4, C_SOLO = 8, C_ROLL = 16, C_BOTH = C_THEME | C_YOU | C_DUO };   /* what is special about a cell */

typedef struct { uint16_t t; uint8_t d,p,q,c,f; } ThemeNote;
typedef struct { uint16_t mask; uint8_t r,flag,shape,pc,n,T[5],nv,v[4]; } Harmony;
static struct {                                                /* his desk: too big for the stack */
    int32_t key, mode, beat, bars, nmel, lift_at;
    const uint8_t *S;
    Study st[MAXPH], hs;
    Phrase hp;
    uint16_t gaps[MAXPH * MAXN];
    Motif mot[MAXPH], his, yours, turned, part, part2, tmp;
    union { struct {
    MelN mel[MAXMEL];
    struct { uint8_t s, e, f; } cell[MAXCELL + 1];             /* which part of the song, how full the band is, C_... */
    uint8_t ncell, chord[MAXCELL * 2], back[MAXCELL * 2][6];
    uint8_t say[MAXCELL * 2], sayr[MAXCELL * 2], sayd[MAXCELL * 2], ctn[MAXCELL * 2], ct[MAXCELL * 2][5];   /* the chord you played in a bar: shape, root, his nearest; what each bar sounds */
    int16_t sayt[MAXCELL * 2];
    uint16_t cmask[MAXCELL * 2];
    uint32_t onset[MAXCELL + 1];
    }; struct {
        ThemeNote line[640];
        Harmony harm[124];
        uint8_t prev[124][6],exact[32],choice[12][3];
    }; };
} C;
/* where everything is in the song he has just made, for what he says about it. turned: how he changed your first phrases, 0 upside down, 1 bent, 2 backwards, 3 in a
 * borrowed rhythm */
static struct { int8_t way[32],last_way; int th, lot, score, copy, game, beat, style, trade, lift, two, turned[2], nturned; char kinds[32]; } FACT;      /* kinds: which part of your beat each cell has, see beat_plan */
static uint32_t spare[MAXEV + 24] GUY_POOL;                    /* for sorting a song, and to pack it in */
static uint16_t tick_at[1026] GUY_POOL;

static int32_t c_deg(int32_t p)
{
    int32_t r = p - C.key + 120, i = 0;
    while (i < 7 && C.S[i] != r % 12) i++;
    return r / 12 * 7 + (i < 7 ? i : -1);
}
static int32_t c_pit(int32_t d) { return C.key - 120 + d / 7 * 12 + C.S[d % 7]; }

static int32_t c_tk(const Study *f, int i, int32_t len) { return idiv((f->m[i].t - f->m[0].t) * 4 + (len >> 1), len); }
/* a phrase -> a two-bar motif: on the grid, in the key, in singing range */
static void c_motif(const Study *f, Motif *o)
{
    int sh = 0;
    const int want = mini(f->n, 5);
    for (; sh < 2; sh++) {
        int k = 0;
        for (int i = 0; i < f->n; i++) if (c_tk(f, i, C.beat << sh) < 30) k++;
        if (k >= want) break;
    }
    const int32_t len = C.beat << sh, grid = f->n > 1 && idiv(f->avg * 4, len) < 2 ? 1 : 2;
    int32_t last = -grid, s = 0, up = 0;
    o->n = 0;
    for (int i = 0; i < f->n; i++) {
        int32_t t = idiv(c_tk(f, i, len) + (grid >> 1), grid) * grid;
        if (t <= last) t = last + grid;
        if (t >= 30 || o->n >= 16) break;
        Nt *x = &o->x[o->n++];
        x->t = (int16_t)t; x->p = (int16_t)c_pit(70 + f->m[i].k); x->c = f->m[i].s;
        x->d = (int16_t)maxi(1, idiv(f->m[i].d * 4, len)); last = t;
    }
    for (int i = 0; i < o->n; i++) {
        Nt *x = &o->x[i];
        int32_t room = (i + 1 < o->n ? o->x[i + 1].t : mini(32, x->t + 8)) - x->t;
        x->d = (int16_t)clampi(x->d, maxi(1, (room * 3) >> 2), room); s += x->p;
    }
    s = idiv(s, o->n);
    while (s + up < 64) up += 12;
    while (s + up > 77) up -= 12;
    for (int i = 0; i < o->n; i++) o->x[i].p = (int16_t)(o->x[i].p + up);
}

/* your pace: the middle gap between notes, folded to a beat -> C.beat; gives the gap itself */
static int32_t c_pace(const Study *st, int np)
{
    int ngap = 0;
    for (int i = 0; i < np; i++) {
        const Study *f = &st[i];
        for (int j = 1; j < f->n; j++) {               /* kept in order as they come */
            int32_t v = f->m[j].t - f->m[j - 1].t, k = ngap;
            if (v >= 1500) continue;
            while (k && C.gaps[k - 1] > v) { C.gaps[k] = C.gaps[k - 1]; k--; }
            C.gaps[k] = (uint16_t)v; ngap++;
        }
    }
    const int32_t med = ngap ? C.gaps[ngap >> 1] : 600;
    C.beat = maxi(med, 60);
    while (C.beat < 480) C.beat *= 2;
    while (C.beat > 960) C.beat >>= 1;
    return med;
}
/* how memorable: enough notes, different steps, different lengths, some reach; not too long, not too sour */
static int c_worth(const Motif *o, const Study *f)
{
    int niv = 0, nln = 0;
    for (int j = 1; j < o->n; j++) {
        int iv = 1, ln = 1;
        for (int k = 1; k < j; k++) {
            if (o->x[k].p - o->x[k - 1].p == o->x[j].p - o->x[j - 1].p) iv = 0;
            if (o->x[k].t - o->x[k - 1].t == o->x[j].t - o->x[j - 1].t) ln = 0;
        }
        niv += iv; nln += ln;
    }
    return mini(o->n, 8) * 4 + niv * 3 + nln * 4 + mini(f->range, 12) - maxi(0, o->n - 10) * 3 - f->clash * 2;
}
/* the same judgement the moment you stop playing, in bites: 1 to 5. st: every phrase so far, this one last */
static int chomps_of(const Study *st, int n, int key, int mode)
{
    C.key = key; C.mode = mode; C.S = SC[mode];
    c_pace(st, n);
    c_motif(&st[n - 1], &C.tmp);
    return clampi(1 + idiv(c_worth(&C.tmp, &st[n - 1]) - 6, 14), 1, 5);
}

/* a cell's tune. e: how full the band is (0 chords only, 1 light, 2 the groove, 3 everything, 4 claps) */
static void c_notes(const Motif *o, int mate)
{
    const int i = C.ncell - 1;
    for (int j = 0; j < o->n && C.nmel < MAXMEL; j++) {
        const Nt *x = &o->x[j];
        MelN *m = &C.mel[C.nmel++];
        int32_t p = x->p;
        while (p > 84) p -= 12;
        while (p < 57) p += 12;
        m->t = (int16_t)(i * 32 + x->t); m->d = (int16_t)mini(x->d, 32 - x->t); m->p = m->q = (int16_t)p;
        m->c = mate ? 0 : x->c; m->th = !mate && (C.cell[i].f & C_THEME); m->s = C.cell[i].s; m->duo = !mate && (C.cell[i].f & C_DUO); m->mate = (uint8_t)mate;
    }
}
static void c_cell(Song *g, const Motif *o, int s, int e, int f)
{
    const int i = C.ncell++;
    C.cell[i].s = (uint8_t)s; C.cell[i].e = (uint8_t)e; C.cell[i].f = (uint8_t)f;
    if (f & C_YOU) g->ages[i] = o->age | 8;                    /* your tune, in the voice he had when he heard it */
    if (o) c_notes(o, 0);
}
/* his answer: your rhythm, your notes turned over, lifted or backwards, and then it goes home. -> C.tmp */
static const Motif *c_reply(const Motif *o)
{
    int32_t h[16], g[16];
    int n = o->n;
    const int way = (int)rnd(n < 4 ? 3 : 4), half = n >> 1;
    FACT.last_way=(int8_t)way;
    if (FACT.nturned < 2) FACT.turned[FACT.nturned++] = way;
    Motif *a = &C.tmp;
    for (int i = 0; i < n; i++) h[i] = c_deg(o->x[i].p);
    if (way == 3) {                                            /* your notes, to a rhythm many songs have */
        const int q = n < 6 ? 0 : n < 8 ? 1 : 2, to = 4 + q * 2;
        const uint8_t *r = RHY[q][rnd(N_RHY[q])];
        int32_t at = 0;
        for (int i = 0; i < to; i++) { const int32_t w = i < to - 1 ? r[i] : 4; a->x[i].t = (int16_t)at; a->x[i].d = (int16_t)maxi(1, (w * 3) >> 2); g[i] = h[i]; at += w; }
        n = to;
    } else for (int i = 0; i < n; i++) {
        a->x[i].t = o->x[i].t; a->x[i].d = o->x[i].d;
        g[i] = way == 0 ? 2 * h[0] - h[i] : way == 1 ? h[i] + (i < half ? 2 : -1) : h[n - 1 - i];
    }
    for (; n < 3; n++) {
        Nt *l = &a->x[n - 1];
        l->d = (int16_t)mini(l->d, 4); a->x[n].t = (int16_t)(l->t + 4); a->x[n].d = 4; g[n] = g[n - 1] + (n & 1 ? 2 : -1);
    }
    g[n - 1] = (g[n - 1] + 3) / 7 * 7; a->x[n - 1].d = (int16_t)clampi(32 - a->x[n - 1].t, 1, 8);
    if (g[n - 2] == g[n - 1]) g[n - 2] += rnd(2) ? 1 : -1;
    for (int i = 0; i < n; i++) { a->x[i].p = (int16_t)c_pit(g[i]); a->x[i].c = 0; }
    a->n = (uint8_t)n; a->age = 0;
    return a;
}
static const Motif *c_half(const Motif *o, int at, Motif *to)  /* its first bar, moved */
{
    to->n = 0; to->age = o->age;
    for (int i = 0; i < o->n; i++) if (o->x[i].t < 16) {
        Nt *x = &to->x[to->n++];
        *x = o->x[i]; x->d = (int16_t)mini(x->d, 16 - x->t); x->t = (int16_t)(x->t + at);
    }
    return to;
}
static const Motif *c_slow(const Motif *o)
{
    C.tmp.n = 0;
    for (int i = 0; i < o->n && i < 5; i++) if (o->x[i].t * 2 < 30) {
        Nt *x = &C.tmp.x[C.tmp.n++];
        x->t = (int16_t)(o->x[i].t * 2); x->d = (int16_t)(o->x[i].d * 2); x->p = o->x[i].p; x->c = 0;
    }
    return &C.tmp;
}
static void c_trade(Song *g, const Motif *o)                   /* a bar each */
{
    c_half(o, 0, &C.part); c_cell(g, &C.part, 2, 4, C_THEME | C_YOU);
    c_notes(c_half(c_reply(&C.part), 16, &C.part2), 1);
}

static int32_t c_tone(int r, int i) { return (C.key + C.S[(r + i * 2) % 7]) % 12; }
static uint32_t c_tones(int r) { return 1u << c_tone(r, 0) | 1u << c_tone(r, 1) | 1u << c_tone(r, 2); }   /* one bit a pitch class */
static int32_t c_fit(int bar, int r)
{
    const uint32_t T = c_tones(r);
    int32_t s = 0;
    for (int i = 0; i < C.nmel; i++) {
        const MelN *x = &C.mel[i];
        if (x->t >> 4 != bar || (x->mate && x->s == 3)) continue;
        int32_t pc = x->p % 12, w = mini(x->d, 8) + (x->t % 8 == 0 ? 3 : 0);
        s += T >> pc & 1 ? 2 * w : T >> ((pc + 11) % 12) & 1 ? -3 * w : -w;
    }
    if (C.say[bar] && C.sayd[bar] == r) s += 100000;                  /* where you played a chord, the bar is that chord */
    if (bar % 16 == 15 && r == (C.mode ? 6 : 4)) s += 10;
    if ((bar >= C.bars - 2 || bar == 0) && r == 0) s += 900;
    if (bar == C.bars - 3 && (r == 3 || r == (C.mode ? 6 : 4))) s += 400;
    if (bar % 8 == 2 && r == 0) s += 8;
    return s;
}
static int32_t c_move(int a, int b) { int d = (b - a + 7) % 7; return d == 0 ? -9 : MOVES[C.mode][a][b]; }
/* to the nearest tone of T; dn: only downwards, from dn semitones below */
static int32_t c_settle(int32_t p, uint32_t T, int dn)
{
    for (int o = dn; o < 8; o++) {
        if (T >> ((p - o + 120) % 12) & 1) return p - o;
        if (!dn && (T >> ((p + o) % 12) & 1)) return p + o;
    }
    return p;
}
static uint32_t ev_make(uint32_t t, int32_t n, int32_t d, int32_t v, int32_t l)
{
    return t << 22 | (uint32_t)n << 15 | (uint32_t)clampi(d, 1, 63) << 9 | (uint32_t)v << 6 | (uint32_t)clampi(l, 1, 63);
}
static void c_add(Song *g, int32_t t, int32_t n, int32_t d, int32_t v, int32_t l)
{
    if (C.lift_at && t >= C.lift_at && (v <= BELL || v == MATE)) n += LIFT;
    if (g->n < MAXEV - 102) g->ev[g->n++] = ev_make((uint32_t)t, n, d, v, l);   /* 102: room for what you play in the gap, and the guest */
}
static void song_sort(Song *g)                                 /* by tick; events on the same tick stay in the order they were added */
{
    for (int i = 0; i < 1026; i++) tick_at[i] = 0;
    for (int i = 0; i < g->n; i++) tick_at[EV_TICK(g->ev[i]) + 1]++;
    for (int i = 1; i < 1025; i++) tick_at[i] = (uint16_t)(tick_at[i] + tick_at[i - 1]);
    for (int i = 0; i < g->n; i++) spare[tick_at[EV_TICK(g->ev[i])]++] = g->ev[i];
    for (int i = 0; i < g->n; i++) g->ev[i] = spare[i];
}
/* three words after the last event, on a tick no song reaches: who dropped by (form 7 bits, shiny, genes). Two more before them if he
 * is made of parts: the 30 bits, 15 each, and above them 7 bits of path[3] and of path[4] */
static const volatile uint32_t GUEST_TICK = 1023;              /* volatile: the chip's tools want no constant like the word this makes */
static int is_guest(uint32_t e) { return EV_TICK(e) == GUEST_TICK; }
static int guest_of(const Song *s, Guy *g)                     /* 1 = somebody does */
{
    if (s->n < 3 || !is_guest(s->ev[s->n - 3])) return 0;
    const uint32_t *w = &s->ev[s->n - 3], f = w[0] & 127u;
    for (int i = 0; i < 10; i++) g->path[i] = 0;
    g->special=0; g->shiny = w[0] >> 7 & 1u; g->n = f >= 54 && f < 62 ? 5 : 4; g->path[g->n - 1] = (uint8_t)f;
    g->path[5] = (uint8_t)(w[0] >> 8); g->path[6] = (uint8_t)w[1]; g->path[7] = (uint8_t)(w[1] >> 8); g->path[8] = (uint8_t)w[2]; g->path[9] = (uint8_t)(w[2] >> 8);
    if (s->n > 4 && is_guest(w[-1]) && is_guest(w[-2])) { set_who(g, (w[-2] & 0x7FFFu) | (w[-1] & 0x7FFFu) << 15); g->path[3] = (uint8_t)(128u | (w[-2] >> 15 & 127u)); g->path[4] = (uint8_t)(128u | (w[-1] >> 15 & 127u)); }
    return 1;
}
static int32_t c_up(int32_t from, int32_t pc) { return from + (pc - from % 12 + 12) % 12; }   /* the first pc at or above from */

static int c_put(char *to, int n, const char *s) { while (*s && n < 23) to[n++] = *s++; return n; }

/* nine kinds of band, the last four to be won. k: kicks | s: snares (55), claps (62), rims (70) | h: hats, 1 soft 2 loud 3 open | b: bass: when, what
 * (root, fifth, octave), how long, how loud | c: little chords | sw: swing */
typedef struct { uint8_t nk, k[4], ns, s[5][2]; char h[17]; uint8_t nb, b[8][4], nc, c[6], sw; } Band;

static const Band BAND[NBAND] = {
    { 3, { 0, 7, 8 }, 2, { { 4, 55 }, { 12, 55 } }, "2010201020102030", 4, { { 0, 0, 6, 50 }, { 6, 0, 2, 34 }, { 8, 1, 6, 44 }, { 14, 0, 2, 32 } }, 2, { 6, 14 }, 0 },
    { 4, { 0, 4, 8, 12 }, 2, { { 4, 62 }, { 12, 62 } }, "1030103010301030", 8, { { 0, 0, 2, 50 }, { 2, 2, 2, 36 }, { 4, 0, 2, 46 }, { 6, 2, 2, 36 }, { 8, 0, 2, 50 }, { 10, 2, 2, 36 }, { 12, 1, 2, 46 }, { 14, 2, 2, 38 } }, 3, { 2, 5, 10 }, 0 },
    { 3, { 0, 7, 10 }, 3, { { 4, 55 }, { 12, 55 }, { 15, 70 } }, "2011201120112031", 4, { { 0, 0, 5, 52 }, { 7, 0, 2, 38 }, { 10, 1, 4, 44 }, { 15, 0, 1, 32 } }, 2, { 4, 11 }, 62 },
    { 4, { 0, 6, 8, 14 }, 5, { { 0, 70 }, { 3, 70 }, { 6, 70 }, { 10, 70 }, { 13, 70 } }, "2111211121112111", 4, { { 0, 0, 5, 48 }, { 6, 1, 2, 38 }, { 8, 1, 5, 46 }, { 14, 0, 2, 36 } }, 3, { 3, 6, 11 }, 0 },
    { 2, { 0, 10 }, 1, { { 8, 62 } }, "0020002000200130", 3, { { 0, 0, 8, 54 }, { 10, 0, 3, 46 }, { 13, 1, 3, 40 } }, 2, { 4, 12 }, 30 },
    /* to be won: polka, reggae, rock, a song for a small computer */
    { 4, { 0, 4, 8, 12 }, 4, { { 2, 70 }, { 6, 55 }, { 10, 70 }, { 14, 55 } }, "0010001000100010", 4, { { 0, 0, 3, 54 }, { 4, 1, 3, 46 }, { 8, 0, 3, 52 }, { 12, 1, 3, 46 } }, 4, { 2, 6, 10, 14 }, 0 },
    { 1, { 8 }, 1, { { 8, 70 } }, "1010101110101011", 4, { { 0, 0, 3, 54 }, { 3, 0, 2, 44 }, { 6, 1, 2, 46 }, { 10, 0, 4, 50 } }, 2, { 4, 12 }, 44 },
    { 4, { 0, 6, 8, 10 }, 2, { { 4, 55 }, { 12, 55 } }, "2020202020202030", 8, { { 0, 0, 2, 54 }, { 2, 0, 2, 44 }, { 4, 0, 2, 50 }, { 6, 0, 2, 44 }, { 8, 0, 2, 52 }, { 10, 0, 2, 44 }, { 12, 1, 2, 48 }, { 14, 1, 2, 44 } }, 2, { 0, 6 }, 0 },
    { 2, { 0, 8 }, 2, { { 4, 70 }, { 12, 70 } }, "1010101010101010", 8, { { 0, 0, 1, 50 }, { 2, 2, 1, 40 }, { 4, 0, 1, 46 }, { 6, 2, 1, 40 }, { 8, 1, 1, 48 }, { 10, 2, 1, 40 }, { 12, 1, 1, 46 }, { 14, 2, 1, 42 } }, 6, { 2, 3, 6, 10, 11, 14 }, 0 },
#include "guy_band28.h"
};

/* Two bars of sixteenths, one bit per drum. */
enum { D_K = 1, D_S = 2, D_H = 4, D_O = 8, D_C = 16, D_R = 32, D_T = 192, D_X = 256, D_U = 512, D_ALL = 1023, SNARES = D_S | D_C, HATS = D_H | D_O };
static int tidy(const uint16_t *raw, uint16_t *g)
{
    int any = 0;
    for (int i=0; i<32; i++) any |= g[i] = raw[i] & D_ALL;
    return any != 0;
}
/* is it a mess? Only when it is plain: hardly any kick or snare on a beat, or nearly everything at once. An odd beat is not a mess */
static int bit_count(uint32_t x) { int n = 0; for (; x; x &= x - 1u) n++; return n; }
static int messy(const uint16_t *g)
{
    int ks = 0, on = 0, thick = 0, hits = 0;
    uint32_t beats = 0;
    for (int i = 0; i < 32; i++) {
        const int n = bit_count(g[i] & D_ALL), k = !!(g[i] & D_K) + !!(g[i] & SNARES);
        hits += n; thick += n > 3; ks += k;
        if (k && !(i & 3)) { on += k; beats |= 1u << (i >> 2); }
    }
    return (ks >= 5 && on * 10 < ks * 3 && bit_count(beats) < 4) || thick >= 8 || hits >= 80;
}
static int t_count(const uint16_t *g, int m, int b) { int n = 0; for (int i = 0; i < 16; i++) if (g[b * 16 + i] & m) n++; return n; }
static void t_thin(uint16_t *g, int m, int o, int most)
{
    for (int k = 1; k < 5; k *= 2) for (int i = 15; i > 0 && t_count(g, m, o >> 4) > most; i--)
        if (k == 1 ? i & 1 : k == 2 ? (i & 3) == 2 : 1) g[o + i] = (uint16_t)(g[o + i] & ~m);
}
static void t_slide(uint16_t *g, int from, int to, int m)
{
    const int x = g[from] & m;
    if (x && !(g[to] & m)) { g[from] = (uint16_t)(g[from] & ~m); g[to] = (uint16_t)(g[to] | x); }
}
/* only if you said yes: kept where it is fine, filled where it is empty, thinned where it is a mess. 0: there was nothing */
static int fix_beat(const uint16_t *raw, uint16_t *g)
{
    static const uint16_t EACH[4] = { D_K, SNARES, HATS, D_R };
    for (int i = 0; i < 32; i++) g[i] = raw[i];
    if (!t_count(g, D_ALL, 0) && !t_count(g, D_ALL, 1)) return 0;
    for (int j = 0; j < 4; j++) {                              /* one bar much emptier than the other: it gets what the other has */
        const int m = EACH[j], a = t_count(g, m, 0), b = t_count(g, m, 1), from = a > b * 2 ? 0 : b > a * 2 ? 16 : -1;
        if (from < 0) continue;
        for (int i = 0; i < 16; i++) g[16 - from + i] = (uint16_t)((g[16 - from + i] & ~m) | (g[from + i] & m));
    }
    for (int o = 0; o < 32; o += 16) {
        uint16_t *q = g + o;
        const int b = o >> 4;
        t_slide(q, 1, 0, D_K); t_slide(q, 7, 8, D_K); t_slide(q, 9, 8, D_K); q[0] |= D_K;                   /* the one is the one */
        t_slide(q, 3, 4, SNARES); t_slide(q, 5, 4, SNARES); t_slide(q, 11, 12, SNARES); t_slide(q, 13, 12, SNARES);   /* nearly on the backbeat is on it */
        const int clap = t_count(g, D_C, 0) + t_count(g, D_C, 1) > t_count(g, D_S, 0) + t_count(g, D_S, 1) ? D_C : D_S, n = t_count(g, SNARES, b);
        if (!n) { q[4] = (uint16_t)(q[4] | clap); q[12] = (uint16_t)(q[12] | clap); }
        else if (n == 1 && !(q[8] & SNARES)) { const int at = q[12] & SNARES ? 4 : 12; q[at] = (uint16_t)(q[at] | clap); }
        t_thin(g, D_K, o, 5); t_thin(g, SNARES, o, 5); t_thin(g, D_R, o, 3); t_thin(g, D_T, o, 3); t_thin(g, D_O, o, 4);
        if (t_count(g, D_K, b) < 2) q[q[8] & SNARES ? 10 : 8] |= D_K;
        for (int i = 0; i < 16; i++) if (q[i] & D_O) q[i] = (uint16_t)(q[i] & ~D_H);
        if (t_count(g, HATS | D_R, b) < 5) for (int i = 0; i < 16; i += 2) if (!(q[i] & HATS)) q[i] |= D_H;   /* something has to keep the time */
        t_thin(g, HATS, o, 8);
    }
    int uh = 0, crash = 0;
    for (int i = 0; i < 32; i++) {
        if ((g[i] & D_U) && ++uh > 2) g[i] = (uint16_t)(g[i] & ~D_U);
        if (g[i] & D_X) { crash = 1; g[i] = (uint16_t)(g[i] & ~D_X); }
    }
    if (crash) g[0] |= D_X;
    return 1;
}
static void band_grid(const Band *B, uint16_t *g)              /* his own beat, the same way */
{
    for (int i = 0; i < 32; i++) g[i] = 0;
    for (int o = 0; o < 32; o += 16) {
        for (int i = 0; i < B->nk; i++) g[o + B->k[i]] |= D_K;
        for (int i = 0; i < B->ns; i++) g[o + B->s[i][0]] |= B->s[i][1] == 62 ? D_C : B->s[i][1] == 70 ? D_R : D_S;
        for (int i = 0; i < 16; i++) if (B->h[i] != '0') g[o + i] |= B->h[i] == '3' ? D_O : D_H;
    }
}
/* Count before thinning the backing tracks, then add every hit at loop volume.
 * Byte 86 tells the sequencer to repeat this two-bar part. */
static int player_drums(Song *g, const uint16_t *mine)
{
    int hits = 0;
    if (mine) for (int t=0; t<32; t++) for (int d=0; d<NDRUM; d++) if (mine[t] >> d & 1) {
        const uint8_t *a = DRUMS[d];
        if (g) c_add(g, t, a[1], a[3], a[0], a[2] + (t & 7 ? 0 : 5));
        hits++;
    }
    return hits;
}

/* he never changes your two bars, he only decides when they play. kinds: what each two-bar cell is
 *   F all of it | M all but the crash, softer | C kick and snares | L kick and hats, softer | N nothing | Z the last cell: only what falls on the first beat
 * -> marks, a fill of half a bar before a chorus, a crash where it begins; and how many. Without g it only counts. A cell that should have drums always has some of yours */
static int beat_plan(Song *g, const uint16_t *mine, const char *kinds, int n)
{
    int m0 = 1023, s0 = 0, all = 0, made = 0;
    if (!mine) return 0;
    for (int i = 0; i < 32; i++) all |= mine[i];
#define PUT_MARK(t, m, soft) do { const uint32_t mm = (uint32_t)(m), ss = (uint32_t)(soft); \
        if ((int)mm != m0 || (mm && (int)ss != s0)) { made++; m0 = (int)mm; s0 = (int)ss; \
            if (g && g->n < MAXEV) g->ev[g->n++] = (uint32_t)(t) << 22 | (mm & 127u) << 15 | (mm >> 7 | ss << 3) << 9 | (uint32_t)SHAKE << 6; } } while (0)
    for (int i = 0; i < n; i++) {
        const int k = kinds[i], t0 = i * 32;
        int m = k == 'M' ? D_ALL & ~D_X : k == 'C' ? D_K | SNARES : k == 'L' ? D_K | HATS | D_R : k == 'N' ? 0 : D_ALL;
        const int soft = k == 'M' ? 2 : k == 'L' ? 3 : 0;
        if (m && !(all & m)) m = D_ALL;
        if (i) PUT_MARK(t0, m, soft);
        if (i && k == 'F' && kinds[i - 1] != 'F' && !(mine[0] & D_X)) { if (g) c_add(g, t0, 63, 16, SHAKE, 36); made++; }
        if (k == 'Z') PUT_MARK(t0 + 1, 0, 0);
        else if (i && k != 'F' && i + 1 < n && kinds[i + 1] == 'F') {
            static const uint8_t ROUND[3] = { 1, 6, 7 };
            const uint8_t *f = FILLS[rnd(N_FILLS)];
            PUT_MARK(t0 + 26, 0, 0);
            for (int q = 2; q < 8; q++) for (int j = 0; j < 3; j++) if (f[q] >> ROUND[j] & 1) {
                const uint8_t *d = DRUMS[ROUND[j]];
                if (g) c_add(g, t0 + 24 + q, d[1], d[3], d[0], 32 + q * 2);
                made++;
            }
        }
    }
#undef PUT_MARK
    return made;
}

/* np: three phrases. Does not touch g->guy and g->no */
static void finish_song(Song *g,const Extra *x,int med)
{
    if (x->guest) {
        const uint32_t top = GUEST_TICK << 22;
        const uint8_t *p = x->guest->path;
        const int old = x->guest->n > GENES;                          /* no genes then */
        if (made(x->guest)) {                                         /* and over them, what he wears */
            const uint32_t w = who_of(x->guest);
            g->ev[g->n++] = top | (w & 0x7FFFu) | (uint32_t)(extra(x->guest, 3) & 127) << 15; g->ev[g->n++] = top | w >> 15 | (uint32_t)(extra(x->guest, 4) & 127) << 15;
        }
        g->ev[g->n++] = top | (uint32_t)(made(x->guest) ? x->guest->n > 4 ? 54 : 34 : form_of(x->guest)) | (x->guest->shiny & 1u) << 7 | (uint32_t)(old ? 0 : p[5]) << 8;
        g->ev[g->n++] = top | (old ? 0u : (uint32_t)p[6] | (uint32_t)p[7] << 8);
        g->ev[g->n++] = top | (old ? 0u : (uint32_t)p[8] | (uint32_t)p[9] << 8);
    }

    const char *a = ADJ[med < 260 ? 0 : med < 520 ? 1 : 2][rnd(10)];
    const char *o = NOUN[C.mode][rnd(20)];
    int n = c_put(g->title, c_put(g->title, c_put(g->title, c_put(g->title, 0, "the "), a), " "), o);
    while (n < 24) g->title[n++] = 0;
}
#include "guy_arrange.h"
static uint8_t options29;
static void settle29(Motif *o,int key)
{
    for(int i=1;i<o->n;i++){
        Nt *x=o->x+i; int t=(x->t+1)&~1;
        if(t<30 && (i+1==o->n || t<x[1].t))x->t=t;
        x[-1].d=mini(x[-1].d,x->t-x[-1].t);
    }
    if(!o->n)return;
    Nt *last=o->x+o->n-1;
    if(!last->c && o->n>1)last->p+=(key-last->p+126)%12-6;
    last->d=mini(32-last->t,maxi(last->d,4));
}
static void compose(const Phrase *phrases, int np, uint32_t sd, const Extra *x, Song *g)
{
    int th = 0, bs = -999, other = -1;
    seed(sd); FACT.nturned = 0;
    for (int i = 0; i < np; i++) study(&phrases[i], &C.st[i]);
    const int32_t med = c_pace(C.st, np);
    const int lively = med < 330;
    const int32_t play = x->play ? x->play : clampi(C.beat, 480, 750);   /* the tempo you tapped */
    const uint16_t *const mine = x->groove;                    /* the beat you drummed */

    /* the most memorable one is the theme */
    static const uint8_t HEARD[MAXPH] = { 1, 2, 4 };           /* his age when he heard each phrase */
    C.key = phrases[0].key; C.mode = phrases[0].mode; C.S = SC[C.mode];
    for (int i = 0; i < np; i++) {
        c_motif(&C.st[i], &C.mot[i]); C.mot[i].age = HEARD[i];
        if(!(options29&16))settle29(&C.mot[i],C.key);
        const int s = c_worth(&C.mot[i], &C.st[i]);
        if (s > bs) { bs = s; th = i; }
    }
    const Motif *theme = &C.mot[th];
    for (int i = 0; i < np; i++) if (i != th && (other < 0 || C.mot[i].n > C.mot[other].n)) other = i;
    /* his tune, at your pace */
    Phrase *hp = &C.hp;
    *hp = *x->tune; hp->mode = (uint8_t)C.mode;
    for (int i = 0; i < hp->n; i++) { hp->t[i] = (uint16_t)idiv(x->tune->t[i] * C.beat, 880); hp->d[i] = (uint16_t)idiv(x->tune->d[i] * C.beat, 880); hp->s[i] = 0; }
    study(hp, &C.hs); c_motif(&C.hs, &C.his); C.his.age = 3;
    /* what you played back to him, in his rhythm: wrong notes and all */
    if (x->ngot) { hp->n = (uint8_t)x->ngot; for (int i = 0; i < x->ngot; i++) hp->k[i] = x->got[i]; }
    for (int i = 0; i < hp->n; i++) hp->p[i] = (uint8_t)deg_pitch(C.key, C.mode, hp->k[i]);
    study(hp, &C.hs); c_motif(&C.hs, &C.yours); C.yours.age = 3;
    const int lifts = x->copy >= 4, sings = x->copy == 5;      /* 4 cookies: the last chorus goes up. 5: and he harmonises */

    g->loop = mine ? 2 : 0; g->form=g->duel=g->swing=0; g->cut.n=0; g->beat=play; g->key=C.key;g->mode=C.mode;
    const int style=pick_style(g,x,lively);
    g->style=style;
    if(style>=9){
        arrange(g,x,th,other,bs);
        finish_song(g,x,med);
        return;
    }
    /* the form, in two-bar cells: 21 or 24 of them */
    const int lot = play <= 640;
    C.ncell = 0; C.nmel = 0; C.lift_at = 0;
    for (int i = 0; i < 32; i++) g->ages[i] = (uint8_t)x->own;
    c_cell(g, 0, 0, 0, 0);
    for (int i = 0; i < 2; i++) {                              /* 1, 2: you, his answer, both */
        c_cell(g, &C.mot[i], 1, i ? 2 : 1, C_THEME | C_YOU);
        c_cell(g, c_reply(&C.mot[i]), 1, i ? 2 : 1, 0);
        c_cell(g, &C.mot[i], 2, 2, C_BOTH);
    }
    c_cell(g, theme, 2, 3, C_BOTH);                            /* the first chorus */
    C.turned = *theme;
    { Nt *l = &C.turned.x[C.turned.n - 1]; l->p = (int16_t)c_pit((c_deg(l->p) + 3) / 7 * 7); }
    c_cell(g, &C.turned, 2, 3, C_BOTH);
    c_cell(g, &C.his, 2, 1, 0); c_cell(g, &C.yours, 2, 2, C_THEME | C_YOU);   /* his tune, and yours back to him */
    if (lot) c_cell(g, &C.his, 2, 2, C_BOTH);
    c_cell(g, c_slow(theme), 1, 0, C_THEME);                   /* everything falls quiet */
    if (lot) c_cell(g, c_slow(&C.mot[th ? 0 : 1]), 1, 0, 0);
    c_trade(g, &C.mot[0]); c_trade(g, &C.mot[1]);              /* quick, a bar each */
    g->solo = C.ncell;                                         /* your gap, and he plays it back to you. If you stay quiet he fills in */
    c_cell(g, c_half(c_reply(theme), 16, &C.part), 2, 2, C_SOLO);
    c_cell(g, c_reply(theme), 2, 2, C_ROLL);
    if (lifts) C.lift_at = C.ncell * 32;
    c_cell(g, &C.mot[2], 3, 3, C_BOTH);                        /* the last chorus; in the middle of it two of your phrases at once */
    if (lot) c_cell(g, theme, 3, 3, C_BOTH);
    c_cell(g, theme, 3, 3, C_THEME | C_YOU); c_notes(&C.mot[other], 1);
    c_cell(g, &C.turned, 3, 3, C_BOTH);
    c_cell(g, c_slow(theme), 4, 1, C_THEME); c_cell(g, 0, 5, 0, 0);
    const int solo0 = g->solo, lift0 = C.lift_at >> 5;         /* what he says is chosen in the whole form, and moved along later */
    if (!lot) {                                                /* too long: parts go, until it lasts under three minutes */
        static const volatile int32_t frames_per_second = 44100;      /* see choose_layout */
        const int32_t f = play * 11025 / 1000;
        int cut = 0;
        for (; cut < 11; cut++) {
            int32_t fr = f * (21 - cut) * 32;
            for (int t = 1; t < 64; t++) fr += (f * t) >> 8;
            if (fr / frames_per_second + play * 2 / 1000 <= LONGEST) break;
        }
        if (cut) {
            uint8_t left[21];
            const int n = plain_cells(cut, left);
            int k = 0;
            for (int i = 0; i < C.nmel; i++) {
                const int c = cell_at(left, n, C.mel[i].t >> 5);
                if (c >= 0) { C.mel[k] = C.mel[i]; C.mel[k].t = (int16_t)(c * 32 + (C.mel[i].t & 31)); k++; }
            }
            C.nmel = k;
            for (int i = 0; i < n; i++) { C.cell[i] = C.cell[left[i]]; g->ages[i] = g->ages[left[i]]; }
            for (int i = n; i < 32; i++) g->ages[i] = (uint8_t)x->own;
            g->solo = (uint8_t)cell_at(left, n, solo0);
            if (lifts) { int i = 0; while (left[i] < lift0) i++; C.lift_at = i * 32; }
            C.ncell = (uint8_t)n; g->form = (uint8_t)(cut * 16);
        }
    }
    const int bars = C.bars = C.ncell * 2;
    FACT.th = th; FACT.lot = lot; FACT.score = bs; FACT.copy = x->copy; FACT.game = x->game; FACT.beat = mine != 0; FACT.trade = solo0 - 2; FACT.lift = lift0; FACT.two = solo0 + (lot ? 4 : 3);

    /* chords: for every bar the one that suits the tune, and follows well from the bar before */
    static const uint8_t CH[2][6] = { { 0, 1, 2, 3, 4, 5 }, { 0, 2, 3, 4, 5, 6 } };
    const uint8_t *ch = CH[C.mode];
    for (int b = 0; b < MAXCELL * 2; b++) C.say[b] = 0;               /* its first tagged note names the chord of a bar */
    for (int i = 0; i < C.nmel; i++) {
        const MelN *m = &C.mel[i];
        const int b = m->t >> 4;
        if (m->c && (!C.say[b] || m->t < C.sayt[b])) { C.say[b] = m->c; C.sayt[b] = m->t; C.sayr[b] = (uint8_t)(m->p % 12); }
    }
    for (int b = 0; b < bars; b++) if (C.say[b]) {                    /* and his own chord nearest to it, for the bars around */
        int bd = 99;
        for (int i = 0; i < 6; i++) {
            const int q = (C.sayr[b] - (C.key + C.S[ch[i]]) % 12 + 12) % 12, d = mini(q, 12 - q);
            if (d < bd) { bd = d; C.sayd[b] = ch[i]; }
        }
    }
    int32_t sc[6], ns[6];
    for (int i = 0; i < 6; i++) sc[i] = c_fit(0, ch[i]);
    for (int b = 1; b < bars; b++) {
        for (int j = 0; j < 6; j++) {
            int32_t m = -0x7fffffff;
            int w = 0;
            for (int i = 0; i < 6; i++) { int32_t s = sc[i] + c_move(ch[i], ch[j]); if (s > m) { m = s; w = i; } }
            ns[j] = m + c_fit(b, ch[j]) + (int32_t)rnd(4); C.back[b][j] = (uint8_t)w;
        }
        for (int j = 0; j < 6; j++) sc[j] = ns[j];
    }
    int at = 0;
    for (int j = 1; j < 6; j++) if (sc[j] > sc[at]) at = j;
    for (int b = bars - 1; b >= 0; b--) { C.chord[b] = ch[at]; if (b) at = C.back[b][at]; }
    for (int b = 0; b < bars; b++) {                                  /* what each bar really sounds: the chord you pressed, shape and all, or his triad */
        const int n = C.say[b] ? SHAPE_N[C.say[b]] : 3;
        for (int i = 0; i < n; i++) C.ct[b][i] = (uint8_t)(C.say[b] ? (C.sayr[b] + SHAPE[C.say[b]][i]) % 12 : c_tone(C.chord[b], i));
        C.ctn[b] = (uint8_t)n; C.cmask[b] = 0;
        for (int i = 0; i < n; i++) C.cmask[b] |= (uint16_t)(1u << C.ct[b][i]);
    }

    /* outside the theme, long or leaning notes settle onto the chord. The theme stays as you played it. */
    for (int i = 0; i <= MAXCELL; i++) C.onset[i] = 0;
    g->n = 0;
    player_drums(g, mine);
    for (int i = 0; i < C.ncell; i++) {
        const int e = C.cell[i].e;
        FACT.kinds[i] = !i ? 'F' : i == C.ncell - 1 ? 'Z' : e == 3 ? 'F' : e == 4 ? 'C' : e == 0 ? 'N' : e == 1 || (C.cell[i].f & C_SOLO) ? 'L' : 'M';
    }
    beat_plan(g, mine, FACT.kinds, C.ncell);
    for (int i = 0; i < C.nmel; i++) {
        MelN *m = &C.mel[i];
        if (!m->th && m->t % 4 == 0 && m->d >= 3) m->p = (int16_t)c_settle(m->p, C.cmask[m->t >> 4], 0);
        C.onset[m->t >> 5] |= 1u << (m->t & 31);
    }
    for (int i = 0; i < C.nmel; i++) {
        static const uint8_t LOUD[5] = { 0, 50, 46, 54, 44 };
        const MelN *m = &C.mel[i];
        const uint32_t T = C.cmask[m->t >> 4];
        const int last = m->s == 3;
        if (m->mate) { c_add(g, m->t, m->t % 4 == 0 ? c_settle(m->p, T, 0) : m->p, m->d, MATE, last ? 38 : 46); continue; }
        const int32_t l = LOUD[m->s] + (m->t % 16 == 0 ? 6 : 0) - (int32_t)rnd(5);
        c_add(g, m->t, m->p, m->d, LEAD, l);
        if (m->c && m->s < 4 && m->d >= 2) c_add(g, m->t, c_settle(m->p, T, 3), m->d, LEAD, 24);
        if (!m->duo) continue;
        const int32_t up = c_pit(c_deg(m->q) + 2), on = m->d >= 3 ? c_settle(up, T, 0) : up;
        c_add(g, m->t, on == m->p ? up : on, m->d, MATE, last ? 42 : 40);                   /* him, a third above you */
        if (sings && last) c_add(g, m->t, c_pit(c_deg(m->q) + 4), m->d, MATE, 26);           /* a perfect copy: he finds a third part */
        if (x->guest && last) c_add(g, m->t, m->p - 12, m->d, MATE, 39);                     /* the old singer, an octave under you */
    }
    /* intro: the note you picked, then the first notes of the theme, far away */
    c_add(g, 0, x->pick < 65 ? x->pick + 12 : x->pick, 8, BELL, 46);
    for (int i = 0; i < theme->n && i < 3; i++) c_add(g, 8 + i * 8, theme->x[i].p + (theme->x[i].p < 76 ? 12 : 0), 8, BELL, 40);

    const Band *B = &BAND[style];
    FACT.style = style;
    uint8_t riff[8][4];
    int nriff = B->nb;
    for (int i = 0; i < nriff; i++) for (int j = 0; j < 4; j++) riff[i][j] = B->b[i][j];
    if (style < 5 && rnd(2)) {                                        /* half the time a bass line everybody knows: the one that sits best on the kicks */
        int most = -99, r = 0;
        for (int i = 0; i < N_RIFFS; i++) {
            int s = (int)rnd(4);
            for (int j = 0; j < RIFFS[i].n; j++) { const int at = RIFFS[i].b[j][0]; s += (mine ? mine[at] & D_K : index_of(B->k, B->nk, at) >= 0) ? 3 : -1; }
            if (s > most) { most = s; r = i; }
        }
        nriff = RIFFS[r].n;
        for (int i = 0; i < nriff; i++) {
            const int at = RIFFS[r].b[i][0];
            riff[i][0] = (uint8_t)at; riff[i][1] = RIFFS[r].b[i][1]; riff[i][2] = (uint8_t)clampi((i + 1 < nriff ? RIFFS[r].b[i + 1][0] : 16) - at, 1, 6); riff[i][3] = at ? at & 3 ? 38 : 44 : 52;
        }
    }
    int32_t prev[4] = { 57, 60, 64, 0 };
    int held = 3;                                                     /* how many voices the pad held last bar */
    for (int b = 0; b < bars; b++) {
        const int cl = b >> 1, s = C.cell[cl].s, e = C.cell[cl].e, t = b * 16, groove = e == 2 || e == 3, more = cl + 1 < C.ncell;
        const uint8_t *T = C.ct[b];
        if (b < bars - 1) {
            int32_t P[4], bv[4] = { 0, 0, 0, 0 }, bm = 999;
            int k = 0;
            const int drop = C.ctn[b] > 4 ? 2 : -1;                   /* the pad holds up to four: a five-note shape leaves out its fifth */
            for (int i = 0; i < C.ctn[b]; i++) if (i != drop) P[k++] = T[i];
            for (int i = 0; i < k; i++) {
                int32_t v[4], mv = 0;
                v[0] = c_up(53, P[i]);
                for (int j = 1; j < k; j++) v[j] = c_up(v[j - 1], P[(i + j) % k]);
                for (int j = 0; j < k; j++) mv += absi(v[j] - (j < held ? prev[j] : prev[held - 1] + 4));
                if (mv < bm) { bm = mv; for (int j = 0; j < k; j++) bv[j] = v[j]; }
            }
            held = k;
            for (int i = 0; i < k; i++) { prev[i] = bv[i]; if (e != 4) c_add(g, t, bv[i], b == bars - 2 ? 30 : 16, PAD, e == 0 ? 48 : 36); }
            const int32_t root = c_up(41, T[0]), fifth = root + 7 > 54 ? root - 5 : root + 7;
            if (groove) for (int i = 0; i < nriff; i++) { const uint8_t *q = riff[i]; c_add(g, t + q[0], q[1] == 2 ? root + 12 : q[1] ? fifth : root, q[2], BASS, q[3]); }
            else if (e == 4) c_add(g, t, root, 3, BASS, 46);
            else c_add(g, t, root, e ? 12 : 16, BASS, 40);
            if (e == 2 && !(C.cell[cl].f & C_SOLO)) for (int j = 0; j < B->nc; j++) for (int i = 1; i < k; i++) c_add(g, t + B->c[j], bv[i] + 12, 2, BELL, 22);   /* little chords between the beats */
        }
        if (e == 3 || (e == 0 && s == 1)) {                           /* the sparkle on top, twice as quick in the last chorus */
            static const uint8_t UP[8] = { 0, 1, 2, 1, 0, 2, 1, 2 };
            const int q = s == 3 ? 1 : 2;
            for (int i = 0; i < 16; i += q) {
                const int tt = t + i;
                if (i && (C.onset[tt >> 5] >> (tt & 31) & 1)) continue;
                if (e == 0 && i % 4) continue;
                const int32_t l = (q == 1 ? 16 : 22) + (int32_t)rnd(8);
                c_add(g, tt, c_up(i & 8 ? 84 : 72, T[UP[(i >> (q - 1)) & 7] % C.ctn[b]]), 3, BELL, l);
            }
        }
        /* drums */
        if (mine) continue;
        if (s == 5) { if (!(b & 1)) { c_add(g, t, 36, 4, KICK, 50); c_add(g, t, 63, 16, SHAKE, 40); } continue; }
        const int turn = (b & 1) && more && (C.cell[cl + 1].e != e || C.cell[cl + 1].s != s) && e, roll = (C.cell[cl].f & C_ROLL) && (b & 1);
        if (groove) {
            if (!(b & 1) && e == 3 && (C.cell[cl - 1].e != 3 || t == C.lift_at)) c_add(g, t, 63, 16, SHAKE, 36);            /* a crash where a chorus begins */
            if (!roll) {
                for (int i = 0; i < B->nk; i++) { const int k = B->k[i]; if (!(turn && k > 11)) c_add(g, t + k, 36, 4, KICK, (k ? 46 : 56) - (e == 3 ? 6 : 0)); }
                for (int i = 0; i < B->ns; i++) { const int k = B->s[i][0], n = B->s[i][1]; if (!(turn && k > 9)) c_add(g, t + k, n, 3, SNARE, n == 70 ? 30 : lively ? 44 : 40); }
                for (int i = 0; i < (turn ? 10 : 16); i++) {
                    const int h = B->h[i] - '0';
                    if (!h) continue;
                    const int32_t l = (h == 3 ? 28 : h == 2 ? 32 : 14) + (int32_t)rnd(6);
                    c_add(g, t + i, h == 3 ? HAT_OPEN : 60, h == 3 ? 2 : 1, SHAKE, l);
                }
            }
        } else if (e == 1) {
            c_add(g, t, 36, 4, KICK, 50); if ((b & 1) && s < 4) c_add(g, t + 10, 36, 3, KICK, 38);
            for (int i = 0; i < 16; i += 4) { const int32_t l = (i % 8 ? 30 : 18) + (int32_t)rnd(6); c_add(g, t + i, 60, 1, SHAKE, l); }
        } else if (e == 4) {
            for (int k = 0; k < 16; k += 8) c_add(g, t + k, 36, 4, KICK, 54);
            for (int k = 4; k < 16; k += 8) c_add(g, t + k, 62, 3, SNARE, 46);
            if (b & 1) c_add(g, t + 14, 62, 2, SNARE, 30);
        }
        if (roll) {                                                   /* here it comes */
            for (int i = 0; i < 16; i += i < 8 ? 2 : 1) c_add(g, t + i, 55, 2, SNARE, 16 + i * 2);
            for (int k = 0; k < 16; k += 4) c_add(g, t + k, 36, 3, KICK, 44 + (k >> 1));
        } else if (turn) {                                            /* round the toms */
            static const uint8_t ROUND[3] = { 1, 6, 7 };
            const uint8_t *f = FILLS[rnd(N_FILLS)];
            for (int i = 2; i < 8; i++) for (int j = 0; j < 3; j++) { const uint8_t *D = DRUMS[ROUND[j]]; if (f[i] >> ROUND[j] & 1) c_add(g, t + 8 + i, D[1], D[3], D[0], 32 + i * 2); }
        }
    }
    /* home */
    const int32_t fin = c_settle(theme->x[0].p, 1u << C.key % 12, 0);
    c_add(g, (bars - 2) * 16, fin, 24, LEAD, 46); c_add(g, (bars - 2) * 16, c_pit(c_deg(fin) + 2), 24, MATE, 34);
    for (int i = 0; i < 3; i++) c_add(g, (bars - 2) * 16 + 8 + i * 4, c_up(72, c_tone(0, i)), 12, BELL, 34 - i * 4);
    song_sort(g);
    finish_song(g,x,med);
    g->key = (uint8_t)C.key; g->mode = (uint8_t)C.mode; g->beat = (uint16_t)play; g->bars = (uint8_t)bars;
    g->lift = (uint8_t)(C.lift_at >> 5); g->theme = (uint8_t)th; g->style = (uint8_t)style; g->swing = B->sw; g->duel = 0; g->cup = 0;
}

/* ---------- a song and who sang it, as saved ---------- */
/* V28 begins a clean shelf. 0..79 song, 80..87 profile (version, room, heir,
 * options, special form, drum loop flag, reserved byte), events, CRC over the whole record. */
#define SONG_MAGIC 0x38555447u
#define SONG_MAGIC_6 0x36555447u
#define SONG_MAGIC_5 0x35555447u
#define SONG_MAGIC_3 0x33555447u
#define SONG_HEAD 88
#define SONG_MAX (SONG_HEAD + MAXEV * 4 + 4)
_Static_assert(SONG_MAX <= sizeof spare, "a song is packed in spare");
static uint32_t guy_crc32(const uint8_t *b, uint32_t n)
{
    uint32_t c = 0xFFFFFFFFu;
    while (n--) { c ^= *b++; for (int k = 0; k < 8; k++) c = c >> 1 ^ (0xEDB88320u & (0u - (c & 1u))); }
    return ~c;
}
static void put32(uint8_t *b, uint32_t v) { b[0] = (uint8_t)v; b[1] = (uint8_t)(v >> 8); b[2] = (uint8_t)(v >> 16); b[3] = (uint8_t)(v >> 24); }
static uint32_t get32(const uint8_t *b) { return b[0] | (uint32_t)b[1] << 8 | (uint32_t)b[2] << 16 | (uint32_t)b[3] << 24; }
static uint32_t song_pack(const Song *s, uint32_t no, uint8_t *b)
{
    const uint32_t len = SONG_HEAD + s->n * 4u + 4u;
    put32(b, SONG_MAGIC); b[4] = (uint8_t)s->n; b[5] = (uint8_t)(s->n >> 8); b[6] = s->key; b[7] = s->mode;
    b[8] = (uint8_t)s->beat; b[9] = (uint8_t)(s->beat >> 8); b[10] = s->bars; b[11] = s->lift;
    for (int i = 0; i < 24; i++) b[12 + i] = (uint8_t)s->title[i];
    put32(b + 36, no); b[40] = s->guy.n; b[41] = s->guy.shiny;
    for (int i = 0; i < 10; i++) b[42 + i] = s->guy.path[i];
    for (int i = 0; i < 16; i++) b[52 + i] = (uint8_t)(s->ages[i * 2] | s->ages[i * 2 + 1] << 4);
    b[68] = s->style; b[69] = s->swing; b[70] = (uint8_t)s->vox; b[71] = (uint8_t)(s->vox >> 8);
    b[72] = s->inst; b[73] = s->cup; b[74] = s->wins[0]; b[75] = s->wins[1]; b[76] = s->wins[2]; b[77] = (uint8_t)(s->dream | (s->met ? 128 : 0)); b[78] = (uint8_t)(s->vox >> 16); b[79] = s->form;
    b[80]=1; b[81]=s->room; b[82]=(uint8_t)s->heir; b[83]=(uint8_t)(s->heir>>8); put32(b+84,s->options); b[85]=s->guy.special; b[86]=s->loop;
    for (uint32_t i = 0; i < s->n; i++) put32(b + SONG_HEAD + i * 4, s->ev[i]);
    put32(b + len - 4, guy_crc32(b, len - 4));
    return len;
}
static int song_unpack(const uint8_t *b, Song *s)              /* 1 = a good song */
{
    const uint32_t n=b[4]|(uint32_t)b[5]<<8, len=SONG_HEAD+n*4+4;
    if(get32(b)!=SONG_MAGIC || n>MAXEV || get32(b+len-4)!=guy_crc32(b,len-4))return 0;
    if(b[80]!=1 || b[81]>=4 || b[83]>=64 || b[6]>=12 || b[7]>1 || b[40]>5 || b[73]>3)return 0;
    s->room=b[81]; s->heir=(uint16_t)(b[82]|b[83]<<8);
    s->options=b[84]<28&&(b[84]&12)!=12?b[84]:0;
    s->n=(uint16_t)n; s->key=b[6]; s->mode=b[7]; s->beat=(uint16_t)(b[8]|b[9]<<8); s->bars=b[10]; s->lift=b[11]; s->theme=0;
    s->loop=b[86]<3?b[86]:0;                                   /* 1: a 1.1.1 song, your beat straight through. 2: arranged */ s->solo=0; s->style=b[68]; s->swing=b[69]; s->vox=b[70]|(uint32_t)b[71]<<8|(uint32_t)b[78]<<16;
    s->duel=0; set_form(s,b[79]);
    if(s->style>=NBAND || (s->style>=9 && (!layout_of(s) || layout_of(s)->n*2!=s->bars)))return 0;
    s->inst=b[72]; s->cup=b[73]; s->dream=b[77]&127; s->met=b[77]>>7;
    for(int i=0;i<3;i++)s->wins[i]=b[74+i];
    for(int i=0;i<32;i++){
        int a=b[52+(i>>1)]>>((i&1)*4)&15;
        s->ages[i]=(uint8_t)((a&8)|mini(a&7,5));
    }
    for (int i = 0; i < 24; i++) s->title[i] = (char)b[12 + i];
    s->title[23] = 0;
    s->no = get32(b + 36); s->guy.n = b[40]; s->guy.special=b[85]<=3?b[85]:0; s->guy.shiny = b[41];
    for (int i = 0; i < 10; i++) s->guy.path[i] = b[42 + i];
    for (uint32_t i = 0; i < n; i++) s->ev[i] = get32(b + SONG_HEAD + i * 4);
    return 1;
}
#endif
