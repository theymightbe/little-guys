/* SPDX-License-Identifier: GPL-3.0-only */
/* Little guy: him. The keys, what he says, a visit from egg to song to goodbye, the shelf, the lights, the screen.
 * A port of Part 1 of the browser prototype: port/trace.c plays the same made-up visits as the prototype and compares every
 * picture, light and sample.
 *
 * The main loop calls game_key / game_pad / game_knob / game_heat / game_feed / game_toy / game_step / game_draw / game_lights. The audio interrupt calls
 * game_audio. The two only meet in two small queues, the sequencer's on / done flags, the drum loop (dl, read with loop_at), and
 * the song (which is never changed while it plays).
 * The device gives: GUY_LOAD(slot, buf), GUY_SAVE(slot, buf) (SONG_MAX bytes; true = worked; a song from before may be shorter),
 * GUY_HUSH(), GUY_UNHUSH(). */
#ifndef GUY_GAME_H
#define GUY_GAME_H
#include <stdint.h>
static void snd_event(uint32_t e);
#define GUY_ON_EVENT(e) snd_event(e)
#include "guy_music.h"
#include "guy_script.h"
#include "guy_art.h"
#include "guy_body.h"
#include "guy_garden.h"
#ifndef RING_PUBLISH
#define RING_PUBLISH() __asm__ volatile("" ::: "memory")
#endif

/* ---------- between the main loop and the audio interrupt ---------- */
enum { CMD_ON, CMD_OFF, CMD_STOP, CMD_DRUM, CMD_SKIP, CMD_TUNE, CMD_GUEST, CMD_VOX, CMD_CROON, CMD_SING };
typedef struct { uint8_t op, p, note, vel; int32_t left, id, wait; } Cmd;
#define NCMD 128u
#define NSEV 128u
static Cmd cmdq[NCMD];
static uint32_t sevq[NSEV];
static volatile uint32_t cmd_w, cmd_r, sev_w, sev_r;

static void snd_push(const Cmd *c)                             /* main loop */
{
    if (cmd_w - cmd_r >= NCMD) return;
    cmdq[cmd_w % NCMD] = *c;
    RING_PUBLISH();
    cmd_w = cmd_w + 1u;
}
static void snd_on(int p, int note, int vel, int32_t left, int32_t id, int32_t wait)
{
    Cmd c = { CMD_ON, (uint8_t)p, (uint8_t)note, (uint8_t)vel, left, id, wait };
    snd_push(&c);
}
static void snd_off(int32_t id) { Cmd c = { CMD_OFF, 0, 0, 0, 0, id, 0 }; snd_push(&c); }
static void snd_stop(void) { Cmd c = { CMD_STOP, 0, 0, 0, 0, 0, 0 }; seq.on = 0; snd_push(&c); }
static void snd_drum(int d, int vel, int32_t frames) { Cmd c = { CMD_DRUM, 0, (uint8_t)d, (uint8_t)vel, frames, 0, 0 }; snd_push(&c); }
static void snd_skip(int d, int s) { Cmd c = { CMD_SKIP, 0, (uint8_t)d, 0, 0, s, 0 }; snd_push(&c); }
static void snd_play(const Song *s, int join)                  /* the interrupt leaves seq alone while on is 0. join: when the loop ends */
{
    seq.on = 0; RING_PUBLISH();
    seq_cue(s, join); RING_PUBLISH();
    seq.on = 1;
}
static void snd_genes(int op, int p, const int8_t *a)          /* whose voices the keys have; or the guest's, made from voice p */
{
    Cmd c = { (uint8_t)op, (uint8_t)p, (uint8_t)a[4], 0, (int32_t)((uint32_t)(uint8_t)a[0] | (uint32_t)(uint8_t)a[1] << 8 | (uint32_t)(uint8_t)a[2] << 16 | (uint32_t)(uint8_t)a[3] << 24), 0, 0 };
    snd_push(&c);
}
static void snd_vox(int who, uint32_t n) { Cmd c = { CMD_VOX, (uint8_t)who, 0, 0, (int32_t)n, 0, 0 }; voice_from(n, &vox_now[who]); snd_push(&c); }   /* whose throat he sings with, or his guest */
static void snd_croon(int note, int vel, int32_t frames) { Cmd c = { CMD_CROON, 0, (uint8_t)note, (uint8_t)vel, frames, 0, 0 }; snd_push(&c); }
static void snd_sing(int i, int note, int vel, int32_t frames) { Cmd c = { CMD_SING, (uint8_t)i, (uint8_t)note, (uint8_t)vel, frames, 0, 0 }; snd_push(&c); }      /* one of his syllables */
static void snd_event(uint32_t e)                              /* audio interrupt: a note of his song, for the eyes */
{
    if (sev_w - sev_r >= NSEV) return;
    sevq[sev_w % NSEV] = e;
    RING_PUBLISH();
    sev_w = sev_w + 1u;
}
static void game_audio(int32_t *out, uint32_t n)               /* audio interrupt */
{
    while (cmd_r != cmd_w) {
        const Cmd *c = &cmdq[cmd_r % NCMD];
        if (c->op == CMD_ON) voice_on(c->p, c->note, c->vel, c->left, c->id, c->wait);
        else if (c->op == CMD_OFF) voice_off(c->id);
        else if (c->op == CMD_DRUM) strike(DRUMS[c->note][0], DRUMS[c->note][1], c->vel, c->left);
        else if (c->op == CMD_SKIP) dl.skip[c->id & 31] = (uint16_t)(dl.skip[c->id & 31] | 1u << c->note);
        else if (c->op == CMD_VOX) voice_from((uint32_t)c->left, &VOX[c->p & 1]);
        else if (c->op == CMD_CROON) utter(VOX[0].say, 0, VOX[0].nsay, 0, c->note, c->left, c->vel, 0);
        else if (c->op == CMD_SING) { const int k = c->p % VOX[0].nsay; utter(VOX[0].say, k, k + 1, 0, c->note, c->left, c->vel, 0); }
        else if (c->op >= CMD_TUNE) {
            const uint32_t w = (uint32_t)c->left;
            const int8_t a[GENES] = { (int8_t)w, (int8_t)(w >> 8), (int8_t)(w >> 16), (int8_t)(w >> 24), (int8_t)c->note };
            if (c->op == CMD_TUNE) tune_voice(a); else bend(&PATCH[c->p], a, &PATCH[GUEST_VOICE]);
        }
        else { hush_words(); for (int i = 0; i < NVOICE; i++) if (V[i].on && V[i].left > 0) { V[i].stage = 2; V[i].left = 0; } }
        RING_PUBLISH();
        cmd_r = cmd_r + 1u;
    }
    synth_audio(out, n);
}

/* ---------- him ---------- */
enum { ASLEEP, WAIT, HEAR, THINK, TALK, GATHER, SING, SHELF, EVOLVE, ASK, LEAVE, EAT, HATCH, DARES, SHOW, COPY, BECOME, NAME, INTRO, TAP, DRUM, OFFER, BATTLE, MULL };   /* INTRO: the title, once, at power-on */
#define BITE 420                                               /* ms: one bite, and how much of it the cookie is in the air */
#define FALL 200
#define LAID 1400                                              /* ms: how long he squirms before the egg is out */
#define KEY_LO 53
#define KEY_HI 79
#define HOLD 10
#define NSONG 8
static const uint8_t WHITE[16] = { 53, 55, 57, 59, 60, 62, 64, 65, 67, 69, 71, 72, 74, 76, 77, 79 };
static const uint8_t BLACK[11] = { 54, 56, 58, 61, 63, 66, 68, 70, 73, 75, 78 };

typedef struct { uint8_t note, w, shape, pick; int8_t idx, rec; uint8_t p; int32_t at; } Held;   /* p: the pitch, 0 = a black key; pick: the one that hatched him; idx, rec: where it is in the phrase, in the gap, -1 = not */
typedef struct { uint8_t t, n, note[5], up; int32_t ms; } Rec;   /* what you play in the gap: when, the notes, his third above (0 = none), how long */
#define NREC 28
static struct {
    uint8_t st, next, listen, full, nudges, replay, asking, hold, shape, key, mode, npast, nheld, chomps, bites;
    uint8_t pick, fed, copy, si, again, back, cut, has_tune, ngot, got[MAXTUNE], good[MAXTUNE], ate[MAXPH + 1];
    int8_t cur;                                                /* the key he is playing to you, -1 = none */
    int32_t since, t0, last_up, t_at, cur_end;
    Phrase tune;                                               /* for you to copy */
    uint8_t old_tune;                                          /* it is a bit of a song people know */
    const char *say[32], *saying;                              /* a remark for each two-bar cell of the song, mostly none; the one on screen */
    int32_t say_at, cell;
    uint8_t game, marks[4], tries, round;                      /* the teen's game. marks: the keys that matter in it */
    int8_t heat;                                               /* how far you were from the hidden key, -1 = not tried */
    uint32_t out;                                              /* keys that are spent, a bit each */
    int32_t at, first, hum;
    uint32_t heir;                                             /* the body in the next egg */
    Phrase past[MAXPH + 1];                                    /* past[npast] is the one being played */
    Study study[MAXPH + 1];
    uint32_t used_say[8];                                      /* one bit a line */
    uint8_t used_first;
    Held held[KEY_HI - KEY_LO + 1];                            /* in the order they were pressed */
    Guy guy, was;
    char line[LONGEST_LINE + 8], script[LONGEST_SCRIPT + 48];
    char *more;                                                /* the bubbles still to come, 0 = none */
    const char *text;                                          /* the bubble on screen */
    int32_t tlen;
    uint8_t nlist, sel, list_slot[NSONG];                      /* the shelf, newest first */
    uint32_t list_no[NSONG];
    Guy list_guy[NSONG]; uint8_t list_style[NSONG];
    int8_t loaded, slot;                                       /* which slot shelf_song holds, -1 = none; where the new song is */
    uint8_t nrec, ei, has_guest, grew;                         /* ei: how much of the gap he has played back */
    int8_t genes[GENES];                                       /* whose voices the keys have now */
    Rec rec[NREC];
    Guy guest;                                                 /* who drops by in the song playing, from which tick */
    /* his heater and his food. temp: -10..10, fine from -3 to 3. moan: what he last complained about. need: 1 cold, 2 hot, 3 hungry, at the age need_at */
    int8_t temp;
    uint8_t hungry, belly, moan, nagged, need_at, need, ndrops;
    int32_t turned;
    struct { int32_t at; int16_t x; uint8_t down; } drops[10];
    /* his drum game, the tempo, and your beat */
    struct { uint8_t n, k[6]; uint16_t t[6]; } dr;
    uint8_t ndgot, dgot[6], ntaps, drum_seen[NDRUM];
    uint16_t nhits;
    int32_t ask_fix;                                           /* since when he waits for your word about your beat, 0 = he doesn't */
    uint8_t mulled;                                            /* he has thought about your ditties, this visit */
    int32_t play, taps[8], fin, hit_at[NDRUM];       /* play: ms a beat, 0 = not set. fin: after which lap he starts, 0 = you are still at it */
    uint8_t toyed;                                             /* which of the knobs at the right you have turned, a bit each */
    int32_t revox, voxed;                                      /* knob 1 while an old song plays; the voice he has now, -1 = none yet */
    uint8_t my_beat;                                           /* you drummed one: */
    uint16_t groove[32];
    /* what he wants, whether he got it, how well you looked after him; and the tournament: where he would go, how often each level was won,
     * what he has just won (what, which; or -1) */
    uint8_t room, dream, met, lvl, wins[3];
    int8_t fresh[2];
    int32_t care;
    int32_t guest_in, total;                                   /* total: the newest song's number is how many have ever been sung */
} G;
#define NDOT 80
static struct {
    int32_t bob, look, flinch, mouth, word, lead, bell30, twinkle, lead2, duet, grew_at, chew_at, heat_at, toy_at, dusk, guest_top;   /* lead, twinkle, lead2: white keys, -1 = none */
    uint8_t ndots;
    struct { uint8_t n, who, placed; int16_t a, x, y; } dots[NDOT];   /* who sang it: 0 bells, 1 you, 2 him, 3 his guest */
} F;
static Song sung, shelf_song;                                  /* the one he sings, the one you look at */
static int32_t sky[3];
#include "guy_round30.h"

/* adds s to the text at `to` (n long); the first `mark` in it becomes `with` */
static int str_add(char *to, int n, int max, const char *s, char mark, const char *with)
{
    for (; *s && n < max - 1; s++) {
        if (!mark || *s != mark) { to[n++] = *s; continue; }
        mark = 0;
        for (const char *w = with; *w && n < max - 1;) to[n++] = *w++;
    }
    to[n] = 0;
    return n;
}

/* a line from a list, and not the same one again until he has used them all */
enum { S_NEWBORN, S_BECAME, S_GOLDEN, S_KID, S_HEIR, S_GARDEN, S_TEASE, S_MORE, S_DARE, S_AGAIN, S_LAST, S_UNDONE, S_LATER, S_NUDGE1, S_NUDGE2, S_READY, S_STUFFED, S_CUT, S_TITLE, S_DONE, S_BYE,
    S_LOVED, S_MEAGER, S_SOFT, S_TURNS, S_HEARD, S_UNHEARD, S_HIGHER, S_GRAND, S_DOUBLE, S_FAMILY, S_AGES_AGO, S_STILL, S_PLAYED,
    S_COPIED, S_ASIDE = S_COPIED + 5, S_FIRSTS = S_ASIDE + 3, S_ANSWER = S_FIRSTS + N_FIRST, S_ECHOED = S_ANSWER + 4, S_GAMELINE = S_ECHOED + 3, S_FARED = S_GAMELINE + 5,
    S_MOAN = S_FARED + 5, S_EASED = S_MOAN + 4, S_SAME = S_EASED + 4, S_PRAISE = S_SAME + 4, S_HOLIDAY, S_POLITICS, S_FLIRT, S_ANYWAY, S_WHEEL, S_YOURBEAT, S_TOYED, S_OLDONE = S_TOYED + 4, S_CAMETRUE, S_NOTTRUE, S_STAY, S_RIVALSAY, S_CHAMPSAY, S_WON, S_LOST,
    S_WANT, S_BOAST = S_WANT + 10, NSAID = S_BOAST + 5 };
static uint16_t said[NSAID];
static const char *pick_of(const char *const *a, uint32_t n, int id)
{
    uint32_t m = said[id], i;
    if (m == (1u << n) - 1u) m = 0;
    do i = rnd(n); while (m >> i & 1u);
    said[id] = (uint16_t)(m | 1u << i);
    return a[i];
}
#define PICK(list) pick_of(list, N_##list, S_##list)
#define PICK_IN(list, i) pick_of(list[i].l, list[i].n, S_##list + (i))      /* from one of a few lists */

static const char *myself(const Guy *g) { return g->n == 5 ? PICK(BECAME) : PICK(NEWBORN); }
/* what he is called: by his head, and from his hat or hair once he has one */
static const char *nickname(const Guy *g) { return made(g) ? HEADNAME[parts_of(g).H] : NAMES[form_of(g) - 1]; }
static const char *name_of(const Guy *g)
{
    if(g->special)return g->special==1?"beat beetle":g->special==2?"chord king":"blue moon";
    static char s[40];
    static const char *const AGE[4] = { "egg", "baby ", "young ", "teen " };
    if (!made(g)) return NAMES[form_of(g) - 1];
    if (!g->n) return AGE[0];
    const Which W = parts_of(g);
    const int n = str_add(s, 0, sizeof s, g->n < 4 ? AGE[g->n] : g->n > 4 ? (pattern_of(g) == GOLDEN_SKIN ? "golden " : "rainbow ") : hat_of(g) ? HATWORD[hat_of(g) - 1] : HATNAME[HAIRS[W.T][3]], 0, 0);
    str_add(s, g->n == 4 ? str_add(s, n, sizeof s, " ", 0, 0) : n, sizeof s, HEADNAME[W.H], 0, 0);
    return s;
}

/* Pick candidates only where the musical fact is true. */
static const char *true_of(const char *const *l, int n, int (*when)(int, const Study *), const Study *f)
{
    uint8_t ok[16];
    int k = 0;
    for (int i = 0; i < n; i++) if (when(i, f)) ok[k++] = (uint8_t)i;
    return k ? l[ok[rnd((uint32_t)k)]] : "";
}
#define TRUE_OF(list, when, f) true_of(list, N_##list, when, f)
#include "guy_remarks.h"
static void candidates(const Song *s)                             /* right after compose() */
{
    const char **o = G.say;
    const Study *best = &C.st[FACT.th];
    Guy who;
    for (int i = 0; i < 32; i++) o[i] = "";
    if(layout_of(s)){style_remarks(s,layout_of(s));return;}
    const int early = (int)rnd(2), k = 1 + (int)rnd(3);
    if (early) o[1] = TRUE_OF(YOURS, yours_when, &C.st[0]); else o[4] = TRUE_OF(YOURS, yours_when, &C.st[1]);
    if (k == 1) o[10] = FACT.game == 5 ? PLAYED[1] : FACT.game ? PICK(PLAYED) : PICK_IN(ECHOED, FACT.copy == 5 ? 2 : FACT.copy > 2 ? 1 : 0);
    else if (!early) o[2] = PICK_IN(ANSWER, FACT.turned[0]);
    else o[5] = k == 2 ? (FACT.beat ? PICK(YOURBEAT) : BANDS[FACT.style]) : PICK_IN(ANSWER, FACT.turned[1]);
    const char *why = rnd(2) ? TRUE_OF(LIKEWHY, likewhy_when, best) : "";
    o[7] = FACT.score < 25 && rnd(2) ? PICK(MEAGER) : *why ? why : PICK(LOVED);
    if (guest_of(s, &who)) return;                             /* he gets the fifth */
    const int z = (int)rnd(FACT.lift ? 4 : 3);                 /* not where he sings words: see words_for */
    if (z == 0 && FACT.lot) o[13] = PICK(SOFT);
    else if (z < 2) o[FACT.trade] = PICK(TURNS);
    else if (z == 2) o[FACT.two] = rnd(2) ? PICK(DOUBLE) : PICK(GRAND);
    else o[FACT.lift + 1] = PICK(HIGHER);
}
static void musings(const Song *s)
{
    candidates(s);
    if(!layout_of(s) && s->form>>4){                           /* a short one of the old kind: to where the parts are now */
        uint8_t left[21]; const int k=plain_cells(s->form>>4,left);
        for(int i=0;i<32;i++)G.say[i]=i<k?G.say[left[i]]:"";
    }
    uint8_t ok[32]; int n=0;
    for(int i=1;i<(s->bars>>1)-1;i++)if(*G.say[i] && (i<s->solo-1 || i>s->solo+2))ok[n++]=(uint8_t)i;
    const int chosen=n?ok[rnd(n)]:-1;
    for(int i=0;i<32;i++)if(i!=chosen)G.say[i]="";
}
/* the same shape as an earlier phrase, in any key? -> its index or -1 */
static int reminds(const Study *f, int npast)
{
    int best = -1, bs = 69;
    for (int i = 0; i < npast; i++) {
        const Study *g = &G.study[i];
        int k = mini(f->n, g->n), hit = 0;
        if (k < 4 || absi(f->n - g->n) > 3) continue;
        for (int j = 1; j < k; j++) if (f->m[j].k - f->m[j - 1].k == g->m[j].k - g->m[j - 1].k) hit++;
        int s = idiv(hit * 100, maxi(f->n, g->n) - 1);
        if (s > bs) { bs = s; best = i; }
    }
    return best;
}
static void remark(const Study *f, int npast, int chomps, char *to, int max)
{
    const int r = reminds(f, npast);
    uint8_t fresh[N_FIRST], nfresh = 0;
    for (int i = 0; i < N_FIRST; i++) if (!(G.used_first >> i & 1) && first_when(i, f)) fresh[nfresh++] = (uint8_t)i;
    for (int i = 0; i < nfresh; i++) G.used_first |= (uint8_t)(1u << fresh[i]);   /* a first is only a first once, said or not */
    if (r >= 0 && rnd(4)) {
        const Study *g = &G.study[r];
        const char *e;
        if (f->mode == 1 && g->mode == 0) e = ". what happened to it?";
        else if (f->mode == 0 && g->mode == 1) e = ". it's cheered up.";
        else if (f->avg * 4 < g->avg * 3) e = ". in a hurry this time.";
        else if (f->avg * 3 > g->avg * 4) e = ". it got tired.";
        else if (f->pos > g->pos + 2) e = ", only higher.";
        else if (f->pos < g->pos - 2) e = ", only lower.";
        else e = ". i never forget.";
        str_add(to, str_add(to, 0, max, "that's the @ one again", '@', NTH[r]), max, e, 0, 0);
        return;
    }
    if (chomps < 3 && rnd(4)) { str_add(to, 0, max, PICK(TEASE), 0, 0); return; }   /* the only place he teases you for what you played */
    if (chomps > 3 && rnd(2)) { str_add(to, 0, max, PICK(PRAISE), 0, 0); return; }
    if (nfresh && npast && rnd(3)) { const int i = fresh[rnd(nfresh)]; str_add(to, 0, max, PICK_IN(FIRSTS, i), 0, 0); return; }
    uint32_t ok = 0, sum = 0;                                  /* the kinds that are true now */
    for (int i = 0; i < N_SAY; i++) if (say_when(i, f)) {
        ok |= 1u << i;
        for (int j = 0; j < SAY[i].n; j++) if (!(G.used_say[i >> 2] >> ((i & 3) * 8 + j) & 1u)) sum += SAY[i].w * SAY[i].w;
    }
    if (!ok) { str_add(to, 0, max, "mm.", 0, 0); return; }
    if (!sum) {                                                /* he has said it all: those kinds start over */
        for (int i = 0; i < N_SAY; i++) if (ok >> i & 1u) G.used_say[i >> 2] &= ~(0xFFu << ((i & 3) * 8));
        remark(f, 0, 3, to, max);
        return;
    }
    int32_t x = (int32_t)rnd(sum);
    for (int i = 0; i < N_SAY; i++) if (ok >> i & 1u) for (int j = 0; j < SAY[i].n; j++) {
        const uint32_t bit = 1u << ((i & 3) * 8 + j);
        if (G.used_say[i >> 2] & bit) continue;
        x -= SAY[i].w * SAY[i].w;
        if (x < 0) {
            char num[4];
            int n = 0;
            if (f->raw >= 10) num[n++] = (char)('0' + f->raw / 10);
            num[n++] = (char)('0' + f->raw % 10); num[n] = 0;
            G.used_say[i >> 2] |= bit;
            str_add(to, 0, max, SAY[i].l[j], '#', num);
            return;
        }
    }
}

/* ---------- the shelf: one song, and who sang it = one slot. Only the one you look at is unpacked ---------- */
#define PACKED ((uint8_t *)spare)
static int shelf_load(int slot)                                /* -> shelf_song */
{
    G.loaded = -1;
    if (!GUY_LOAD(slot, PACKED) || !song_unpack(PACKED, &shelf_song)) return 0;
    G.loaded = (int8_t)slot;
    return 1;
}
static void shelf_add(int slot)                                /* the one just loaded */
{
    int i = G.nlist++;
    while (i && G.list_no[i - 1] < shelf_song.no) { G.list_no[i] = G.list_no[i - 1]; G.list_slot[i] = G.list_slot[i - 1]; G.list_style[i]=G.list_style[i-1]; G.list_guy[i] = G.list_guy[i - 1]; i--; }
    G.list_no[i] = shelf_song.no; G.list_slot[i] = (uint8_t)slot; G.list_style[i]=shelf_song.style; G.list_guy[i] = shelf_song.guy;
}
static void shelf_drop(int slot)
{
    int n = 0;
    for (int i = 0; i < G.nlist; i++) if (G.list_slot[i] != slot) { G.list_no[n] = G.list_no[i]; G.list_style[n]=G.list_style[i]; G.list_guy[n] = G.list_guy[i]; G.list_slot[n++] = G.list_slot[i]; }
    G.nlist = (uint8_t)n;
}
static void shelf_save(const Song *s, int slot)
{
    for (uint32_t i = song_pack(s, s->no, PACKED); i < SONG_MAX; i++) PACKED[i] = 0;
    GUY_HUSH();
    (void)GUY_SAVE(slot, PACKED);
    GUY_UNHUSH();
    shelf_drop(slot);
    if (shelf_load(slot)) shelf_add(slot);                     /* only what really reads back is on the shelf */
}
static void shelf_keep(Song *s)                                /* a free slot, or the oldest song's */
{
    int slot = 0;
    for (int i = 0; i < G.nlist; i++) if (G.list_slot[i] == slot) { slot++; i = -1; }
    if (slot >= NSONG) slot = G.list_slot[G.nlist - 1];
    s->room=G.room; s->options=options29; s->heir=(uint16_t)G.heir;
    s->no = G.nlist ? G.list_no[0] + 1u : 1u;
    G.slot = (int8_t)slot;
    shelf_save(s, slot);
}
static const Song *shelf_sel(void)                             /* the one picked, 0 = "back to him" */
{
    if (G.sel >= G.nlist) return 0;
    if (G.loaded != G.list_slot[G.sel] && !shelf_load(G.list_slot[G.sel])) { shelf_drop(G.list_slot[G.sel]); return 0; }
    return &shelf_song;
}

static void new_guy(Guy *g) { g->n = 0; g->shiny = 0; g->special=0; for (int i = 0; i < 10; i++) g->path[i] = 0; }
static void set_genes(const Guy *g, int always)
{
    int8_t a[GENES];
    int same = !always;
    genes_of(g, a);
    for (int i = 0; i < GENES; i++) { if (a[i] != G.genes[i]) same = 0; G.genes[i] = a[i]; }
    if (!same) snd_genes(CMD_TUNE, 0, a);
}
static int levels(void) { return G.wins[1] ? 3 : G.wins[0] ? 2 : 1; }      /* a level opens once the one before it has been won */
static void outfit(Guy *g)                                     /* what a new egg has in it. What was won last is in it for sure */
{
    static const uint8_t SORT[4] = { 0, 1, 4, 5 };
    uint8_t own[48], W[6] = { 0 };
    for (int j = 0; j < 4; j++) {
        const int k = SORT[j], n = owned(k, G.wins, own), most = k == 0 ? mini(40 + n * 5, 80) : k == 1 ? mini(30 + n * 5, 70) : 34, odds = (int)rnd(100);
        if (n) { const uint8_t i = own[rnd((uint32_t)n)]; if (odds < most) W[k] = i; }
    }
    if (G.fresh[0] >= 0 && G.fresh[0] != 2 && G.fresh[0] != 3) { W[G.fresh[0]] = (uint8_t)G.fresh[1]; G.fresh[0] = -1; }
    wearing(g, W[5], W[0], W[4], W[1]);
}
static struct { uint8_t on, i, part; int8_t cur; int32_t si, end, at; Phrase fix; } M112;      /* the ditty he is thinking about, see guy_help112.h */
static void new_visit(void)                                   /* G.used_say stays: old remarks wait their turn */
{
    R30.kind=0; G.npast = 0; G.used_first = 0; G.mulled = 0; M112.on = 0;
    G.past[0].n = 0; G.full = 0; G.nudges = 0;
    new_guy(&G.guy); set_who(&G.guy, G.heir); G.heir = rnd(1u << 14);
    G.shape = 0; G.fed = 0; G.cut = (uint8_t)(5 + rnd(4)); G.has_tune = 0; G.copy = 0; G.ngot = 0; G.nrec = 0; G.grew = 0;
    static const uint8_t WHEN[5] = { 1, 2, 2, 4, 0 };
    G.play = 0; G.nhits = 0; G.ntaps = 0; G.fin = 0; G.ndgot = 0; for (int i = 0; i < 4; i++) twist[i] = 0;
    G.toyed = 0; G.temp = 0; G.hungry = 0; G.belly = 0; G.moan = 0; G.nagged = 0; G.ndrops = 0;
    G.need_at = WHEN[rnd(5)]; G.need = (uint8_t)(1u + rnd(3));
    G.dream = (uint8_t)((G.dream + 1u + rnd(9)) % 10u); G.met = 0; G.care = 0; G.my_beat = 0; outfit(&G.guy);
    const Guy *b = G.nlist ? &G.list_guy[rnd(G.nlist)] : 0;
    breed(&G.guy, G.nlist ? &G.list_guy[0] : 0, b);
    set_genes(&G.guy, 1);
}
static void tend(void);
#include "guy_visit29.h"
static int inkCount30,coat30;
static uint16_t inks30[4], frequency30[256];
#include "guy_intro29.h"
static void go(int st, int32_t now)
{
    if (G.st == INTRO && st != INTRO) snd_stop();
    if (st != HEAR) release29();
    G.st = (uint8_t)st; G.since = now;
}
static void hush_text(void) { G.text = ""; G.tlen = 0; }
static void bubble(int32_t now)                                /* the next one in G.more */
{
    char *s = G.more;
    G.text = s;
    while (*s && *s != '|') s++;
    G.tlen = (int32_t)(s - G.text);
    G.more = *s ? s + 1 : 0;
    *s = 0;
    G.t_at = now; F.word = 0; go(TALK, now);
}
/* what he is about to say, piece by piece, a bubble each: lead_in(...), then talk(...) */
static int nscript;
static void lead_in(const char *s, const char *with)           /* @ becomes `with` */
{
    if (!*s) return;
    if (nscript) nscript = str_add(G.script, nscript, sizeof G.script, "|", 0, 0);
    nscript = str_add(G.script, nscript, sizeof G.script, s, with ? '@' : 0, with);
}
static void talk(const char *text, const char *with, const char *then, int next, int listen, int32_t now)
{
    lead_in(text, with); if (then) lead_in(then, 0);
    nscript = 0;
    G.more = G.script; G.next = (uint8_t)next; G.listen = (uint8_t)listen; G.asking = 0;
    bubble(now);
}
static void key_name(char *to, int max, int key, int mode)
{
    str_add(to, str_add(to, 0, max, KEYNAME[key], 0, 0), max, mode ? " minor" : " major", 0, 0);
}
static void tend(void) { G.total = G.nlist ? (int32_t)G.list_no[0] : 0; paint_garden(G.total); }
/* ---------- the four knobs at the right. Nobody tells you about them; he has a word to say afterwards ---------- */
static int replaying(void) { return G.st == SING && G.replay; }
static uint32_t vox_no(void)
{
    const int re = replaying();
    const uint32_t base = re ? (sung.vox ? sung.vox : voice_no(&sung.guy)) : voice_no(&G.guy);
    const int32_t off = re ? G.revox : twist[0];
    uint8_t own[48];
    const int won = off && off % 7 == 0 ? owned(4, G.wins, own) : 0;      /* every seventh click of the knob is one of the voices he has won */
    const uint32_t lo = (base + (uint32_t)off) & 0xFFFFu;
    return (!re||off||(base&VOICE28)?VOICE28:0u) | (won ? own[absi(off / 7) % won] : off ? 0u : (base >> 16)&3u) << 16 | (lo ? lo : 1u);
}
static void clear_throat(void) { const int32_t n = (int32_t)vox_no(); if (n != G.voxed) { G.voxed = n; snd_vox(0, (uint32_t)n); } }
static void croon(int32_t frames, int vel) { snd_croon(48 + G.key, vel, frames); F.mouth = 256; }      /* a word of nonsense, on his home note */
static void game_toy(int i, int d, int32_t now)
{
    if(R30.kind){turn30(i,d);return;}
    if (menu29>=0 || G.st == INTRO || !d) return;
    if (G.st == WAIT) G.since = now;
    if (!i) {
        F.toy_at = now;
        if (G.st == SHELF) return;
        if (replaying()) G.revox += d; else twist[0] = twist[0] + d;
        clear_throat(); if (G.st != SING) croon(20000, 46);
    } else { twist[i] = clampi(twist[i] + d, -TWISTMAX, TWISTMAX); if (G.st != SING) snd_on(MY_TALK, 60 + G.key, 40, 9000, -2, 0); }
    if (!replaying() && G.st != SHELF) G.toyed = (uint8_t)(G.toyed | 1u << i);
}
/* ---------- his heater (PRESETS) and his food (ALGORITHM). Four visits in five he needs one of them, and you can always overdo it ---------- */
#define COMFY 3
#define FULL 8
#define MOSTFOOD 12
#define NDROP 10
#define DROP 620                                               /* ms: how long it falls */
static int trouble(void) { return G.temp < -COMFY ? 1 : G.temp > COMFY ? 2 : G.hungry ? 3 : G.belly > FULL ? 4 : 0; }
static int visiting(void) { return G.st != INTRO && G.st != LEAVE && G.st != OFFER && G.st != BATTLE && !(G.st == SING && G.replay); }
static void complain(void)                                     /* goes first in what he says next */
{
    const int t = trouble();
    G.moan = (uint8_t)t; G.nagged = 0; lead_in(PICK_IN(MOAN, t - 1), 0);
    if (t < 4) lead_in(HOWTO[t - 1], 0);
}
static const char *afterwards(void)                            /* did you do something about it? "" if there is nothing to say */
{
    const int m = G.moan;
    if (!m) {
        const unsigned k = G.toyed;
        int i = 0;
        G.toyed = 0;
        if (!k) return "";
        while (!(k >> i & 1u)) i++;
        return PICK_IN(TOYED, i);
    }
    if (trouble() != m) { G.moan = 0; G.care++; return PICK_IN(EASED, m - 1); }
    if (G.nagged) return "";
    G.nagged = 1; G.care--; return PICK_IN(SAME, m - 1);
}
/* ---------- his dream, and what he is made of inside ---------- */
static int came_true(void)
{
    int32_t raw = 0, shaped = 0, pos = 0, n = 0;
    for (int i = 0; i < G.npast; i++) { const Study *f = &G.study[i]; raw += f->raw; shaped += f->shaped; pos += f->pos * f->n; n += f->n; }
    pos = idiv(pos * 10, n);                                   /* tenths of a white key */
    switch (G.dream) {
    case 0: return G.play <= 540;
    case 1: return G.play >= 640;
    case 2: return shaped >= 4;
    case 3: return G.nhits >= 14;
    case 4: return pos <= 55;
    case 5: return pos >= 95;
    case 6: return raw >= 20;
    case 7: return G.copy >= 4;
    case 8: return G.fed >= 13;
    default: return raw <= 14;
    }
}
static void insides(uint8_t *s)                                /* rhythm, melody, harmony, power, heart: 5 to 99, all from how you played and looked after him */
{
    int32_t uneven = 0, raw = 0, shaped = 0, gaps = 0, ate = 0;
    const int32_t n = maxi(G.npast, 1), drums = mini(G.nhits, 20) * 5, copied = G.copy * 20;
    for (int i = 0; i < G.npast; i++) { const Study *f = &G.study[i]; uneven += mini(f->uneven, 100); raw += f->raw; shaped += f->shaped; gaps += mini(f->avg, 1000); ate += G.ate[i]; }
    const int32_t v[5] = { idiv((100 - idiv(uneven, n)) * 35 + drums * 45 + (G.game == 5 ? copied : 50) * 20, 100), idiv(idiv(ate * 100, n * 5) * 55 + copied * 45, 100),
        12 + shaped * 10, 8 + G.nhits * 3 + raw, 12 + idiv(gaps, n * 12) + G.care * 12 };
    for (int i = 0; i < 5; i++) s[i] = (uint8_t)clampi(v[i], 5, 99);
}
static const char *boast(void)
{
    uint8_t s[5];
    int b = 0;
    insides(s); s[3] = 0;
    for (int i = 1; i < 5; i++) if (s[i] > s[b]) b = i;
    return PICK_IN(BOAST, b);
}
static const char *aside(int n)                                /* now and then he adds something, by age: youth, teen, adult */
{
    const int k = (int)rnd(n == 2 ? 2 : n == 3 ? 3 : 5);
    return k == 0 ? PICK_IN(ASIDE, mini(n, 4) - 2) : k == 1 ? PICK(HOLIDAY) : k == 2 ? PICK(POLITICS) : PICK(FLIRT);
}
static void feeding(int32_t now)                               /* what has landed, he eats */
{
    int n = 0;
    for (int i = 0; i < G.ndrops; i++) {
        if (!G.drops[i].down && now - G.drops[i].at >= DROP) {
            if (G.belly < MOSTFOOD) {
                G.belly++; G.hungry = 0; F.bob = 256; F.chew_at = now;
                if (G.st != SING) { snd_on(SHAKE, 60, 34, 1600, -2, 0); snd_on(BLIP, 64 + G.belly, 30, 1200, -2, 400); }
                continue;
            }
            G.drops[i].down = 1; G.drops[i].x = (int16_t)(G.drops[i].x * 4);   /* no room: it stays on the floor */
        }
        G.drops[n++] = G.drops[i];
    }
    G.ndrops = (uint8_t)n;
}
static void ask(int32_t now)                                   /* G.guy.n is his age: 1 baby, 2 youth, 3 teen, 4 adult, 5 ultimate */
{
    char k[20];
    const char *s, *with = 0;
    int first = 0;
    const int n = G.guy.n, heir = n == 1 && !rnd(4) && G.nlist && (G.loaded == G.list_slot[0] || shelf_load(G.list_slot[0]));
    if (n > 3) s = PICK(LAST);
    else if (n > 1) s = PICK(MORE);
    else if (G.guy.shiny & 1) s = PICK(GOLDEN);
    else if (heir) { s = PICK(HEIR); with = shelf_song.title; }
    else if (G.total >= 15 && !rnd(5)) s = PICK(GARDEN);
    else { key_name(k, sizeof k, G.key, G.mode); s = PICK(KID); with = k; }
    if (n == G.need_at) {
        G.need_at = 0;
        if (!trouble()) { if (G.need == 3) G.hungry = 1; else G.temp = G.need == 1 ? -7 : 7; }
    }
    const int t = trouble();
    if (t && t != G.moan) { complain(); first = 1; }
    else if (n > 3 && rnd(4)) { lead_in(aside(n), 0); first = 1; }   /* grown up, he likes to chat first */
    if (t && first) { s = PICK(ANYWAY); with = 0; }
    talk(s, with, 0, WAIT, 1, now);
    G.asking = 1;
}
/* ---------- his games: 0 repeat after me, 1 the last note, 2 hold the lights, 3 hot and cold, 4 catch the light, 5 copy his
 * drumming. Each ends with G.copy,
 * 1 to 5, and in G.got at most as many white keys as his tune has: that is all the song wants to know ---------- */
static void set_marks(void)
{
    static const uint8_t TWIST[4][4] = { { 0, 2, 4, 7 }, { 0, 2, 4, 6 }, { 0, 3, 4, 7 }, { 0, 4, 7, 9 } };
    uint8_t *M = G.marks;
    G.game = (uint8_t)(G.game==6?rnd(6):(G.game + 1u + rnd(5)) % 6u);           /* never the same one twice running */
    M[0] = M[1] = M[2] = M[3] = 0;
    if (G.game == 1) {                                         /* the true one, and two others */
        M[0] = G.tune.k[G.tune.n - 1];
        for (int i = 1; i < 3; i++) do { const int32_t way = rnd(2) ? 1 : -1; M[i] = (uint8_t)clampi(M[0] + way * (1 + (int32_t)rnd(4)), 0, 15); } while (M[i] == M[0] || (i == 2 && M[2] == M[1]));
    } else if (G.game == 2) {
        const uint8_t *c = TWIST[rnd(4)];
        const uint32_t b = rnd(16u - c[3]);
        for (int i = 0; i < 4; i++) M[i] = (uint8_t)(b + c[i]);
        for (int i = 3; i > 0; i--) { const uint32_t j = rnd((uint32_t)i + 1u); const uint8_t x = M[i]; M[i] = M[j]; M[j] = x; }
    } else if (G.game == 3) M[0] = (uint8_t)rnd(16);
    else if (G.game == 4) for (int i = 0; i < 4; i++) M[i] = (uint8_t)(3u + rnd(10));
    else if (G.game == 5) {                                    /* five or six strokes on three drums, starting with the kick */
        static const uint8_t ONE[2] = { 1, 4 }, TWO[4] = { 2, 3, 5, 7 };
        uint8_t kit[3] = { 0, 0, 0 };
        uint8_t *k = G.dr.k;
        int t = 0;
        kit[1] = ONE[rnd(2)]; kit[2] = TWO[rnd(4)]; G.dr.n = (uint8_t)(5u + rnd(2));
        const uint8_t *b = BARS[rnd(N_BARS)];                  /* a real beat, every other sixteenth of it, one drum at a time */
        for (int i = 0, j = 0, last = 0; i < G.dr.n; j = (j + 2) % 16) {
            const int m = b[j];
            if (!m && i && t - last < 600) { t += 300; continue; }
            int d = !i || ((m & D_K) && !(m & SNARES)) ? 0 : m & (SNARES | D_R) ? 1 : 2;
            if (i > 1 && kit[d] == k[i - 1] && kit[d] == k[i - 2]) d = (d + 1) % 3;
            k[i] = kit[d]; last = t; G.dr.t[i++] = (uint16_t)t; t += 300;
        }
    }
}
static void set_game(int32_t now) { G.ngot = 0; G.ndgot = 0; G.out = 0; G.tries = 0; G.round = 0; G.heat = -1; G.hum = 0; G.at = now + 700; G.last_up = now; for (int i = 0; i < MAXTUNE; i++) G.good[i] = 0; }
static void settle_game(int score, int32_t now) { G.copy = (uint8_t)score; go(THINK, now); }
static const uint8_t LIGHTSTEP[4] = { 115, 100, 85, 75 };      /* ms a key: faster every time */
static int light_at(int32_t now)
{
    const int32_t t = now - G.at;
    if (t < 0) return -1;
    const int32_t x = t / LIGHTSTEP[G.round & 3] % 30;
    return (int)(x < 16 ? x : 30 - x);
}
static int is_held(int w) { for (int i = 0; i < G.nheld; i++) if (G.held[i].p && G.held[i].w == w) return 1; return 0; }
static void chime(int w) { snd_on(BELL, deg_pitch(G.key, G.mode, w + 7), 40, 9000, -2, 0); }
static void next_light(int32_t now)
{
    G.round++; G.at = now + 700;
    if (G.round == 4) settle_game(1 + G.good[0] + G.good[1] + G.good[2] + G.good[3], now);
}
static void game_press(int w, int32_t now)                     /* a white key, in one of the last four */
{
    const uint8_t *M = G.marks;
    if (!G.tries) G.first = now;
    if (G.tries < 255) G.tries++;
    if (G.game == 1) {
        if ((w != M[0] && w != M[1] && w != M[2]) || (G.out >> w & 1u)) return;
        if (!G.out && G.tune.n) { G.ngot = G.tune.n; for (int i = 0; i < G.tune.n; i++) G.got[i] = G.tune.k[i]; G.got[G.tune.n - 1] = (uint8_t)w; }   /* what you thought it was goes in the song */
        if (w == M[0]) { chime(w); settle_game(!G.out ? 5 : G.out & (G.out - 1u) ? 2 : 3, now); } else { G.out |= 1u << w; F.flinch = 256; }
    } else if (G.game == 3) {
        if (G.ngot == G.tune.n) { G.ngot--; for (int i = 0; i < G.ngot; i++) G.got[i] = G.got[i + 1]; }
        G.got[G.ngot++] = (uint8_t)w; G.heat = (int8_t)absi(w - M[0]); G.out |= 1u << w; G.hum = now;
        if (!G.heat) { chime(w); settle_game(G.tries < 4 ? 5 : G.tries < 6 ? 4 : G.tries < 8 ? 3 : 2, now); }
    } else if (G.game == 4 && now >= G.at) {
        const int ok = w == M[G.round] && absi(light_at(now) - w) <= 1;
        G.got[G.ngot++] = (uint8_t)w; G.good[G.round] = (uint8_t)ok;
        if (ok) chime(w); else F.flinch = 256;
        next_light(now);
    }
}
static void game_turn(int32_t now, int32_t el)
{
    const uint8_t *M = G.marks;
    const int32_t quiet = G.nheld ? 0 : now - G.last_up;
    if (G.game == 2) {
        if (G.round < 4 && el >= G.round * 1500) { const int w = M[G.round++]; snd_on(live29(), deg_pitch(G.key, G.mode, w), 46, 26000, -2, 0); F.bob = 256; F.look = clampi((w - 7) * 36, -256, 256); }
        int n = 0;
        for (int i = 0; i < 4; i++) n += is_held(M[i]);
        if (G.tries && ((n == 4 && el > 5300) || (el > 8000 && now - G.first > 5000))) {
            G.ngot = 0;
            for (int i = 0; i < 4; i++) if (is_held(M[i])) G.got[G.ngot++] = M[i];
            settle_game(1 + n, now);
            return;
        }
    } else if (G.game == 3) {
        if (G.heat > 0 && now >= G.hum && now - G.last_up < 5000) { G.hum = now + 110 + G.heat * 75; snd_on(BLIP, deg_pitch(G.key, G.mode, 14 + maxi(0, 5 - G.heat)), 34, 1500, -2, 0); }
    } else if (G.game == 4) {
        const int x = light_at(now);
        if (x >= 0) F.look = clampi((x - 7) * 36, -256, 256);
        if (G.tries && now - G.at > LIGHTSTEP[G.round & 3] * 60) { G.good[G.round] = 0; next_light(now); return; }      /* it crosses four times, then moves on */
    }
    if ((G.game & 1) && G.tries && (el > 25000 || quiet > 8000)) settle_game(1, now);
    else if (!G.tries && !G.again && el > 9000) { G.again = 1; talk(PICK(AGAIN), 0, 0, G.game > 1 ? COPY : SHOW, 0, now); }
    else if (!G.tries && el > 20000) go(ASLEEP, now);
}
static void dare(int32_t now)                                  /* a twist on the phrase he liked best */
{
    if (!G.has_tune) {
        int b = 0;
        for (int i = 1; i < G.npast; i++) if (G.ate[i] > G.ate[b]) b = i;
        G.old_tune = (uint8_t)make_tune(&G.study[b], G.key, G.mode, &G.tune); G.has_tune = 1; set_marks();
    }
    if(begin30(now))return;
    G.again = 0; talk(G.game ? PICK_IN(GAMELINE, G.game - 1) : G.old_tune ? PICK(OLDONE) : PICK(DARE), 0, 0, G.game > 1 && G.game < 5 ? COPY : SHOW, 0, now);
}
static void stir_up(int32_t now) { if (G.guy.n == 3) dare(now); else ask(now); }   /* he wakes up where he was */
static int lifted(const Song *s, int32_t tick) { return s->lift && tick >= s->lift * 32; }
static void tune(int *key, int *mode, int32_t *beat)           /* whose key and colour it is now */
{
    const Song *s = G.st == SING ? &sung : G.st == SHELF ? shelf_sel() : 0;
    *key = s ? s->key : G.key; if (G.st == SING && seq.on && lifted(s, seq.tick)) *key = (*key + LIFT) % 12;
    *mode = s ? s->mode : G.mode; *beat = s ? s->beat : 1;
}

static int voice_now(void)                                     /* what the keys sound like: his age, or the singer's */
{
    if(G.st!=SHELF && !(G.st==SING && G.replay))return live29();
    const Song *s = G.st == SING ? &sung : G.st == SHELF ? shelf_sel() : 0;
    return MY_VOICE + (s ? s->ages[31] & 7 : G.guy.n);
}
static const Guy *my_voice(void)                               /* whose voices the keys have */
{
    const Song *s = G.st == SHELF ? shelf_sel() : G.st == SING && G.replay ? &sung : 0;
    return s ? &s->guy : &G.guy;
}
static int soloing(void)                                       /* the gap he leaves you: two bars */
{
    return G.st == SING && !G.replay && sung.solo && seq.on && seq.tick >= sung.solo * 32 - 2 && seq.tick < sung.solo * 32 + 32;
}
static void float_up(int n, int who) { if (F.ndots < NDOT) { F.dots[F.ndots].n = (uint8_t)n; F.dots[F.ndots].who = (uint8_t)who; F.dots[F.ndots].placed = 0; F.dots[F.ndots++].a = 0; } }
static int held_shape(void)                                    /* the chord key still down, the newest first */
{
    int s = 0;
    for (int i = 0; i < G.nheld; i++) { int b = G.held[i].pick ? -1 : index_of(BLACK, 11, G.held[i].note); if (b >= 0 && b != HOLD) s = b + 1; }
    return s;
}
static void hold_key(int note, int idx, int32_t now, int p, int w, int shape)
{
    Held *h = &G.held[G.nheld++];
    h->note = (uint8_t)note; h->idx = (int8_t)idx; h->at = now; h->p = (uint8_t)p; h->w = (uint8_t)w; h->shape = (uint8_t)shape; h->pick = 0; h->rec = -1;
}
/* ---------- the tempo, and your beat ---------- */
#define LATE 352                                               /* frames: how far behind your fingers the sound is, 8 ms */
#define PLAYPAD 10
static const uint8_t KEYDRUM[27] = { 0, 0, 0, 0, 0, 4, 1, 1, 4, 1, 1, 1, 2, 2, 2, 2, 2, 5, 3, 3, 5, 7, 7, 7, 6, 9, 8 };   /* F3..G5: low keys are low drums */
static const uint8_t PADDRUM[12] = { 8, 6, 7, 5, 4, 9, 0, 1, 2, 3, 0, 1 }, DRUMPAD[NDRUM] = { 6, 7, 8, 9, 4, 3, 1, 2, 0, 5 };   /* FX SEL ENV LFO EDIT GLO / HOME SAVE ARP SEQ PLAY REC */
static int drum_game(void) { return G.game == 5 && (G.st == COPY || G.st == SHOW); }
static int drums_on(void) { return G.st == TAP || G.st == DRUM || drum_game(); }   /* the keys and the buttons over them are drums */
static void tell(const char *s, int32_t now) { if (G.saying != s) { G.saying = s; G.say_at = now; } }
static void struck(int d)
{
    snd_drum(d, DRUMS[d][2] + 4, DRUMS[d][3] * (G.play ? G.play * 11025 / 1000 : 6000)); G.hit_at[d] = -1; F.bob = 256; if (d == 9) F.mouth = 256;
}
static void start_loop(int32_t beat, int32_t at, int32_t now)
{
    dl.on = 0; RING_PUBLISH();
    G.play = beat; G.nhits = 0; G.fin = 0; G.ask_fix = 0; G.saying = ""; G.at = at; uh_note = 48 + G.key;
    dl.tf = beat * 11025 / 1000; dl.tick = 0; dl.frac = 0; dl.lap = 0; dl.last = 0; dl.click = 1; dl.wait = (maxi(0, at - now) * 44) & ~31;
    for (int i = 0; i < 32; i++) { dl.grid[i] = 0; dl.skip[i] = 0; }
    for (int i = 0; i < NDRUM; i++) G.drum_seen[i] = dl.fired[i];
    RING_PUBLISH();
    dl.on = 1; go(DRUM, now);
}
static void set_tempo(int32_t now)                             /* the mean of the gaps, but for the odd ones out */
{
    int32_t gap[7], sum = 0, n = 0;
    const int k = G.ntaps - 1;
    for (int i = 0; i < k; i++) { const int32_t g = G.taps[i + 1] - G.taps[i]; int j = i; while (j && gap[j - 1] > g) { gap[j] = gap[j - 1]; j--; } gap[j] = g; }
    const int32_t mid = gap[k >> 1];
    for (int i = 0; i < k; i++) if (absi(gap[i] - mid) * 3 <= mid) { sum += gap[i]; n++; }
    int32_t beat = idiv(sum + (n >> 1), n);
    while (beat < 400) beat *= 2;
    beat = mini(beat, 2000); /* 30 BPM. Never double a slow tap. */
    int32_t at = G.taps[k] + beat;
    while (at < now + 30) at += beat;
    start_loop(beat, at, now);                                 /* in step with your taps */
}
static void tap_in(int32_t now)                                /* 4 to 8 taps; any button or key will do */
{
    if (G.ntaps && now - G.taps[G.ntaps - 1] < 140) return;
    G.taps[G.ntaps++] = now; struck(G.ntaps & 1 ? 0 : 5);
    if (G.ntaps == 8) set_tempo(now);
}
static void drum_in(int d, int32_t now)
{
    struck(d); G.hit_at[d] = now;
    if (G.fin || G.ask_fix) return;
    const LoopAt a = loop_at();
    const int32_t q = step_len(); /* always use the nearest sixteenth */
    int32_t pos = a.tick * q + a.frac - a.wait - LATE;
    if (pos < 0) pos = a.wait > 0 || !a.lap ? 0 : pos + 32 * q;
    const int s = (int)((pos + (q >> 1)) / q & 31), ahead = (int)((s - a.tick) & 31);
    if (ahead ? ahead < 3 : a.frac == 0) snd_skip(d, s);
    /* The grid is the recording. One aligned write, no eviction of older hits. */
    const uint16_t bit = (uint16_t)(1u << d);
    if (!(dl.grid[s] & bit)) { dl.grid[s] |= bit; G.nhits++; }
    dl.click = G.nhits < 6;
}
static void copy_drum(int d, int32_t now)
{
    struck(d); G.hit_at[d] = now; G.last_up = now;
    if (G.ndgot >= G.dr.n) return;
    const int was = got_of(G.dr.k, G.dr.n, G.dgot, G.ndgot);
    G.dgot[G.ndgot] = (uint8_t)d;
    const int ok = got_of(G.dr.k, G.dr.n, G.dgot, G.ndgot + 1) > was;
    G.good[G.ndgot++] = (uint8_t)ok;
    if (!ok) F.flinch = 256;
}
static void write_song(int32_t now)                            /* he keeps your beat, writes the song and says its name, and the loop goes on under it */
{
    evolve30();
    uint16_t g[32];
    for(int i=0;i<32;i++) g[i]=dl.grid[i];
    const int mine = G.nhits != 0;
    const Guy *old = 0;                                        /* two songs in five, once there are two on the shelf, somebody drops by */
    if (G.nlist > 1 && rnd(5) < 2) old = &G.list_guy[rnd(G.nlist)];
    for(int j=0;j<3;j++) recent_styles[j]=j<G.nlist?G.list_style[j]:0;
    const Extra x = { &G.tune, G.got, G.ngot, G.copy, G.pick, G.guy.n, old, G.game, (int)G.play, mine ? g : 0, G.wins, G.fresh };
    compose(G.past, G.npast, guy_rs ^ (uint32_t)now, &x, &sung); G.fresh[0] = -1; musings(&sung);
    G.met = sung.met = (uint8_t)came_true(); sung.dream = G.dream; G.my_beat = (uint8_t)mine;
    for (int i = 0; i < 32; i++) G.groove[i] = g[i];
    if (!mine) band_grid(&BAND[sung.style], g);
    for (int i = 0; i < 32; i++) dl.grid[i] = g[i];
    dl.click = 0;
    const char *t = PICK(TITLE), *a = t;                       /* the half of it with the name in: it waits in G.line, which is free now */
    for (; *t && *t != '@'; t++) if (*t == '|') a = t + 1;
    int n = 0;
    while (a[n] && a[n] != '|') { G.line[n] = a[n]; n++; }
    G.line[n] = 0;
    char with[LONGEST_LINE + 8];
    n = str_add(with, 0, sizeof with, G.line, '@', sung.title); str_add(G.line, 0, sizeof G.line, with, 0, 0);
    G.saying = G.line; G.say_at = now;
    const int32_t lap = step_len() * 32, need = (n * 38 + 1500) * 44;
    int32_t left = loop_left();
    for (G.fin = dl.lap + 1; left < need; left += lap) G.fin++;
}
static void jam_heard(int p);
static void jam_clear(void);
static void drums_done(int32_t now);
static void answer_fix(int yes, int32_t now);
static void mull_answer(int yes, int32_t now);
static void key_down(int note, int32_t now)                    /* a key of the FM-1, F3..G5 */
{
    if(menu29>=0)return;
    if (note < KEY_LO || note > KEY_HI || R30.kind==9) return;
    for (int i = 0; i < G.nheld; i++) if (G.held[i].note == note) return;
    release29();if(G.nheld)partner29=-1;
    if (G.st == INTRO) { go(ASLEEP, now); return; }            /* any key skips the title; it does not pick his home */
    if (G.st == ASLEEP && !G.guy.n) {                          /* the egg: the first key is his home. Low = minor, from the middle F up = major */
        G.pick = (uint8_t)note; G.key = (uint8_t)(note % 12); G.mode = note < 65; snd_on(live29(), note, 56, -1, note, 0); F.bob = 256;
        hold_key(note, -1, now, 0, 0, 0); G.held[G.nheld - 1].pick = 1; G.last_up = now; go(HATCH, now);
        return;
    }
    if (G.st == HATCH || G.st == OFFER || G.st == BATTLE || G.st == MULL) return;      /* at the tournament you only watch */
    if (drums_on()) {
        const int d = KEYDRUM[note - KEY_LO];
        hold_key(note, -1, now, 0, 0, 0); G.held[G.nheld - 1].pick = 1; G.last_up = now;
        if (G.st == TAP) tap_in(now); else if (G.st == DRUM) drum_in(d, now); else if (G.st == COPY) copy_drum(d, now);
        return;
    }
    const int w = index_of(WHITE, 16, note), b = index_of(BLACK, 11, note);
    if (b >= 0 && R30.kind)return;
    if (b >= 0) {                                              /* black: the chord a note becomes, while you hold the key; with HOLD lit, until you press it again */
        if (b == HOLD) { G.hold ^= 1; if (!G.hold) G.shape = (uint8_t)held_shape(); }
        else G.shape = (uint8_t)(G.hold && G.shape == b + 1 ? 0 : b + 1);
        hold_key(note, -1, now, 0, 0, 0); G.last_up = now;
        if (G.st == WAIT) G.since = now;
        if (G.st == ASLEEP) stir_up(now);
        return;
    }
    static const uint8_t LOUD[6] = { 0, 52, 40, 34, 27, 22 };
    int key, mode;
    int32_t beat;
    tune(&key, &mode, &beat);
    const int shape = G.st == SHOW || G.st == COPY ? 0 : G.shape, n = SHAPE_N[shape], vo = voice_now(), p0 = deg_pitch(key, mode, w), gap = soloing();
    for (int i = 0; i < n; i++) snd_on(vo, p0 + SHAPE[shape][i], LOUD[n] * ((G.st == SING && !gap) || G.st == SHOW ? 2 : 4) >> 2, -1, note, 0);
    if (G.st == SING && !gap) jam_heard(p0);
    int rec = -1, sum = 0;
    for (int i = 0; i < G.nrec; i++) sum += G.rec[i].n + 1;
    if (gap && sum < 54 && G.nrec < NREC) {                    /* the gap is yours: he sings along a third up, a breath behind */
        const int up = shape ? 0 : deg_pitch(key, mode, w + 2);
        Rec *r = &G.rec[rec = G.nrec++];
        seq.mute = 1;
        if (up) snd_on(live29(), up, 34, -1, note, 1984);
        r->t = (uint8_t)clampi(seq.tick + (seq.frac * 2 >= tick_frames(&sung, seq.tick) ? 1 : 0) - sung.solo * 32, 0, 31);
        r->n = (uint8_t)n; r->up = (uint8_t)up; r->ms = 100;
        for (int i = 0; i < n; i++) r->note[i] = (uint8_t)(p0 + SHAPE[shape][i]);
        float_up(p0, 1); if (up) float_up(up, 2);
    }
    F.bob = 256; F.look = clampi((w - 7) * 36, -256, 256);
    if (!shape) for (int i = 0; i < G.nheld; i++) if (G.held[i].p) { int iv = absi(G.held[i].p - p0) % 12; if (iv == 1 || iv == 11) F.flinch = 256; }
    int idx = -1;
    Phrase *p = &G.past[G.npast];
    if(R30.kind)press30(w,now);
    else if (G.st == COPY && G.game) game_press(w, now);
    else if (G.st == COPY && G.ngot < G.tune.n) {
        const int was = got_right(&G.tune, G.got, G.ngot);
        G.got[G.ngot] = (uint8_t)w;
        const int ok = got_right(&G.tune, G.got, G.ngot + 1) > was;
        G.good[G.ngot++] = (uint8_t)ok;
        if (!ok) F.flinch = 256;
    }
    if (G.st == ASLEEP) stir_up(now);                          /* the first key only wakes him */
    else if (G.st == WAIT || (G.st == TALK && G.listen)) { p->n = 0; p->key = G.key; p->mode = G.mode; G.t0 = now; G.full = 0; go(HEAR, now); hush_text(); }
    else if (G.st == THINK && G.guy.n != 3) go(HEAR, now);                     /* you weren't finished */
    if (G.st == HEAR && !G.full) {
        idx = p->n++;
        p->p[idx] = (uint8_t)p0; p->k[idx] = (uint8_t)w; p->s[idx] = (uint8_t)shape; p->t[idx] = (uint16_t)(now - G.t0); p->d[idx] = 60;
        if (p->n == MAXN) G.full = 1;
    }
    hold_key(note, idx, now, p0, w, shape); G.held[G.nheld - 1].rec = (int8_t)rec;
}
static void key_up(int note, int32_t now)
{
    int i = 0;
    while (i < G.nheld && G.held[i].note != note) i++;
    if (i == G.nheld) return;
    const Held h = G.held[i];
    for (G.nheld--; i < G.nheld; i++) G.held[i] = G.held[i + 1];
    snd_off(note);
    release29();if(G.nheld)partner29=-1;
    if (!G.hold && index_of(BLACK, 11, note) >= 0) G.shape = (uint8_t)held_shape();
    if (h.idx >= 0) G.past[G.npast].d[h.idx] = (uint16_t)clampi(now - h.at, 20, 8000);   /* he never thinks while a key is down, so it is still this phrase */
    if (h.rec >= 0) G.rec[h.rec].ms = clampi(now - h.at, 20, 8000);
    G.last_up = now;
}
static void game_key(int note, int down, int32_t now) { if (down) key_down(note, now); else key_up(note, now); }

static void open_shelf(int32_t now) { G.sel = (uint8_t)mini(G.sel, G.nlist); hush_text(); go(SHELF, now); }
static int white_of(const Song *s, int n, int up)                    /* which white key is this note */
{
    int w = 0;
    for (int d = 0; d < 16; d++) { int p = deg_pitch((s->key + up) % 12, s->mode, d); if (p == n) return d; if ((p - n) % 12 == 0) w = d; }
    return w;
}
static void play_song(int join)                                    /* start `sung`, with whoever drops by */
{
    jam_clear(); F.ndots = 0; F.lead = F.lead2 = F.duet = -1; G.saying = ""; G.cell = -1; G.guest_in = 0;
    G.has_guest = (uint8_t)guest_of(&sung, &G.guest);
    if (G.has_guest) {
        int8_t a[GENES];
        genes_of(&G.guest, a); snd_genes(CMD_GUEST, G.guest.n == 5 ? SHIMMER : LEAD, a);
        for (int i = 0; i < sung.n && !G.guest_in; i++) if (EV_VOICE(sung.ev[i]) == MATE && (EV_VEL(sung.ev[i]) & 1u)) G.guest_in = (int32_t)(EV_TICK(sung.ev[i]) & ~31u);
        snd_vox(1, voice_no(&G.guest) | (!G.replay || (sung.vox&VOICE28)?VOICE28:0u));
    }
    clear_throat(); snd_play(&sung, join);
}
/* the gap: what you play there goes into the song, on the grid, with his harmony. Then he plays it back, and ends it at home */
static int homeward(const Rec *r)
{
    const int w = white_of(&sung, r->note[0], 0);
    int h = 0;
    for (int i = 7; i <= 14; i += 7) if (absi(i - w) < absi(h - w)) h = i;
    return deg_pitch(sung.key, sung.mode, h);
}
static void echo_back(void)                                    /* the two bars after the gap */
{
    const int32_t at = (sung.solo + 1) * 32;
    if (G.replay || !seq.on || seq.tick < at) return;
    while (G.ei < G.nrec && seq.tick >= at + G.rec[G.ei].t) {
        const Rec *r = &G.rec[G.ei++];
        const int last = G.ei == G.nrec, n0 = last ? homeward(r) : r->note[0];
        for (int j = 0; j < (last ? 1 : r->n); j++) snd_on(live29(), j ? r->note[j] : n0, j ? 30 : 48, r->ms * 44, -2, 0);
        F.mouth = 256; F.lead = white_of(&sung, n0, 0); F.lead2 = -1; float_up(n0, 2);
    }
}
static void gap_add(int32_t t, int n, int32_t d, int v, int l) { if (sung.n < MAXEV) sung.ev[sung.n++] = ev_make((uint32_t)t, n, d, v, l); }
static int32_t gap_len(const Rec *r) { return clampi(idiv(r->ms * 4 + (sung.beat >> 1), sung.beat), 1, 32 - r->t); }
static void keep_song(void)                                    /* when it is over: what you played in the gap goes in, and it is saved */
{
    const int32_t at = sung.solo * 32;
    sung.vox = vox_no(); for (int i = 0; i < 3; i++) sung.wins[i] = G.wins[i];
    if (G.nrec) {
        int n = 0;
        for (int i = 0; i < sung.n; i++) if (!(EV_VOICE(sung.ev[i]) == LEAD && (EV_TICK(sung.ev[i]) >> 5) - sung.solo < 2u)) sung.ev[n++] = sung.ev[i];
        sung.n = (uint16_t)n;
        for (int i = 0; i < G.nrec; i++) {
            const Rec *r = &G.rec[i];
            if (i == G.nrec - 1) gap_add(at + 32 + r->t, homeward(r), gap_len(r), LEAD, 48);
            else for (int j = 0; j < r->n; j++) gap_add(at + 32 + r->t, r->note[j], gap_len(r), LEAD, j ? 30 : 48);
        }
        for (int i = 0; i < G.nrec; i++) {
            const Rec *r = &G.rec[i];
            for (int j = 0; j < r->n; j++) gap_add(at + r->t, r->note[j], gap_len(r), LEAD, j ? 30 : 50);
            if (r->up) gap_add(at + r->t, r->up, gap_len(r), MATE, 36);
        }
        song_sort(&sung);
        sung.ages[sung.solo] = G.guy.n | 8;
        G.nrec = 0;
    }
    shelf_keep(&sung);
    for (int i = 0; i < G.nheld; i++) G.held[i].rec = -1;
}
static void say_goodbye(const char *s, const char *with, int32_t now)
{
    lead_in(s, with); lead_in(afterwards(), 0);
    talk(PICK(BYE), 0, 0, LEAVE, 0, now);
}
static void enter(int32_t now);
static void hurry(int32_t now);
static void game_button(int32_t now)                           /* PLAY */
{
    if(R30.kind){finish30(now);return;}
    if(menu29>=0){select29();return;}
    if (G.st == TALK && G.next == OFFER && !G.more) { hush_text(); enter(now); return; }
    if (G.st == OFFER) { enter(now); return; }
    if (G.st == BATTLE) { hurry(now); return; }
    if (G.st == TALK && G.next == TAP && !G.more) { hush_text(); go(TAP, now); }      /* no need to hear him out */
    if (G.st == INTRO) go(ASLEEP, now);
    else if (G.st == MULL) mull_answer(1, now);
    else if (G.st == TAP) tap_in(now);
    else if (G.st == DRUM) {                                   /* done. Right after the taps it is one more kick */
        if (G.fin) return;
        if (G.ask_fix) answer_fix(1, now);
        else if (G.nhits && dl.lap >= 1) drums_done(now); else drum_in(0, now);
    } else if (G.st == SING) {
        snd_stop(); if (!G.replay) keep_song();
        if (G.replay) open_shelf(now);
        else say_goodbye(PICK(CUT), 0, now);
    } else if (G.st == SHELF) {
        const Song *s = shelf_sel();
        if (s) { G.replay = 1; G.revox = 0; sung = *s; go(SING, now); play_song(0); }
        else go(G.back, now);
    } else if (G.st == WAIT || G.st == ASLEEP || (G.st == TALK && G.listen)) { G.back = G.st == ASLEEP ? ASLEEP : WAIT; open_shelf(now); }
}
static void game_knob(int d, int32_t now)
{
    if(R30.kind){turn30(1,d);return;}
    if(menu29>=0){option29(d);return;}
    if((G.st==ASLEEP||G.st==INTRO)&&!G.guy.n&&d){G.room=(uint8_t)((G.room+(d>0?1:3))%4);return;}
    if (G.st == SHELF) { G.sel = (uint8_t)clampi(G.sel + d, 0, G.nlist); G.since = now; }
    else if (G.st == OFFER && d) {
        const int l = (int)clampi(G.lvl + (d > 0 ? 1 : -1), 0, levels() - 1);
        G.since = now;
        if (l != G.lvl) { G.lvl = (uint8_t)l; snd_on(BLIP, 72 + l * 5, 36, 1500, -2, 0); }
    }
}

static void game_pad(int i, int32_t now)                       /* the twelve buttons over the keys */
{
    if(i==7 && (G.st==INTRO || (G.st==ASLEEP&&!G.guy.n))){
        reset_at29=-1;
        if(G.st==INTRO)go(ASLEEP,now);
        menu29=menu29<0?0:-1;return;
    }
    if (i == PLAYPAD) { game_button(now); return; }
    if(menu29>=0)return;
    if (G.st == MULL) { if (i == 11) mull_answer(0, now); return; }
    if (i == 11 && G.st == DRUM && G.ask_fix) { answer_fix(0, now); return; }
    const int d = PADDRUM[i];
    if (G.st == TAP) tap_in(now); else if (G.st == DRUM) drum_in(d, now); else if (G.st == COPY && G.game == 5) copy_drum(d, now);
}
static void game_heat(int d, int32_t now)                      /* his heater */
{
    if(R30.kind){turn30(0,d);return;}
    if(menu29>=0){if(menu29<6&&d)menu29=(menu29+(d>0?1:5))%6;return;}
    if (G.st == SHELF || G.st == OFFER) { game_knob(d, now); return; }
    if (!visiting()) return;
    G.temp = (int8_t)clampi(G.temp + d, -10, 10); G.turned = F.heat_at = now;
    if (G.st == WAIT) G.since = now;
    if (G.st != SING) snd_on(BLIP, 72 + G.temp * 2, 26, 900, -2, 0);
}
static void game_feed(int d, int32_t now)                      /* a bit of food a click, whichever way you turn it */
{
    if(R30.kind){turn30(2,d);return;}
    if(menu29>=0){option29(d);return;}
    if (G.st == SHELF || G.st == OFFER) { game_knob(d, now); return; }
    if (!visiting() || !G.guy.n || !d) return;
    if (G.st == ASLEEP) stir_up(now);
    if (G.st == WAIT) G.since = now;
    G.turned = now;
    for (int i = mini(absi(d), 3) - 1; i >= 0 && G.ndrops < NDROP; i--) { G.drops[G.ndrops].x = (int16_t)((int32_t)rnd(41) - 20); G.drops[G.ndrops].at = now + i * 130; G.drops[G.ndrops++].down = 0; }
}

static void begin(int join)                                    /* he sings. Saved when he is done: saving silences the FM-1 for a moment */
{
    G.replay = 0; hush_text(); G.nrec = 0; G.ei = 0;
    for (int i = 0; i < G.nheld; i++) G.held[i].rec = -1;
    sung.guy = G.guy; sung.vox = 0; play_song(join);
}
#include "guy_battle.h"
static void game_events(void)                                  /* the notes he has sung since the last pass */
{
    while (sev_r != sev_w) {
        const uint32_t e = sevq[sev_r % NSEV];
        sev_r = sev_r + 1u;
        const int v = (int)EV_VOICE(e), n = (int)EV_NOTE(e), cell = (int)(EV_TICK(e) >> 5), odd = (int)(EV_VEL(e) & 1u);
        if (G.st == BATTLE) { battle_event(v, cell & 1); continue; }
        if (v != LEAD && v != BELL && v != MATE) continue;
        const int w = white_of(&sung, n, lifted(&sung, (int32_t)EV_TICK(e)) ? LIFT : 0);
        if (v == BELL) { F.twinkle = w; F.bell30=6; }
        else {
            F.mouth = 256; F.look = clampi((n - 70) * 18, -256, 256);
            if (v == MATE) { F.duet = cell; if (!odd) F.lead2 = w; } else if (EV_VEL(e) > 30) { F.lead = w; F.lead2 = -1; }
        }
        if (F.ndots < 24) float_up(n, v == BELL ? 0 : v == LEAD && (sung.ages[cell & 31] & 8) ? 1 : v == MATE && odd ? 3 : 2);
    }
}
static int whose(void)                                         /* who has this part of the song: 0 nobody in particular (older songs), 1 you, 2 him, 3 both */
{
    const int32_t c = seq.tick >> 5;
    int any = 0;
    for (int i = 0; i < 32; i++) any |= sung.ages[i] & 8;
    if (!seq.on || !any || c < 1 || c >= (sung.bars >> 1) - 1) return 0;
    return F.duet == c ? 3 : sung.ages[c & 31] & 8 ? 1 : 2;
}

static int32_t slowly(int32_t ms) { return G.again ? ms + (ms >> 2) : ms; }   /* the second time he takes it easy */
static void fanfare(void)                                      /* each change is played by what he has just become */
{
    static const uint8_t RISE[6][8] = { { 0 }, { 4, 0, 2, 4, 7 }, { 4, 0, 4, 2, 7 }, { 4, 7, 4, 2, 0 }, { 4, 0, 4, 7, 9 }, { 7, 0, 2, 4, 7, 9, 11, 14 } };   /* how many, then the notes */
    static const int16_t GAP[6] = { 0, 5600, 6400, 8800, 8800, 5600 };
    const int n = G.guy.n;
    for (int i = 0; i < RISE[n][0]; i++) snd_on(live29(), deg_pitch(G.key, G.mode, RISE[n][i + 1] + (n == 3 ? 0 : 7)), 38, n > 3 ? 16000 : 7000, -2, i * GAP[n]);
    snd_on(BELL, deg_pitch(G.key, G.mode, 14), 26, 9000, -2, 0);
    clear_throat(); croon(22000, 40);                          /* and he tries his voice */
}
static uint32_t wb(int w) { return w >= 0 && w < 16 ? 1u << (WHITE[w] - KEY_LO) : 0; }
#include "guy_help112.h"
static void ask_tempo(int32_t now, const char *first)                             /* "stop stop stop" is the one you hear most */
{
    const char *s;
    if (!G.mulled) { G.mulled = 1; if (worst_ditty() >= 0) { talk(MULLED, 0, 0, MULL, 0, now); return; } }
    if (first) lead_in(first, 0);
    if (G.fed > 15 && rnd(2)) s = PICK(STUFFED); else if (rnd(4)) s = PICK(READY); else s = READY[0];
    G.again = 0; G.ntaps = 0; G.saying = ""; lead_in(s, 0); lead_in(PICK(WHEEL), 0); lead_in(TEMPTED[G.dream], 0); talk(TAPIT, 0, 0, TAP, 0, now);
}
static int eat_phrase(void)                                    /* judges past[npast] -> study[npast], cookies */
{
    study(&G.past[G.npast], &G.study[G.npast]);
    return chomps_of(G.study, G.npast + 1, G.key, G.mode);
}
/* your last one: he can't wait for the end of it. He swallows it whole, and either has his song or isn't finished */
static void cut_in(int32_t now)
{
    for (int i = 0; i < G.nheld; i++) {
        Held *h = &G.held[i];
        snd_off(h->note);
        if (h->idx >= 0) { G.past[G.npast].d[h->idx] = (uint16_t)clampi(now - h->at, 20, 8000); h->idx = -1; }
    }
    G.chomps = (uint8_t)eat_phrase(); G.fed = (uint8_t)(G.fed + G.chomps); G.ate[G.npast++] = G.chomps; G.nudges = 0; G.full = 0; F.flinch = 256;
    if (rnd(1000) < ultimate_odds(G.fed, G.copy)) talk(PICK(UNDONE), 0, 0, BECOME, 0, now); else ask_tempo(now, 0);
}

static void game_step(int32_t now)                           /* each pass of the main loop */
{
    if(menu29>=0){reset29(now);return;}
    join29(now);
    if(R30.kind){step30(now);dance30(now);return;}
    game_events();
    set_genes(my_voice(), 0);
    clear_throat(); feeding(now);
    const int32_t el = now - G.since;
    switch (G.st) {
    case INTRO:
        if (G.since < 0) G.since = now;
        if (now - G.since >= 6336) go(ASLEEP, now);
        else step29(now - G.since);
        break;
    case WAIT:
        if (trouble() && trouble() != G.moan && el > 600 && now - G.turned > 1200) { complain(); talk("", 0, 0, WAIT, 1, now); break; }   /* you went too far with a knob */
        if (el > 20000) {
            const int k = G.nudges++;
            if (k < 2) talk(k ? PICK(NUDGE2) : PICK(NUDGE1), 0, 0, WAIT, 1, now); else go(ASLEEP, now);
        }
        break;
    case HEAR:
        if (now - G.t0 > 20000) G.full = 1;
        if (G.guy.n == 4 && ((G.past[G.npast].n >= G.cut && now - G.t0 > 2000) || (G.past[G.npast].n > 2 && now - G.t0 > 9000))) { cut_in(now); break; }
        if (!G.nheld && now - G.last_up > (G.full ? 500 : 1800)) go(THINK, now);
        break;
    case HATCH:
        if (el > 1500) {
            G.was = G.guy; hatch(&G.guy);
            int n = str_add(G.line, 0, sizeof G.line, myself(&G.guy), 0, 0);
            n = str_add(G.line, n, sizeof G.line, "|", 0, 0); str_add(G.line, n, sizeof G.line, PICK_IN(WANT, G.dream), 0, 0); fanfare(); go(EVOLVE, now);
        }
        break;
    case TAP: {
        static const char *const MORETAPS[4] = { "", "3 more.", "2 more.", "1 more." };
        const int n = G.ntaps;
        const int32_t rest = n ? now - G.taps[n - 1] : 0;
        if (n > 3 && rest * 5 * (n - 1) > (G.taps[n - 1] - G.taps[0]) * 8) { set_tempo(now); break; }      /* you stopped: he has it */
        if (n && n < 4 && rest > 2500) { G.ntaps = 0; G.since = now; tell("at least four taps. tap the flashing play button.", now); }
        else if (n > 3) tell("good. stop when you like.", now);
        else if (n) tell(MORETAPS[n], now);
        else if (!*G.saying) tell(TAPIT, now);
        if (!G.ntaps && now - G.since > 9000) {                /* nobody there: your own pace will do */
            if (G.again) { G.again++; c_pace(G.study, G.npast); start_loop(clampi(C.beat, 480, 750), now + 400, now); }
            else { G.again = 1; G.since = now; G.saying = ""; }
        }
        break; }
    case DRUM:
        for (int d = 0; d < NDRUM; d++) if (dl.fired[d] != G.drum_seen[d]) {
            G.drum_seen[d] = dl.fired[d]; G.hit_at[d] = now;
            if (d == 0) F.bob = maxi(F.bob, 130);
            if (d == 9) F.mouth = 256;
        }
        if (G.ask_fix) { if (now - G.ask_fix > 12000) answer_fix(0, now); }      /* no word: no */
        else if (!G.fin && (dl.lap >= 14 || (!G.nhits && dl.lap >= 4))) write_song(now);      /* 32 bars, or 8 if you don't drum */
        if (G.fin && dl.lap >= G.fin - 1 && loop_left() <= dl.tf * 4) { dl.last = 1; go(SING, now); begin(1); }
        break;
    case MULL: mull_step(now); break;
    case SHOW:                                                 /* he plays, the keys light up */
        if (G.game == 5) {
            if (G.si < G.dr.n && el >= 700 + slowly(G.dr.t[G.si])) { const int d = G.dr.k[G.si++]; struck(d); G.hit_at[d] = now; G.cur_end = now + 300; }
            if (G.si == G.dr.n && now > G.cur_end + 250) { G.last_up = now; go(COPY, now); }
            break;
        }
        if (G.si < G.tune.n - (G.game != 0) && el >= 700 + slowly(G.tune.t[G.si])) {
            const int i = G.si++;
            const int32_t d = slowly(G.tune.d[i]);
            snd_on(live29(), G.tune.p[i], 52, d * 44, -1, 0); G.cur = (int8_t)G.tune.k[i]; G.cur_end = now + d; F.bob = 256; F.look = clampi((G.cur - 7) * 36, -256, 256);
        }
        if (G.si == G.tune.n - (G.game != 0) && now > G.cur_end + 250) { G.cur = -1; G.last_up = now; go(COPY, now); }
        break;
    case COPY: {                                               /* your turn */
        if (G.game && G.game < 5) { game_turn(now, el); break; }
        if (G.game == 5) {                                     /* the same patience as with his tune */
            const int n = G.ndgot;
            const int32_t rest = now - G.last_up;
            if (n && (rest > (n == G.dr.n ? 500 : 3500) || el > 20000)) settle_game(copy_bites(got_of(G.dr.k, G.dr.n, G.dgot, n), G.dr.n), now);
            else if (!n && !G.again && el > 9000) { G.again = 1; talk(PICK(AGAIN), 0, 0, SHOW, 0, now); }
            else if (!n && el > 20000) go(ASLEEP, now);
            break;
        }
        const int32_t n = G.ngot, quiet = G.nheld ? 0 : now - G.last_up;
        if (n && (quiet > (n == G.tune.n ? 350 : 3500) || el > 20000)) go(THINK, now);
        else if (!n && !G.again && el > 9000) { G.again = 1; talk(PICK(AGAIN), 0, 0, SHOW, 0, now); }
        else if (!n && el > 20000) go(ASLEEP, now);
        break; }
    case THINK:
        if (el > 900) {
            G.nudges = 0; G.full = 0; G.bites = 0;
            if (G.guy.n == 3) G.chomps = G.copy = G.game ? G.copy : (uint8_t)copy_bites(got_right(&G.tune, G.got, G.ngot), G.tune.n);
            else G.chomps = (uint8_t)eat_phrase();
            G.fed = (uint8_t)(G.fed + G.chomps); go(EAT, now);
        }
        break;
    case EAT:                                                  /* he eats what you played: the better, the more bites */
        if (G.bites < G.chomps && el >= G.bites * BITE + FALL) {
            snd_on(SNARE, 60, 30, 2000, -2, 0); snd_on(SHAKE, 60, 40, 2000, -2, 2600);
            snd_on(BLIP, deg_pitch(G.key, G.mode, 14 + G.bites * 2), 44, 2400, -2, 0); F.bob = 256; G.bites++;
        }
        if (el >= G.chomps * BITE + 160) {
            const int n = G.guy.n, max = sizeof G.line;
            const char *add = 0;
            G.was = G.guy; G.belly >>= 1;
            { int k = 0; for (int i = 0; i < G.ndrops; i++) if (!G.drops[i].down) G.drops[k++] = G.drops[i]; G.ndrops = (uint8_t)k; }
            const char *word = afterwards();
            if (n == 3) {
                grow_adult(&G.guy); str_add(G.line, 0, max, G.game ? PICK_IN(FARED, G.copy - 1) : PICK_IN(COPIED, G.copy - 1), 0, 0);
                if (G.copy > 3) add = PICK(LATER);
                if (!*word) word = boast();
            } else {
                const Study *f = &G.study[G.npast];
                if (n == 1) grow_youth(&G.guy, f); else if (n == 2) grow_teen(&G.guy, f);
                remark(f, G.npast, G.chomps, G.line, max);
                if (!*word && !rnd(3)) add = aside(G.guy.n);
                G.ate[G.npast++] = G.chomps;
            }
            if (add) { int l = 0; while (G.line[l]) l++; str_add(G.line, str_add(G.line, l, max, "|", 0, 0), max, add, 0, 0); }
            if (*word) { int l = 0; while (G.line[l]) l++; str_add(G.line, str_add(G.line, l, max, "|", 0, 0), max, word, 0, 0); }
            if (n == 2) { int l = 0; while (G.line[l]) l++; str_add(G.line, str_add(G.line, l, max, "|", 0, 0), max, REMIND[G.dream], 0, 0); }
            if (n != 4) { fanfare(); go(EVOLVE, now); }
            else if (rnd(1000) < ultimate_odds(G.fed, G.copy)) talk(PICK(UNDONE), 0, 0, BECOME, 0, now);   /* that was the last one */
            else talk(G.line, 0, 0, GATHER, 0, now);
        }
        break;
    case EVOLVE:
        if (el > 1300) { const int n = G.guy.n; talk(G.line, 0, 0, n == 3 ? DARES : n == 5 ? GATHER : ASK, n != 3 && n != 5, now); }
        break;
    case TALK: {
        static const int8_t OCT[6] = { 0, 12, 5, -12, 0, -5 };
        const int32_t shown = idiv(now - G.t_at, 38);
        int32_t words = 1;
        for (int i = 0; i < shown && i < G.tlen; i++) if (G.text[i] == ' ') words++;
        if (shown <= G.tlen && words > F.word) {               /* he speaks in your notes */
            const Phrase *p = G.npast ? &G.past[G.npast - 1] : 0;
            F.word = words;
            snd_on(MY_TALK, clampi((p ? p->p[(words - 1) % p->n] + 12 : deg_pitch(G.key, G.mode, 14 + (words * 2) % 5)) + OCT[G.guy.n], 50, 103), 36, 1600, -1, 0);
        }
        if (now - G.t_at > G.tlen * 38 + (G.more ? 850 + G.tlen * 12 : G.next == ASK ? 1700 : G.next == SING ? 1200 : 2200)) {
            if (G.more) bubble(now);
            else if (G.next == GATHER) ask_tempo(now, 0);
            else if (G.next == MULL) { hush_text(); start_mull(now); }
            else if (G.next == DARES) dare(now);
            else if (G.next == BECOME) { hush_text(); G.was = G.guy; grow_ultimate(&G.guy); str_add(G.line, 0, sizeof G.line, myself(&G.guy), 0, 0); fanfare(); go(EVOLVE, now); }
            else if (G.next == SHOW) { hush_text(); G.si = 0; G.cur = -1; set_game(now); go(SHOW, now); }
            else if (G.next == COPY) { hush_text(); set_game(now); go(COPY, now); }
            else if (G.next == ASK) ask(now);
            else { go(G.next, now); hush_text(); }
        }
        break; }
    case SING:
        if (G.nrec) echo_back();
        jam_step();
        {
            const int32_t tick = seq.tick, c = tick >> 5;
            const int on = seq.on;
            if (on && c != G.cell && (tick & 31) > 1) {        /* a word about what he is singing */
                G.cell = c; G.say_at = now;
                G.saying = G.replay ? "" : c==sung.solo+1 ? (G.nrec ? PICK(HEARD) : "") :
                    G.has_guest && c==(G.guest_in>>5) ? "" : G.say[c & 31];
            }
            if (on && SW.on == 1 && tick >= sung.bars * 16 - 16) F.mouth = 200;                  /* goodbye */
        }
        if (seq.done) {
            seq.done = 0;
            for (int i = 0; i < G.nheld; i++) if (G.held[i].rec >= 0) G.rec[G.held[i].rec].ms = clampi(now - G.held[i].at, 20, 8000);
            if (G.replay) open_shelf(now);
            else {
                keep_song(); lead_in(PICK(DONE), sung.title);
                if (G.met) { G.lvl = (uint8_t)(levels() - 1); lead_in(PICK(CAMETRUE), 0); talk(SHOULDI, 0, 0, OFFER, 0, now); }
                else say_goodbye(PICK(NOTTRUE), 0, now);
            }
        }
        break;
    case OFFER: if (el > 10000) say_goodbye(PICK(STAY), 0, now); break;      /* nobody says yes: no */
    case BATTLE: battle_step(now); break;
    case LEAVE:
        if (G.grew < 5 && el >= G.grew * 280) { snd_on(MY_TALK, deg_pitch(G.key, G.mode, 9 + G.grew * 2), 34, 5000, -2, 0); G.grew++; }   /* he squirms, higher and higher */
        if (G.grew == 5 && el >= LAID) { G.grew = 6; snd_on(TOM, 74, 63, 900, -2, 0); snd_on(BLIP, 91, 60, 900, -2, 960); tend(); F.grew_at = now; }   /* pop */
        if (el > LAID + 2700 && !reunion30(now)) { new_visit(); go(ASLEEP, now); }
        break;
    case SHELF: if (el > 30000) go(G.back, now); break;
    default: break;
    }
}

/* ---------- the lights: each key is off, dim or lit ---------- */
static uint32_t led_on, led_dim;                               /* 27 bits each, bit 0 = F3 */
static uint32_t led_pads, led_pad_dim;                         /* 12 bits each: the buttons over the keys, as in PADDRUM */
static uint32_t bb(int b) { return b >= 0 && b < 11 ? 1u << (BLACK[b] - KEY_LO) : 0; }
static int tri(int32_t now, int p) { int x = now / p % 30; return x < 16 ? x : 30 - x; }   /* up and down the white keys */
static void battle_lights(int32_t now, int32_t el);
static unsigned understood(int n);
static void game_lights(int32_t now)
{
    if(R30.kind){lights30(now);return;}
    if(menu29>=0){
        led_pads=1u<<7;led_pad_dim=1u<<10;led_on=led_dim=0;
        if(menu29<6){for(int i=0;i<6;i++)led_dim|=wb(5+i);led_on=wb(5+menu29);led_dim&=~led_on;}
        if(menu29==6)led_on=(1u<<(understood(G.total)*27/1000))-1;
        if(menu29==7){
            led_pad_dim|=1u<<11;
            if(reset_at29>=0){led_on=(1u<<clampi((now-reset_at29)*27/2000,0,27))-1;led_pads|=1u<<11;led_pad_dim&=~led_pads;}
        }
        return;
    }
    uint32_t on = 0, dim = 0;
    const int32_t el = now - G.since;
    const int st = G.st;
    int key, mode;
    int32_t beat;
    if (st == OFFER) { led_pads = now / 300 & 1 ? 1u << PLAYPAD : 0; led_pad_dim = 0; led_on = 0; led_dim = 0x7ffffffu; return; }      /* only PLAY matters */
    if (st == MULL) { led_on = M112.on && now < M112.end ? wb(M112.cur) : 0; led_dim = 0; led_pad_dim = 0; led_pads = M112.on && M112.part > 1 && (now / 300 & 1) ? 1u << PLAYPAD | 1u << 11 : 0; return; }
    if (st == BATTLE) { battle_lights(now, el); return; }
    if (drums_on()) {
        uint32_t pads = 0, glow = 0;
        for (int d = 0; d < NDRUM; d++) if (now - G.hit_at[d] < 110) pads |= 1u << DRUMPAD[d];
        if (st == TAP) pads = (now / 220 & 1) || (G.ntaps && now - G.taps[G.ntaps - 1] < 110) ? 1u << PLAYPAD : 0;
        else if (st == DRUM && G.ask_fix) pads = now / 300 & 1 ? 1u << PLAYPAD | 1u << 11 : 0;
        else if (st == DRUM) { glow = 0xBFF; dim = 0x7ffffffu; if (!G.fin && G.nhits && dl.lap >= 1 && (now / 400 & 1)) pads |= 1u << PLAYPAD; }
        else if (st == COPY && el > 300) { const int shown = mini(G.dr.n, 1 + (el - 300) / 450); for (int i = 0; i < shown; i++) glow |= 1u << DRUMPAD[G.dr.k[i]]; }   /* what he struck stays as a clue */
        for (int i = 0; i < G.nheld; i++) on |= 1u << (G.held[i].note - KEY_LO);
        led_on = on; led_dim = dim & ~on; led_pads = pads; led_pad_dim = glow & ~pads;
        return;
    }
    led_pads = 0; led_pad_dim = st == WAIT || st == ASLEEP || st == SHELF ? 1u << PLAYPAD : 0;
    tune(&key, &mode, &beat);
    if (st == INTRO) { if (I29.lit && el - I29.at < 230) on = 1u << (I29.lit - KEY_LO); }
    else if (st == ASLEEP && !G.guy.n) {                       /* every key glows, a shimmer runs along: pick one */
        const int x = now / 60 % 44;
        dim = 0x7ffffffu;
        for (int i = 0; i < 3; i++) if (x - i >= 0 && x - i < 27) on |= 1u << (x - i);
    } else if (st == HATCH) on = 1u << (G.pick - KEY_LO);
    else if (st == ASLEEP) dim = wb(tri(now, 260));                 /* one dim light, breathing up and down the keys */
    else if (st == THINK) { int x = tri(now, 45); on = wb(x); dim = wb(x - 1) | wb(x + 1); }
    else if (st == EAT) { for (int i = 0; i < G.bites; i++) on |= wb(3 + i * 2); dim = wb(1 + G.bites * 2); }   /* one more light a bite */
    else if (st == EVOLVE) { int r = el % 440 / 36; on = wb(7 - r) | wb(8 + r); dim = wb(8 - r) | wb(7 + r) | (el > 900 ? 0x7ffffffu : 0); }
    else if (st == LEAVE) on = wb(el / 110);
    else if (st == SHELF) dim = wb(0) | wb(7) | wb(14);
    else {
        const int game = st == SHOW || st == COPY;             /* the tune to copy: no other light may mislead */
        dim = game ? 0 : wb(0) | wb(7) | wb(14);               /* home notes always glow */
        if (st == COPY && G.game) {
            const uint8_t *M = G.marks;
            if (G.game == 1) { for (int i = 0; i < 3; i++) if (!(G.out >> M[i] & 1u)) dim |= wb(M[i]); }
            else if (G.game == 2) { for (int i = 0; i < G.round; i++) if (i==G.round-1 && el-i*1500<590) on |= wb(M[i]); else dim |= wb(M[i]); }
            else if (G.game == 3) { for (int i = 0; i < 16; i++) if (G.out >> i & 1u) dim |= wb(i); }
            else { on |= wb(light_at(now)); if (G.round < 4) dim |= wb(M[G.round]); }
        } else if (st == COPY && el > 300) {                          /* the notes he played stay as a clue, one more every half second */
            const int shown = mini(G.tune.n, 1 + (el - 300) / 450);
            for (int i = 0; i < shown; i++) dim |= wb(G.tune.k[i]);
        }
        if (st == TALK && G.asking && !G.more) {   /* "here are your notes" */
            int x = el / 60;
            if (x < 18) { on = wb(x) | wb(x - 1); for (int i = 0; i < x; i++) dim |= wb(i); }
            else if (x < 26) dim |= wb(x - 11) | wb(x - 10);
        }
        if (st == SHOW && now < G.cur_end) on |= wb(G.cur);
        if (st == SING) {
            if (F.mouth > 40) { on |= wb(F.lead); on |= wb(F.lead2); }
            if (soloing()) solo_lights(&on, &dim);
            if (F.bell30>0) on |= wb(F.twinkle);
        }
        on |= (G.shape ? bb(G.shape - 1) : 0) | (G.hold ? bb(HOLD) : 0);
        for (int i = 0; i < G.nheld; i++) {
            const Held *h = &G.held[i];
            on |= 1u << (h->note - KEY_LO);
            if (h->p && !game) for (int o = 0; o < SHAPE_N[h->shape]; o++) for (int w = 0; w < 16; w++)   /* the chord's other notes glow */
                if ((deg_pitch(key, mode, w) - h->p - SHAPE[h->shape][o]) % 12 == 0) dim |= wb(w);
        }
    }
    if(st==INTRO || (st==ASLEEP&&!G.guy.n)){
        led_pad_dim=(1u<<7)|(1u<<10);
        if(st==INTRO && I29.lit && el-I29.at<430)dim|=1u<<(I29.lit-KEY_LO);
        if(st==ASLEEP){int r=now/110%24;on=r<14?(1u<<(13-r))|(1u<<(13+r)):0;}
    }
    if(st==SHELF){dim=0;for(int i=0;i<G.nlist;i++)dim|=wb(4+i);on=G.sel<G.nlist?wb(4+G.sel):0;}
    if(st==SING)led_pads=1u<<10;
    if((st==WAIT||st==HEAR||st==THINK)&&!(options29&16)&&!G.shape&&!G.hold){
        dim=0;for(int i=0;i<16;i++)if(((G.mode?93:55)>>(i%7))&1)dim|=wb(i);
    }
    if(partner29>0 && G.nheld==1)on|=wb(G.held[0].w+2);
    if(st==WAIT||st==HEAR||st==THINK||st==COPY||st==SHOW||st==SING)on|=heldLights30();
    led_on = on; led_dim = dim & ~on;
}

/* ---------- the screen: 240 x 240, 16-bit, one framebuffer (113 KB, pool) ---------- */
static uint16_t FB[240 * 240] GUY_POOL;
static void rect(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    const int32_t x1 = mini(240, x + w), y1 = mini(240, y + h);
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    for (; y < y1; y++) { uint16_t *d = FB + y * 240 + x; for (int32_t i = x; i < x1; i++) *d++ = c; }
}
static void box(int32_t x, int32_t y, int32_t w, int32_t h, uint16_t c)
{
    static const uint8_t CUT_IN[4] = { 4, 2, 1, 1 };
    for (int i = 0; i < 4; i++) { int k = CUT_IN[i]; rect(x + k, y + i, w - 2 * k, 1, c); rect(x + k, y + h - 1 - i, w - 2 * k, 1, c); }
    rect(x, y + 4, w, h - 8, c);
}
static int32_t ch_w(char c) { const int n = FONT5[c & 127][0]; return c == ' ' ? 8 : n ? n * 2 + 2 : 0; }
static int32_t text_wn(const char *s, int n) { int32_t w = 0; while (n-- > 0 && *s) w += ch_w(*s++); return w; }
static int32_t text_px(const char *s) { return text_wn(s, 1000); }
static void text_n(int32_t x, int32_t y, const char *s, int n, uint16_t c)   /* the 5 x 7 font at 2x */
{
    for (; n-- > 0 && *s; s++) {
        const uint8_t *g = FONT5[*s & 127];
        for (int i = 0; i < g[0]; i++) for (int k = 0; k < 8; k++) if (g[i + 1] >> k & 1) rect(x + i * 2, y + k * 2, 2, 2, c);
        x += ch_w(*s);
    }
}
#define INK RGB16(36, 33, 40)
#define CREAM RGB16(252, 247, 234)
#define DOUGH RGB16(206, 148, 84)
static void text_mid(const char *s, int32_t y)                 /* near the top with a shadow: a tall hat may be behind it */
{
    const int32_t x = (240 - text_px(s)) >> 1;
    if (y < 60) text_n(x + 2, y + 2, s, 1000, INK);
    text_n(x, y, s, 1000, CREAM);
}
static void big(int32_t y, const char *s, int z)               /* centred, z times the font's size, with a shadow to lift it off the garden */
{
    for (int pass = 0; pass < 2; pass++) {
        const int32_t o = pass ? 0 : z;
        int32_t x = 120 - (text_px(s) * z >> 2) + o;
        for (const char *c = s; *c; c++) {
            const uint8_t *g = FONT5[*c & 127];
            for (int i = 0; i < g[0]; i++) for (int k = 0; k < 8; k++) if (g[i + 1] >> k & 1) rect(x + i * z, y + o + k * z, z, z, pass ? CREAM : INK);
            x += ch_w(*c) * z >> 1;
        }
    }
}
static uint16_t sky_colour(int32_t k) { return RGB16(sky[0] * k >> 8, sky[1] * k >> 8, sky[2] * k >> 8); }

typedef struct { int32_t up, squash, lean, flip, white, z, pose, two, foot; } Pose;   /* foot: the row he stands on, 0 = 212 */
/* at z / 64 times its size (192 = three times), standing at x0. up (px), squash (rows it gives up), lean (px at the top), flip, white (a
 * silhouette), pose: see posed(), two: in the second cel. -> the top of his head, hat or no hat */
static int32_t stand(const Guy *g, int32_t x0, const Pose *o)
{
    Cel *const C2 = o->two ? &cel2 : &cel;
    wear(g, C2, o->pose);
    const int32_t z = o->z, w = C2->w, h = C2->h, H = h * z / 64 - o->squash, W = w * z / 64 + (o->squash >> 1), y0 = (o->foot ? o->foot : 212) - H - o->up;
    static uint8_t col[CW * 4 + 64];                           /* which column of the picture each screen column shows */
    for (int32_t x = 0; x < W; x++) { const int32_t s = x * w / W; col[x] = (uint8_t)(o->flip ? w - 1 - s : s); }
    for (int32_t y = 0; y < H; y++) {
        const int32_t row = y * h / H, lx = x0 - (W >> 1) + o->lean * (h - row) / (h * 3) * 3, sy = y0 + y;
        const uint8_t *r = C2->px + row * w;
        if (sy < 0 || sy >= 240) continue;
        uint16_t *d = FB + sy * 240;
        for (int32_t x = maxi(0, -lx); x < W && lx + x < 240; x++) { const int c = r[col[x]]; if (c) d[lx + x] = o->white ? CREAM : C2->pal[c]; }
    }
    if(!o->white)crest30(g->special,x0,y0,z);
    return y0 + C2->face * H / h;
}

static void sparkle(int32_t x, int32_t y, int32_t r) { rect(x - 1, y - r, 2, r * 2, CREAM); rect(x - r, y - 1, r * 2, 2, CREAM); }
static void draw_garden(int32_t now)
{
    uint16_t col[16] = { 0 };
    for (int i = 0; i < 15; i++) {
        int32_t c[3];
        for (int k = 0; k < 3; k++) c[k] = ((DYE[i][k] * (i == 10 || i == 14 ? 256 : F.dusk) >> 8) * MIXED[i] + sky[k] * (256 - MIXED[i])) >> 8;
        col[i + 1] = RGB16(c[0], c[1], c[2]);
    }
    for (int32_t y = 0; y < 109; y++) {                        /* a breath of wind: more the higher up */
        const int32_t sh = y < 98 ? (isin(now / 20 + y * 2) * (98 - y)) >> 21 : 0;
        const uint8_t *g = GD + y * 120;
        uint16_t *d = FB + y * 480;
        for (int32_t x = 0; x < 120; x++) if (g[x]) {
            const int32_t at = x * 2 + sh;
            if (at >= 0 && at <= 238) d[at] = d[at + 1] = d[at + 240] = d[at + 241] = col[g[x]];
        }
    }
    const int32_t flies = G.total < 105 ? 0 : mini(12, 1 + (G.total - 105) / 30);   /* fireflies, one more every thirty songs */
    for (int32_t i = 0; i < flies; i++) {
        const int32_t t = now / (45 + i * 3) + i * 57, x = 120 + (isin(t + i * 40) * (60 + i * 4) >> 15), y = 120 + (isin(t * 2 + i * 90) * 34 >> 15) - i * 3;
        if (isin(now / 9 + i * 70) > -12000) rect(x, y, 3, 3, col[11]);
    }
    const int32_t age = now - F.grew_at;
    if (age >= 0 && age < 1600) for (int i = 0; i < N_BEDS; i++) {                  /* what grew just now */
        const int32_t z = grown(i, G.total), k = age / 60 - i % 12;
        if (z && (z < 256 || grown(i, G.total - 1) < 256) && k >= 0 && k < 10) sparkle(BEDS[i][1] * 2, BEDS[i][2] * 2 - 8 - (i * 7) % 24, k < 5 ? k + 2 : 11 - k);
    }
}
/* little pictures, 9 x 9, a row a number, bit 8 is the left: what is ink, dough, cream and red in them */
#define RED RGB16(214, 84, 96)
#define WET RGB16(120, 184, 224)
static const uint16_t ICON[4][4][9] = {
    { { 0x38, 0x44, 0x92, 0x101, 0x109, 0x141, 0x92, 0x44, 0x38 }, { 0, 0x38, 0x6c, 0xfe, 0xf6, 0xbe, 0x6c, 0x38, 0 } },                          /* a cookie: you */
    { { 0x1f, 0x11, 0x15, 0x17, 0x74, 0x9c, 0x104, 0x88, 0x70 }, { 0 }, { 0, 0x0e, 0x0a, 0x08, 0x08, 0x60, 0xf8, 0x70, 0 } },                     /* a note: him */
    { { 0xc6, 0x129, 0x111, 0x101, 0x101, 0x82, 0x44, 0x28, 0x10 }, { 0 }, { 0 }, { 0, 0xc6, 0xee, 0xfe, 0xfe, 0x7c, 0x38, 0x10, 0 } },           /* a heart: his guest */
    { { 0xe0, 0x110, 0x108, 0x108, 0x88, 0x74, 0x0b, 0x05, 0x02 }, { 0, 0xe0, 0xf0, 0xf0, 0x70 }, { 0, 0, 0x40, 0, 0, 0x08, 0x04, 0x02, 0 }, { 0 } } };   /* a drumstick: real food */
static void icon(int k, int32_t cx, int32_t cy, int32_t z, int dim)
{
    static const uint16_t INKS[4] = { INK, DOUGH, CREAM, RED };
    for (int l = 0; l < 4; l++) for (int j = 0; j < 9; j++) for (int i = 0; i < 9; i++) if (ICON[k - 1][l][j] >> (8 - i) & 1)
        rect(cx - (9 * z >> 1) + i * z, cy - (9 * z >> 1) + j * z, z, z, dim ? sky_colour(l ? 205 : 170) : INKS[l]);
}

/* a picture from the sheets, straight onto the screen, z times its size. how: 1 mirrored, 2 every other dot and no dark ones (light you can
 * see through), 4 a dark shape */
static void paste(int i, int32_t x0, int32_t y0, int32_t z, int how)
{
    const uint8_t *q = PIX + PIX_AT[i], *p = q + 32;
    const int32_t w = q[0] & 127, h = q[1];
    for (int32_t x = 0, y = 0; y < h;) {
        const int c = *p & 15;
        int32_t n = (*p++ >> 4) + 1;
        const uint16_t v = c ? how & 4 ? INK : (uint16_t)(q[c * 2] | q[c * 2 + 1] << 8) : 0;
        while (n && y < h) {
            const int32_t m = mini(n, w - x);
            if (c && (how & 2)) {
                if ((v >> 11) + (v >> 6 & 31) > 24) {
                    const int32_t a = maxi(0, x0 + x * z), b = mini(240, x0 + (x + m) * z), y1 = mini(240, y0 + (y + 1) * z);
                    for (int32_t Y = maxi(0, y0 + y * z); Y < y1; Y++) for (int32_t X = a + ((a + Y) & 1); X < b; X += 2) FB[Y * 240 + X] = v;
                }
            } else if (c) rect(x0 + (how & 1 ? w - x - m : x) * z, y0 + y * z, m * z, z, v);
            x += m; n -= m;
            if (x == w) { x = 0; y++; }
        }
    }
}
static int32_t pic_w(int i) { return PIX[PIX_AT[i]] & 127; }
static int32_t pic_h(int i) { return PIX[PIX_AT[i] + 1]; }
static void paste_mid(int i, int32_t cx, int32_t cy, int32_t z, int how) { paste(i, cx - (pic_w(i) * z >> 1), cy - (pic_h(i) * z >> 1), z, how); }
static void text_in(const char *s, int32_t y) { text_n((240 - text_px(s)) >> 1, y, s, 1000, INK); }      /* in the middle, dark on a light box */
/* A word has one pronunciation and one threshold for the whole lineage.
 * Same length as the English, so the typewriter, audio and keys stay in time. */
static unsigned understood(int n)
{
    return n>=500?1000:n<10?n*30:n<40?300+(n-10)*10:n<100?600+(n-40)*200/60:800+(n-100)/2;
}
static int alien_talk(const char *s)
{
    if(G.guy.n==1 && G.next==ASK && s!=G.script)return 0;
    if(G.next==SHOW||G.next==COPY||G.next==TAP||G.next==OFFER)return 0;
    static const char *const keys[]={"play","key","note","drum","tap","press","button","listen","turn","hold","feed","cold","hot","hungr","warm","food","beat","tune","again","more","louder","slower","faster","tournament","dream","chord","simple","fast","slow","high","low","cookies","i want",0};
    for(int k=0;keys[k];k++)for(const char *p=s;*p;p++){
        int j=0;while(keys[k][j]&&p[j]==keys[k][j])j++;
        if(!keys[k][j])return 0;
    }
    return 1;
}
static int letter28(char c){return (c>='a'&&c<='z')||c==39;}
static void tongue(const char *s,char *out,int total)
{
    unsigned level=understood(total);
    int i=0;
    while(s[i]){
        if(!letter28(s[i])){out[i]=s[i];i++;continue;}
        int start=i;uint32_t h=2166136261u;
        while(letter28(s[i])){h=(h^(uint8_t)s[i])*16777619u;i++;}
        int known=h%1000<level;
        for(int j=start;j<i;j++){
            int vowel=i==start+1||((j-start)&1);
            h=h*1664525u+1013904223u;
            out[j]=known?s[j]:vowel?"aeiou"[(h>>8)%5]:"vknmlrzshyt"[(h>>8)%11];
        }
    }
    out[i]=0;
}
static void balloon(const char *words, int32_t tlen, int32_t shown, int32_t x0, int32_t top)      /* what somebody at x0 says, so many letters of it so far */
{
    const int32_t tail = clampi(x0, 24, 216);
    struct { int16_t at, n; } L[8];                            /* its lines */
    int nl = 0, at = 0, n = 0;
    int32_t w = 0;
    for (int i = 0; i <= tlen && nl < 8; i++) {
        if (i < tlen && words[i] != ' ') continue;             /* i: the end of a word */
        if (n && text_wn(words + at, i - at) > 212) { L[nl].at = (int16_t)at; L[nl++].n = (int16_t)n; at += n + 1; }
        n = i - at;
    }
    if (nl < 8) { L[nl].at = (int16_t)at; L[nl++].n = (int16_t)n; }
    for (int i = 0; i < nl; i++) w = maxi(w, text_wn(words + L[i].at, L[i].n));
    w += 20;
    const int32_t bh = nl * 19 + 11, x = clampi(tail - (w >> 1), 2, 238 - w);
    box(x, top, w, bh, CREAM);
    for (int i = 0; i < 3; i++) rect(tail - 8 + i * 2, top + bh + i * 2, 12 - 4 * i, 2, CREAM);
    for (int i = 0; i < nl; i++) text_n(x + 10, top + 6 + i * 19, words + L[i].at, mini(L[i].n, shown - L[i].at), INK);
}
#include "guy_arena.h"
#include "guy_roomdata.h"
#include "guy_scene28.h"
#include "guy_title30.h"
#include "guy_gifts29.h"
#include "guy_decor29.h"
#include "guy_games30.h"
#include "guy_menu30.h"

static void game_draw(int32_t now)                             /* 25 times a second, into FB */
{
    if(menu29>=0){draw_menu29(now);return;}
    if (G.st == BATTLE) { F.bob = F.bob * 13 >> 4; F.mouth = F.mouth * 13 >> 4; F.flinch = F.flinch * 14 >> 4; F.ndots = 0; draw_battle(now); return; }
    int key, mode;
    int32_t beat;
    tune(&key, &mode, &beat);
    const Song *pickd = G.st == SHELF ? shelf_sel() : 0;
    const int picking = (G.st == ASLEEP || G.st == INTRO) && !G.guy.n, hatching = G.st == HATCH, hue = picking ? now / 1000 % 12 : key, dk = mode && !picking ? 176 : 256, ease = hatching ? 24 : 5, shown = visiting() && G.st != SHELF;
    static const int8_t WARM[3] = { 7, -2, -6 }, COLD[3] = { 3, 0, -3 };
    for (int i = 0; i < 3; i++) sky[i] += clampi(clampi((SKY[hue][i] * dk >> 8) + (shown ? G.temp * (G.temp > 0 ? WARM : COLD)[i] : 0), 8, 218) - sky[i], -ease, ease);   /* cold is bluer, heat redder */
    F.bob = F.bob * 13 >> 4; F.flinch = F.flinch * 14 >> 4; F.mouth = F.mouth * 13 >> 4;
    rect(0, 0, 240, 196, sky_colour(256));
    for (int i = 0; i < 4; i++) rect(0, 196 + i * 4, 240, i < 3 ? 4 : 48, sky_colour(236 - i * 14));
    F.dusk += clampi(dk - F.dusk, -5, 5); scene28(G.room,0,0,now);draw_garden(now);decor28(now);decor29(now);if(R30.kind){draw30(now);return;}if(F.bell30>0)F.bell30--;
    const int st = G.st, sing = st == SING, drumming = st == DRUM, dance = sing || drumming, zz = st == ASLEEP, hear = st == HEAR || st == COPY, think = st == THINK, shelf = st == SHELF;
    const int32_t el = now - G.since;
    if (st == INTRO) { draw29(maxi(0, el)); return; }
    const Guy *guy = pickd ? &pickd->guy : sing && G.replay ? &sung.guy : &G.guy;
    const int32_t bms = sing ? sung.beat : drumming ? G.play : zz ? 2200 : 1300, turn = (drumming ? maxi(0, now - G.at) : el) % (bms * 2) * 256 / (bms * 2), wave = isin(turn), half = el / bms & 1;
    const int32_t bounce = absi(wave), tick = seq.tick;
    const int talking = st == TALK && (now - G.t_at) / 38 < G.tlen;
    int nd = 0;
    for (int i = 0; i < F.ndots; i++) {
        const int32_t n = F.dots[i].n, a = F.dots[i].a + 4;
        if (a >= 150) continue;
        if (!F.dots[i].who) rect((120 + (n - 70) * 4 + (isin(a * 2 + n * 9) * 6 >> 15)) & ~3, (150 - a) & ~3, 4, 4, sky_colour(200));
        F.dots[nd] = F.dots[i]; F.dots[nd++].a = (int16_t)a;
    }
    F.ndots = (uint8_t)nd;
    /* one still picture each, so all his life is in how it is held: he squashes, leans, hops and turns round */
    Pose o;
    o.white = 0; o.two = 0; o.foot = 0; o.z = 192; o.flip = dance ? el / (bms * 4) & 1 : F.look < -90; o.up = dance ? bounce * 9 >> 15 : 0;
    o.squash = (F.bob * 10 >> 8) + (dance ? (32767 - bounce) * 5 >> 15 : talking ? (now / 95 & 1) * 3 : zz ? 3 + (wave * 3 >> 15) : 1 + (wave * 2 >> 15)) + (hear ? -2 : 0);
    o.lean = dance ? wave * 9 >> 15 : think ? 8 : zz && !guy->n ? (bounce > 30000 ? (now / 70 & 1) * 6 - 3 : 0) : hear ? F.look * 5 >> 8 : wave * 2 >> 15;
    const int gap = soloing(), part = sing ? whose() : 0;
    /* his face: he blinks, looks at the keys you press, shuts his eyes to sleep and in the long notes, and his mouth goes when he talks, eats and sings */
    const int32_t bk = now % 4700;
    const int chewing = now - F.chew_at < 420, biting = chewing || (st == EAT && el % BITE >= FALL && el / BITE < G.chomps), voiced = dance && F.mouth > 60;
    const int eyes = F.flinch > 60 ? 5 : zz && guy->n ? 2 : bk < 120 || (bk > 2600 && bk < 2700) ? 2 : think || st == SHOW ? (now / 900 & 1) + 3
        : hear || part == 1 || gap ? (F.look < -60 ? 3 : F.look > 60 ? 4 : 0) : sing && (el / (bms * 8) & 3) == 3 ? 1 : 0;
    o.pose = posed(eyes, biting ? 3 : talking ? now / 95 & 1 : voiced && part != 1 ? (F.mouth > 150 ? 2 : 1) : 0, sing && part != 1 && bounce > 16000, st == LEAVE ? el / 160 & 1 : 0);
    if(sing&&part!=1&&!gap)motion28(&o,sung.style,el,bms,wave,bounce,half);
    if (gap || part == 1) { o.up = 0; o.squash = (F.bob * 10 >> 8) + 1 + (wave * 2 >> 15); o.lean = F.look * 4 >> 8; }   /* your part: he stands still and listens */
    if (hatching) o.lean = ((now / 60 & 1) * 2 - 1) * (3 + el / 160);   /* something wants out */
    const int ill = shown && guy->n && st != EVOLVE ? trouble() : 0;
    if (ill == 1 && !dance) o.lean += (now / 60 & 1) * 4 - 2;  /* he shivers; he wilts */
    if (ill == 2 && !dance) o.squash += 5;
    if (o.squash < 0) o.squash = 0;
    const int32_t end = sung.bars * 16 - 8, here = sing && G.has_guest && seq.on && tick >= G.guest_in - 16 && tick < end ? clampi(mini((tick - G.guest_in + 16) * 8, (end - tick) * 8), 0, 64) : 0;   /* 64: the old singer is all the way in */
    /* with company they both stand at twice their size, side by side, as close as they must to fit */
    int32_t x0 = 120, gx = 0;
    int gp = 0;
    if (here) {
        gp = posed(bk > 2000 && bk < 2120 ? 2 : 0, F.duet == tick >> 5 && F.mouth > 60 ? 2 : 0, bounce < 16000, 0);
        wear(guy, &cel, o.pose); wear(&G.guest, &cel2, gp);
        const int32_t aw = cel.w >> 1, bw = cel2.w >> 1, al = (aw - cel.l) * 2, ar = (cel.r + 1 - aw) * 2, al1 = o.flip ? ar : al, ar1 = o.flip ? al : ar,
            bl = (cel2.r + 1 - bw) * 2, br = (bw - cel2.l) * 2, /* the guest faces him, the other way round */
            apart = mini(ar1 + bl + 4, 236 - al1 - br), a = (240 - al1 - apart - br) / 2 + al1;
        x0 = 120 + (a - 120) * here / 64; gx = 240 + bl + (a + apart - 240 - bl) * here / 64; o.z = 192 - here;
    }
    x0 += F.flinch > 60 ? (now / 40 & 1) * 6 - 3 : 0;
    if (shelf || st == OFFER) o.z = 144;                       /* room for the title, or the three cups */
    rect(x0 - 34, 210, 68, 4, sky_colour(150));
    if (here) rect(gx - 26, 210, 52, 4, sky_colour(150));
    int32_t top;
    if (st == EVOLVE) {                                        /* flickers between what he was and what he is */
        const int p = el / 80, fresh = p > 11 || (p & 1);
        o.squash = p == 12 ? 10 : p == 13 ? 5 : 0; o.lean = 0; o.white = p <= 11;
        o.two = !fresh;                                        /* each stays put together */
        top = stand(fresh ? &G.guy : &G.was, 120, &o);
        if (p > 11) for (int i = 0; i < 8; i++) { const int32_t r = (p - 10) * 14; rect(120 + (isin(i * 32) * r >> 15), 150 + (isin(i * 32 + 64) * r >> 15), 4, 4, CREAM); }
    } else if (st == LEAVE) {                                  /* off he goes; an egg stays */
        static const uint8_t HOP[4] = { 0, 5, 8, 5 };
        const int32_t q = el - LAID;                           /* the egg was in him all along, and made him bigger */
        int32_t x = 120;
        o.flip = 0; o.up = 0;
        if (q < 0) {
            o.z = 192 + el / 50 + (isin(el / 3) * 5 >> 15); o.lean = ((el / 90 & 1) * 2 - 1) * (2 + el / 250); o.squash = (el / 130 & 1) * 6;
            o.pose = posed(q > -350 ? 5 : 2, el / 180 & 1, 0, el / 180 & 1);
        } else if (q < 400) {
            x += q * 68 / 400; o.up = isin(q * 128 / 400) * 26 >> 15; o.z = 220 - q * 64 / 400; o.lean = 0; o.squash = 0; o.pose = posed(5, 2, 1, 0);
        } else {
            x = 188; o.z = 156; o.lean = 0;o.flip=q<1180;
            if (q < 1180) o.pose = posed(3, 0, 0, 0); else { x += (q - 1180) * 9 / 100 & ~1; o.up = HOP[q / 80 & 3]; }
        }
        top = stand(guy, x, &o);
        if(q>=0)arrival28(q);
    } else {
        if (here) { const Pose g = { .up = (32767 - bounce) * 7 >> 15, .lean = -(wave * 5 >> 15), .flip = 1, .z = 128, .two = 1, .pose = gp }; F.guest_top = stand(&G.guest, gx, &g); }
        if (!here && !shelf) {                                 /* what the knobs do to him: bigger or smaller, swaying, floating off */
            const int32_t b = twist[1], w = twist[2], far = maxi(0, twist[3]);
            if (b) o.z = 192 - b * (b > 0 ? 9 : 5);
            if (w) o.lean += (isin(w < 0 ? now : now / 8) * absi(w) * (w < 0 ? 1 : 2)) >> 15;
            if (far) { o.up += far * 2 + (isin(now / 12) * far >> 15); o.squash = 0; }
        }
        top = stand(guy, x0, &o);
    }
    if (twist[3] < 0) {                                        /* crunchy to look at, too */
        static const uint8_t TILE[TWISTMAX + 1] = { 1, 3, 4, 4, 5, 6, 8, 10, 12 };
        const int z = TILE[-twist[3]];
        for (int y = 0; y < 240; y += z) {
            uint16_t *r = FB + y * 240;
            for (int x = 0; x < 240; x += z) for (int i = 1; i < z && x + i < 240; i++) r[x + i] = r[x];
            for (int j = 1; j < z && y + j < 240; j++) for (int x = 0; x < 240; x++) r[j * 240 + x] = r[x];
        }
    }
    int saylen = 0;
    const int told = st == TAP || st == MULL || (drumming && (G.fin || G.ask_fix));
    if ((sing && !gap) || told) while (G.saying[saylen]) saylen++;
    const int saying = sing && saylen && now - G.say_at < saylen * 38 + 1350;
    for (int i = 0; i < F.ndots; i++) if (F.dots[i].who) {     /* everything sung floats up out of a head: cookies are your notes, music notes his, hearts his guest's */
        const int32_t who = F.dots[i].who, n = F.dots[i].n, a = F.dots[i].a;
        if (!F.dots[i].placed) {
            F.dots[i].placed = 1;
            F.dots[i].x = (int16_t)(who < 3 ? x0 + (who == 1 ? -14 : 14) + (n - 70) : gx); F.dots[i].y = (int16_t)(who < 3 ? top + 6 : F.guest_top + 6);
        }
        const int32_t y = (F.dots[i].y - a) & ~1, words = gap ? 54 : here && tick < G.guest_in + 16 ? 44 : saying ? 64 : -14;
        if (y > words) icon((int)who, (F.dots[i].x + (isin(a * 2 + n * 9) * 5 >> 15)) & ~1, y, 3, 0);   /* not over the words */
    }
    if (((guy->shiny & 1) || guy->n == 5) && st != EVOLVE) for (int i = 0; i < 4; i++) {
        static const int8_t TX[4] = { -52, 44, -38, 56 }, TY[4] = { 30, 62, 84, 22 };
        const int32_t k = (now / 60 + i * 11) % 44;
        if (k < 8) sparkle(120 + TX[i], 206 - TY[i], k < 4 ? k + 2 : 9 - k);
    }

    if (st == EAT) {                                           /* a cookie drops in, a bite, crumbs */
        const int32_t i = el / BITE, k = el % BITE, ty = (top + 212) >> 1;
        if (i < G.chomps && k < FALL) {
            const int32_t y = 8 + idiv((ty - 8) * k * k, FALL * FALL);
            box(108, y - 12, 24, 24, INK); box(110, y - 10, 20, 20, DOUGH); rect(114, y - 6, 4, 4, INK); rect(122, y - 2, 4, 4, INK); rect(115, y + 3, 4, 4, INK);
        } else if (i < G.chomps) {
            const int32_t r = 26 + (k - FALL) / 3;
            for (int j = 0; j < 6; j++) rect(120 + (isin(j * 43) * r >> 15), ty + (isin(j * 43 + 64) * r >> 15), 6, 6, j & 1 ? CREAM : DOUGH);
        }
    }
    if (ill == 1) for (int i = 0; i < 9; i++) {                /* snow */
        const int32_t y = (now / (22 + i % 3 * 5) + i * 47) % 150 + 62;
        if (y < 208) rect((i * 53 + 17 + (isin(now / 12 + i * 60) * 8 >> 15)) % 236, y, 3, 3, CREAM);
    }
    if (ill == 2) for (int i = 0; i < 4; i++) {                /* sweat */
        static const int8_t SX[4] = { -40, 36, -30, 46 };
        const int32_t k = (now / 14 + i * 23) % 92, x = x0 + SX[i], y = maxi(60, top) + 8 + k * k / 40;
        if (k < 60) { rect(x - 2, y, 8, 8, INK); rect(x, y - 4, 4, 4, INK); rect(x, y, 4, 6, WET); }
    }
    for (int i = 0; i < G.ndrops; i++) {                       /* his food, on its way down, or on the floor */
        const int32_t k = now - G.drops[i].at, x = G.drops[i].x, y = (top + 212) >> 1;
        if (k < 0) continue;
        if (G.drops[i].down) icon(4, (120 + x) & ~1, 206, 2, 0);
        else icon(4, (x0 + x - x * mini(k, DROP) / DROP) & ~1, 8 + (y - 8) * (k * k / 620) / 620, 2, 0);
    }
    if (chewing) { const int32_t r = 20 + (now - F.chew_at) / 12; for (int j = 0; j < 6; j++) rect(x0 + (isin(j * 43) * r >> 15), ((top + 212) >> 1) + (isin(j * 43 + 64) * r >> 15), 4, 4, j & 1 ? CREAM : DOUGH); }
    if (shown && now - F.heat_at < 1600) {                     /* while you turn his heater: how warm it is. The two marks are where he likes it */
        const int32_t y = 120 - G.temp * 4;
        box(212, 70, 16, 100, INK); rect(216, 76, 8, 88, CREAM); rect(216, y, 8, 164 - y, trouble() == 1 ? WET : RED);
        rect(206, 120 + COMFY * 4, 6, 2, CREAM); rect(206, 120 - COMFY * 4, 6, 2, CREAM);
    }
    if (zz) { const int32_t y = maxi(60, top); text_n(172, y - 2 - half * 4, "z", 1, CREAM); text_n(186, y - 18 - half * 4, "z", 1, CREAM); }
    if (think) for (int i = 0; i <= el / 280; i++) rect(104 + i * 12, maxi(20, top - 24), 6, 6, CREAM);
    const int aloud = saying || (told && saylen);
    if ((st == TALK && G.tlen) || aloud) {                    /* what he says. While he sings, a word about this part of the song */
        const char *words = aloud ? G.saying : G.text;
        char translated[sizeof G.script];
        if(G.total<500 && (saying||(!told&&alien_talk(words))) && (aloud?saylen:G.tlen)<(int)sizeof translated){
            tongue(words,translated,G.total);words=translated;
        }
        balloon(words, aloud ? saylen : G.tlen, (now - (aloud ? G.say_at : G.t_at)) / 38, x0, 4);
    }
    if(zz&&!G.guy.n){char label[24];str_add(label,0,sizeof label,"room  @",'@',roomNames[G.room]);text_mid(label,222);progress29(now);}
    if (zz) text_mid(G.guy.n ? "play to wake him" : "pick one note", 20);
    if (hatching) { char s[24]; key_name(s, sizeof s, G.key, G.mode); text_mid(s, 20); }
    if (st == TAP) for (int i = 0; i < 8; i++) rect(58 + i * 16, 220, 12, 12, i < G.ntaps ? CREAM : i < 4 ? INK : sky_colour(190));      /* a box a tap; four will do */
    if ((drumming && G.ask_fix) || (st == MULL && M112.on && M112.part > 1)) { text_n(8, 222, "play: yes", 1000, CREAM); text_n(232 - text_px("rec: no"), 222, "rec: no", 1000, CREAM); }
    if (drumming && !G.fin && !G.ask_fix) {                                  /* two bars of boxes: hats on top, snares, kicks. A light runs along; under it, how long you have */
        static const uint16_t LANE[3] = { D_H | D_O | D_R | D_X, SNARES | D_U, D_K | D_T };
        const uint16_t faint = sky_colour(190);
        const LoopAt a = loop_at();
        const int32_t light = a.wait > 0 ? -1 : a.tick;
        for (int i = 0; i < 32; i++) for (int l = 0; l < 3; l++)
            rect(6 + i * 7 + (i >> 2 & 1) + (i >> 4) * 3, 8 + l * 9, 6, 7, dl.grid[i] & LANE[l] ? (i == light ? RED : CREAM) : i == light ? INK : faint);
        rect(8, 37, (14 * 32 - mini(14 * 32, a.lap * 32 + a.tick)) * 224 / (14 * 32), 3, CREAM);
        text_mid(!G.nhits ? "drum! buttons or keys" : a.lap < 1 ? "it loops. keep adding" : "press play when done", 46);
    }
    if (drum_game()) {
        const int n = G.dr.n;
        for (int i = 0; i < n; i++) rect(122 - n * 8 + i * 16, 12, 12, 12, st == SHOW ? (i < G.si ? CREAM : sky_colour(190)) : i < G.ndgot ? (G.good[i] ? CREAM : INK) : sky_colour(190));
        if (st == SHOW) text_mid("watch the buttons", 32); else if (!G.ndgot) text_mid("your turn. drum it", 32);
    } else if (st == SHOW || st == COPY) {                     /* one box a note */
        const int a = st == COPY ? G.game : 0, n = a == 2 || a == 4 ? 4 : G.tune.n, ngood = a == 4 ? G.round : G.ngot;      /* one box a note, or one for each light */
        const uint16_t faint = sky_colour(190);
        if (a != 3) for (int i = 0; i < n; i++)
            rect(120 - n * 8 + 2 + i * 16, 12, 12, 12, st == SHOW ? (i < G.si ? CREAM : faint) : a == 1 ? (i < n - 1 ? CREAM : now / 300 & 1 ? INK : faint)
                : a == 2 ? (i < G.round ? (is_held(G.marks[i]) ? CREAM : INK) : faint) : i < ngood ? (G.good[i] ? CREAM : INK) : faint);
        if (st == SHOW) text_mid("watch", 32);
        else if (a == 3) text_mid(G.heat < 0 ? "find the hidden key" : G.heat < 2 ? "burning" : G.heat < 4 ? "hot" : G.heat < 7 ? "warm" : G.heat < 10 ? "cold" : "frozen", 20);
        else if (a) text_mid(a == 1 ? "which comes last?" : a == 2 ? "hold the lights" : "catch it on the mark", 32);
        else if (!G.ngot) text_mid("your turn", 32);
    }
    if (gap) {                                                 /* your two bars: eight cookies, one gone every beat */
        const int32_t b = clampi((tick - sung.solo * 32) >> 2, 0, 8);
        text_mid("your turn", 4);
        for (int32_t i = 0; i < 8; i++) icon(1, 36 + i * 24, 32, 2, i < b);
    } else if (here && tick < G.guest_in + 16) { char s[40]; str_add(s, 0, sizeof s, "@ is back", '@', nickname(&G.guest)); text_mid(s, 10); }
    const int turned = now - F.toy_at < 1600 && !shelf && st != EVOLVE && st != TAP;
    if (turned) text_n(232 - text_px(vox_now[0].name), 222, vox_now[0].name, 1000, CREAM);   /* what kind of voice that was */
    if(sing&&!turned&&!gap&&!G.shape&&!G.hold)stamp28(sung.style,0);
    if(sing && !G.replay && G.guy.special && el<2400){box(24,6,192,27,INK);text_mid(name_of(&G.guy),12);}
    if (st == OFFER) draw_offer(now, el);
    if (st == LEAVE && el >= LAID) text_mid("he left you an egg", 20);
    if (st == EVOLVE) { if (el > 950) text_mid(name_of(&G.guy), 222); }
    else if (shelf) {
        text_mid(pickd ? pickd->title : G.nlist ? "back to him" : "no songs yet", 10);
        if (pickd) {
            char s[48] = { (char)('1' + G.sel), ' ', 'o', 'f', ' ', (char)('0' + G.nlist), 0 };
            text_mid(s, 30); stamp28(pickd->style,1);
            str_add(s, 0, sizeof s, "by @", '@', name_of(guy)); text_mid(s, 222);
            if (pickd->cup) paste(PIC_BITS[(pickd->cup - 1) % 3], 206, 180, 1, 0);
        }
    } else if (!zz && !hatching && st != LEAVE && st != TAP && st != OFFER && st != MULL && !(drumming && G.ask_fix)) {                           /* the key, and what the black keys are doing */
        char s[24];
        key_name(s, sizeof s, key, mode); text_n(8, 222, s, 1000, CREAM);
        str_add(s, str_add(s, 0, sizeof s, G.shape ? SHAPE_NAME[G.shape] : "", 0, 0), sizeof s, G.hold ? " hold" : "", 0, 0);
        if (drumming && !turned) {
            int bpm = idiv(60000 + G.play / 2, G.play);
            char label[] = "000 bpm";
            for (int i=2; i>=0; i--) { label[i] += bpm % 10; bpm /= 10; }
            const char *value = label + (label[0] == '0');
            text_n(232 - text_px(value), 222, value, 1000, CREAM);
        } else if (!turned && st != SHOW && st != COPY) text_n(232 - text_px(s), 222, s, 1000, CREAM);
    }
}

static void game_boot(uint32_t s)
{
    synth_init(); art_init();
    sky[0] = 140; sky[1] = 156; sky[2] = 142;
    F.bell30=0; F.lead = F.twinkle = F.lead2 = F.duet = -1; F.grew_at = F.chew_at = F.heat_at = F.toy_at = G.turned = -9999; G.voxed = -1; for (int i = 0; i < NDRUM; i++) G.hit_at[i] = -9999;
    F.dusk = 256; F.guest_top = 140; G.next = WAIT; G.listen = 1; G.cur = -1; G.back = ASLEEP; G.saying = ""; hush_text();
    G.nlist = 0; G.loaded = -1; G.fresh[0] = -1;
    for (int i = 0; i < NSONG; i++) if (shelf_load(i)) {       /* every song carries what had been won when it was sung */
        shelf_add(i);
        for (int l = 0; l < 3; l++) if (shelf_song.wins[l] > G.wins[l]) G.wins[l] = shelf_song.wins[l];
    }
    seed(s); G.heir = rnd(1u << 14); G.room=0;
    menu29=reset_at29=-1;partner29=options29=0;
    if(G.nlist && shelf_load(G.list_slot[0])){G.room=shelf_song.room; G.heir=shelf_song.heir;options29=shelf_song.options;}
    G.game = (uint8_t)rnd(6); new_visit(); tend();
    /* The singer may come from any slot. Keep the egg and room from the newest. */
    const int slot = G.nlist ? G.list_slot[s % G.nlist] : -1;
    inkCount30=0; prepare29(slot >= 0 && (G.loaded == slot || shelf_load(slot)) ? &shelf_song : 0);
    G.st = options29&8 ? ASLEEP:INTRO; G.since = G.st==INTRO?-1:0;
}
/* the chip starts the same way every time; the moment of the first touch does not. Only during the title and while the first egg sleeps */
static void game_stir(uint32_t s)
{
    if ((G.st != ASLEEP && G.st != INTRO) || G.guy.n) return;
    G.heir = who_of(&G.guy);                                   /* the egg on screen stays the same one */
    seed(guy_rs ^ s); G.game = (uint8_t)rnd(6); new_visit();
}
#endif
