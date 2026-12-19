/* SPDX-License-Identifier: GPL-3.0-only */
/* Little guy: who he is. 30 bits say it, the rest is worked out from them with a dice of its own.
 * A port of "him, made of parts" in the browser prototype. Included by guy_music.h; guy_body.h draws what this decides.
 *   bits 0-13 his body (head, eyes, size, colour, pattern, egg) | 14-18 nose and mouth | 19-23 eyebrows and ears | 24-29 hair and chin
 * They live in path[0..2] and the top six bits of shiny; shiny bit 1 says he is made of parts (singers of older songs are not), bit 0
 * that he is rare. */
#ifndef GUY_LOOKS_H
#define GUY_LOOKS_H
#include "guy_parts.h"

static int32_t isin(int32_t a) { return SIN[(a & 255) << 2]; }               /* 256 steps a turn, Q15 */
static inline int made(const Guy *g) { return g->shiny >> 1 & 1; }
static uint32_t who_of(const Guy *g) { return g->path[0] | (uint32_t)g->path[1] << 8 | (uint32_t)g->path[2] << 16 | (uint32_t)(g->shiny >> 2) << 24; }

static uint32_t looks_ds = 1;                                  /* his own dice, so the music's stay as they were */
static int32_t dn(uint32_t n) { looks_ds ^= looks_ds << 13; looks_ds ^= looks_ds >> 17; looks_ds ^= looks_ds << 5; return (int32_t)(looks_ds % n); }
static void dseed(uint32_t s) { looks_ds = (s ^ 0x9E3779B9u) * 0x85EBCA6Bu; if (!looks_ds) looks_ds = 1; for (int i = 0; i < 6; i++) dn(2); }
static int32_t mild(int32_t a) { const int32_t p = dn(257), q = dn(257); return 256 + ((a * (p + q - 256)) >> 8); }   /* 256 = as drawn. Usually near it, now and then far */

enum { RAINBOW = 9, GOLDEN_SKIN = 10 };                        /* patterns 1 to 8 are spots, stripes and so on: see marked() */
typedef struct {                                               /* lengths in 1/16 of his pixels, sizes in 1/256 */
    int32_t who, H, E, N, M, B, R, T, C;                       /* which head, eyes, nose, mouth, brows, ears, hair, chin */
    int32_t hw, hh, nw, nh, ew, eh, eye0, eye1, tall, mw, mh, bw, bh, tw, th, cw, ch, up, apart, down;
    int32_t turn, bright, rich, t0, t1, t2, match, dye, pattern, second, slip;
} Looks;
static int32_t tinge(int32_t b, int32_t a) { return 256 - ((b * (32768 - isin(a))) >> 16); }
static const Looks *looks_of(uint32_t w)                       /* keeps the last one. The dice in this order */
{
    static const int16_t EYE[5] = { 256, 256, 294, 333, 384 };
    static Looks m = { .who = -1 };
    int32_t a, b;
    if (m.who == (int32_t)w) return &m;
    m.who = (int32_t)w; dseed(w & 0x3FFFu);
    m.H = dn(BASE_HEADS); m.E = dn(BASE_EYESETS);
    a = mild(36); m.hw = (a * mild(77)) >> 8; m.hh = (a * mild(72)) >> 8;
    a = mild(90); m.nw = (a * mild(90)) >> 8; m.nh = (a * mild(102)) >> 8;
    a = mild(102); m.ew = (a * mild(77)) >> 8; m.eh = (a * mild(90)) >> 8;
    m.eye0 = m.eye1 = EYE[dn(5)];
    if (dn(100) < 18) { m.eye1 += dn(2) ? 90 : -90; if (m.eye1 < 256) m.eye1 = 256; }
    m.tall = dn(4) ? 256 : 320; m.mw = mild(102); m.mh = mild(77); m.bw = mild(90); m.bh = dn(3) ? 256 : 384; m.tw = mild(51); m.th = mild(102); m.cw = mild(64); m.ch = mild(102);
    m.up = dn(49) - 24; m.apart = dn(27); m.down = dn(33) - 16;
    const int32_t k = dn(100);
    m.turn = k < 50 ? dn(26) - 13 : k < 80 ? dn(256) : 0; m.bright = 210 + dn(82); m.rich = 192 + dn(180);
    a = dn(256); b = k < 50 ? 26 : 77; m.t0 = tinge(b, a + 64); m.t1 = tinge(b, a + 149); m.t2 = tinge(b, a + 235);
    m.match = dn(100) < 40; m.dye = dn(100) < 45 ? 1 + dn(255) : 0;
    a = dn(100); b = dn(8); m.pattern = a < 2 ? 9 + (b & 1) : a < 10 ? 1 + b : 0; m.second = dn(2); m.slip = dn(10);
    dseed((w & 0x7FFFFu) | 1u << 30); m.N = dn(BASE_NOSES); m.M = dn(BASE_MOUTHS);
    dseed((w & 0x3FFFu) | (w >> 19 & 31u) << 14 | 1u << 29); m.B = dn(BASE_BROWS); m.R = dn(BASE_EARSETS);
    dseed((w & 0x3FFFu) | (w >> 24 & 63u) << 14 | 3u << 29); m.T = dn(BASE_HAIRS); a = dn(2); b = dn(BASE_CHINS - 1); m.C = a ? 1 : b ? b + 1 : 0;   /* half of them have no chin: number 1 is none */
    return &m;
}
/* what the tournament gave him. path[3]: bit 7, then his head (0 = by his number, 1 to 3) and his hat (0 to 31). path[4]: bit 7, then his
 * voice (0 to 3) and what he wears (0 to 31). Without bit 7 they are from an older build and mean nothing here */
static int extra(const Guy *g, int i) { return made(g) && (g->path[i] & 128) ? g->path[i] : 0; }
static int hat_of(const Guy *g) { return extra(g, 3) & 31; }
static int head_of(const Guy *g) { return extra(g, 3) >> 5 & 3; }
static int gear_of(const Guy *g) { return extra(g, 4) & 31; }
static int sing_of(const Guy *g) { return extra(g, 4) >> 5 & 3; }
static void wearing(Guy *g, int head, int hat, int sing, int gear) { g->path[3] = (uint8_t)(128 | head << 5 | hat); g->path[4] = (uint8_t)(128 | sing << 5 | gear); }
/* which part goes where. A head from the tournament brings two in three of its own parts along */
typedef struct { int32_t H, E, N, M, B, R, T, C; } Which;
static Which parts_of(const Guy *g)
{
    const uint32_t w = who_of(g);
    const Looks *m = looks_of(w);
    Which W = { m->H, m->E, m->N, m->M, m->B, m->R, m->T, m->C };
    const int k = head_of(g);
    if (!k) return W;
    dseed((w & 0x3FFFu) | 5u << 28); W.H = BASE_HEADS - 1 + k;
    if (dn(3)) W.E = BASE_EYESETS - 1 + k;
    if (dn(3)) W.N = BASE_NOSES - 1 + k;
    if (dn(3)) W.M = BASE_MOUTHS - 1 + k;
    if (dn(3)) W.B = BASE_BROWS - 1 + k;
    if (dn(3)) W.R = BASE_EARSETS - 1 + k;
    if (dn(3)) W.T = BASE_HAIRS - 1 + k;
    if (k == 1 && dn(2)) W.C = BASE_CHINS;
    return W;
}
static void set_who(Guy *g, uint32_t w)
{
    g->path[0] = (uint8_t)w; g->path[1] = (uint8_t)(w >> 8); g->path[2] = (uint8_t)(w >> 16);
    g->shiny = (uint8_t)((w >> 24 & 63u) << 2 | 2u | (looks_of(w)->pattern != 0));
}
static int pattern_of(const Guy *g)                            /* an ultimate turns gold or rainbow */
{
    const int p = (int)looks_of(who_of(g))->pattern;
    return g->n != 5 ? p : p == GOLDEN_SKIN ? RAINBOW : p == RAINBOW ? GOLDEN_SKIN : RAINBOW + (int)(who_of(g) & 1u);
}
#endif
