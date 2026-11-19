/* @fragment CODE2:m414b0:1 */
#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
struct SKY **g_sky_sets;
short g_sky_tile_base[10];
/* BSS end */
/* @modular CODE2 */
#include "c2gfx.h"
#include "c2party.h"
#include "c2res.h"
#include "c2view.h"
#include "c2world.h"
#include "codes.h"
#include "world.h"
struct SKY { short id, ang, w, y; };
extern short g_sky_tile_base[10]; extern struct SKY **g_sky_sets; extern int g_party_facing; extern unsigned char g_shade_level;
extern int g_sintab_shade_max, g_sintab_tile_count; extern unsigned char g_shade_level; extern short *g_shade_table; extern unsigned short g_view_far_shade;
extern int g_sintab_shade_max, g_sintab_tile_count; extern unsigned char g_shade_level; extern short g_light_level_scale[];
extern short *g_shade_table; extern unsigned short g_view_far_shade; extern signed char g_view_row_shade_rev_mid[], g_view_row_shade_rev[];
extern int g_sintab_shade_max; extern unsigned char g_shade_level; extern short *g_shade_table; extern unsigned short g_view_far_shade;
extern unsigned g_time_of_day; extern int g_sky_last_hour, g_sky_night_picture, g_sky_next_night_picture, g_ambient_level, g_light_boost;
extern short g_hour_darkness[]; extern unsigned short g_hour_sun_angle[], g_hour_sun_row[];
/* @fragment CODE2:m414b0:3 */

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
