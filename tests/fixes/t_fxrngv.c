/* Fix test (phase 6, docs/fixes.md FIX_B1122), CODE.2: the 3D view's drawing with the drawing generator - the sprite
   collectors (src/engine/view/sprites.c), the sky (src/engine/view/sky.c) and a whole drawn frame (view_render_scene,
   view_draw_sprites, view_render_finish: src/engine/view/frame.c).  Expected values written by hand
   (tests/expected-fix/code2/fx1122v.txt):
   - mon.* / mis.* / all / lights: the cases of vcol (tests/engine/view/t_vcol.c, the same records, fakes and seeds; the
     seed vcol gives srand goes to the drawing generator as well): the draw list CRCs are vcol's expected values (the
     picture of the default build for the same seed: docs/REFACTOR.md 6.7, 6.C test 3); `next`, the game generator's
     next value, is the first value of a generator freshly seeded with vcol's seed (the collectors drew nothing from
     it and did not reseed it: 6.C test 1) - in vcol it is whatever the tick reseeding left;
   - sky.*: the 32 cloud tiles of view_draw_sky are those the original's code takes from the game generator seeded with
     the facing (the default build: rng_seed(facing), then (rng_next() * 7 >> 15) + the row's tile base for each tile),
     computed here with the game generator as the oracle; the game generator is untouched;
   - frame.*: a frame with a sky and dying monsters (state 3) in view: the game generator's next value is that of a
     fresh seed (6.C test 1: "a drawn frame"). */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "fixes.h"
#include "world.h"
#include "codes.h"
#include "records.h"
#include "t.h"
struct DE { short column; unsigned short dist; unsigned short image; short idx, kind, order, unk_0c, box_x0, box_x1, box_y0, box_y1; };
struct OC { int row, col; unsigned char unk_8, unk_9, unk_a; unsigned char unk_b0 : 1, absent : 1, big : 1, has_frame_table : 1, unk_b4 : 4; unsigned short cell, type; short timer, unk_12; unsigned short unk_bit0 : 1, state : 2, face : 3, frame : 3, unk_bits9 : 5, top : 2; };
struct MO { int row, col; unsigned char unk_8, unk_9, unk_a, unk_b; unsigned short cell, type; short timer, unk_12; unsigned short unk_bits0 : 6, frame : 3, unk_bits9 : 7; };
#pragma pack(1)
struct TY { unsigned char unk_00[0x14]; unsigned short image_base; unsigned char unk_16[2]; unsigned char dir_frames, unk_19, unk_1a, light, unk_1c; unsigned char unk_1d[0xa]; unsigned short unk_27; unsigned char frame_table[0x1c]; };
#pragma pack()
struct SKY { short id, ang, w, y; };
extern int view_collect_monsters(int), view_collect_missiles(int);
extern void view_draw_sky(int), view_render_scene(void), view_draw_sprites(void), view_render_finish(void);
extern void rng_draw_seed(unsigned);
extern unsigned char g_monsters[], g_missiles[], g_view_draw_list[];
extern unsigned short g_level_map[];
extern unsigned char g_view_fog_limit, g_shade_level, g_opt_sky; extern P32T(uchar) g_monster_types; extern P32T(uchar) g_missile_types;
extern int g_draw_page, g_missile_count, g_party_facing, g_sintab_param3;
extern short g_view_sprite_base[4];
extern struct view_column g_view_columns[256];
extern P32SP(SKY) g_sky_sets; extern short g_sky_tile_base[10];
extern short g_view_group_fixture[10];

/* vcol's window of the draw list (its comment: the 4 bytes behind g_view_group_fixture are no result) */
static unsigned long list_crc(int count)
{
    static const unsigned char zero[4];
    const unsigned char *p = g_view_draw_list + g_draw_page * DRAW_LIST_PAGE_BYTES;
    const unsigned char *end = (const unsigned char *)g_view_group_fixture + sizeof g_view_group_fixture;
    unsigned n = (unsigned)(count + 2) * 22, over = p + n > end ? (unsigned)(p + n - end) : 0;
    return t_crc(t_crc(0, p, n - over), zero, over);
}

static unsigned tk, nproj, nbox;
unsigned pf_ticks(void) { return tk; }
void view_project_point(int row, int col, void *e, unsigned short *dist)
{
    struct DE *d = (struct DE *)e; nproj++;
    d->column = (short)((col >> 14) + 40);
    *dist = (unsigned short)((((row >> 16) & 0x3f) * 5 + ((col >> 16) & 0x1f)) & 0xff);
    if (((row >> 16) & 7) == 7) *dist = 0;
}
void view_sprite_screen_box(void *e, int n)
{
    struct DE *d = (struct DE *)e; nbox++;
    d->box_x0 = d->column - n; d->box_x1 = d->column + n; d->box_y0 = d->dist & 0xf; d->box_y1 = (d->dist & 0xf) + 9;
}
/* the sky's drawing calls: the cloud tiles (row 4, 8 pixels wide, columns 0x20 .. 0x118) are recorded in order */
static int cloud[64], ncloud, nmono;
void gfx_draw_res_mono(int a, int b, int c, int d, int e, unsigned char f)
{
    nmono++; (void)a; (void)e; (void)f;
    if (b == 4 && c == 0x20 + ncloud * 8 && ncloud < 64) cloud[ncloud++] = d;
}
void gfx_draw_res_mono_clipped(int a, int b, int c, int d, int e, unsigned char f) { nmono++; (void)a; (void)b; (void)c; (void)d; (void)e; (void)f; }

static struct TY types[0x60]; static unsigned char mtypes[16 * OBJECT_TYPE_SIZE];
static struct SKY s0[] = { { 0x18, 90, 40, 20 }, { 3, 0, 60, 30 }, { 9, 180, 50, 25 }, { 0, 0, 0, 0 } };
static P32S(SKY) sets[1];

extern void scene_ops_register(void);
int main(void)
{
    int s, i, k, n, count, c0, nrand = 0; unsigned long crc, all, lights = 0; struct OC *m; struct MO *q; struct TY *ty;
    static const int dirs[] = { 1, 2, 4, 8, 16 }, flame[] = { 0, 3, 4, 7 }; static const int mt[] = { 0, 1, 2, 5, 8, 0x10, 0x21, 0x51 };
    t_check("fix.B1122 switch on", FIX_B1122, 1);
    t_stub_counting = 1;
    scene_ops_register();
    P32_SET(g_monster_types, (unsigned char *)types); P32_SET(g_missile_types, mtypes);
    all = 0;
    /* ---- vcol's cases */
    for (s = 0; s < 120; s++) {
        t_seed(7000 + s); memset(g_view_draw_list, 0x5a, 2 * DRAW_LIST_PAGE_BYTES);
        memset(types, 0, sizeof types);
        for (i = 0; i < 0x60; i++) {
            ty = types + i; ty->image_base = (unsigned short)(t_rand_n(900)); ty->dir_frames = (unsigned char)dirs[t_rand_n(5)];
            ty->unk_19 = (unsigned char)t_rand_n(4); ty->unk_1a = (unsigned char)t_rand_n(3); ty->unk_1c = (unsigned char)t_rand_n(3);
            ty->light = (unsigned char)(t_rand_n(3) ? 0 : 1 + t_rand_n(5)); ty->unk_27 = (unsigned short)t_rand_n(200);
            for (k = 0; k < 0x1c; k++) ty->frame_table[k] = (unsigned char)t_rand_n(5);
        }
        g_draw_page = s & 1; g_view_fog_limit = (unsigned char)(s % 7 == 0 ? 20 : 2); g_party_facing = (int)t_rand_n(360); g_sintab_param3 = (int)t_rand_n(4000);
        for (k = 0; k < 4; k++) g_view_sprite_base[k] = (short)(t_rand_n(50) * (k + 1));
        for (i = 0; i < 64; i++) g_level_map[i] = (unsigned short)((t_rand_n(5) ? 0x40 : 0) | (t_rand_n(0x40) & 0x3f));
        n = 1 + (int)t_rand_n(8); g_level_header.n_monsters = (short)n; memset(g_monsters, 0, n * 0x16);
        for (i = 0; i < n; i++) {
            m = (struct OC *)g_monsters + i;
            m->row = (int)(t_rand_n(0x40) << 16 | t_rand_n(0x10000)); m->col = (int)(t_rand_n(0x20) << 16 | t_rand_n(0x10000));
            m->absent = t_rand_n(8) == 0; m->big = t_rand_n(3) == 0; m->has_frame_table = t_rand_n(3) == 0;
            m->cell = (unsigned short)t_rand_n(64); m->type = (unsigned short)mt[t_rand_n(8)]; m->state = t_rand_n(4);
            m->face = t_rand_n(8); m->frame = t_rand_n(8); m->top = t_rand_n(4);
        }
        count = s % 5 == 0 ? 398 : (int)t_rand_n(6); c0 = count; tk = 1000 + s * 17; nproj = nbox = 0;
        srand(s * 3 + 1); rng_draw_seed(s * 3 + 1);
        count = view_collect_monsters(count);
        lights = t_crc(lights, g_view_columns, sizeof g_view_columns);
        crc = list_crc(count);
        k = rand(); nrand += k & 1;
        t_line("mon.%d n=%d count %d -> %d crc=%08lx proj=%u box=%u next=%d", s, n, c0, count, crc, nproj, nbox, k);
        all ^= crc;
        n = 1 + (int)t_rand_n(6); g_missile_count = n; memset(g_missiles, 0, n * 0x16); memset(mtypes, 0, sizeof mtypes);
        for (i = 0; i < 16; i++) { *(unsigned short *)(mtypes + i * OBJECT_TYPE_SIZE) = (unsigned short)t_rand_n(300); mtypes[i * OBJECT_TYPE_SIZE + 4] = (unsigned char)(t_rand_n(2) ? 1 : dirs[t_rand_n(5)]);
                                         mtypes[i * OBJECT_TYPE_SIZE + 6] = (unsigned char)(t_rand_n(4) ? 0 : 1 + t_rand_n(4)); }
        for (i = 0; i < n; i++) {
            q = (struct MO *)g_missiles + i;
            q->row = (int)(t_rand_n(0x40) << 16 | t_rand_n(0x10000)); q->col = (int)(t_rand_n(0x20) << 16 | t_rand_n(0x10000));
            q->cell = (unsigned short)t_rand_n(64); q->type = (unsigned short)(t_rand_n(2) ? flame[t_rand_n(4)] : (int)t_rand_n(16)); q->frame = t_rand_n(2) ? 4 : t_rand_n(8);
        }
        count = s % 5 == 1 ? 399 : (int)t_rand_n(4); c0 = count; nproj = 0;
        srand(s * 5 + 2); rng_draw_seed(s * 5 + 2);
        count = view_collect_missiles(count);
        lights = t_crc(lights, g_view_columns, sizeof g_view_columns);
        crc = list_crc(count);
        k = rand(); nrand += k & 1;
        t_line("mis.%d n=%d count %d -> %d crc=%08lx proj=%u next=%d", s, n, c0, count, crc, nproj, k);
        all ^= crc;
    }
    t_line("all crc=%08lx", all);
    t_line("lights crc=%08lx", lights);
    t_check("calls to the fakes happened", nproj != 0 && nrand != 0, 1);

    /* ---- the sky's clouds against the original's code on the game generator */
    {
        static const int facings[] = { 0, 45, 90, 180, 270, 340, 359 }, shades[] = { 0, 5, 8, 9, 10 };
        int f, h, want[32], equal, ok = 0, cases = 0;
        P32_SET(sets[0], s0); P32_SET(g_sky_sets, sets); g_sky_tile_base[0] = 20;
        for (h = 0; h < 5; h++) for (f = 0; f < 7; f++) {
            k = shades[h] <= 8 ? 0 : shades[h] == 9 ? 8 : 0x10;
            srand(facings[f]); for (i = 0; i < 32; i++) want[i] = 20 + k + ((unsigned)rand() * 7 >> 15);
            srand(4242); rng_draw_seed(31337); ncloud = 0; nmono = 0;
            g_party_facing = facings[f]; g_shade_level = (unsigned char)shades[h]; tk = 5000 + f;
            view_draw_sky(0);
            equal = ncloud == 32; for (i = 0; i < 32 && equal; i++) equal = cloud[i] == want[i];
            k = rand(); cases++; ok += equal && k == 26623;   /* 26623: the first value after srand(4242) */
            t_line("sky.%d.%d clouds=%d same as the original's=%d game next=%d", shades[h], facings[f], ncloud, equal, k);
        }
        t_line("sky: %d of %d cases with the original's clouds and the game generator untouched", ok, cases);
        g_shade_level = 0;
    }

    /* ---- a drawn frame: sky, dying monsters (state 3, type 8 in state 3) in view */
    {
        int f;
        P32_SET(sets[0], s0); P32_SET(g_sky_sets, sets); g_sky_tile_base[0] = 20; g_opt_sky = 1;
        g_level_header.sky_set = 0; g_level_header.ceiling_tex = 0; g_level_header.n_fixtures = 0; g_level_header.n_floor_items = 0; g_missile_count = 0;
        for (f = 0; f < 4; f++) {
            t_seed(900 + f); memset(types, 0, sizeof types);
            for (i = 0; i < 0x60; i++) { types[i].image_base = (unsigned short)(t_rand_n(900)); types[i].dir_frames = 1; types[i].unk_1a = (unsigned char)t_rand_n(3); }
            for (i = 0; i < 64; i++) g_level_map[i] = 0x40;
            n = 5; g_level_header.n_monsters = (short)n; memset(g_monsters, 0, n * 0x16);
            for (i = 0; i < n; i++) {
                m = (struct OC *)g_monsters + i;
                m->row = (int)((8 + i) << 16 | 0x8000); m->col = (int)((3 + i) << 16 | 0x8000); m->cell = (unsigned short)(i * 9);
                m->type = (unsigned short)(i == 0 ? 8 : 2 + i); m->state = 3; m->top = 0;
            }
            g_draw_page = f & 1; g_view_fog_limit = 2; g_party_facing = 90 * f; g_shade_level = (unsigned char)(f * 3); tk = 7000 + f; nmono = 0; ncloud = 0;
            srand(1000 + f); rng_draw_seed(77 + f);
            view_render_scene(); view_draw_sprites(); view_render_finish();
            t_line("frame.%d sky tiles=%d game next=%d", f, ncloud, rand());
        }
    }
    return t_done();
}
