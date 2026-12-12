/* Class 2 / 3 unit test, CODE.2: the sky and shade module m414b0, unmodified object.  The module's own data (g_shade_level,
   g_ambient_level, g_light_boost, the hour tables, the sky variables) is real.  Everything it reads from or writes to other
   modules is defined by the driver as a fixture, so that the test sees every byte written: the shade table pointer and its
   buffer (g_shade_table), the three per-row shade byte tables, g_view_far_shade, the table sizes g_sintab_tile_count /
   g_sintab_shade_max, the party records g_party (light status), the level header (sky set number), the clock g_time_of_day and the
   facing.  Fakes: the drawing calls (gfx_set_clip, gfx_draw_res_mono, gfx_draw_res_mono_clipped) log their arguments, pf_ticks
   returns a counter.  rand / srand are the C library's.
   shade_build_indoor / shade_build_table / shade_build_fog  the three table builders, over the light levels, darkness and
        fog density, for several (tile count, shade max) pairs; the whole table and the three row tables are CRC'd
   light_party_boost  8 if a living member (flags word below 0x4000) has status bits 0x402
   shade_set_ambient / shade_set_boost  clamp + rebuild with party boost added (shade_build_table is real, it is in the same object)
   sky_hourly_update  wrap the hour of the clock, rebuild on a new hour (sun / moon picture, angle, row, ambient level)
   view_draw_sky  cloud band and sky pictures for the three horizontal placements, at every shade level */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
#include "p32.h"
/* branch-review: sky_hourly_update CODE2 (4.G4)
 *   source: src/engine/view/sky.c at phase3; case ids of tests/expected/code2/shade.txt (sky.SET.LAST.PIC: SET 2 = no sky
 *           (0xff), LAST 1 = the hour unchanged, PIC 1 = no night picture yet; 16 hours each, 0xffff among them, in crc=)
 *   if#1    hour 0xffff (becomes 23): sky.0.0.0 (crc); other hours sky.0.0.0 (h8)
 *   if#2    the hour changed: sky.0.0.0; unchanged sky.0.1.0
 *   if#3    the level has a sky: sky.0.0.0; 0xff sky.2.0.0
 *   if#4    darkness < 10 (the sun): sky.0.0.0 (h8: 0018); night sky.0.0.1 (h22)
 *   if#5    no night picture yet (picks the next, reseeds): sky.0.0.1 (h22: n0 p7); already one sky.0.0.0 (h22: p6)
 *   mutate-branches: 5 of 5 killed (CONFIG=reference)
 */
/* branch-review: light_party_boost CODE2 (4.S17)
 *   source: src/engine/view/sky.c at phase3; case ids of tests/expected/code2/shade.txt
 *   loop#1  the four members: exit at the bound boost.single boost.random; no early exit (a dead member continues)
 *   if#1    status >= 0x4000 (dead / empty: skipped): boost ("m3 light dead=0") boost.single (0x4000); living boost ("m3 light=8")
 *   if#2    effects & 0x402 (a light): boost ("m3 light=8") boost.single (0x400, 0x2, 0x402); no light boost.single (0, 0x1, 0xf000)
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 *   4.G4: the party records read through the scene description (g_view_scene; the driver registers its fixture in the
 *           modular build); the branches are those above
 */
/* covers: shade_build_indoor shade_build_table shade_build_fog light_party_boost shade_set_ambient shade_set_boost sky_hourly_update view_draw_sky */
extern void shade_build_indoor(int), shade_build_table(int, int), shade_build_fog(int), shade_set_ambient(int), shade_set_boost(int), sky_hourly_update(void), view_draw_sky(int);
extern int light_party_boost(void);
/* module data */
extern int g_sky_night_picture, g_sky_next_night_picture, g_light_boost, g_ambient_level, g_sky_last_hour;
extern unsigned char g_shade_level;
struct SKY { short id, ang, w, y; };
extern P32SP(SKY) g_sky_sets; extern short g_sky_tile_base[10];
/* fixtures of other modules */
#include "state.h"
T_STATEDEF4 P32T(char) g_shade_table;
signed char g_view_row_shade[256], g_view_row_shade_rev[256], g_view_row_shade_rev_mid[512];
unsigned short g_view_far_shade;
int g_sintab_tile_count, g_sintab_shade_max;
#include "state.h"
T_STATEDEF unsigned char g_party[0x920];
T_STATEDEF4 unsigned char g_level_header[0x2a4];
T_STATEDEF4 unsigned g_time_of_day;   /* lane 4.A1c: a member of g_vars in the product */
T_STATEDEF4 int g_party_facing;   /* lane 4.A1d: a member of g_vars in the product */
static short tbl[2048];

static char lg[8000]; static int lgn, nsetclip, nmono, nclip; static int tickv;
int pf_ticks(void) { return tickv += 13; }
void gfx_set_clip(int a, int b, int c, int d) { nsetclip++; lgn += sprintf(lg + lgn, "C%d,%d,%d,%d;", a, b, c, d); }
void gfx_draw_res_mono(int a, int b, int c, int d, int e, unsigned char f) { nmono++; lgn += sprintf(lg + lgn, "M%d,%d,%d,%d,%d,%d;", a, b, c, d, e, f); }
void gfx_draw_res_mono_clipped(int a, int b, int c, int d, int e, unsigned char f) { nclip++; lgn += sprintf(lg + lgn, "K%d,%d,%d,%d,%d,%d;", a, b, c, d, e, f); }

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long snap(const t_span *ex, int n) { return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(blo, bhi, ex, n); }
static unsigned long fixcrc(int n)
{
    unsigned long c = t_crc(0, tbl, n * 2);
    c = t_crc(c, g_view_row_shade, 256); c = t_crc(c, g_view_row_shade_rev, 256); c = t_crc(c, g_view_row_shade_rev_mid, 512);
    return t_crc_long(c, g_view_far_shade);
}
static void clear(void) { memset(tbl, 0x55, sizeof tbl); memset(g_view_row_shade, 0x66, 256); memset(g_view_row_shade_rev, 0x77, 256); memset(g_view_row_shade_rev_mid, 0x78, 512); g_view_far_shade = 0xabcd; }

#if defined(TEST_MODULAR) && !defined(TEST_PHASE3)
#include "viewscn.h"
/* lane 4.G4: the game registers where its objects are (scene_ops_register); here the driver's fixtures */
static void scene_register(void)
{
    static struct view_scene sc;
    sc.level = (struct level_header *)g_level_header; sc.party = (struct party_member *)g_party;
    view_set_scene(&sc);
}
#endif
int main(void)
{
    static const int dims[][2] = { { 128, 255 }, { 100, 200 }, { 90, 180 }, { 64, 127 }, { 200, 400 }, { 45, 100 }, { 160, 255 } };
    static const int dk[] = { 0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 12 };
    int d, l, k, i, j, bad = 0, n; unsigned long before, after, crc, c2; t_span ex[8]; char w[300];
#if defined(TEST_MODULAR) && !defined(TEST_PHASE3)
    scene_register();
#endif
    t_check("region m414b0.data known", t_region("m414b0.data", &dlo, &dhi), 1);
    t_check("region m414b0.bss known", t_region("m414b0.bss", &blo, &bhi), 1);
    P32_SET(g_shade_table, (char *)tbl);
    ex[0].p = &g_shade_level; ex[0].n = 1;

    for (d = 0; d < 7; d++) {
        g_sintab_tile_count = dims[d][0]; g_sintab_shade_max = dims[d][1]; n = g_sintab_shade_max + 1; crc = 0; w[0] = 0;
        for (l = 0; l <= 10; l++) {
            clear(); before = snap(ex, 1); shade_build_indoor(l); after = snap(ex, 1); if (before != after) bad++;
            crc ^= fixcrc(n) * (unsigned)(l + 1);
            if (l == 0 || l == 5 || l == 10) sprintf(w + strlen(w), " l%d=%08lx lvl=%d far=%04x t0=%04x t%d=%04x", l, fixcrc(n), g_shade_level, g_view_far_shade, tbl[0], n - 1, tbl[n - 1]);
            if (tbl[n] != 0x5555) bad++;
        }
        t_line("indoor.%d tile=%d max=%d crc=%08lx%s", d, g_sintab_tile_count, g_sintab_shade_max, crc, w);
        crc = 0; w[0] = 0;
        for (l = 0; l <= 10; l++) for (k = 0; k < 11; k++) {
            clear(); before = snap(ex, 1); shade_build_table(l, dk[k]); after = snap(ex, 1); if (before != after) bad++;
            c2 = fixcrc(n); crc = (crc << 1 | crc >> 31) ^ c2;
            if (tbl[n] != 0x5555 || g_shade_level != l) bad++;
            if (k == 0 || k == 4 || k == 8) if (l == 3 || l == 10) sprintf(w + strlen(w), " l%dd%d=%08lx far=%04x", l, dk[k], c2, g_view_far_shade);
        }
        t_line("table.%d crc=%08lx%s", d, crc, w);
        crc = 0; w[0] = 0;
        for (l = 0; l <= 12; l++) {
            clear(); before = snap(ex, 1); shade_build_fog(l); after = snap(ex, 1); if (before != after) bad++;
            c2 = fixcrc(n); crc = (crc << 1 | crc >> 31) ^ c2;
            if (g_shade_level != 3 || tbl[n] != 0x5555) bad++;
            if (l == 0 || l == 4 || l == 12) sprintf(w + strlen(w), " p%d=%08lx far=%04x", l, c2, g_view_far_shade);
        }
        t_line("fog.%d crc=%08lx%s", d, crc, w);
    }
    /* the first dimension in detail: a few entries of the table */
    g_sintab_tile_count = 128; g_sintab_shade_max = 255; clear(); shade_build_table(5, 0);
    sprintf(w, "table(5,0)"); for (i = 0; i < 256; i += 32) sprintf(w + strlen(w), " %04x", (unsigned short)tbl[i]); t_line("%s", w);
    clear(); shade_build_table(2, 6);
    sprintf(w, "table(2,6)"); for (i = 0; i < 256; i += 32) sprintf(w + strlen(w), " %04x", (unsigned short)tbl[i]); t_line("%s mid=%d,%d rev=%d,%d", w, g_view_row_shade_rev_mid[0x46], g_view_row_shade_rev_mid[0xc5], g_view_row_shade_rev[0x7f], g_view_row_shade_rev[0]);

    /* light_party_boost */
    {
        static const unsigned short fl[] = { 0, 0x3fff, 0x4000, 0x8000, 0xffff }, ef[] = { 0, 0x400, 0x2, 0x402, 0x1, 0xfbfd, 0xf000 };
        int m; unsigned short *f, *e; crc = 0; t_seed(5);
        for (m = 0; m < 4; m++) for (i = 0; i < 5; i++) for (j = 0; j < 7; j++) {
            memset(g_party, 0, sizeof g_party);
            f = (unsigned short *)(g_party + 16 + m * 0x248); e = (unsigned short *)(g_party + 306 + m * 0x248); *f = fl[i]; *e = ef[j];
            k = light_party_boost(); crc = t_crc_long(crc, k);
            if (k != ((fl[i] < 0x4000 && (ef[j] & 0x402)) ? 8 : 0)) bad++;
        }
        t_line("boost.single crc=%08lx", crc);
        crc = 0; w[0] = 0;
        for (k = 0; k < 400; k++) {
            for (m = 0; m < 4; m++) { f = (unsigned short *)(g_party + 16 + m * 0x248); e = (unsigned short *)(g_party + 306 + m * 0x248); *f = (unsigned short)(t_rand_n(3) ? t_rand_n(0x4000) : 0x4000 + t_rand_n(0x4000)); *e = (unsigned short)(t_rand_n(2) ? 0 : t_rand()); }
            crc = t_crc_long(crc, light_party_boost());
        }
        t_line("boost.random crc=%08lx", crc);
        /* a member whose flags are above 0x4000 is skipped even with a light, one below it lights */
        memset(g_party, 0, sizeof g_party); *(unsigned short *)(g_party + 306 + 3 * 0x248) = 2; t_line("boost m3 light=%d", light_party_boost());
        *(unsigned short *)(g_party + 16 + 3 * 0x248) = 0x4000; t_line("boost m3 light dead=%d", light_party_boost());
        memset(g_party, 0, sizeof g_party);
    }

    /* shade_set_ambient / shade_set_boost */
    g_sintab_tile_count = 128; g_sintab_shade_max = 255;
    {
        static const int vs[] = { -5, -1, 0, 1, 5, 9, 10, 11, 20, 0x7fff, -0x8000 };
        for (k = 0; k < 2; k++) {
            memset(g_party, 0, sizeof g_party); if (k) *(unsigned short *)(g_party + 306) = 0x400;
            for (i = 0; i < 11; i++) {
                g_ambient_level = 4; g_light_boost = 3; clear();
                ex[0].p = &g_shade_level; ex[0].n = 1; ex[1].p = &g_ambient_level; ex[1].n = 4; ex[2].p = &g_light_boost; ex[2].n = 4; before = snap(ex, 3);
                shade_set_ambient(vs[i]); after = snap(ex, 3); if (before != after) bad++;
                t_line("ambient.%d.%d v=%d -> ambient=%d boost=%d lvl=%d tbl=%08lx", k, i, vs[i], g_ambient_level, g_light_boost, g_shade_level, fixcrc(256));
                g_ambient_level = 4; g_light_boost = 3; clear(); before = snap(ex, 3);
                shade_set_boost(vs[i]); after = snap(ex, 3); if (before != after) bad++;
                t_line("boost.%d.%d v=%d -> ambient=%d boost=%d lvl=%d tbl=%08lx", k, i, vs[i], g_ambient_level, g_light_boost, g_shade_level, fixcrc(256));
            }
        }
        memset(g_party, 0, sizeof g_party);
    }

    /* sky_hourly_update: a sky set of one record {id, angle, width, row} (4 shorts, only 0, 1, 3 are written) */
    {
        static unsigned short rec[2][4]; static P32T(ushort) sets[2]; static const unsigned hrs[] = { 0, 1, 7, 8, 12, 14, 15, 22, 23, 24, 25, 47, 48, 100, 0xfffe, 0xffff };
        int last, sky, pic; unsigned hv;
        P32_SET(g_sky_sets, (P32S(SKY) *)sets); P32_SET(sets[0], rec[0]); P32_SET(sets[1], rec[1]);
        for (sky = 0; sky < 3; sky++) for (last = 0; last < 3; last++) for (pic = 0; pic < 2; pic++) {
            crc = 0; w[0] = 0;
            for (i = 0; i < 16; i++) for (j = 0; j < 2; j++) {
                hv = hrs[i];
                g_level_header[0x290] = (unsigned char)(sky == 2 ? 0xff : sky); g_time_of_day = hv << 16 | (0x1234 + j);
                g_sky_last_hour = last == 0 ? -1 : (last == 1 ? (int)(hv % 24) : 5); g_sky_night_picture = pic ? -1 : 6; g_sky_next_night_picture = 7; g_ambient_level = 4; g_light_boost = 2; tickv = 100 * i;
                memset(rec, 0xee, sizeof rec); g_sintab_tile_count = 128; g_sintab_shade_max = 255; clear(); srand(1);
                ex[0].p = &g_time_of_day; ex[0].n = 4; ex[1].p = &g_sky_last_hour; ex[1].n = 4; ex[2].p = &g_sky_night_picture; ex[2].n = 4; ex[3].p = &g_sky_next_night_picture; ex[3].n = 4;
                ex[4].p = &g_ambient_level; ex[4].n = 4; ex[5].p = &g_shade_level; ex[5].n = 1; before = snap(ex, 6);
                sky_hourly_update(); after = snap(ex, 6); if (before != after) bad++;
                crc = t_crc(crc, rec, sizeof rec); crc = t_crc_long(crc, g_time_of_day); crc = t_crc_long(crc, g_sky_last_hour); crc = t_crc_long(crc, g_sky_night_picture);
                crc = t_crc_long(crc, g_sky_next_night_picture); crc = t_crc_long(crc, g_ambient_level); crc = t_crc_long(crc, fixcrc(256)); crc = t_crc_long(crc, rand());
                if (j == 0 && (i == 3 || i == 4 || i == 7)) sprintf(w + strlen(w), " h%u:[%04x %04x %04x %04x]n%d p%d a%d t%08lx", hv, rec[0][0], rec[0][1], rec[0][2], rec[0][3], g_sky_next_night_picture, g_sky_night_picture, g_ambient_level, g_time_of_day);
            }
            t_line("sky.%d.%d.%d crc=%08lx%s", sky, last, pic, crc, w);
        }
    }

    /* view_draw_sky */
    {
        static struct SKY s0[] = { { 0x18, 90, 40, 20 }, { 3, 0, 60, 30 }, { 9, 180, 50, 25 }, { 12, 355, 70, 22 }, { 5, 10, 30, 15 }, { 0, 0, 0, 0 } };
        static struct SKY s1[] = { { 4, 200, 20, 5 }, { 0, 0, 0, 0 } };
        static const int facings[] = { 0, 45, 90, 180, 270, 340, 359 };
        static const int sets[] = { 0, 1 };
        P32S(SKY) two[2]; int sh, f, sn; P32_SET(two[0], s0); P32_SET(two[1], s1); P32_SET(g_sky_sets, two);
        for (i = 0; i < 10; i++) g_sky_tile_base[i] = (short)(20 + i * 3);
        for (sn = 0; sn < 2; sn++) for (sh = 0; sh <= 10; sh++) {
            crc = 0;
            for (f = 0; f < 7; f++) {
                lgn = 0; lg[0] = 0; nsetclip = nmono = nclip = 0; g_party_facing = facings[f]; g_shade_level = (unsigned char)sh; tickv = 1000 * f;
                before = snap(ex, 0); view_draw_sky(sets[sn]); after = snap(ex, 0); if (before != after) bad++;
                crc = t_crc(crc, lg, lgn); crc = t_crc_long(crc, rand());
                if (sn == 0 && (sh == 0 || sh == 5 || sh == 9 || sh == 10) && (f == 0 || f == 5))
                    t_line("draw.%d.%d.%d clips=%d mono=%d clipped=%d first=%.60s ... last=%.40s", sn, sh, facings[f], nsetclip, nmono, nclip, lg, lg + (lgn > 40 ? lgn - 40 : 0));
            }
            t_line("draw.%d.%d crc=%08lx", sn, sh, crc);
        }
        g_shade_level = 0;
    }
    t_check("property failures", bad, 0);
    return t_done();
}
