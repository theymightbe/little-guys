/* SPDX-License-Identifier: GPL-3.0-only */
/* Little guy: the garden. Every song ever sung makes it grow, quickly to about 100, then slowly to 500.
 * Painted once a visit into a 120 x 120 map of colour numbers (14 KB, pool) and shown at twice the size, so a picture only
 * copies it. A port of Part 1 of the browser prototype. The order of the gr() calls is part of the result: keep it. */
#ifndef GUY_GARDEN_H
#define GUY_GARDEN_H
#include "guy_script.h"                                        /* BEDS, DYE, MIXED: made by script.py */

enum { P_GRASS, P_FLOWER, P_BUSH, P_FERN, P_SHROOM, P_SUN, P_TREE, P_VINE, P_REED, P_FAR, P_CRYSTAL, P_GLOW, P_GREAT, P_ARCH, P_STAR, P_HILL };
static uint8_t GD[120 * 120] GUY_POOL;
static uint32_t gr_s = 1;                                      /* its own dice: the same garden every time */
static int32_t gr(int32_t n) { gr_s ^= gr_s << 13; gr_s ^= gr_s >> 17; gr_s ^= gr_s << 5; return (int32_t)(gr_s % (uint32_t)n); }

static void dot(int32_t x, int32_t y, int c) { if (x >= 0 && x < 120 && y >= 0 && y < 120) GD[y * 120 + x] = (uint8_t)c; }
static void ball(int32_t x, int32_t y, int32_t r, int c)
{
    for (int32_t j = -r; j <= r; j++) for (int32_t i = -r; i <= r; i++) if (i * i + j * j <= r * r + (r >> 1)) dot(x + i, y + j, c);
}
static void leaves(int32_t x, int32_t y, int32_t r)            /* lit from the upper left, with ragged edges */
{
    for (int32_t j = -r; j <= r; j++) for (int32_t i = -r; i <= r; i++) {
        const int32_t q = i * i + j * j, n = gr(6), t = i + j * 2 + n - 2;
        if (q > r * r + (r >> 1) || (q > (r - 1) * (r - 1) && n < 2)) continue;
        dot(x + i, y + j, t < -r ? 3 : t > r ? 1 : 2);
    }
}
static void bloom(int32_t x, int32_t y, int c, int large)
{
    dot(x + 1, y, c); dot(x - 1, y, c); dot(x, y + 1, c); dot(x, y - 1, c);
    if (large) { dot(x + 1, y + 1, c); dot(x - 1, y + 1, c); dot(x + 1, y - 1, c); dot(x - 1, y - 1, c); }
    if(large){dot(x,y-2,8);dot(x+2,y,c);dot(x-2,y,c);dot(x,y+2,c);}
    dot(x, y, c == 7 ? 4 : 7);
}
static void plant(int k, int32_t x, int32_t y, int32_t z)      /* z: how grown it is, 1..256 */
{
#define OF(n) (((n) * z + 128) >> 8)
    static const int8_t SIDE[3] = { 0, -4, 4 };
    switch (k) {
    case P_GRASS:
        for (int32_t i = 4 + gr(3); i--;) {
            const int32_t bx = x - 4 + gr(9), g = gr(6), h = 1 + OF(2 + g), l = gr(3) - 1, c = 1 + gr(3);
            for (int32_t j = 0; j < h; j++) dot(bx + (j > h >> 1 ? l : 0), y - j, (int)c);
        }
        break;
    case P_FLOWER: {
        const int n = 1 + (z > 150) + (z > 230), c = 6 + (int)gr(4);
        for (int f = 0; f < n; f++) {
            const int32_t bx = x + SIDE[f], g = gr(9), h = 2 + OF(5 + g), l = gr(3) - 1;
            for (int32_t j = 0; j < h; j++) dot(bx + (j > h >> 1 ? l : 0), y - j, 2);
            if(h>7){dot(bx-2,y-(h>>1)-1,3);dot(bx+2,y-(h>>2)-1,2);}
            dot(bx - 1, y - (h >> 1), 3); dot(bx + 1, y - (h >> 2), 1);
            if (z > 120) bloom(bx + l, y - h, c, z > 200); else dot(bx + l, y - h, 3);
        }
        break; }
    case P_BUSH: {
        const int32_t g = gr(2), r = 1 + OF(4 + g);
        const int c = 6 + (int)gr(5);
        leaves(x - r, y - (r >> 1), r - (r >> 2)); leaves(x + r, y - (r >> 1), r - (r >> 2)); leaves(x, y - r, r);
        if (z > 170) for (int i = 0; i < 7; i++) { const int32_t a = gr(2 * r + 3), b = gr(r * 2); dot(x - r - 1 + a, y - 1 - b, c); }
        break; }
    case P_FERN: {
        const int32_t L = 3 + OF(10);
        for (int f = -3; f <= 3; f++) if (f) {
            const int32_t w = f < 0 ? -f : f, run = L * (w + 1) / 4, H = L + 5 - w * 3, s = f < 0 ? -1 : 1;
            for (int32_t i = 0; i <= run; i++) {
                const int32_t yy = y - idiv(H * i * (2 * run - i), run * run) + (i * 2 > run ? (i * 2 - run) * w / 3 : 0);
                dot(x + s * i, yy, 2); if (i & 1) { dot(x + s * i, yy + 1, 1); dot(x + s * i, yy - 1, 3); }
            }
        }
        break; }
    case P_SHROOM: case P_GLOW: {
        const int glow = k == P_GLOW;
        const int32_t h = 1 + OF(glow ? 13 : 3), r = 1 + OF(glow ? 6 : 2);
        for (int32_t j = 0; j < h; j++) { dot(x, y - j, 8); if (glow) dot(x + 1, y - j, 5); }
        for (int32_t j = 0; j <= r; j++) for (int32_t i = -r; i <= r; i++) if (i * i + j * j <= r * r + 1) dot(x + i, y - h - j, !j?(glow?14:4):i<0&&j==r-1?8:glow?11:10);
        if (r > 1) { dot(x - 1, y - h - 1, 8); dot(x + 1, y - h - r + 1, 8); }
        if (r > 4) { dot(x - 3, y - h - 2, 8); dot(x + 3, y - h - 2, 8); dot(x, y - h - 4, 8); for (int32_t i = 1 - r; i < r; i++) dot(x + i, y - h, 14); }
        if (glow && z > 200) { for (int32_t j = 0; j < 5; j++) dot(x + 5, y - j, 8); ball(x + 5, y - 6, 2, 11); for (int32_t i = 3; i < 8; i++) dot(x + i, y - 4, 14); }
        break; }
    case P_SUN: case P_STAR: {
        const int gold = k == P_STAR, c = gold ? 15 : 7;
        const int32_t g = gr(14), h = 4 + OF(22 + g), r = 1 + OF(2);
        for (int32_t j = 0; j < h; j++) {
            dot(x, y - j, 2);
            if (j % 6 == 3 && j < h - 4) { const int32_t s = j % 12 == 3 ? 1 : -1; for (int32_t i = 1; i < 4; i++) dot(x + s * i, y - j - (i >> 1), i & 1 ? 3 : 2); }
        }
        if (z > 90) {
            static const int8_t AX[4] = { 0, 1, 0, -1 }, AY[4] = { 1, 0, -1, 0 };
            ball(x, y - h, r + 1, c);
            for (int i = 0; i < 4; i++) { dot(x + AX[i] * (r + 2), y - h + AY[i] * (r + 2), c); if (gold) dot(x + AX[i] * (r + 3), y - h + AY[i] * (r + 3), 8); }
            if(r>2)for(int dx=-3;dx<=3;dx+=6)for(int dy=-3;dy<=3;dy+=6)dot(x+dx,y-h+dy,c);
            ball(x, y - h, r - 1, gold ? 8 : 4);
        } else ball(x, y - h, 1, 3);
        break; }
    case P_TREE: {
        const int32_t g = gr(12), h = 5 + OF(30 + g), w = OF(2), r = 2 + OF(8);
        const int c = 6 + (int)gr(4);
        for (int32_t j = 0; j < h; j++) for (int32_t i = -w; i <= w; i++) dot(x + i + (j < 2 ? i : 0), y - j, i < 0 ? 5 : 4);
        if (z > 70) {
            for (int32_t i = 2; i < r; i++) { dot(x + i, y - h + r - 2 - i, 4); dot(x - i, y - h + r - i, 5); }
            leaves(x - r, y - h + (r >> 2), r - 2); leaves(x + r, y - h + (r >> 2), r - 2);
        }
        leaves(x, y - h - (r >> 2), r); leaves(x - (r >> 1), y - h - (r >> 1), r >> 1);
        if (z > 190) for (int i = 0; i < 16; i++) {
            const int32_t a = x - r - 4 + gr(2 * r + 9), b = y - h - r + gr(2 * r), at = b * 120 + a;
            if (at >= 0 && at < 120 * 120 && GD[at] > 0 && GD[at] < 4) { dot(a, b, c); dot(a + 1, b, c); }
        }
        break; }
    case P_VINE: {
        const int32_t g = gr(34), L = 4 + OF(26 + g);
        const int c = 6 + (int)gr(4);
        const int32_t ph = gr(64);
        for (int32_t j = 0; j < L; j++) {
            const int32_t a = x + (isin(j * 9 + ph * 4) * 2 >> 15);
            dot(a, j, 1);
            if (j % 3 == 1) { const int32_t s = j % 6 == 1 ? 1 : -1; dot(a + s, j, 2); dot(a + s * 2, j + 1, 3); dot(a + s, j + 1, 2); }
            if (z > 140 && j % 11 == 8) bloom(a + (j % 2 ? 2 : -2), j, c, z > 220);
        }
        break; }
    case P_REED:
        for (int i = 0; i < 5; i++) {
            const int32_t g = gr(9), h = 3 + OF(10 + g), bx = x - 4 + i * 2;
            for (int32_t j = 0; j < h; j++) dot(bx, y - j, j & 3 ? 2 : 1);
            if (z > 130 && i & 1) for (int32_t j = 0; j < 4; j++) dot(bx, y - h - j, 4);
        }
        break;
    case P_FAR: {
        const int32_t g = gr(16), h = 8 + OF(24 + g), r = 3 + OF(6);
        for (int32_t j = 0; j < h; j++) { dot(x, y - j, 12); dot(x + 1, y - j, 12); }
        for (int i = 0; i < 4; i++) { const int32_t a = gr(2 * r), b = gr(r), c = gr(3); ball(x - r + a, y - h + b - (r >> 1), r - c, 12); }
        break; }
    case P_HILL: {
        const int32_t h = OF(16), r = 44;
        for (int32_t i = -r; i <= r; i++) { const int32_t t = h - h * i * i / (r * r); for (int32_t j = 0; j < t; j++) dot(x + i, y - j, 13); }
        break; }
    case P_CRYSTAL: {
        static const uint8_t TALL[3] = { 15, 8, 10 };
        for (int c = 0; c < 3; c++) {
            const int32_t bx = x + SIDE[c], h = OF(TALL[c]), w = c ? 1 : 2;
            for (int32_t j = 0; j < h; j++) {
                const int32_t q = w < h - 1 - j ? w : h - 1 - j;
                for (int32_t i = -q; i <= q; i++) dot(bx + i + (c == 1 ? -(j >> 2) : c == 2 ? j >> 2 : 0), y - j, i < 0 ? 8 : i ? 9 : 14);
            }
        }
        break; }
    case P_GREAT: {                                            /* one enormous old tree, far behind everything */
        static const uint8_t DOME[9] = { 0, 6, 11, 14, 15, 14, 11, 6, 0 };
        const int32_t h = 12 + OF(62), w = 1 + OF(5);
        for (int32_t j = 0; j < h; j++) {
            const int32_t q = w + (j < 8 ? (8 - j) >> 1 : 0) - j * w / (h * 2);
            for (int32_t i = -q; i <= q; i++) dot(x + i, y - j, i < -(q >> 1) ? 13 : 12);
        }
        for (int i = 0; i < 9; i++) { const int32_t a = gr(5), b = gr(4); ball(x - OF(34) + OF(68) * i / 8, y - h + OF(8) + a - OF(DOME[i]), 3 + OF(9 + b), i & 1 ? 12 : 13); }
        if (z > 160) for (int i = 0; i < 14; i++) { const int32_t a = gr(60), b = gr(22); dot(x - 34 + a, y - h - 8 + b, 11); }
        break; }
    case P_ARCH: {                                             /* it grows up from both sides and meets above him */
        const int32_t top = OF(64);
        for (int32_t a = 0; a <= top; a++) for (int32_t s = -1; s <= 1; s += 2) {
            const int32_t px = x + s * (isin(64 - a) * 46 >> 15), py = y - (isin(a) * 62 >> 15);
            ball(px, py, 1, a & 1 ? 1 : 2);
            if (a % 3 == 0) { const int32_t u = gr(5), v = gr(5); dot(px + u - 2, py + v - 2, 3); }
            if (a % 8 == 4) bloom(px, py, 6 + (int)(a >> 3) % 4, 1);
        }
        break; }
    default: break;
    }
#undef OF
}
/* bed i after n songs: 0 = not planted yet, 256 = fully grown */
static int32_t grown(int i, int32_t n)
{
    if (n < BEDS[i][3]) return 0;
    const int32_t age = n - BEDS[i][3] + 1;
    return age >= BEDS[i][4] ? 256 : age * 256 / BEDS[i][4];
}
static void paint_garden(int32_t n)
{
    const int32_t moss = (n < 100 ? n : 100) * 3;
    for (int i = 0; i < 120 * 120; i++) GD[i] = 0;
    for (int i = 0; i < N_BEDS; i++) {
        const int32_t z = grown(i, n);
        gr_s = 0x9E37u + (uint32_t)i * 7919u; gr(2); gr(2);
        if (z) plant(BEDS[i][0], BEDS[i][1], BEDS[i][2], z);
    }
    gr_s = 4242;
    for (int32_t i = 0; i < moss; i++) {
        const int32_t x = gr(120), y = 99 + gr(10);
        if (!GD[y * 120 + x]) { int c = 3; if (gr(7)) c = 1 + (int)gr(2); dot(x, y, c); }
    }
}
#endif
