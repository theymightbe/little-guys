/* SPDX-License-Identifier: GPL-3.0-only */
/* Little guy: the Battle of the Pets. You watch. Walk on, the two side by side, then rounds of eight bars (they take turns, two bars each)
 * and the judges; the first to win two has won. A part of guy_game.h, which includes it; guy_arena.h draws it. */
enum { P_WALK, P_TAPE, P_CALL, P_ROUND, P_JUDGE, P_END, P_PRIZE };
#define NPOP 10
static struct {
    uint8_t lvl, ph, round, champ, won, lost, shown, my[5], his[5], total[3][2], card[3][2][3];   /* card: round, 0 the rival 1 him, judge: 1 to 9 */
    int8_t prize[2];                                           /* what, which, or -1 */
    Guy rival;
    int16_t tune, hook[2];                                     /* the tune the other one is known for: RIVALT, or two of DITTIES, or -1 */
    int32_t at, meter, goal, cell, miss, missed, cheer;
    const char *say;
    uint8_t npop;
    int32_t pop, popped;
    struct { int32_t at; int16_t x; uint8_t side; } pops[NPOP];
} BT;
static void phase(int p, int32_t now) { BT.ph = (uint8_t)p; BT.at = now; BT.shown = 0; }
static void claps(int32_t now)
{
    BT.cheer = now;
    for (int i = 0; i < 7; i++) { const int vel = 16 + (int)rnd(22); const int32_t wait = (int32_t)rnd(700) * 32; snd_on(CLAP, 62, vel, 900, -1, wait); }
}
static int32_t counts(const uint8_t *s, int r) { return (r == 0 ? s[0] * 2 + s[3] : r == 1 ? s[1] * 2 + s[2] : s[4] * 2 + s[2]) / 3; }   /* rhythm and power, melody and harmony, heart and harmony */
static void enter(int32_t now)                                 /* off to the tournament */
{
    static const uint8_t RIVALS[3] = { 32, 46, 60 };           /* how good the others are, level by level */
    Guy *R = &BT.rival;
    uint8_t hats[20], gears[20];
    int nh = 0, ng = 0;
    new_guy(R); BT.lvl = G.lvl; BT.champ = BT.lvl == 2;
    set_who(R, rnd(1u << 30)); R->n = 4;
    for (int i = 0; i < GENES; i++) { const int v = (int)rnd(201) - 100; R->path[5 + i] = (uint8_t)(v ? v : 1); }
    for (int i = 0; i < N_PRIZES[BT.lvl]; i++) { const uint8_t *p = PRIZES[BT.lvl][i]; if (p[0] == 0) hats[nh++] = p[1]; else if (p[0] == 1) gears[ng++] = p[1]; }      /* he shows off what can be won here */
    { const int a = hats[rnd((uint32_t)nh)], b = gears[rnd((uint32_t)ng)], c = (int)rnd(3); wearing(R, 0, a, 0, c ? 0 : b); }
    insides(BT.my);
    for (int i = 0; i < 5; i++) BT.his[i] = (uint8_t)(RIVALS[BT.lvl] + rnd(26));
    const int wild = clampi(60 + G.care * 20 - (trouble() ? 25 : 0), 0, 100) < 40;      /* he doesn't trust you: anything can happen, mostly not good */
    for (int r = 0; r < 3; r++) {
        int32_t s[2], sum[2] = { 0, 0 };
        s[0] = counts(BT.his, r) + (int32_t)rnd(41) - 20;
        s[1] = counts(BT.my, r) + (int32_t)rnd(41) - 20;
        if (wild) s[1] -= (int32_t)rnd(31);
        for (int j = 0; j < 3; j++) for (int k = 0; k < 2; k++) { BT.card[r][k][j] = (uint8_t)clampi(idiv(s[k], 10) + (int32_t)rnd(3), 1, 9); sum[k] += BT.card[r][k][j]; }
        if (sum[0] == sum[1]) {                                /* never a draw: a point for him */
            int j = 0;
            while (j < 2 && BT.card[r][1][j] == 9) j++;
            if (BT.card[r][1][j] < 9) { BT.card[r][1][j]++; sum[1]++; } else { BT.card[r][0][j]--; sum[0]--; }
        }
        BT.total[r][0] = (uint8_t)sum[0]; BT.total[r][1] = (uint8_t)sum[1];
    }
    BT.round = BT.won = BT.lost = 0; BT.meter = BT.goal = BT.missed = 0; BT.cell = BT.miss = -1; BT.npop = 0; BT.pop = BT.popped = 0; BT.prize[0] = -1;
    BT.say = BT.champ ? PICK(CHAMPSAY) : PICK(RIVALSAY);
    BT.tune = BT.hook[0] = BT.hook[1] = -1;
    const int nt = N_RIVALT[BT.lvl], nd = N_DITTIES[sung.mode & 1], d0 = sung.mode & 1 ? N_DITTIES[0] : 0;
    if (nt) { int i = (int)rnd((uint32_t)nt); for (int l = 0; l < BT.lvl; l++) i += N_RIVALT[l]; BT.tune = (int16_t)i; }
    if (nd > 1 && rnd(2)) { const int a = (int)rnd((uint32_t)nd), b = (a + 1 + (int)rnd((uint32_t)nd - 1u)) % nd; BT.hook[0] = (int16_t)(d0 + a); BT.hook[1] = (int16_t)(d0 + b); BT.tune = -1; }
    int8_t a[GENES];
    genes_of(R, a); snd_genes(CMD_GUEST, BT.champ ? SHIMMER : LEAD, a); snd_vox(1, VOICE28|(BT.champ ? 1u : voice_no(R)));
    seq.done = 0; hush_text(); G.saying = ""; go(BATTLE, now); phase(P_WALK, now); claps(now);
}
static void d_add(int32_t t, int32_t n, int32_t d, int32_t v, int32_t l) { if (shelf_song.n < MAXEV) shelf_song.ev[shelf_song.n++] = ev_make((uint32_t)t, n, d, v, l); }
static int32_t d_low(int32_t p) { return 41 + (p - 41 + 120) % 12; }      /* that note, but down where the bass is */
/* one round as a song of its own, eight bars, the rival first -> shelf_song, which nobody looks at now */
static void duel(int r)
{
    static const uint8_t ROOT[8] = { 0, 0, 3, 3, 4, 4, 0, 0 };
    Song *s = &shelf_song;
    const int key = sung.key, mode = sung.mode, tn = r ? BT.tune : -1;
    const Band *K = &BAND[sung.style];
    G.loaded = -1; BT.miss = -1;
    s->n = 0; s->key = (uint8_t)key; s->mode = (uint8_t)mode; s->beat = (uint16_t)clampi(sung.beat, 420, 600); s->bars = 8; s->swing = K->sw; s->style = sung.style; s->inst = sung.inst;
    s->loop = s->form = s->solo = s->lift = s->theme = s->cup = 0; s->title[0] = 0; s->vox = 0; s->duel = (uint8_t)(r + 1); s->guy = G.guy;
    for (int i = 0; i < 32; i++) s->ages[i] = G.guy.n | 8;
    for (int b = 0; b < 8; b++) {
        const int32_t t = b * 16;
        const int own = tn >= 0 && !(b >> 1 & 1), ch = own ? RIVALT[tn].ch[((r - 1) * 2 + (b >> 2)) * 2 + (b & 1)] : 0, or = ch & 15, os = ch >> 4;
        const int32_t root = d_low(own ? 48 + key + or : deg_pitch(key, mode, ROOT[b])), fifth = root + 7 > 54 ? root - 5 : root + 7;
        if (r) {
            for (int i = 0; i < K->nb; i++) { const uint8_t *q = K->b[i]; d_add(t + q[0], q[1] == 2 ? root + 12 : q[1] ? fifth : root, q[2], BASS, q[3] - 6); }
            for (int i = 0; i < K->nk; i++) d_add(t + K->k[i], 36, 4, KICK, 44);
            for (int i = 0; i < K->ns; i++) d_add(t + K->s[i][0], K->s[i][1], 3, SNARE, 30);
            for (int i = 0; i < 16; i += 2) if (K->h[i] != '0') d_add(t + i, 60, 1, SHAKE, 20);
            if (own) for (int i = 0; i < SHAPE_N[os]; i++) d_add(t, 53 + (key + or + 48 - 53 + 120) % 12 + SHAPE[os][i], 15, PAD, 28);      /* his tune comes with its own chords */
            else for (int o = 0; o < 5; o += 2) d_add(t, deg_pitch(key, mode, ROOT[b] + o), 15, PAD, 30);
        } else {
            d_add(t, root, 6, BASS, 46); d_add(t + 8, fifth, 5, BASS, 40);
            if (!G.my_beat || !(b & 2)) for (int i = 4; i < 16; i += 8) d_add(t + i, 70, 2, SNARE, 18);
        }
    }
    for (int c = 0; c < 4; c++) {
        const int him = c & 1, late = c > 1, sum = BT.total[r][him], skill = sum * 3, v = him ? LEAD : MATE, vel = him ? 50 : 49;      /* skill: 9 to 81. A MATE with an odd loudness is the rival */
        const int32_t t0 = c * 32;
        if (r == 0) {                                          /* drums: his beat is the one you made. The second time they show off */
            static const uint16_t EXTRA[8] = { D_H, D_K, D_S, D_C, D_R, 64, 128, D_H }, SHOW_OFF[4] = { 64, 128, D_S, D_K | D_O };
            uint16_t g[32] = { 0 };
            const int mine = him && G.my_beat;
            const uint8_t *bar = BARS[rnd(N_BARS)];
            if (mine) {
                /* Both replies use the recorded beat, even during the show-off round. */
                s->swing = 0;
                for (int i=0; i<32; i++) for (int d=0; d<NDRUM; d++) if (G.groove[i] >> d & 1)
                    d_add(t0+i, DRUMS[d][1], DRUMS[d][3], DRUMS[d][0], DRUMS[d][2]+(i&7?0:5));
                continue;
            }
            for (int i = 0; i < 32; i++) { g[i] = bar[i & 15]; if ((int)rnd(100) < skill >> 1) g[i] = (uint16_t)(g[i] | EXTRA[rnd(8)]); }
            if (late) { for (int i = 16; i < 32; i++) if ((int)rnd(100) < skill) g[i] = SHOW_OFF[rnd(4)]; g[0] = (uint16_t)(g[0] | D_X); }
            for (int i = 0; i < 32; i++) for (int d = 0; d < 9; d++) if (g[i] >> d & 1) d_add(t0 + i, DRUMS[d][1], DRUMS[d][3], DRUMS[d][0], mini(60, DRUMS[d][2] + (i & 3 ? 4 : 10)));
            if (late && sum < 13) BT.miss = t0 + 12;
            continue;
        }
        struct { int32_t t, d, p; } o[40];                     /* a tune: his is the one he taught you, the other one plays his own */
        int n = 0;
        if (him) {
            C.key = key; C.mode = mode; C.S = SC[mode]; C.beat = 880;
            study(&G.tune, &C.hs); c_motif(&C.hs, &C.tmp);
            for (; n < C.tmp.n; n++) { o[n].t = C.tmp.x[n].t; o[n].d = C.tmp.x[n].d; o[n].p = C.tmp.x[n].p; }
        } else if (tn >= 0) {
            const uint16_t *q = RIVALNOTES + RIVALT[tn].at;
            const int part = (r - 1) * 2 + (c >> 1), md = RIVALT[tn].mode;
            int32_t top = 0;
            int all = 0, at = 0;
            for (int i = 0; i < 4; i++) { if (i < part) at += RIVALT[tn].n[i]; all += RIVALT[tn].n[i]; }
            for (int i = 0; i < all; i++) top = maxi(top, deg_pitch(key, md, q[i] >> 10));
            for (; n < RIVALT[tn].n[part]; n++) { const int e = q[at + n]; o[n].t = e & 31; o[n].d = e >> 5 & 31; o[n].p = deg_pitch(key, md, e >> 10) - (top > 88 ? 12 : 0); }
        } else if (BT.hook[0] >= 0) {
            const int h = BT.hook[r - 1];
            int32_t t = 0;
            for (int i = 0; i < DITTIES[h].n; i++) {
                const int kw = DITTIES[h].kw[i], d = kw >> 4 ? kw >> 4 : 4;
                if (t < 31) { o[n].t = t; o[n].d = mini(d, 31 - t); o[n++].p = deg_pitch(key, mode, kw & 15); }
                t += d;
            }
        } else {
            static const int8_t GO[6] = { -3, -2, -1, 1, 2, 4 };
            int32_t d = 7 + (int32_t)rnd(5), t = 0;
            const int most = 4 + skill / 14;
            for (int i = 0; i < most && t < 28; i++) { o[n].t = t; o[n].d = 3; o[n++].p = deg_pitch(key, mode, d); t += (int)rnd(100) < skill ? 2 : 4; d = clampi(d + GO[rnd(6)], 4, 15); }
            o[n - 1].p = deg_pitch(key, mode, 7); o[n - 1].d = 6;
        }
        if (r == 2) {                                          /* sung: not too quick, not too much */
            const int most = tn >= 0 ? 12 : 8;
            int k = 0;
            int32_t was = -99;
            for (int i = 0; i < n; i++) { const int32_t t = o[i].t; if (t - was >= 2 && k < most) { o[k] = o[i]; o[k].d = maxi(o[k].d, 3); k++; } was = t; }
            n = k;
        }
        if (late && (him || tn < 0)) {                         /* the second time higher, and with more in it if they can */
            const int L = n;
            for (int i = L >> 1; i < L; i++) if (o[i].p < 77) o[i].p += 12;
            if (r == 1) for (int i = 0; i + 1 < L; i++) if (o[i + 1].t - o[i].t >= 4 && (int)rnd(100) < skill) { o[n].t = o[i].t + 2; o[n].d = 2; o[n++].p = o[i + 1].p; }
        }
        if (late && sum < 13) { o[n >> 1].p--; BT.miss = t0 + o[n >> 1].t; }
        for (int i = 0; i < n; i++) {
            d_add(t0 + o[i].t, clampi(o[i].p, 48, 91), o[i].d, v, r == 2 ? (him ? 26 : 27) : vel);
            if (him && r == 1 && skill > 50) d_add(t0 + o[i].t, clampi(o[i].p - 12, 48, 91), o[i].d, LEAD, 24);
        }
    }
    song_sort(s);
}
static void fanfare(void);
static void battle_over(int32_t now)
{
    snd_stop(); seq.done = 0; clear_throat(); phase(P_END, now); claps(now);
    if (BT.won > BT.lost) fanfare(); else for (int i = 0; i < 4; i++) snd_on(MY_VOICE + 4, deg_pitch(G.key, 1, 7 - i), 40, i == 3 ? 30000 : 12000, -2, i * 14112);
}
static void hurry(int32_t now)                                 /* PLAY: get on with it */
{
    if (now - G.since < 500) return;
    if (BT.ph < P_END) {
        for (int r = BT.won + BT.lost; r < 3 && BT.won < 2 && BT.lost < 2; r++) if (BT.total[r][1] > BT.total[r][0]) BT.won++; else BT.lost++;
        battle_over(now);
    } else if (now - BT.at > 700) BT.at = now - 20000;
}
static void reward(void)                                       /* the next thing in this level's row. It is written into his song, which is how it is remembered */
{
    const int n = G.wins[BT.lvl];
    G.wins[BT.lvl] = (uint8_t)mini(n + 1, 255); BT.prize[0] = G.fresh[0] = -1;
    if (n < N_PRIZES[BT.lvl]) {
        const uint8_t *p = PRIZES[BT.lvl][n];
        BT.prize[0] = G.fresh[0] = (int8_t)p[0]; BT.prize[1] = G.fresh[1] = (int8_t)p[1];
        if (p[0] < 2) for (int i = 0; i < 2; i++) { Guy *g = i ? &sung.guy : &G.guy; wearing(g, head_of(g), p[0] ? hat_of(g) : p[1], sing_of(g), p[0] ? p[1] : gear_of(g)); }      /* and he puts it on */
    }
    sung.cup = (uint8_t)(BT.lvl + 1);
    for (int i = 0; i < 3; i++) sung.wins[i] = G.wins[i];
    shelf_save(&sung, G.slot);
}
static void battle_event(int v, int side)                      /* a note of the round, for the eyes */
{
    if (v != LEAD && v != MATE && (BT.round || v < SHAKE)) return;
    F.mouth = 256; F.look = side; BT.pop++;
    if (v == KICK || v == SNARE) F.bob = 256;
}
static void battle_step(int32_t now)
{
    const int32_t el = now - BT.at;
    const uint8_t *T = BT.total[BT.round];
    if (BT.pop != BT.popped) {
        BT.popped = BT.pop;
        if (BT.npop == NPOP) { for (int i = 1; i < NPOP; i++) BT.pops[i - 1] = BT.pops[i]; BT.npop--; }
        BT.pops[BT.npop].at = now; BT.pops[BT.npop].side = BT.cell & 1; BT.pops[BT.npop++].x = (int16_t)((int32_t)rnd(40) - 20);
    }
    switch (BT.ph) {
    case P_WALK: if (el > 4600) phase(P_TAPE, now); break;
    case P_TAPE:
        if (el > 5000) phase(P_CALL, now);
        else if (BT.shown < 5 && el > 400 + BT.shown * 260) { snd_on(BLIP, 67 + BT.shown * 2, 30, 1500, -2, 0); BT.shown++; }
        break;
    case P_CALL:
        if (!BT.shown) { BT.shown = 1; BT.goal = 0; for (int i = 0; i < 3; i++) snd_on(TOM, 50 - i * 4, 46, 3000, -2, i * 5600); }
        if (el > 2000) { seq.on = 0; duel(BT.round); BT.cell = 0; snd_play(&shelf_song, 0); phase(P_ROUND, now); }
        break;
    case P_ROUND:
        if (seq.on) {
            const int32_t tick = seq.tick, c = mini(tick >> 5, 3), by = (T[1] - T[0]) * 3;
            if (c != BT.cell) { BT.cell = c; BT.goal = clampi(c == 0 ? 0 : c == 1 ? -T[0] * 2 : c == 2 ? by : by - T[0], -60, 60); if (T[(c - 1) & 1] > 14) claps(now); }
            if (BT.miss >= 0 && tick >= BT.miss) { BT.miss = -1; BT.missed = now; F.flinch = 256; snd_on(SNARE, 62, 30, 1500, -2, 0); }
        }
        if (seq.done) { seq.done = 0; BT.goal = clampi((T[1] - T[0]) * 6, -60, 60); phase(P_JUDGE, now); }
        break;
    case P_JUDGE: {
        static const int16_t WHEN[6] = { 600, 900, 1200, 2300, 2600, 2900 };
        if (BT.shown < 6 && el > WHEN[BT.shown]) { snd_on(BELL, deg_pitch(G.key, G.mode, BT.card[BT.round][BT.shown < 3 ? 0 : 1][BT.shown % 3] + 5), 44, 9000, -2, 0); BT.shown++; }
        if (BT.shown == 6 && el > 3600) { BT.shown = 7; if (T[1] > T[0]) BT.won++; else BT.lost++; claps(now); }
        if (el > 5400) { if (BT.won == 2 || BT.lost == 2) battle_over(now); else { BT.round++; phase(P_CALL, now); } }
        break; }
    case P_END:
        if (BT.shown < 3 && el > 900 + BT.shown * 900) { BT.shown++; claps(now); }
        if (el > 5200) {
            if (BT.won > BT.lost) {
                reward(); phase(P_PRIZE, now);
                snd_on(BELL, deg_pitch(G.key, G.mode, 14), 46, 20000, -2, 0); snd_on(BELL, deg_pitch(G.key, G.mode, 18), 40, 20000, -2, 5600);
            } else say_goodbye(PICK(LOST), 0, now);
        }
        break;
    default: if (el > 5500) say_goodbye(PICK(WON), 0, now); break;
    }
}
