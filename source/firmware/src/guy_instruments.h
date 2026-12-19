/* SPDX-License-Identifier: GPL-3.0-only
 * Sound Lab: immutable patch descriptors in flash. A sounding note keeps its
 * own pointer across changes of song, including the old band's release tails. */
#include "guy_bank28.h"
typedef struct {
    union {const Tone28 *p; const Kit28 *kit;};
    uint32_t z;
    int32_t x,y,u,w;
    int16_t sw,de,re,at,su,a,b,room;
    uint8_t model,role,key,slot;
    union {
        struct {uint32_t ds; int32_t q; int16_t len,frac,mask,shift,fill;};
        struct {int32_t drift,target,ef; uint32_t freq2; int16_t depth,sf,c[6];};
    };
} Instrument;
static const Band28 *band28;
static int fast_waltz,slow_choir;
static int16_t delay28[4][512] GUY_POOL;
static void cue_band(const Song *s)
{
    band28=0;fast_waltz=slow_choir=0;
    if(!layout_of(s))return;
    uint32_t h=s->beat;
    for(const char *t=s->title;*t;t++)h=(31*h+(uint8_t)*t)&65535;
    band28=bands28+(s->style-9)*16+((h^(h>>5))&15);
    slow_choir=s->style==13&&s->beat>700;
    fast_waltz=s->style==9&&s->beat<490;
}
