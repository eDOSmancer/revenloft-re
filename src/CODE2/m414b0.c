#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
struct SKY **g_sky_sets;
short g_sky_tile_base[10];
/* BSS end */
#include "c2gfx.h"
#include "c2party.h"
#include "c2res.h"
#include "c2view.h"
#include "c2world.h"
/* Sky and lighting of the 3D view: the outdoor sky drawing, the distance shading tables (indoor light level, ambient
   and fog), the party's light boost and the hourly sky update.  A shade table entry (g_shade_table[distance step]) holds
   two shade indices 0..9, the low byte the main one and the high byte the alternate used for dithering.
   Entry points: view_draw_sky, shade_set_ambient, shade_set_boost, sky_hourly_update. */
#define SKY_PIC_SUN  0x18               /* picture id of the first sky object by day (the sun) */
#include "world.h"
struct SKY { short id, ang, w, y; };
extern short g_sky_tile_base[10]; extern struct SKY **g_sky_sets; extern int g_party_facing; extern unsigned char g_shade_level;

extern void srand(unsigned); extern unsigned rand(void); extern int pf_ticks(void);
/* Draws the outdoor sky for sky set sky_set into the top band of the 3D window (rows 4 .. 0x83): first the cloud band, 32
   random tiles from the set's tile base (the tile row depends on the shade level: darker tile rows at levels 9 and
   10, the random sequence seeded from the party facing so it does not flicker), then the sky objects (sun / moon,
   mountains: picture, angle, width, row) placed by the angle relative to the party facing, 3.55 pixels per degree, drawn
   once or wrapped round the 360-degree seam.  The first object (the sun) is shaded by half the shade level, the others
   by the full level (at most 8).  Reseeds the random generator from the tick count and restores the full clip. */
void view_draw_sky(int sky_set)
{
    int i, y, x; struct SKY *objects; int angle, tile_base, shade, picture;
    tile_base = g_sky_tile_base[sky_set];
    objects = g_sky_sets[sky_set];
    gfx_set_clip(4, 0x20, 0x83, 0x11f);
    srand(g_party_facing);
    if (g_shade_level <= 8) {
        for (i = 0; i < 0x20; i++) gfx_draw_res_mono(0, 4, i * 8 + 0x20, (rand() * 7 >> 15) + tile_base, 8, g_shade_level);
    } else if (g_shade_level == 9) {
        for (i = 0; i < 0x20; i++) gfx_draw_res_mono(0, 4, i * 8 + 0x20, tile_base + 8 + (rand() * 7 >> 15), 8, 8);
    } else if (g_shade_level == 10) {
        for (i = 0; i < 0x20; i++) gfx_draw_res_mono(0, 4, i * 8 + 0x20, tile_base + 0x10 + (rand() * 7 >> 15), 8, 8);
    }
    srand(pf_ticks());
    for (i = 0; ; i++) {
        if (i > 0 && !objects[i].id) break;
        shade = g_shade_level;
        if (shade > 8) shade = 8;
        if (i == 0) {
            shade /= 2;
            if (objects[i].id != SKY_PIC_SUN) shade = 0;
        }
        picture = objects[i].id;
        if (picture >= 8) picture += tile_base;
        y = objects[i].y;
        angle = objects[i].ang - g_party_facing;
        angle = (angle * 128 + 0x12) / 0x24;
        x = 0xa0 - angle;
        x -= objects[i].w / 2;
        if (x < 0x120 && objects[i].w + x >= 0x20) gfx_draw_res_mono_clipped(0, y, x, picture, 8, shade);
        else {
            angle = objects[i].ang - g_party_facing + 0x168;
            angle = (angle * 128 + 0x12) / 0x24;
            x = 0xa0 - angle;
            x -= objects[i].w / 2;
            if (x < 0x120 && objects[i].w + x >= 0x20) gfx_draw_res_mono_clipped(0, y, x, picture, 8, shade);
            else {
                angle = objects[i].ang - g_party_facing - 0x168;
                angle = (angle * 128 + 0x12) / 0x24;
                x = 0xa0 - angle;
                x -= objects[i].w / 2;
                gfx_draw_res_mono_clipped(0, y, x, picture, 8, shade);
            }
        }
    }
    gfx_set_clip(0, 0, 0x18f, 0x13f);
}

extern int g_sintab_shade_max, g_sintab_tile_count; extern unsigned char g_shade_level; extern short *g_shade_table; extern unsigned short g_view_far_shade;

/* Builds the shading table for an indoor light level light_level: for each distance step the dithered pair of shade
   indices (brighter near the party, full darkness 8 from the view distance on), and the per-row shade bytes of the
   floor and ceiling for the near half (g_view_row_shade and its mirror).  The far shade is 0x808. */
void shade_build_indoor(int light_level)
{
    int i, view_steps, pair, scale; signed char shade_a, shade_b;
    view_steps = g_sintab_tile_count;
    scale = light_level + 9;
    g_shade_level = light_level;
    for (i = 0; i < g_sintab_shade_max + 1; i++) {
        if (i < view_steps) {
            shade_a = (i * scale + (g_sintab_tile_count >> 1)) / g_sintab_tile_count;
            if (shade_a < 0) shade_a = 0;
            shade_b = shade_a;
            if (shade_a > 9) shade_a = 9;
            if (shade_b > 9) shade_b = 9;
            if (i / (view_steps / (scale * 2)) & 1) shade_b--;
            if (shade_a <= 2) shade_b = shade_a;
            if (shade_a == 8 && shade_b == 9) shade_b = 8;
        } else {
            shade_b = 8;
            shade_a = shade_b;
        }
        pair = shade_b;
        pair <<= 8;
        pair += shade_a;
        g_shade_table[i] = pair;
        if (i < 0x80) {
            if (shade_a > 8) shade_a = 8;
            g_view_row_shade_rev[0x7f - i] = shade_a;
            g_view_row_shade[i] = shade_a;
        }
    }
    g_view_far_shade = 0x808;
}

extern int g_sintab_shade_max, g_sintab_tile_count; extern unsigned char g_shade_level; extern short g_light_level_scale[];
extern short *g_shade_table; extern unsigned short g_view_far_shade; extern signed char g_view_row_shade_rev_mid[], g_view_row_shade_rev[];
/* Builds the distance shading table for light level light_level (0..10, higher is darker) and extra darkness dark (0..8, e.g.
   from a light spell's boost or the party's light): for each distance step the dithered pair of shade indices, with the
   darkness ramping in over the far part of the view, plus the per-row shade bytes of the floor and ceiling.
   Remembers the level in g_shade_level and the shade of the farthest step in g_view_far_shade. */
void shade_build_table(int light_level, int dark)
{
    int i, steps, pair, level_plus1, ramp_len, dark_plus1, darken, ramp_start, ramp_len2; signed char shade_a, shade_b;
    if (dark > 8) dark = 8;
    level_plus1 = light_level + 1;
    steps = g_sintab_shade_max + 1;
    dark_plus1 = dark + 1;
    ramp_len = dark * (g_sintab_tile_count / (10 - dark_plus1));
    ramp_start = g_sintab_tile_count - ramp_len;
    ramp_len2 = g_sintab_shade_max - ramp_start;
    g_shade_level = light_level;
    for (i = 0; i < g_sintab_shade_max + 1; i++) {
        shade_a = ((steps - i + 1) * level_plus1 + (g_sintab_shade_max + 1 >> 1)) / (g_sintab_shade_max + 1);
        if (shade_a < 0) shade_a = 0;
        shade_a = (shade_a * 5 + (g_light_level_scale[light_level] >> 1)) / g_light_level_scale[light_level];
        shade_b = shade_a;
        if (shade_a > 9) shade_a = 9;
        if (shade_b > 9) shade_b = 9;
        if (dark && i) {
            if (i > ramp_start) darken = ((i - ramp_start) * 8 + (ramp_len2 >> 1)) / ramp_len2;
            else darken = 0;
            shade_a -= darken;
            shade_b -= darken;
            if (shade_a < 0) shade_a = 0;
            if (shade_b < 0) shade_b = 0;
        }
        if (i / (steps / (level_plus1 * 2)) & 1) shade_b--;
        if (shade_a <= 2) shade_b = shade_a;
        if (shade_a == 8 && shade_b == 9) shade_b = 8;
        pair = shade_b;
        pair <<= 8;
        pair += shade_a;
        g_shade_table[i] = pair;
        if (shade_a > 8) shade_a = 8;
        if (i >= 0x46 && i < 0xc6) g_view_row_shade_rev_mid[i] = shade_a;
        if (i >= 0x32 && i < 0xb2) g_view_row_shade_rev[0x7f - (i - 0x32)] = shade_a;
    }
    g_view_far_shade = pair;
}

extern int g_sintab_shade_max; extern unsigned char g_shade_level; extern short *g_shade_table; extern unsigned short g_view_far_shade;

/* Builds the shading table for outdoor fog of density density: no fog near the party, solid fog (9) in the far band and a
   linear ramp between (dithered pairs), and the matching shade bytes of the floor and ceiling rows. */
void shade_build_fog(int density)
{
    int level, ramp_unit, i, steps, pair, level_plus1, near_clear, far_solid, ramp_len; signed char shade_a, shade_b;
    level = 3;
    ramp_unit = 4;
    level_plus1 = level + 1;
    steps = g_sintab_shade_max + 1;
    near_clear = ramp_unit * 0x1e + density * 5;
    far_solid = near_clear * 3 - density * 5;
    ramp_len = g_sintab_shade_max + 1 - near_clear - far_solid;
    g_shade_level = level;
    for (i = 0; i < g_sintab_shade_max + 1; i++) {
        if (i < near_clear) shade_a = 0;
        else if (g_sintab_shade_max + 1 - far_solid <= i) shade_a = 9;
        else shade_a = ((i - near_clear) * 8 + 8 + (ramp_len >> 1)) / ramp_len;
        if (shade_a < 0) shade_a = 0;
        shade_b = shade_a;
        if (shade_a > 9) shade_a = 9;
        if (shade_b > 9) shade_b = 9;
        if (i / (steps / (level_plus1 * 2)) & 1) shade_b--;
        if (shade_a <= 2) shade_b = shade_a;
        if (shade_a == 8 && shade_b == 9) shade_b = 8;
        pair = shade_b;
        pair <<= 8;
        pair |= shade_a;
        g_shade_table[i] = pair;
    }
    g_view_far_shade = pair;
    near_clear = level * 5;
    far_solid = near_clear * 3;
    ramp_len = 0x81 - near_clear - far_solid;
    for (i = 0; i < 0x80; i++) {
        if (i < near_clear) shade_a = 0;
        else if (0x81 - far_solid <= i) shade_a = 8;
        else shade_a = ((i - near_clear + 1) * 7 + (ramp_len >> 1)) / ramp_len;
        if (shade_a > 8) shade_a = 8;
        g_view_row_shade[i] = shade_a;
        g_view_row_shade_rev[0x7f - i] = shade_a;
    }
}

extern unsigned char g_party[];
#define g_member0_effects ((unsigned short *)((char *)&g_party + 306)) /* STANDIN: view, g_party + 0x132 */
#define g_member0_flags ((unsigned short *)((char *)&g_party + 16)) /* STANDIN: view, g_party + 0x10 */

/* Returns 8 if a living party member (status below 0x4000) has effect bit 0x2 or 0x400 set (a light), else 0. */
int light_party_boost(void)
{
    int i, boost;
    boost = 0;
    for (i = 0; i < 4; i++) {
        if (*(unsigned short *)((char *)g_member0_flags + i * 0x248) >= 0x4000) continue;
        if (*(unsigned *)((char *)g_member0_effects + i * 0x248) & 0x402) boost = 8;
    }
    return boost;
}

extern int light_party_boost(void); extern void shade_build_table(int, int);

/* Sets the ambient light level (clamped to 0..10) and rebuilds the shading table with the party's light boost plus
   the scripted boost. */
void shade_set_ambient(int level)
{
    g_ambient_level = level;
    if (g_ambient_level > 10) g_ambient_level = 10;
    if (g_ambient_level < 0) g_ambient_level = 0;
    shade_build_table(g_ambient_level, light_party_boost() + g_light_boost);
}

/* Sets the scripted light boost (clamped to 0..8) and rebuilds the shading table. */
void shade_set_boost(int boost)
{
    g_light_boost = boost;
    if (g_light_boost > 8) g_light_boost = 8;
    if (g_light_boost < 0) g_light_boost = 0;
    shade_build_table(g_ambient_level, light_party_boost() + g_light_boost);
}

extern unsigned g_time_of_day; extern int g_sky_last_hour, g_sky_night_picture, g_sky_next_night_picture, g_ambient_level, g_light_boost;

extern short g_hour_darkness[]; extern unsigned short g_hour_sun_angle[], g_hour_sun_row[];
extern int pf_ticks(void), light_party_boost(void); extern void srand(unsigned), shade_build_table(int, int);
/* Hourly update of the sky: wraps the hour in the high word of the game time (0xffff becomes 23, then mod 24) and,
   when the hour changed and the level has a sky, sets the first sky object: by day (light level below 10) the sun
   (picture 0x18), at night the next of eight pictures (cycled each night; the random generator is reseeded from
   the ticks), with the angle and row from the hour tables, then sets the ambient light of the hour and rebuilds the
   shading table. */
void sky_hourly_update(void)
{
    unsigned short *sky_object; unsigned short hour;
    hour = g_time_of_day >> 16;
    if (hour == 0xffff) hour = 0x17;
    hour = hour % 0x18;
    g_time_of_day = ((unsigned)hour << 16) + (g_time_of_day & 0xffff);
    if (hour != g_sky_last_hour) {
        if (B00075618_b1.sky_set != 0xff) {
            sky_object = ((unsigned short **)g_sky_sets)[B00075618_b1.sky_set];
            if (g_hour_darkness[hour] < 10) {
                sky_object[0] = SKY_PIC_SUN;
                g_sky_night_picture = -1;
            } else if (g_sky_night_picture == -1) {
                srand(pf_ticks());
                g_sky_night_picture = g_sky_next_night_picture;
                sky_object[0] = g_sky_night_picture;
                g_sky_next_night_picture = (g_sky_next_night_picture + 1) % 8;
            }
            sky_object[1] = g_hour_sun_angle[hour];
            sky_object[3] = g_hour_sun_row[hour];
            g_ambient_level = g_hour_darkness[hour];
            shade_build_table(g_ambient_level, light_party_boost() + g_light_boost);
        }
        g_sky_last_hour = hour;
    }
}

int g_sky_night_picture = -1;
int g_sky_next_night_picture = 0;
unsigned char g_shade_level = 0;
unsigned char g_shade_pad[3] = { 0x73, 0x74, 0x28 };   /* STANDIN: bytes before the next name: filler bytes that exist only to reproduce the data image */
int g_light_boost = 0;
int g_ambient_level = 0;
short g_hour_darkness[24] = { 10, 10, 10, 10, 10, 10, 10, 9, 8, 7, 5, 4, 2, 1, 0, 1, 2, 4, 5, 7, 8, 9, 10, 10 };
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
