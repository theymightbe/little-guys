/* SPDX-License-Identifier: GPL-3.0-only
 * 1.1.2: he offers to fix messy drums and a messy ditty, lights the chord in your solo, and answers when you play along. */

/* ---------- "want me to fix them?" ---------- */
/* you are done. If it is plainly a mess he asks first: PLAY is yes, REC is no, and no answer is no */
static void drums_done(int32_t now)
{
    uint16_t g[32];
    for (int i = 0; i < 32; i++) g[i] = dl.grid[i];
    if (messy(g)) { G.ask_fix = now; tell("woah. want me to fix them?", now); } else write_song(now);
}
static void answer_fix(int yes, int32_t now)
{
    G.ask_fix = 0;
    if (yes) {
        uint16_t raw[32], g[32];
        for (int i = 0; i < 32; i++) raw[i] = dl.grid[i];
        if (fix_beat(raw, g)) for (int i = 0; i < 32; i++) dl.grid[i] = g[i];
    }
    write_song(now);
}

/* ---------- the ditty he can't stop thinking about ----------
 * Before he asks for the tempo he thinks of the messiest thing you played, plays it back, then plays it his way: "do you like it more like this?"
 * PLAY is yes, REC is no, no answer is no. Once a visit. In your first five songs he offers sooner; after two times no, only when it is plain */
#define FRESH 5
static const char MULLED[] = "i've been thinking about when you played.";
static uint8_t no_thanks;
static int smudge(const Phrase *p, int i) { return i && p->t[i] - p->t[i - 1] < 80 && absi(p->k[i] - p->k[i - 1]) == 1 && !p->s[i]; }
/* 1 neighbouring keys mashed | 2 it jumps all over | 3 hardly any notes, or one key over and over. C.hs is free while nothing is composed */
static int ditty_trouble(const Phrase *p, int fresh)
{
    Study *f = &C.hs;
    int s = 0;
    study(p, f);
    for (int i = 1; i < p->n; i++) s += smudge(p, i);
    if ((s >= (fresh ? 2 : 3) && s * 6 >= p->n) || (f->n >= 12 && f->avg < 100)) return 1;
    if (f->n >= 4 && (fresh ? f->leaps * 2 >= f->n - 1 : f->leaps * 4 >= (f->n - 1) * 3)) return 2;
    return fresh && (f->n < 3 || f->distinct == 1) ? 3 : 0;
}
static int worst_ditty(void)                                   /* the messiest of them, or -1 */
{
    const int fresh = G.total < FRESH && no_thanks < 2;
    int at = -1, best = 9;
    for (int i = 0; i < G.npast; i++) { const int k = ditty_trouble(&G.past[i], fresh); if (k && k < best) { best = k; at = i; } }
    return at;
}
/* his version. Your notes in your order: slips dropped, wild jumps brought near, gaps evened out, and it comes home. A bare one gets an answer:
 * your steps turned over, landing on notes of the chord */
static void fix_ditty(const Phrase *p, Phrase *r)
{
    typedef struct { int32_t t, d, k, s; } N112;
    N112 o[13];
    int32_t was[12];
    int n = 0;
    for (int i = 0; i < p->n; i++) {
        if (n && smudge(p, i)) { if (p->d[i] > r->d[n - 1]) { r->k[n - 1] = p->k[i]; r->d[n - 1] = p->d[i]; } continue; }
        r->t[n] = p->t[i]; r->d[n] = p->d[i]; r->k[n] = p->k[i]; r->s[n++] = p->s[i];
    }
    r->n = (uint8_t)n; r->key = p->key; r->mode = p->mode;
    study(r, &C.hs);
    const Mel *m = C.hs.m;
    n = mini(C.hs.n, 12);
    int32_t gap[12];
    int ng = 0, one = 1;
    for (int i = 1; i < n; i++) {                              /* half the usual gap: what his version counts in */
        const int32_t v = m[i].t - m[i - 1].t;
        int j = ng++;
        while (j && gap[j - 1] > v) { gap[j] = gap[j - 1]; j--; }
        gap[j] = v; if (m[i].k != m[0].k) one = 0;
    }
    const int32_t u = clampi(ng ? gap[ng >> 1] >> 1 : 150, 60, 500);
    if (one) n = mini(n, 4);
    for (int i = 0; i < n; i++) {
        o[i] = (N112){ 0, m[i].d, m[i].k, m[i].s }; was[i] = m[i].t;
        if (!i) continue;
        o[i].t = o[i - 1].t + clampi(idiv(was[i] - was[i - 1] + (u >> 1), u), 1, 8) * u;
        while (o[i].k - o[i - 1].k > 3 && o[i].k >= 7) o[i].k -= 7;
        while (o[i - 1].k - o[i].k > 3 && o[i].k <= 8) o[i].k += 7;
        o[i].k = clampi(o[i].k, o[i - 1].k - 3, o[i - 1].k + 3);
    }
    if (n < 3 || one) {
        static const int8_t STEP[6] = { 1, 1, -1, 1, -1, -1 };
        const int n0 = n, want = maxi(6, n + 4);
        for (; n < want; n++) {
            const N112 *l = &o[n - 1];
            const int j = n - n0;
            int st = n0 > 1 && !one && !j ? clampi(o[0].k - o[1].k, -2, 2) : STEP[j % 6];
            if (!st) st = 1;
            int k = l->k + st;
            if (k < 0 || k > 15) k = l->k - st;
            const int up = st > 0 ? 1 : -1, q = k % 7;
            if (!(n & 1) && q != 0 && q != 2 && q != 4) k += k + up >= 0 && k + up <= 15 ? up : -up;
            o[n] = (N112){ l->t + u * 2, u * 2, k, 0 };
        }
    }
    N112 *e = &o[n - 1], *b = e - 1;
    if (n > 1 && !e->s && !(options29 & 16)) {
        int h = 0;
        for (int i = 7; i < 15; i += 7) if (absi(i - e->k) < absi(h - e->k)) h = i;
        e->k = h;
        if (b->k == h && !b->s && n > 3) b->k += b->k < 15 ? 1 : -1;
        e->d = maxi(e->d, u * 2);
    }
    r->n = (uint8_t)n;
    for (int i = 0; i < n; i++) {
        const int32_t room = i + 1 < n ? o[i + 1].t - o[i].t : 4 * u;
        r->t[i] = (uint16_t)o[i].t; r->d[i] = (uint16_t)clampi(o[i].d, (mini(room, 2 * u) * 3) >> 2, room);
        r->k[i] = (uint8_t)o[i].k; r->s[i] = (uint8_t)o[i].s; r->p[i] = (uint8_t)deg_pitch(p->key, p->mode, o[i].k);
    }
}
static void ask_tempo(int32_t now, const char *first);
static void start_mull(int32_t now)
{
    const int i = worst_ditty();
    if (i < 0) { ask_tempo(now, 0); return; }
    fix_ditty(&G.past[i], &M112.fix);
    M112.on = 1; M112.i = (uint8_t)i; M112.part = 0; M112.si = 0; M112.cur = -1; M112.end = now; M112.at = now + 500;
    G.saying = MULLED; G.say_at = now - 9999; go(MULL, now);
}
/* parts: 0 as you played it | 1 a breath | 2 his way | 3 waiting for you */
static void mull_step(int32_t now)
{
    if (M112.part == 0 || M112.part == 2) {
        static const uint8_t LOUD[6] = { 0, 52, 40, 34, 27, 22 };
        const Phrase *p = M112.part ? &M112.fix : &G.past[M112.i];
        while (M112.si < p->n && now - M112.at >= p->t[M112.si] && p->t[M112.si] < 7000) {
            const int i = M112.si++, s = p->s[i], n = SHAPE_N[s], base = deg_pitch(p->key, p->mode, p->k[i]);
            const int32_t d = mini(p->d[i], 2000);
            for (int j = 0; j < n; j++) snd_on(live29(), base + SHAPE[s][j], LOUD[n], d * 44, -2, 0);
            M112.cur = (int8_t)p->k[i]; M112.end = now + d; F.bob = 256; F.look = clampi((M112.cur - 7) * 36, -256, 256);
        }
        if ((M112.si == p->n || p->t[M112.si] >= 7000) && now > M112.end + 350) { M112.part++; M112.end = now; M112.cur = -1; }
    } else if (M112.part == 1) {
        if (now > M112.end + 500) { M112.part = 2; M112.si = 0; M112.at = now + 700; tell("do you like it more like this?", now); }
    } else if (now > M112.end + 12000) mull_answer(0, now);
}
static void mull_answer(int yes, int32_t now)
{
    if (!M112.on || M112.part < 2) return;
    M112.on = 0;
    if (yes) { no_thanks = 0; G.past[M112.i] = M112.fix; study(&M112.fix, &G.study[M112.i]); } else if (no_thanks < 255) no_thanks++;
    ask_tempo(now, yes ? "good. i'll sing it like that." : "ok. it stays how you played it.");
}

/* ---------- playing along with his song ---------- */
/* the notes of the chord sounding at a tick, a bit for each of the twelve: what the chords play in this half bar, else in this bar, else in these
 * two; else the chord of the key that the bass fits best. Nobody playing: his home chord */
static uint32_t chord_now(const Song *s, int32_t tick)
{
    for (int w = 8; w <= 32; w *= 2) {
        const int32_t a = tick - tick % w;
        uint32_t m = 0;
        int n = 0;
        for (int i = 0; i < s->n; i++) {
            const uint32_t e = s->ev[i];
            const int32_t t = (int32_t)EV_TICK(e);
            if (t >= a + w) break;
            if (EV_VOICE(e) != PAD || !EV_VEL(e) || t + w <= a || (w == 8 ? t + (int32_t)EV_DUR(e) <= a : t <= a)) continue;
            const uint32_t b = 1u << EV_NOTE(e) % 12;
            if (!(m & b)) { m |= b; n++; }
        }
        if (n > 1 && n < 6) return m;
    }
    const int key = (s->key + (seq.on && lifted(s, seq.tick) ? LIFT : 0)) % 12;
    const int32_t a = tick & ~15;
    uint8_t h[12] = { 0 };
    for (int i = 0; i < s->n; i++) {
        const uint32_t e = s->ev[i];
        const int32_t t = (int32_t)EV_TICK(e);
        if (t >= a + 16) break;
        if (EV_VOICE(e) == BASS && t >= a) h[EV_NOTE(e) % 12] = (uint8_t)(h[EV_NOTE(e) % 12] + EV_DUR(e) + (t - a < 4 ? 2 : 0));
    }
    uint32_t best = 0;
    int bs = 0;
    for (int d = 0; d < 7; d++) {
        const int x = deg_pitch(key, s->mode, d) % 12, y = deg_pitch(key, s->mode, d + 2) % 12, z = deg_pitch(key, s->mode, d + 4) % 12, v = h[x] * 3 + h[y] * 2 + h[z] * 2;
        if (v > bs || !d) { bs = v; best = 1u << x | 1u << y | 1u << z; }      /* the first is his home chord */
    }
    return best;
}
/* the gap is yours: five safe keys glow, and those in the chord of the moment are lit. With "newbie" off all of them glow, as before */
static void solo_lights(uint32_t *on, uint32_t *dim)
{
    if (options29 & 16) { for (int w = 0; w < 16; w++) *dim |= wb(w); return; }
    const uint32_t c = chord_now(&sung, clampi(seq.tick, sung.solo * 32, sung.solo * 32 + 31));
    for (int w = 0; w < 16; w++) {
        if (c >> deg_pitch(sung.key, sung.mode, w) % 12 & 1) *on |= wb(w);
        else if ((sung.mode ? 93 : 55) >> w % 7 & 1) *dim |= wb(w);
    }
}
/* and in the rest of the song: play three or four notes, leave a beat and a half, and he answers.
 * Your last four notes and their rhythm, bent to the chord of the moment on the beats and at the end. Only heard: the song that is kept stays as it was */
static struct { uint8_t n, i, sung; int32_t p[4], t[4], at[4], end; } JAM;
static void jam_clear(void) { JAM.n = JAM.i = 0; jam_on = 0; }
static int jam_free(int32_t t)
{
    return seq.on && !seq.join && t < sung.bars * 16 - 32 && (G.replay || !sung.solo || t < sung.solo * 32 - 4 || t >= sung.solo * 32 + 64);
}
static void jam_heard(int p)
{
    const int32_t now = seq.tick;
    if (jam_on) jam_clear();
    if (!jam_free(now)) { jam_clear(); return; }
    if (JAM.n && now - JAM.t[JAM.n - 1] > 16) JAM.n = 0;
    if (JAM.n == 4) { for (int i = 0; i < 3; i++) { JAM.p[i] = JAM.p[i + 1]; JAM.t[i] = JAM.t[i + 1]; } JAM.n = 3; }
    JAM.p[JAM.n] = p; JAM.t[JAM.n++] = now;
}
static void jam_step(void)
{
    const Song *s = &sung;
    const int32_t now = seq.tick;
    if (!JAM.n) return;
    if (!seq.on) { jam_clear(); return; }
    if (!jam_on) {
        for (int i = 0; i < G.nheld; i++) if (G.held[i].p) return;
        const int32_t quiet = now - JAM.t[JAM.n - 1];
        if (quiet < 6) return;
        if (JAM.n < 3) { if (quiet > 16) jam_clear(); return; }
        int32_t t = (now + 4) & ~3;
        for (int i = 0; i < JAM.n; i++) { if (i) t += clampi((JAM.t[i] - JAM.t[i - 1] + 1) >> 1, 1, 4) * 2; JAM.at[i] = t; }
        JAM.end = t + 6;
        if (!jam_free(JAM.at[0]) || !jam_free(JAM.end)) { jam_clear(); return; }
        JAM.i = 0; jam_on = 1;
        return;
    }
    if (JAM.i < JAM.n && now >= JAM.at[JAM.i]) {
        const int i = JAM.i++, last = i == JAM.n - 1;
        const int32_t t = JAM.at[i];
        const uint32_t c = chord_now(s, t);
        int p = JAM.p[i];
        while (p < 60) p += 12;
        while (p > 84) p -= 12;
        if (last || !(t & 3)) for (int o = 0; o < 5; o++) { if (c >> (p - o) % 12 & 1) { p -= o; break; } if (c >> (p + o) % 12 & 1) { p += o; break; } }
        const int32_t d = mini(last ? 6 : JAM.at[i + 1] - t, 6) * tick_frames(s, now);
        int busy = SW.on == 1 && !JAM.sung;                    /* he has words of his own just now */
        for (int j = 0; j < nsung && !busy; j++) busy = sung_on[j].t >= now - 2 && sung_on[j].t <= JAM.end;
        JAM.sung = (uint8_t)!busy;
        if (!busy) snd_sing(i, p, 48, d);
        snd_on(voice_now(), p, busy ? 46 : 26, d, -2, 0);
        F.mouth = 256; F.lead = white_of(s, p, lifted(s, now) ? LIFT : 0); F.lead2 = -1;
        if (F.ndots < 24) float_up(p, 2);
    }
    if (JAM.i == JAM.n && now >= JAM.end) jam_clear();
}
