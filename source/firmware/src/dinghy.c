/* SPDX-License-Identifier: GPL-3.0-only */
/* Little guys, on the FM-1. Goes in as firmware/src/dinghy.c of Dinghy (https://github.com/zvenson/dinghy).
 *   keys      the first one hatches him and is his home key; then white = the notes of that key, black = chords, the last
 *             black one = hold
 *   PLAY      his kept songs; SELECT or PRESETS turns through them, PLAY plays / stops. Near the end of a visit: tap the tempo
 *   PRESETS   his heater
 *   ALGORITHM his food
 *   KNOB 1-4  at the right: his voice, his size, the wobble, crunchy or far away. He does not explain them
 *   the 12 buttons over the keys: drums, when he asks for a beat (and the keys are drums then too)
 *   MASTER    the volume
 *   MIDI in   notes F3..G5 play his keys too
 *   HOME      held: how long the sound and a picture take, in microseconds and milliseconds (for us; not while it is a drum) */
#include <stdint.h>
#define APP_NAME "LITTLE GUYS"
#define STORE_MAGIC 0x38325056u                                /* "VP28": his songs are not Dinghy's presets */
#include "platform.c"
#ifdef DINGHY_HOST                                             /* the pretend FM-1 has no such clock */
#define FM1_TICKS_PER_US 24u
static uint32_t fm1_ticks(void) { return fm1_ms * 24000u; }
#endif

#define GUY_POOL __attribute__((section(".pool")))
static void hush(void);
static void unhush(void);
/* The v28 profile shares the song slot and its CRC. */
#define GUY_LOAD(slot, b) (slot_load((uint32_t)(slot), (b), SONG_MAX) == 0)
#define GUY_SAVE(slot, b) (slot_save((uint32_t)(slot), (b), SONG_MAX) == 0)
#define GUY_HUSH() hush()
#define GUY_UNHUSH() unhush()
#include "guy_game.h"
#include "guy_rest.h"
_Static_assert(SONG_MAX <= SLOT_MAX && NSONG == NSLOT && NSONG == NBLOB, "a song is one slot");
_Static_assert(BTN_PLAY == BTN_FX + PLAYPAD && BTN_REC == BTN_FX + 11, "the twelve buttons in a row");

/* ---------- the sound. A flash erase holds it up for some 50 ms, so it is faded to nothing first ---------- */
static volatile uint32_t quiet, t_audio;                       /* quiet: 0 = playing, 1 = fade, then counts silent blocks */
static void app_audio(int32_t *out, uint32_t n)
{
    const uint32_t t0 = fm1_ticks();
    game_audio(out, n);
    rest_audio(out, (int32_t)n);
    if (quiet) {
        for (uint32_t i = 0; i < n; i++) {
            const int32_t g = quiet == 1u ? (int32_t)(n - 1u - i) : 0;   /* n is 256 */
            out[2 * i] = (c16(out[2 * i]) * g) >> 8; out[2 * i + 1] = (c16(out[2 * i + 1]) * g) >> 8;
        }
        if (quiet < 100u) quiet = quiet + 1u;
    }
    const uint32_t us = (fm1_ticks() - t0) / FM1_TICKS_PER_US;
    if (us > t_audio) t_audio = us;
}
static void hush(void)                                         /* both halves of the sound buffer are silent after this */
{
    const uint32_t t0 = fm1_ms;
    quiet = 1;
    while (quiet < 5u && fm1_ms - t0 < 60u) platform_poll();
}
static void unhush(void) { quiet = 0; }

/* ---------- the panel ---------- */
static void panel(void)
{
    static uint32_t prev;
    static uint8_t touched;
    const int32_t now = (int32_t)fm1_ms;
    uint32_t rel;
    const uint32_t edges = fm1_input_note_edges(), keys = fm1_in.notes & 0x7FFFFFFu;   /* in this order: a new press is never seen twice */
    const uint32_t pressed=fm1_input_edges(&rel), pads = pressed >> BTN_FX & 0xFFFu;   /* FX .. REC, the twelve over the keys, in the game's order */
    const int32_t turn = fm1_enc_take(ENC_SELECT), heat = fm1_enc_take(ENC_PRESETS), food = fm1_enc_take(ENC_ALGORITHM);
    int32_t toy[4], toys = 0;
    for (int i = 0; i < 4; i++) { toy[i] = fm1_enc_take(ENC_KNOB1 + i); toys |= toy[i]; }
    uint8_t s, d1, d2;
    if (!touched && (keys || edges || pads || turn || heat || food || toys)) { touched = 1; game_stir(fm1_ticks()); }
    for (uint32_t k = 0; k < 27u; k++) {
        const uint32_t is = keys >> k & 1u, was = prev >> k & 1u, tap = edges >> k & 1u;
        if (!was && (is || tap)) game_key(KEY_LO + (int)k, 1, now);
        if (!is && (was || tap)) game_key(KEY_LO + (int)k, 0, now);
    }
    prev = keys;
    while (midi_get(&s, &d1, &d2)) {
        if ((s & 0xF0u) == 0x90u && d2) { if (!touched) { touched = 1; game_stir(fm1_ticks()); } game_key(d1, 1, now); }
        else if ((s & 0xF0u) == 0x80u || (s & 0xF0u) == 0x90u) game_key(d1, 0, now);
    }
    if(G.st==ASLEEP && !G.guy.n && (pressed&3u))game_knob((int)(pressed>>BTN_OCT_UP&1u)-(int)(pressed>>BTN_OCT_DOWN&1u),now);
    if (turn) game_knob((int)turn, now);
    if (heat) game_heat((int)heat, now);
    if (food) game_feed((int)food, now);
    for (int i = 0; i < 4; i++) if (toy[i]) game_toy(i, (int)toy[i], now);
    for (uint32_t i = 0; i < 12u; i++) if (pads >> i & 1u) game_pad((int)i, now);
    if(!(fm1_in.buttons>>BTN_REC&1u))hold29(0,now);
    else if(pads>>11&1u)hold29(1,now);
}
static void show_lights(void)
{
    static uint32_t on, dim, pads, glow;
    const int rooms=G.st==ASLEEP&&!G.guy.n&&menu29<0;
    fm1_led_key_glow(BTN_OCT_DOWN,rooms);
    fm1_led_key_glow(BTN_OCT_UP,rooms);
    for (uint32_t k = 0; k < 27u; k++) {
        if ((on ^ led_on) >> k & 1u) fm1_led_key(KEY_LED(k), (int)(led_on >> k & 1u));
        if ((dim ^ led_dim) >> k & 1u) fm1_led_key_glow(KEY_LED(k), (int)(led_dim >> k & 1u));
    }
    for (uint32_t i = 0; i < 12u; i++) {
        if ((pads ^ led_pads) >> i & 1u) fm1_led_key(BTN_FX + i, (int)(led_pads >> i & 1u));
        if ((glow ^ led_pad_dim) >> i & 1u) fm1_led_key_glow(BTN_FX + i, (int)(led_pad_dim >> i & 1u));
    }
    on = led_on; dim = led_dim; pads = led_pads; glow = led_pad_dim;
}

/* ---------- the screen: a whole picture takes 77 ms to send, so only what changed goes out, 8 rows at a time, and the
 * keys are read in between: playing never waits for the picture ---------- */
#define ROWS 8
static uint16_t shown[240 * 240] GUY_POOL;                     /* what the panel has now (black after lcd_init) */
static void show_picture(void)
{
    static uint16_t strip[2][240 * ROWS];                      /* one goes out while the next is made */
    static uint8_t which;
    for (int y = 0; y < 240; y += ROWS) {
        int x0 = 240, x1 = -1, y0 = ROWS, y1 = -1;
        for (int j = 0; j < ROWS; j++) {
            const uint16_t *a = FB + (y + j) * 240, *b = shown + (y + j) * 240;
            int l = 0, r = 239;
            while (l < 240 && a[l] == b[l]) l++;
            if (l == 240) continue;
            while (a[r] == b[r]) r--;
            if (l < x0) x0 = l;
            if (r > x1) x1 = r;
            if (j < y0) y0 = j;
            y1 = j;
        }
        if (x1 < 0) continue;
        uint16_t *d = strip[which];
        for (int j = y0; j <= y1; j++) {
            const uint16_t *a = FB + (y + j) * 240;
            uint16_t *b = shown + (y + j) * 240;
            for (int x = x0; x <= x1; x++) { b[x] = a[x]; *d++ = swap16(a[x]); }
        }
        lcd_blit((uint32_t)x0, (uint32_t)(y + y0), (uint32_t)(x1 - x0 + 1), (uint32_t)(y1 - y0 + 1), strip[which]);   /* waits for the one before */
        which ^= 1u;
        panel();
    }
}

static int put_num(char *s, int n, uint32_t v)
{
    char b[10];
    int k = 0;
    do { b[k++] = (char)('0' + v % 10u); v /= 10u; } while (v);
    while (k) s[n++] = b[--k];
    s[n] = 0;
    return n;
}
static void app_main(void)
{
    uint32_t last = 0, lights_at = 0, seed0 = 0x1D872B41u, frame_us = 0;
#ifndef DINGHY_HOST
    for (uint32_t t0 = fm1_ms; fm1_ms - t0 < 60u;) {           /* the lowest bits of the knob and the battery never sit still */
        platform_poll();
        seed0 = seed0 * 31u + (uint32_t)fm1_adc_read(FM1_ADC_BATT) * 7u + (uint32_t)fm1_adc_read(FM1_ADC_MASTER) + fm1_ticks();
        fm1_delay_us(500);
    }
#endif
    game_boot(seed0);
    for (;;) {
        platform_poll();
        panel();
        game_step((int32_t)fm1_ms);
        /* Keep pad feedback responsive between LCD frames. */
        if (fm1_ms - lights_at >= 10u) {
            lights_at = fm1_ms;
            game_lights((int32_t)lights_at);
            show_lights();
        }
        if (fm1_ms - last < 40u) continue;                     /* 25 pictures a second */
        last = fm1_ms;
        const uint32_t t0 = fm1_ticks();
        game_draw((int32_t)last);
        if ((fm1_in.buttons >> BTN_HOME & 1u) && !drums_on()) {
            char s[48];
            int n = put_num(s, str_add(s, 0, sizeof s, "sound ", 0, 0), t_audio);
            n = put_num(s, str_add(s, n, sizeof s, " frame ", 0, 0), frame_us / 1000u);
            rect(0, 0, 240, 20, INK); text_mid(s, 3);
        }
        panel(); /* catch keys pressed during drawing before starting display I/O */
        show_picture();
        frame_us = (fm1_ticks() - t0) / FM1_TICKS_PER_US;
        if (!(fm1_in.buttons >> BTN_HOME & 1u)) t_audio = 0;   /* while HOME is down it keeps the worst */
    }
}
