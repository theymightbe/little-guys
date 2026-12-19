/* SPDX-License-Identifier: GPL-3.0-only */
/* True silence. The echo and the reverb round down, so after the last note they never reach zero: they stay at some 20 of 32,767 for good,
 * and every wobble of the MASTER knob's reading moves that. Once nothing plays and the sound has stood still for a fifth of a second, it
 * fades to nothing. Any new sound opens it at once. Only the audio interrupt uses this. */
#define REST_WAIT 36                                 /* blocks of 5.8 ms */
#define REST_FADE 16
static int32_t rest_n;                               /* blocks in a row that stood still */
static void rest_audio(int32_t *out, int32_t n)      /* n is 256: L R L R */
{
    int still = !seq.on && !dl.on && !SW.on;
    for (int i = 0; i < NVOICE && still; i++) if (V[i].on) still = 0;
    if (still) {
        int32_t l0 = out[0], l1 = l0, r0 = out[1], r1 = r0;
        for (int32_t i = 1; i < n; i++) {
            const int32_t l = out[2 * i], r = out[2 * i + 1];
            if (l < l0) l0 = l; else if (l > l1) l1 = l;
            if (r < r0) r0 = r; else if (r > r1) r1 = r;
        }
        still = l1 - l0 <= 4 && r1 - r0 <= 4;
    }
    if (!still) { rest_n = 0; return; }
    if (rest_n < REST_WAIT + REST_FADE) rest_n++;
    if (rest_n <= REST_WAIT) return;
    const int32_t left = REST_WAIT + REST_FADE - rest_n;       /* 15 .. 0 */
    for (int32_t i = 0; i < n; i++) {
        const int32_t g = rest_n < REST_WAIT + REST_FADE ? left * 256 + 255 - i : 0;       /* of 4096 */
        out[2 * i] = (out[2 * i] * g) / 4096; out[2 * i + 1] = (out[2 * i + 1] * g) / 4096;
    }
}
