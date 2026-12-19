/* SPDX-License-Identifier: GPL-3.0-only */
/* Little guy: putting him together. The parts (guy_parts.h) are sized, coloured and laid over each other into a small picture, a Cel,
 * which the screen then shows three times as big. A port of the same part of the browser prototype; port/golden.json and the traces say what
 * it must give. Also the egg (guy_art.h). */
#ifndef GUY_BODY_H
#define GUY_BODY_H

#define CW 88                                                  /* feet at the bottom, his middle at CW / 2 */
#define CH 72
#define BITMAX 2500
#define RGB16(r, g, b) ((uint16_t)(((r) & 248) << 8 | ((g) & 252) << 3 | (b) >> 3))
typedef struct { int32_t id, age, pose, on, w, h, face, l, r, n; uint16_t pal[256]; uint8_t px[CW * CH]; } Cel;   /* id: who, or -2 - form; on: what he wears; face: the row his head begins; l, r: the columns he fills */
static Cel cel, cel2;                                          /* him, and his guest: 7 KB each */
static uint32_t ART_AT[1], PIX_AT[NPIC];
static struct { int32_t id, w, h, line; uint8_t c[48], px[BITMAX]; } bit;                       /* one part, unpacked */
static uint8_t ids[16], ids2[16], bows[256];                   /* the part's colours as numbers in the cel, the same in his pattern's second colour, his rainbow */
static int32_t Q[3], mean[3];                                  /* a colour; what his skin comes to */

static void art_init(void)
{
    uint32_t p = 0;
    for (int i = 0; i < 1; i++) { int n = ART[p] * ART[p + 1]; ART_AT[i] = p; p += 32; while (n > 0) n -= (ART[p++] >> 4) + 1; }
    p = 0;
    for (int i = 0; i < NPIC; i++) { int n = (PIX[p] & 127) * PIX[p + 1]; PIX_AT[i] = p; p += 32; while (n > 0) n -= (PIX[p++] >> 4) + 1; }
    cel.id = cel2.id = bit.id = -1;
}
static void open_part(int i)
{
    if (bit.id == i) return;
    const uint8_t *p = PIX + PIX_AT[i];
    bit.id = i; bit.w = p[0] & 127; bit.line = p[0] >> 7; bit.h = p[1];
    for (int k = 0; k < 15; k++) {
        const int v = p[2 + k * 2] | p[3 + k * 2] << 8, r = v >> 11, g = v >> 5 & 63, b = v & 31;
        bit.c[k * 3 + 3] = (uint8_t)(r << 3 | r >> 2); bit.c[k * 3 + 4] = (uint8_t)(g << 2 | g >> 4); bit.c[k * 3 + 5] = (uint8_t)(b << 3 | b >> 2);
    }
    p += 32;
    for (int32_t k = 0, n = bit.w * bit.h; k < n;) { const int b = *p++; for (int j = (b >> 4) + 1; j-- && k < n;) bit.px[k++] = (uint8_t)(b & 15); }
}

static int32_t lum(int32_t r, int32_t g, int32_t b) { return (r * 77 + g * 151 + b * 28) >> 8; }
static int32_t snap(int32_t v) { static const uint8_t STEP[8] = { 0, 36, 73, 109, 146, 182, 219, 255 }; return STEP[(clampi(v, 0, 255) * 7 + 127) / 255]; }   /* 3 bits a channel, as ever */
static uint8_t ink(Cel *C, int32_t r, int32_t g, int32_t b)
{
    const uint16_t v = RGB16(snap(r), snap(g), snap(b));
    for (int i = 1; i <= C->n; i++) if (C->pal[i] == v) return (uint8_t)i;
    if (C->n == 255) return 1;
    C->pal[++C->n] = v;
    return (uint8_t)C->n;
}
static void hue(int32_t r, int32_t g, int32_t b, int32_t turn, int32_t rich, int32_t bright, int32_t t0, int32_t t1, int32_t t2)   /* -> Q: the same colour, turned round the wheel (256 = all the way) */
{
    const int32_t l = lum(r, g, b);
    if (l < 8) { Q[0] = r; Q[1] = g; Q[2] = b; return; }
    const int32_t i = (153 * r - 70 * g - 83 * b) >> 8, j = (54 * r - 134 * g + 80 * b) >> 8, c = isin(turn + 64), s = isin(turn),
        u = (((i * c - j * s) >> 15) * rich) >> 8, v = (((i * s + j * c) >> 15) * rich) >> 8, L = (l * bright) >> 8;
    Q[0] = (clampi(L + ((245 * u + 159 * v) >> 8), 0, 255) * t0) >> 8;
    Q[1] = (clampi(L - ((70 * u + 166 * v) >> 8), 0, 255) * t1) >> 8;
    Q[2] = (clampi(L + ((436 * v - 283 * u) >> 8), 0, 255) * t2) >> 8;
}
static void skin_hue(const Looks *m, int32_t r, int32_t g, int32_t b, int turned) { hue(r, g, b, m->turn + (turned ? 100 : 0), m->rich, m->bright, m->t0, m->t1, m->t2); }

/* how a part is coloured: as drawn, his skin, his skin but for whites and blacks, matched to his skin, a grey one in his skin's colour,
 * dyed hair, a hat never in its own colour */
enum { PLAIN, SKIN, OWN, LIKE, GREY, DYED, COSTUME };
static void paint(Cel *C, const Looks *m, int how, int turned) /* the colours of the part in `bit`, as numbers in C */
{
    for (int k = 1; k < 16; k++) {
        const int32_t r = bit.c[k * 3], g = bit.c[k * 3 + 1], b = bit.c[k * 3 + 2], l = lum(r, g, b), hi = maxi(r, maxi(g, b)), lo = mini(r, mini(g, b));
        const int bland = hi < 60 || (lo > 175 && hi - lo < 50);
        Q[0] = r; Q[1] = g; Q[2] = b;
        if (!hi) { ids[k] = ink(C, 0, 0, 0); continue; }
        if (how == SKIN || (how == OWN && !bland)) skin_hue(m, r, g, b, turned);
        else if (how == DYED) hue(r, g, b, m->dye, 256, 256, 256, 256, 256);
        else if (how == COSTUME) hue(r, g, b, 57 + m->who % 142, 256, 256, 256, 256, 256);
        else if (how == GREY) for (int i = 0; i < 3; i++) Q[i] = mean[i] * r / 150;
        else if (how == LIKE && !bland && l >= 45) {
            const int32_t ml = lum(mean[0], mean[1], mean[2]), a = 90 + 166 * l / maxi(60, ml), z = clampi(33280 / (ml ? ml : 1), 154, 320);
            for (int i = 0; i < 3; i++) Q[i] = (((mean[i] * a) >> 8) * z) >> 8;
        }
        ids[k] = ink(C, Q[0], Q[1], Q[2]);
    }
}
/* where the second colour of a pattern goes: spots, stripes, bars, checkers, zigzag, half, tiger, dipped */
static int marked(int p, int32_t x, int32_t y, int32_t w, int32_t h)
{
    switch (p) {
    case 1: { const int32_t a = ((x + (y >> 3 & 1) * 5) % 10) * 2 - 9, b = (y & 7) * 2 - 7; return a * a + b * b < 26; }
    case 2: return (y & 7) < 3;
    case 3: return (x & 7) < 3;
    case 4: return (x / 5 + y / 5) & 1;
    case 5: return (y + absi(x % 10 - 5)) % 9 < 3;
    case 6: return x * 2 > w;
    case 7: return (y + (x & 1)) % 7 < 2 && absi(x * 2 - w) * 5 > w * 2;
    default: return y * 100 > h * 62 + absi(x % 6 - 3) * 100;
    }
}
static int32_t sized(int32_t n, int32_t z) { return maxi(2, (n * z + 128) >> 8); }
static int32_t mid16(int32_t c, int32_t n) { return (c - n * 8 + 8) >> 4; }   /* the first pixel of something n long, centred on c sixteenths */
/* the part in `bit` at w x h, its left top corner at x0, y0. A drawn edge is mended. from: the first row to draw. mir: the other way
 * round. coat: his pattern */
static void put(Cel *C, const Looks *m, int32_t x0, int32_t y0, int32_t w, int32_t h, int32_t from, int mir, int coat)
{
    static uint8_t col[256];                                   /* which column of the part each one shows */
    const int32_t bw = bit.w, bh = bit.h;
    const uint8_t black = bit.line ? ink(C, 0, 0, 0) : 0;
    if (w > 256) w = 256;
    for (int32_t x = 0; x < w; x++) col[x] = (uint8_t)(((mir ? w - 1 - x : x) * 2 + 1) * bw / (w * 2));
#define ROW(y) (bit.px + ((y) * 2 + 1) * bh / (h * 2) * bw)
    for (int32_t y = maxi(from, -y0); y < h && y0 + y < CH; y++) {
        const uint8_t *r = ROW(y), *ra = y ? ROW(y - 1) : r, *rb = y < h - 1 ? ROW(y + 1) : r;
        uint8_t *d = C->px + (y0 + y) * CW + x0;
        for (int32_t x = maxi(0, -x0); x < w && x0 + x < CW; x++) {
            const int c = r[col[x]];
            if (!c) continue;
            uint8_t v = ids[c];
            if (black && (!x || !y || x == w - 1 || y == h - 1 || !r[col[x - 1]] || !r[col[x + 1]] || !ra[col[x]] || !rb[col[x]])) v = black;
            else if (coat == RAINBOW) {
                const int32_t a = ((y * 9 + x * 2) * 182 >> 12) & 15, i = c << 4 | a;
                if (!bows[i]) {
                    const int32_t l = lum(bit.c[c * 3], bit.c[c * 3 + 1], bit.c[c * 3 + 2]);
                    hue((l >> 1) + (l < 20 ? 0 : 120), (l * 141) >> 8, (l * 90) >> 8, a << 4, 333, 256, 256, 256, 256); bows[i] = ink(C, Q[0], Q[1], Q[2]);
                }
                v = bows[i];
            } else if (coat && coat < RAINBOW && marked(coat, x + m->slip, y, w + m->slip * 2, h)) v = ids2[c];
            d[x] = v;
        }
    }
#undef ROW
}

/* what he is doing: eyes 0 open, 1 half, 2 shut, 3 left, 4 right, 5 wide | mouth 0 shut, 1 ajar, 2 open, 3 chewing | hop: his hat and
 * ears are up a pixel | step: the other foot */
static int posed(int eyes, int mouth, int hop, int step) { return eyes | mouth << 3 | hop << 5 | step << 6; }

static void edges(Cel *C)
{
    C->l = C->w; C->r = 0;
    for (int32_t y = 0; y < C->h; y++) for (int32_t x = 0; x < C->w; x++) if (C->px[y * C->w + x]) { if (x < C->l) C->l = x; if (x > C->r) C->r = x; }
}

static struct { Cel *C; const Looks *m; Which W; const int16_t *H; int coat; int32_t w, h, hx, hy, z, lo, hi; } D;   /* the one being dressed */
static int32_t size_of(int32_t n) { return (n * D.z) >> 8; }
static int32_t wide_at(int32_t r)                              /* how wide his head (in `bit`) is at this row -> D.lo, D.hi too */
{
    const uint8_t *p = bit.px + (clampi(r, 0, D.h - 1) * 2 + 1) * bit.h / (D.h * 2) * bit.w;
    int32_t a = 0, b = bit.w - 1;
    while (a < b && !p[a]) a++;
    while (b > a && !p[b]) b--;
    D.lo = a * D.w / bit.w; D.hi = ((b + 1) * D.w - 1) / bit.w;
    return maxi(8, D.hi - D.lo + 1);
}
static void skin(int first)                                    /* the colours of the head in `bit`: ids, the pattern's ids2, and once the colour it all comes to */
{
    Cel *C = D.C;
    const Looks *m = D.m;
    const int turned = D.H[9];
    int32_t sr = 0, sg = 0, sb = 0, sn = 0;
    uint16_t many[16] = { 0 };
    paint(C, m, SKIN, turned);
    for (int i = 0; i < 256; i++) bows[i] = 0;
    if (first) for (int32_t i = 0, n = bit.w * bit.h; i < n; i++) many[bit.px[i]]++;
    for (int k = 1; k < 16; k++) {
        const int32_t r = bit.c[k * 3], g = bit.c[k * 3 + 1], b = bit.c[k * 3 + 2], l = lum(r, g, b);
        skin_hue(m, r, g, b, turned);
        if (D.coat == GOLDEN_SKIN) { Q[0] = l < 20 ? 0 : ((l * 294) >> 8) + 30; Q[1] = l < 20 ? 0 : ((l * 235) >> 8) + 6; Q[2] = l >> 2; ids[k] = ink(C, Q[0], Q[1], Q[2]); }
        const int32_t R = clampi(Q[0], 0, 255), G8 = clampi(Q[1], 0, 255), B = clampi(Q[2], 0, 255);
        if (lum(R, G8, B) > 50) { sr += R * many[k]; sg += G8 * many[k]; sb += B * many[k]; sn += many[k]; }
        if (D.coat && D.coat < RAINBOW) {
            if (m->second) ids2[k] = ink(C, (R * 141) >> 8, (G8 * 141) >> 8, (B * 141) >> 8);
            else { hue(R, G8, B, 107, 333, 230, 256, 256, 256); ids2[k] = ink(C, Q[0], Q[1], Q[2]); }
        }
    }
    if (first) { mean[0] = idiv(sr, sn); mean[1] = idiv(sg, sn); mean[2] = idiv(sb, sn); }
}
static void body(int b, int32_t from) { open_part(b); skin(0); put(D.C, D.m, D.hx, D.hy, D.w, D.h, from, 0, D.coat); }
static int own_of(int who) { return who == D.W.H ? OWN : D.m->match ? LIKE : PLAIN; }
static void stick(int i, int how, int32_t sw, int32_t sh, int32_t c, int32_t y, int mir)        /* centred on c, y */
{
    open_part(i); paint(D.C, D.m, how, D.H[9]);
    const int32_t a = sized(bit.w, sw), b = sized(bit.h, sh);
    put(D.C, D.m, mid16(c, a), mid16(y, b), a, b, 0, mir, 0);
}
static void hair_on(int32_t cx, int32_t crown, int hop)
{
    const Looks *m = D.m;
    const int16_t *T = HAIRS[D.W.T];
    open_part(T[0]);
    const int32_t sit = T[1], k = sit ? clampi(crown * 256 / 18, 205, 384) : clampi(crown * 256 / 19, 205, 371), room = 67 - D.h,
        sh = mini((clampi(k, 230, 307) * m->th) >> 8, sit ? (room + sit) * 256 / bit.h : room * 610 / bit.h);
    paint(D.C, m, T[2] ? COSTUME : m->dye ? DYED : PLAIN, 0);
    const int32_t a = sized(bit.w, (k * m->tw) >> 8), b = sized(bit.h, sh);
    put(D.C, m, mid16(cx, a), D.hy + (sit ? sit - b : -((b * 108) >> 8)) - hop, a, b, 0, 0, 0);
}
/* what he wears. k: how big, 256 = as drawn. x, y: its middle (across) and its top or its middle, in sixteenths */
static void worn(int i, int32_t k, int32_t x, int32_t y, int middle)
{
    open_part(i); paint(D.C, D.m, PLAIN, 0);
    const int32_t a = sized(bit.w, k), b = sized(bit.h, k), y0 = middle ? mid16(y, b) : (y + 8) >> 4;
    put(D.C, D.m, mid16(x, a), y0 + b > CH ? CH - b : y0, a, b, 0, 0, 0);
}
static void dress(Cel *C, const Guy *g, int pose)
{
    static const int16_t GROWN[6] = { 0, 170, 206, 234, 256, 256 }, SMALL[6] = { 0, 206, 226, 244, 256, 256 };   /* how big his head is at each age, and what is on it */
    static const uint8_t LOOK[6] = { 0, 2, 4, 6, 6, 8 };
    const uint32_t w0 = who_of(g);
    const int age = g->n, on = extra(g, 3) << 8 | extra(g, 4);
    if (C->id == (int32_t)w0 && C->age == age && C->pose == pose && C->on == on) return;
    C->id = (int32_t)w0; C->age = age; C->pose = pose; C->on = on; C->w = CW; C->h = CH; C->n = 0;
    for (int i = 0; i < CW * CH; i++) C->px[i] = 0;
    const Looks *m = looks_of(w0);
    const Which W = parts_of(g);
    const int16_t *H = HEADS[W.H];
    const int hat = hat_of(g), gear = gear_of(g), what = gear ? GEARS[gear - 1][0] : 0, kind = gear ? GEARS[gear - 1][1] : -1, fits = gear ? GEARS[gear - 1][2] : 1;
    const int es = pose & 7, ms = pose >> 3 & 3, hop = pose >> 5 & 1;
    D.C = C; D.m = m; D.W = W; D.H = H; D.coat = pattern_of(g); D.z = SMALL[age];
    open_part(H[0]);
    const int32_t kx = (mini(clampi(m->hw, 184, 358), 12800 / bit.w) * GROWN[age]) >> 8, ky = (mini(clampi(m->hh, 184, 358), 12800 / bit.h) * GROWN[age]) >> 8,
        w = D.w = sized(bit.w, kx), h = D.h = sized(bit.h, ky), hx = D.hx = (CW - w) >> 1, hy = D.hy = CH - h;
    C->face = hy;
#define UX(v) (((v) * kx) >> 8)
#define UY(v) (((v) * ky) >> 8)
    const int32_t cx = CW * 8 + UX(H[2]), top = hy * 16, eye = UY(H[3]) + m->up, nose = UY(H[5]) + m->up, mouth = UY(H[6]) + m->down, ear = UY(H[7]), feet = (UY(H[8]) + 8) >> 4;
    const int32_t crown = wide_at((h * 41) >> 8), jaw = wide_at(mouth >> 4), brow = wide_at(eye >> 4), neck = wide_at((mouth >> 4) + 5), some = (D.z * clampi(jaw * 256 / 26, 205, 320)) >> 8;
    wide_at(ear >> 4);
    const int32_t el = hx + D.lo, er = hx + D.hi;
    skin(1);
    if (age > 2) {                                             /* ears go behind his head */
        const int32_t sw = size_of(clampi(m->ew, 166, 410)), sh = size_of(clampi(m->eh, 166, 410));
        for (int i = 0; i < 2; i++) {
            open_part(EARSETS[W.R][i]); paint(C, m, LIKE, 0);
            const int32_t a = sized(bit.w, sw), b = sized(bit.h, sh);
            put(C, m, i ? er - 2 : el + 3 - a, mid16(top + ear, b) - hop, a, b, 0, 0, 0);
        }
    }
    body(H[0], 0);
    if (pose >> 6 & 1) { for (int32_t y = maxi(0, hy + feet); y < CH; y++) for (int32_t x = 0; x < w; x++) C->px[y * CW + hx + x] = 0; body(H[1], mini(feet, h)); }
    if (age > 3 && CHINS[W.C][0] >= 0) {
        const int16_t *K = CHINS[W.C];
        const int32_t k = clampi(jaw * 256 / 27, 192, 346);
        open_part(K[0]); paint(C, m, GREY, 0);
        const int32_t a = sized(bit.w, (k * m->cw) >> 8), b = sized(bit.h, (clampi(k, 218, 294) * m->ch) >> 8);
        put(C, m, mid16(cx, a), hy + mini((mouth + K[1]) >> 4, feet + 1 - b), a, b, 0, 0, 0);
        if (feet + 1 < h) body(H[0], feet + 1);                /* his feet stay in front of it */
    }
    const int cap = HAIRS[W.T][1];
    if (age > 3 && !cap && !hat) hair_on(cx, crown, hop);              /* a wig goes under his face, so it never covers his eyes; a hat goes on last */
    if (age > 1) {
        const int16_t *M = MOUTHS[W.M], *N = NOSES[W.N];
        stick(M[ms] >= 0 ? M[ms] : M[0], own_of(M[4]), size_of(clampi(m->mw * jaw / 26, 154, 384)), size_of(m->mh), cx, top + mouth, 0);
        open_part(N[0]); paint(C, m, N[1] == W.H ? SKIN : own_of(N[1]), H[9]);
        const int32_t a = sized(bit.w, size_of(clampi(m->nw, 166, 435))), b = sized(bit.h, size_of(clampi(m->nh, 166, 384))), ny = (top + nose + 8) >> 4;
        put(C, m, mid16(cx, a), ny, a, b, 0, 0, 0);
        if (kind == 2) worn(what, some, cx, (ny + b) * 16 + 12, 1);
    } else if (kind == 2) worn(what, some, cx, top + nose + 80, 1);
    if (kind == 4) worn(what, clampi(maxi(neck + 2, 20) * 4096 / fits, 150, 420), cx, top + mouth + 56, 0);      /* over his mouth, if that is where it hangs */
    else if (kind == 5) worn(what, some, cx, top + mouth + 64, 0);
    else if (kind == 6) worn(what, some, cx - jaw * 4, top + mouth + 120, 1);
    else if (kind == 3) worn(what, some, er * 16 + 28, top + ear + 56, 1);
    const int16_t *E = EYESETS[W.E];
    const int32_t fit = clampi(brow * 256 / 25, 218, 307), zs[2] = { size_of(maxi(256, (m->eye0 * fit) >> 8)), size_of(maxi(256, (m->eye1 * fit) >> 8)) };
    const int there = E[LOOK[es]] >= 0, a0 = there ? LOOK[es] : 0, slide = there ? 0 : es == 3 ? -16 : es == 4 ? 16 : 0, mir = es == 4 && there;
    open_part(E[0]);
    const int32_t r0 = sized(bit.w, zs[0]), tall = sized(bit.h, (zs[0] * m->tall) >> 8);
    open_part(E[1]);
    const int32_t r1 = sized(bit.w, zs[1]), gap = maxi(UX(H[4]) + m->apart, (r0 + r1) * 4 + 5);
    if (kind == 8) worn(what, clampi(maxi(gap * 2, (r0 + r1) * 9) * 256 / fits, 150, 480), cx, top + eye, 1);      /* clear glass goes behind his eyes */
    else if (kind == 1) {                                      /* one glass: its middle is 127 sixteenths in from its corner */
        const int32_t k = clampi(r1 * 5120 / fits, 150, 420);
        open_part(what);
        worn(what, k, cx + gap - ((127 * k) >> 8) + ((bit.w * k) >> 5), top + eye - ((127 * k) >> 8), 0);
    }
    for (int i = 0; i < 2; i++) stick(E[a0 + (i ^ mir)], own_of(E[11]), zs[i], (zs[i] * m->tall) >> 8, cx + (i ? gap : -gap) + slide, top + eye, mir);
    if (age > 2 && !(E[10] && !a0)) {
        const int32_t k = maxi(256, (m->eye0 * 218) >> 8);
        for (int i = 0; i < 2; i++) {
            const int b = BROWS[W.B][i];
            open_part(b);
            stick(b, PLAIN, size_of((m->bw * k) >> 8), size_of(m->bh), cx + (i ? gap + 10 : -gap - 10), top + eye - maxi(118, tall * 8 + 35) - sized(bit.h, size_of(m->bh)) * 8 - (es == 5 ? 48 : 0), 0);
        }
    }
    if (kind == 0) worn(what, clampi(gap * 512 / fits, 150, 440), cx, top + eye, 1);      /* dark glasses, over his eyes */
    if (hat) {                                                 /* sized so it fits the top of his head; instead of his hair, and from baby on */
        const int16_t *A = LIDS[hat - 1];
        const int32_t k = clampi(crown * 4096 / A[1], 130, 430), sit = (A[2] * k) >> 12;
        open_part(A[0]); paint(C, m, PLAIN, 0);
        const int32_t a = sized(bit.w, k), b = mini(sized(bit.h, k), hy + sit);
        put(C, m, mid16(cx + ((A[3] * k) >> 8), a), hy + sit - b - hop, a, b, 0, 0, 0);
    } else if (age > 3 && cap) hair_on(cx, crown, hop);
#undef UX
#undef UY
    edges(C);
}

/* a whole picture as it was drawn: the egg's shell */
static void art_load(Cel *C, int id)
{
    if (C->id == -2 - id) return;
    const uint8_t *p = ART + ART_AT[id];
    C->id = -2 - id; C->w = p[0]; C->h = p[1]; C->face = 0; C->n = 15;
    for (int i = 0; i < 15; i++) C->pal[i + 1] = (uint16_t)(p[2 + i * 2] | p[3 + i * 2] << 8);
    p += 32;
    for (int32_t i = 0, n = C->w * C->h; i < n;) { const int b = *p++; for (int k = (b >> 4) + 1; k-- && i < n;) C->px[i++] = (uint8_t)(b & 15); }
    edges(C);
}
/* the egg: a plain shell in a colour of its own, and one sign in the middle */
#include "guy_shell28.h"
static void lay_egg(Cel *C, const Guy *g)
{
    const uint32_t w0 = who_of(g);
    if (C->id == (int32_t)w0 && !C->age) return;
    art_load(C, 0);
    C->id = (int32_t)w0; C->age = 0; C->pose = 0;
    dseed((w0 & 0x3FFFu) | 1u << 28);
    const int16_t *S = SIGNS[dn(134)];
    const int32_t turn = dn(256), deep = 31 + dn(77), sh = S[0], sw = S[1], gx = (C->w - sw + 1) >> 1, gy = ((C->h * 138) >> 8) - (sh >> 1);
    int32_t shell[3];
    uint16_t dark[16];
    uint8_t T[4];
    static const int16_t TONE[4] = { 271, 248, 205, 164 };
    for (int k = 0; k < 3; k++) shell[k] = (250 * tinge(deep, turn + (k == 0 ? 0 : k == 1 ? 85 : 171) + 64)) >> 8;
    for (int i = 0; i < 16; i++) dark[i] = C->pal[i];
    C->n = 0;
    const uint8_t ol = ink(C, 0, 0, 0);
    for (int i = 0; i < 4; i++) T[i] = ink(C, (shell[0] * TONE[i]) >> 8, (shell[1] * TONE[i]) >> 8, (shell[2] * TONE[i]) >> 8);
    const uint8_t sg = ink(C, (shell[0] * 72) >> 8, (shell[1] * 56) >> 8, (shell[2] * 87) >> 8);
    for (int32_t y = 0; y < C->h; y++) for (int32_t x = 0; x < C->w; x++) {
        uint8_t *d = &C->px[y * C->w + x];
        if (!*d) continue;
        if (!dark[*d]) { *d = ol; continue; }
        const int32_t t = (2 * x - C->w) * 141 / C->w + (200 * y - 112 * C->h) * 192 / (100 * C->h);
        const int odd = (x + y) & 1, on = y >= gy && y < gy + sh && x >= gx && x < gx + sw && (S[2 + y - gy] >> (sw - 1 - x + gx) & 1);
        const int mark=shell28((int)w0,x,y,gx,gy,sw,sh);
        *d = on ? sg : mark ? T[mark] : t < -141 ? T[0] : t < 77 ? T[1] : t < 123 ? T[odd ? 1 : 2] : t < 184 ? T[2] : T[odd ? 2 : 3];
    }
}
static void wear(const Guy *g, Cel *C, int pose)
{
    if (!made(g)) art_load(C, 0);
    else if (!g->n) lay_egg(C, g);
    else dress(C, g, pose);
}
#endif
