#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
struct SKY **B0007b764_fp;
short B0007b750_el[10];
/* BSS end */
/* Module: view_draw_sky, shade_build_indoor, shade_build_table, shade_build_fog, light_party_boost, shade_set_ambient, shade_set_boost, sky_hourly_update */
/* ---- from build/var/mod/parts/p414b0.c */
/* view_draw_sky @ 000414b0: draw the outdoor sky for sky set n: the cloud band (random tiles, darker at night) then the sky pictures (sun, moon, mountains) placed by the view angle, wrapping round 360 degrees */
#include "world.h"
struct SKY { short id, ang, w, y; };
extern short B0007b750_el[10]; extern struct SKY **B0007b764_fp; extern int g_party_facing; extern unsigned char g_shade_level;
extern void gfx_set_clip(int, int, int, int), gfx_draw_res_mono(int, int, int, int, int, unsigned char), gfx_draw_res_mono_clipped(int, int, int, int, int, unsigned char);
extern void srand(unsigned); extern unsigned rand(void); extern int pf_ticks(void);
void view_draw_sky(int n)
{
    int i, y, x; struct SKY *sky; int a, base, sh, pic;
    base = B0007b750_el[n];
    sky = B0007b764_fp[n];
    gfx_set_clip(4, 0x20, 0x83, 0x11f);
    srand(g_party_facing);
    if (g_shade_level <= 8) {
        for (i = 0; i < 0x20; i++) gfx_draw_res_mono(0, 4, i * 8 + 0x20, (rand() * 7 >> 15) + base, 8, g_shade_level);
    } else if (g_shade_level == 9) {
        for (i = 0; i < 0x20; i++) gfx_draw_res_mono(0, 4, i * 8 + 0x20, base + 8 + (rand() * 7 >> 15), 8, 8);
    } else if (g_shade_level == 10) {
        for (i = 0; i < 0x20; i++) gfx_draw_res_mono(0, 4, i * 8 + 0x20, base + 0x10 + (rand() * 7 >> 15), 8, 8);
    }
    srand(pf_ticks());
    for (i = 0; ; i++) {
        if (i > 0 && !sky[i].id) break;
        sh = g_shade_level;
        if (sh > 8) sh = 8;
        if (i == 0) {
            sh /= 2;
            if (sky[i].id != 0x18) sh = 0;
        }
        pic = sky[i].id;
        if (pic >= 8) pic += base;
        y = sky[i].y;
        a = sky[i].ang - g_party_facing;
        a = (a * 128 + 0x12) / 0x24;
        x = 0xa0 - a;
        x -= sky[i].w / 2;
        if (x < 0x120 && sky[i].w + x >= 0x20) gfx_draw_res_mono_clipped(0, y, x, pic, 8, sh);
        else {
            a = sky[i].ang - g_party_facing + 0x168;
            a = (a * 128 + 0x12) / 0x24;
            x = 0xa0 - a;
            x -= sky[i].w / 2;
            if (x < 0x120 && sky[i].w + x >= 0x20) gfx_draw_res_mono_clipped(0, y, x, pic, 8, sh);
            else {
                a = sky[i].ang - g_party_facing - 0x168;
                a = (a * 128 + 0x12) / 0x24;
                x = 0xa0 - a;
                x -= sky[i].w / 2;
                gfx_draw_res_mono_clipped(0, y, x, pic, 8, sh);
            }
        }
    }
    gfx_set_clip(0, 0, 0x18f, 0x13f);
}

/* ---- from build/var/mod/parts/p418b4.c */
/* shade_build_indoor @ 000418b4: build the shading table for the indoor light level lvl: per distance step the dithered shade pair, full darkness (8) beyond the view distance, and the floor/ceiling fade bytes for the near half */
extern int g_sintab_shade_max, g_sintab_tile_count; extern unsigned char g_shade_level; extern short *B000758c4_j7; extern unsigned short g_view_far_shade;
extern signed char g_view_row_shade_rev[], g_view_row_shade[];
void shade_build_indoor(int lvl)
{
    int i, n, v, l9; signed char c1, c2;
    n = g_sintab_tile_count;
    l9 = lvl + 9;
    g_shade_level = lvl;
    for (i = 0; i < g_sintab_shade_max + 1; i++) {
        if (i < n) {
            c1 = (i * l9 + (g_sintab_tile_count >> 1)) / g_sintab_tile_count;
            if (c1 < 0) c1 = 0;
            c2 = c1;
            if (c1 > 9) c1 = 9;
            if (c2 > 9) c2 = 9;
            if (i / (n / (l9 * 2)) & 1) c2--;
            if (c1 <= 2) c2 = c1;
            if (c1 == 8 && c2 == 9) c2 = 8;
        } else {
            c2 = 8;
            c1 = c2;
        }
        v = c2;
        v <<= 8;
        v += c1;
        B000758c4_j7[i] = v;
        if (i < 0x80) {
            if (c1 > 8) c1 = 8;
            g_view_row_shade_rev[0x7f - i] = c1;
            g_view_row_shade[i] = c1;
        }
    }
    g_view_far_shade = 0x808;
}

/* ---- from build/var/mod/parts/p41a14.c */
/* shade_build_table @ 00041a14: build the distance shading table for light level lvl and darkness dark (0..8): per distance step the two shade indices (dithered pair), the floor and ceiling fade bytes */
extern int g_sintab_shade_max, g_sintab_tile_count; extern unsigned char g_shade_level; extern short g_light_level_scale[];
extern short *B000758c4_j7; extern unsigned short g_view_far_shade; extern signed char g_view_row_shade_rev_mid[], g_view_row_shade_rev[];
void shade_build_table(int lvl, int dark)
{
    int i, n1, v, l1, t, d1, sub, a, b; signed char c1, c2;
    if (dark > 8) dark = 8;
    l1 = lvl + 1;
    n1 = g_sintab_shade_max + 1;
    d1 = dark + 1;
    t = dark * (g_sintab_tile_count / (10 - d1));
    a = g_sintab_tile_count - t;
    b = g_sintab_shade_max - a;
    g_shade_level = lvl;
    for (i = 0; i < g_sintab_shade_max + 1; i++) {
        c1 = ((n1 - i + 1) * l1 + (g_sintab_shade_max + 1 >> 1)) / (g_sintab_shade_max + 1);
        if (c1 < 0) c1 = 0;
        c1 = (c1 * 5 + (g_light_level_scale[lvl] >> 1)) / g_light_level_scale[lvl];
        c2 = c1;
        if (c1 > 9) c1 = 9;
        if (c2 > 9) c2 = 9;
        if (dark && i) {
            if (i > a) sub = ((i - a) * 8 + (b >> 1)) / b;
            else sub = 0;
            c1 -= sub;
            c2 -= sub;
            if (c1 < 0) c1 = 0;
            if (c2 < 0) c2 = 0;
        }
        if (i / (n1 / (l1 * 2)) & 1) c2--;
        if (c1 <= 2) c2 = c1;
        if (c1 == 8 && c2 == 9) c2 = 8;
        v = c2;
        v <<= 8;
        v += c1;
        B000758c4_j7[i] = v;
        if (c1 > 8) c1 = 8;
        if (i >= 0x46 && i < 0xc6) g_view_row_shade_rev_mid[i] = c1;
        if (i >= 0x32 && i < 0xb2) g_view_row_shade_rev[0x7f - (i - 0x32)] = c1;
    }
    g_view_far_shade = v;
}

/* ---- from build/var/mod/parts/p41c58.c */
/* shade_build_fog @ 00041c58: build the fog shading table for fog density p: clear near band, solid fog far band, a linear ramp between (dithered pairs), and the matching floor/ceiling fade bytes */
extern int g_sintab_shade_max; extern unsigned char g_shade_level; extern short *B000758c4_j7; extern unsigned short g_view_far_shade;
extern signed char g_view_row_shade_rev[], g_view_row_shade[];
void shade_build_fog(int p)
{
    int a, b, i, n1, v, a1, s, t, u; signed char c1, c2;
    a = 3;
    b = 4;
    a1 = a + 1;
    n1 = g_sintab_shade_max + 1;
    s = b * 0x1e + p * 5;
    t = s * 3 - p * 5;
    u = g_sintab_shade_max + 1 - s - t;
    g_shade_level = a;
    for (i = 0; i < g_sintab_shade_max + 1; i++) {
        if (i < s) c1 = 0;
        else if (g_sintab_shade_max + 1 - t <= i) c1 = 9;
        else c1 = ((i - s) * 8 + 8 + (u >> 1)) / u;
        if (c1 < 0) c1 = 0;
        c2 = c1;
        if (c1 > 9) c1 = 9;
        if (c2 > 9) c2 = 9;
        if (i / (n1 / (a1 * 2)) & 1) c2--;
        if (c1 <= 2) c2 = c1;
        if (c1 == 8 && c2 == 9) c2 = 8;
        v = c2;
        v <<= 8;
        v |= c1;
        B000758c4_j7[i] = v;
    }
    g_view_far_shade = v;
    s = a * 5;
    t = s * 3;
    u = 0x81 - s - t;
    for (i = 0; i < 0x80; i++) {
        if (i < s) c1 = 0;
        else if (0x81 - t <= i) c1 = 8;
        else c1 = ((i - s + 1) * 7 + (u >> 1)) / u;
        if (c1 > 8) c1 = 8;
        g_view_row_shade[i] = c1;
        g_view_row_shade_rev[0x7f - i] = c1;
    }
}

/* ---- from build/var/mod/parts/p41e74.c */
/* light_party_boost @ 00041e74: 8 if a living party member carries a light (status bits 0x402), else 0; debug-info module */
extern unsigned char B000718e0_iO[];
#define g_member0_effects ((unsigned short *)((char *)&B000718e0_iO + 306)) /* STANDIN: view, B000718e0_iO + 0x132 */
#define g_member0_flags ((unsigned short *)((char *)&B000718e0_iO + 16)) /* STANDIN: view, B000718e0_iO + 0x10 */

int light_party_boost(void)
{
    int i, r;
    r = 0;
    for (i = 0; i < 4; i++) {
        if (*(unsigned short *)((char *)g_member0_flags + i * 0x248) >= 0x4000) continue;
        if (*(unsigned *)((char *)g_member0_effects + i * 0x248) & 0x402) r = 8;
    }
    return r;
}

/* ---- from build/var/mod/parts/p41edc.c */
/* shade_set_ambient, shade_set_boost: music volume / sound volume setters (this module looks unoptimised) */
extern int light_party_boost(void); extern void shade_build_table(int, int);
extern int g_light_boost, g_ambient_level;
void shade_set_ambient(int v)
{
    g_ambient_level = v;
    if (g_ambient_level > 10) g_ambient_level = 10;
    if (g_ambient_level < 0) g_ambient_level = 0;
    shade_build_table(g_ambient_level, light_party_boost() + g_light_boost);
}

/* ---- from build/var/mod/parts/p41f38.c */
void shade_set_boost(int v)
{
    g_light_boost = v;
    if (g_light_boost > 8) g_light_boost = 8;
    if (g_light_boost < 0) g_light_boost = 0;
    shade_build_table(g_ambient_level, light_party_boost() + g_light_boost);
}

/* ---- from build/var/mod/parts/p41f94.c */
/* sky_hourly_update @ 00041f94: hourly update of the outdoor sky: wrap the game clock's hour, and on a new hour set the sky picture (night, or a random cloud set by day), its palette and the ambient light; debug-info module */
extern unsigned g_time_of_day; extern int g_sky_last_hour, g_sky_sun_picture, g_sky_next_cloud, g_ambient_level, g_light_boost;

extern short g_hour_light_level[]; extern unsigned short g_hour_sun_angle[], g_hour_sun_row[];
extern int pf_ticks(void), light_party_boost(void); extern void srand(unsigned), shade_build_table(int, int);
void sky_hourly_update(void)
{
    unsigned short *p; unsigned short h;
    h = g_time_of_day >> 16;
    if (h == 0xffff) h = 0x17;
    h = h % 0x18;
    g_time_of_day = ((unsigned)h << 16) + (g_time_of_day & 0xffff);
    if (h != g_sky_last_hour) {
        if (B00075618_b1.solo != 0xff) {
            p = ((unsigned short **)B0007b764_fp)[B00075618_b1.solo];
            if (g_hour_light_level[h] < 10) {
                p[0] = 0x18;
                g_sky_sun_picture = -1;
            } else if (g_sky_sun_picture == -1) {
                srand(pf_ticks());
                g_sky_sun_picture = g_sky_next_cloud;
                p[0] = g_sky_sun_picture;
                g_sky_next_cloud = (g_sky_next_cloud + 1) % 8;
            }
            p[1] = g_hour_sun_angle[h];
            p[3] = g_hour_sun_row[h];
            g_ambient_level = g_hour_light_level[h];
            shade_build_table(g_ambient_level, light_party_boost() + g_light_boost);
        }
        g_sky_last_hour = h;
    }
}

/* ---- module data _DATA 0005f910-0005f9d0 (docs/data/dataown.CODE2.csv: certain (ref; some shared)), generated by tools/data2c.py */
int g_sky_sun_picture = -1;
int g_sky_next_cloud = 0;
unsigned char g_shade_level = 0;
unsigned char g_shade_pad[3] = { 0x73, 0x74, 0x28 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int g_light_boost = 0;
int g_ambient_level = 0;
short g_hour_light_level[24] = { 10, 10, 10, 10, 10, 10, 10, 9, 8, 7, 5, 4, 2, 1, 0, 1, 2, 4, 5, 7, 8, 9, 10, 10 };
short g_light_level_scale[11] = { 9, 9, 8, 7, 7, 6, 6, 6, 5, 5, 5 };
unsigned short g_hour_sun_row[24] = {
    0x19, 0xffea, 0xffba, 0xffea, 0x19, 0x49, 0x78, 0x78, 0x5d, 0x42, 0x27, 0xc, 0xfff1, 0xffd6, 0xffba, 0xffd6,
    0xfff1, 0xc, 0x27, 0x42, 0x5d, 0x78, 0x78, 0x49
};
unsigned short g_hour_sun_angle[25] = {
    0x2d, 0x2d, 0x2d, 0xe1, 0xe1, 0xe1, 0xe1, 0, 0, 0, 0, 0, 0, 0, 0, 0xb4,
    0xb4, 0xb4, 0xb4, 0xb4, 0xb4, 0xb4, 0x2d, 0x2d
};
int g_sky_last_hour = -1;
/* ---- end of module data _DATA */
