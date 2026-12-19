/* SPDX-License-Identifier: GPL-3.0-only */
/* Little guy: what the tournament looks like. A part of guy_game.h, which includes it; guy_battle.h decides what happens. */
static void battle_lights(int32_t now, int32_t el)             /* his half of the keys, or the other one's */
{
    const uint32_t side = BT.cell & 1 ? 0x1fffu : 0x7ffc000u, odd = BT.ph == P_ROUND ? now / 60 & 1 : now / 120 & 1, flash = odd ? 0x5555555u : 0x2aaaaaau;
    const int x = (int)(el / 70 % 27);
    led_pads = led_pad_dim = 0;
    led_on = BT.ph == P_ROUND ? (F.mouth > 110 ? side & flash : 0) : BT.ph >= P_END && BT.won == 2 ? flash : 1u << x | 1u << (26 - x);
    led_dim = (BT.ph == P_ROUND ? side : 0x7ffffffu) & ~led_on;
}
static int prize_pic(int sort, int i)
{
    static const uint8_t KIND[4] = { 16, 18, 11, 4 };
    return sort == 0 ? LIDS[i - 1][0] : sort == 1 ? GEARS[i - 1][0] : sort == 2 ? PIC_BITS[KIND[(i - 5) & 3]] : sort == 3 ? PIC_BITS[11 + i] : sort == 4 ? PIC_BITS[19 + i] : HEADS[BASE_HEADS - 1 + i][0];
}
static void draw_offer(int32_t now, int32_t el)                /* three cups. The ones he hasn't earned yet are dark */
{
    const int open = levels();
    char s[24];
    rect(0, 0, 240, 112, INK); text_mid("should i go?", 5);
    for (int i = 0; i < 3; i++) {
        const int32_t x = 14 + i * 74;
        const int on = i == G.lvl;
        box(x, 24, 64, 60, on ? CREAM : sky_colour(i < open ? 220 : 120));
        paste_mid(PIC_BITS[i], x + 32, 54 + (on ? isin(now / 6) * 2 >> 15 : 0), 2, i < open ? 0 : 4);
        if (i >= open) text_n(x + 28, 48, "?", 1, CREAM);
    }
    str_add(s, str_add(s, str_add(s, 0, sizeof s, LEVELNAME[G.lvl][0], 0, 0), sizeof s, " ", 0, 0), sizeof s, LEVELNAME[G.lvl][1], 0, 0);
    text_mid(s, 92); rect(0, 112, 240, 2, CREAM);
    text_mid(open > 1 && (el / 2000 & 1) ? "turn presets to pick" : "press play for yes", 222); rect(20, 216, (10000 - mini(el, 10000)) * 200 / 10000, 3, CREAM);      /* how long he waits */
}
enum { BUSY = 1, SAD = 2, GLAD = 4, WALKS = 8 };
#define FOOT 174
static const uint8_t SIDE[2] = { 178, 62 };                    /* the rival at the right, him at the left */
static void fighter(int k, int32_t now, int32_t x, int how, int32_t z)      /* k: 1 him, 0 the other one */
{
    const int busy = how & BUSY, sad = how & SAD, glad = how & GLAD;
    const int32_t hop = busy ? F.bob * 9 >> 8 : glad ? absi(isin(now / 5)) * 12 >> 15 : 0, sway = isin(now / 14 + k * 90), bk = (now + k * 1900) % 4300;
    rect(x - 26, FOOT - 2, 52, 4, INK);
    if (!k && BT.champ) {
        const int i = PIC_CHAMPS[sad ? 3 : glad ? 2 : busy && F.mouth > 70 ? 1 : 0];
        paste(i, x - pic_w(i), FOOT - pic_h(i) * 2 - hop + (!busy && sway > 0 ? 1 : 0), 2, 0);
        return;
    }
    const Pose o = { .z = z, .foot = FOOT, .two = !k, .flip = !k, .up = hop, .lean = busy ? sway * 5 >> 15 : sway * 2 >> 15, .squash = (busy ? F.bob * 6 >> 8 : 1 + (sway >> 15)) + (sad ? 8 : 0),
        .pose = posed(sad ? 1 : busy && F.flinch > 60 ? 5 : bk < 130 ? 2 : glad && bk < 2600 ? 5 : 0, busy && F.mouth > 60 ? (F.mouth > 150 ? 2 : 1) : glad ? (now / 160 & 1) * 2 : 0, hop > 4, how & WALKS ? now / 160 & 1 : 0) };
    stand(k ? &G.guy : &BT.rival, x, &o);
}
static const char *call_name(int k) { return k ? nickname(&G.guy) : BT.champ ? "champion" : nickname(&BT.rival); }
static int32_t crowd_up(int k, int32_t now, int loud) { return loud ? absi(isin(now / 4 + k * 60)) * 8 >> 15 : BT.ph == P_ROUND ? F.bob * 3 >> 8 : 0; }
static void draw_battle(int32_t now)
{
    const int32_t el = now - BT.at;
    const int p = BT.ph, loud = now - BT.cheer < 1500, won = BT.won > BT.lost;
    BT.meter += clampi(BT.goal - BT.meter, -8, 8);
    rect(0, 192, 240, 48, INK); paste(PIC_STAGES[BT.lvl], 0, 0, 2, 0);
    if (p == P_WALK) {
        const int32_t a = mini(el, 1800), q = a * 106 / 1800;
        const int how = a < 1800 ? WALKS : 0;
        fighter(0, now, 284 - q, how, 128); fighter(1, now, -44 + q, how, 128);
        if (el < 1900) { big(26, LEVELNAME[BT.lvl][0], 4); big(64, LEVELNAME[BT.lvl][1], 4); }
    }
    if (p == P_CALL) {
        char s[8] = { 'r', 'o', 'u', 'n', 'd', ' ', (char)('1' + BT.round), 0 };
        fighter(0, now, SIDE[0], 0, 128); fighter(1, now, SIDE[1], 0, 128); big(22, s, 4); big(58, ROUNDNAME[BT.round], 4);
    }
    if (p == P_ROUND) {
        const int c = BT.cell & 1;
        paste(PIC_BITS[10], SIDE[c] - 57, -2, 5, 2); fighter(!c, now, SIDE[!c], 0, 128); fighter(c, now, SIDE[c], BUSY, 128);
        for (int i = 0; i < BT.npop; i++) { const int32_t a = now - BT.pops[i].at; if (a < 900 && BT.pops[i].side == c) paste_mid(PIC_BITS[BT.round ? 4 : 11], SIDE[c] + BT.pops[i].x * 2, 84 - a / 16, 1, 0); }
        if (now - BT.missed < 900) paste_mid(PIC_BITS[5], SIDE[c], 50, 2, 0);
    }
    if (p == P_END) {
        const int32_t a = el - 1400;
        if (!won) fighter(1, now, 40, SAD, 96);
        fighter(won, now, 120, GLAD, 160); paste_mid(PIC_BITS[BT.lvl], 186, 130 - (absi(isin(now / 5)) * 8 >> 15), 2, 0);
        if (won) {
            for (int i = 0; i < 6; i++) paste_mid(PIC_BITS[9], 20 + i * 40, (now / (14 + i % 3 * 4) + i * 53) % 220 - 12, 1, i & 1);
            if (a > 0 && a < 1100) paste_mid(PIC_BITS[7], 230 - a * 90 / 1100, 150 - (isin(a * 128 / 1100) * 70 >> 15), 1, 0);
        } else if (a > 0 && a < 500) paste_mid(PIC_BITS[8], 200 - a * 160 / 500, 80 + a * 70 / 500, 1, 0);      /* somebody in the crowd brought a tomato */
        else if (a >= 500) paste_mid(PIC_BITS[8], 44, 128, 1, 0);
        big(12, won ? "he won!" : "he lost", 4);
    }
    paste(PIC_CROWDS[0], 0, 186 - crowd_up(0, now, loud), 2, 0);
    if (loud) for (int k = 0; k < 2; k++) paste_mid(PIC_BITS[3], 44 + k * 150, 186 - crowd_up(k + 1, now, loud), 1, 0);
    if (p == P_TAPE || p == P_JUDGE || p == P_PRIZE) for (int32_t y = 0; y < 240; y++) for (int32_t x = y & 1; x < 240; x += 2) FB[y * 240 + x] = INK;
    if (p == P_WALK && el > 2300) { int n = 0; while (BT.say[n]) n++; balloon(BT.say, n, (el - 2300) / 38, 178, 8); }
    if (p == P_TAPE) {                                         /* who has what */
        const char *n = call_name(0);
        box(8, 18, 224, 176, CREAM); text_n(18, 26, call_name(1), 1000, INK); text_n(222 - text_px(n), 26, n, 1000, INK);
        for (int i = 0; i < 5; i++) {
            const int32_t y = 52 + i * 27, g = clampi(idiv((el - 300 - i * 260) * 256, 700), 0, 256), a = BT.my[i] * 54 * g / 25600, b = BT.his[i] * 54 * g / 25600;
            rect(16, y, 56, 14, DOUGH); rect(168, y, 56, 14, DOUGH);
            rect(17 + 54 - a, y + 1, a, 12, BT.my[i] >= BT.his[i] ? RED : INK); rect(169, y + 1, b, 12, BT.his[i] > BT.my[i] ? RED : INK);
            text_in(STATNAME[i], y);
        }
    }
    if (p == P_JUDGE) {
        static const uint8_t PADDLE[3][2] = { { 5, 12 }, { 52, 10 }, { 76, 15 } };
        const uint8_t *T = BT.total[BT.round];
        const int k = BT.shown, up = k > 0 && !(el > 1950 && el < 2250), side = el >= 2000;
        paste(PIC_JUDGES[up ? 0 : 1], 120 - 81, 120, 2, 0);
        if (up) for (int j = 0; j < 3; j++) if (k > side * 3 + j || k > 5) { const char s[2] = { (char)('0' + BT.card[BT.round][side][j]), 0 }; text_n(120 - 81 + PADDLE[j][0] * 2 - 4, 120 + PADDLE[j][1] * 2 - 6, s, 1, INK); }
        for (int q = 0; q < 2; q++) {
            const int32_t y = 26 + q * 32;
            const int n = q ? maxi(0, mini(3, k - 3)) : mini(3, k), best = k == 7 && T[q] > T[1 - q];
            const uint16_t c = best ? INK : CREAM;
            int sum = 0, l = 0;
            char s[3] = { 0 };
            box(20, y - 6, 200, 28, best ? CREAM : INK); text_n(30, y + 1, call_name(q), 1000, c);
            for (int j = 0; j < n; j++) sum += BT.card[BT.round][q][j];
            if (sum > 9) s[l++] = (char)('0' + sum / 10);
            s[l] = (char)('0' + sum % 10);
            if (n) text_n(210 - text_px(s), y + 1, s, 1000, c);
        }
    }
    if (p == P_PRIZE) {
        const int z = BT.prize[0], i = z >= 0 ? prize_pic(z, BT.prize[1]) : PIC_BITS[23];
        box(20, 24, 200, 176, CREAM); text_in(z >= 0 ? "new!" : "well done", 34);
        if (z >= 0) paste_mid(PIC_BITS[6], 120, 108, 6, 2);
        paste_mid(i, 120, 108 + (isin(now / 7) * 3 >> 15), mini(5, 110 / maxi(pic_w(i), pic_h(i))), 0);
        text_in(z >= 0 ? PRIZENAME[z][BT.prize[1] - 1] : "you have it all", 162);
        if (z >= 0) text_in(NEWS[z], 180);
    }
    if (p == P_CALL || p == P_ROUND) {                         /* who the crowd likes, and the rounds so far */
        if (p == P_ROUND) {
            box(50, 6, 140, 12, INK); rect(119, 8, 2, 8, DOUGH);
            if (BT.meter > 0) rect(120 - BT.meter, 9, BT.meter, 6, RED); else rect(120, 9, -BT.meter, 6, CREAM);
        }
        for (int i = 0; i < 2; i++) {
            box(8 + i * 18, 5, 14, 14, INK); if (BT.won > i) box(11 + i * 18, 8, 8, 8, RED);
            box(218 - i * 18, 5, 14, 14, INK); if (BT.lost > i) box(221 - i * 18, 8, 8, 8, CREAM);
        }
    }
}
