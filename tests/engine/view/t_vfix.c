/* Class 2 unit test, CODE.2: the fixture collector of the 3D view's sprite pass, view_collect_fixtures, from the
   unmodified object of m3ac80 (its predicates fixture_type_is_clickable / fixture_type_is_two_layer,
   view_pick_sprite_frame and view_add_light_source are the real ones).  Fakes: view_project_point and
   view_sprite_screen_box (deterministic functions of the position and the distance, as in t_vcol.c).  Per case: the
   returned count, a CRC of the draw list entries written and of the column records (lights), the number of
   projections and of screen boxes (only the clickable types 0x52, 0x6e, 0x71, 0x91 get one).  The records are random
   (t_rand) but fixed: fixture types drawn from the clickable ones, the two-layer ones (0x3c .. 0x43), the grouped
   pieces (2 .. 31) and others; seen bit, fog limit, distance 0, light, a full draw list (count 399 / 400).
   covers: view_collect_fixtures scene_ops_register */
/* branch-review: view_collect_fixtures CODE2 (4.G4)
 *   source: src/engine/view/sprites.c at phase3; case ids of tests/expected/code2/vfix.txt (100 seeded cases fix.*)
 *   loop#1  i < n_fixtures: exit at the bound fix.*; no early exit
 *   if#1    the cell's in_view bit: seen fix.0; not seen fix.*
 *   if#2    dist != 0 && dist > fog limit: dist fix.0, fog 30 (every 6th seed) fix.6; dist 0 fix.*
 *   if#3    the game's fixture_has_box (clickable types): box fix.0 (box=1); not fix.1 (box=0)
 *   if#4    count != 400: fix.0 (398 -> 399); at 400 fix.9 (398 -> 400)
 *   if#5    the type's light: cols= (column records); no light fix.*
 *   mutate-branches: 11 of 11 killed (CONFIG=reference)
 */
/* branch-review: scene_ops_register CODE2 (4.G4)
 *   source: src/game/level/scene_ops.c at phase3; case ids of tests/expected/code2/vfix.txt
 *   none:   straight-line code (the registration the driver makes first; every fix.* case reads the game's hooks
 *           through it, since lane 4.G4 also the scene description)
 *   mutate-branches: 0 of 0 killed (CONFIG=modular)
 */
#include <stdio.h>
#include <string.h>
#include "world.h"
#include "codes.h"
#include "records.h"
#include "t.h"
struct DE { short column; unsigned short dist; unsigned short image; short idx, kind, order, unk_0c, box_x0, box_x1, box_y0, box_y1; };
struct MO { int row, col; unsigned char unk_8, unk_9, unk_a, unk_b; unsigned short cell, type; short timer, unk_12; unsigned short unk_bits0 : 1, state : 2, face : 3, frame : 3, unk_bits9 : 7; };
extern int view_collect_fixtures(int);
extern unsigned char g_fixtures[], g_view_draw_list[];
extern unsigned short g_level_map[];
extern unsigned char g_view_fog_limit; extern P32T(uchar) g_fixture_types;
extern int g_draw_page, g_party_facing, g_sintab_param3;
extern short g_view_sprite_base[4];
extern struct view_column g_view_columns[256];

/* The CRC of the page's draw list up to two entries behind the count.  At the cap on page 1 (count 400) that window
   ends 44 bytes behind the list: the collector writes entry 400 there, over g_view_group_dir and the first word of
   g_view_group_fixture (the objects behind the list in the module's BSS), and the last 4 bytes of the window lie behind
   g_view_group_fixture, in no object of the module (g_party_prev_row in the program).  Those 4 bytes are not read: in
   a unit test they are whatever object the link puts there, no result of the function (zero in the reference's test;
   lane 4.G3: with scene_ops.c linked directly behind, the first pointer of g_view_scene, an address).  Four zero bytes
   take their place in the CRC, so the lines are those of the reference. */
extern short g_view_group_fixture[10];
static unsigned long list_crc(int count)
{
    static const unsigned char zero[4];
    const unsigned char *p = g_view_draw_list + g_draw_page * DRAW_LIST_PAGE_BYTES;
    const unsigned char *end = (const unsigned char *)g_view_group_fixture + sizeof g_view_group_fixture;
    unsigned n = (unsigned)(count + 2) * 22, over = p + n > end ? (unsigned)(p + n - end) : 0;
    return t_crc(t_crc(0, p, n - over), zero, over);
}

static unsigned nproj, nbox;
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
    d->box_x0 = (short)(d->column - n); d->box_x1 = (short)(d->column + n); d->box_y0 = (short)(d->dist & 0xff); d->box_y1 = (short)((d->dist & 0xff) + 9);
}

static unsigned char ftypes[0xa0 * OBJECT_TYPE_SIZE];

extern void scene_ops_register(void);   /* step 3.9z (modular build only) */
int main(void)
{
    int s, i, n, count, c0; unsigned long crc, ccol, all, tproj = 0, tbox = 0; struct MO *f;
    static const int ty[] = { 0x52, 0x6e, 0x71, 0x91, 0x3c, 0x40, 0x43, 0x44, 2, 3, 4, 7, 31, 32, 0x51, 0x53, 0x90, 0x6d, 0 };
    static const int dirs[] = { 1, 2, 4, 8, 16 };
#ifdef TEST_MODULAR
    scene_ops_register();   /* step 3.9z: the game registers its hooks with the engine at start-up (the reference has them built in) */
#endif
    P32_SET(g_fixture_types, ftypes); all = 0;
    for (s = 0; s < 100; s++) {
        t_seed(9100 + s); memset(g_view_draw_list, 0x5a, 2 * DRAW_LIST_PAGE_BYTES);
        for (i = 0; i < 0xa0; i++) {
            *(unsigned short *)(ftypes + i * OBJECT_TYPE_SIZE) = (unsigned short)t_rand_n(700);
            ftypes[i * OBJECT_TYPE_SIZE + 4] = (unsigned char)dirs[t_rand_n(5)];
            ftypes[i * OBJECT_TYPE_SIZE + 6] = (unsigned char)(t_rand_n(4) ? 0 : 1 + t_rand_n(3));
        }
        for (i = 0; i < 256; i++) { g_view_columns[i].cell = (short)t_rand_n(64); g_view_columns[i].shade = (short)t_rand_n(8); }
        g_draw_page = s & 1; g_view_fog_limit = (unsigned char)(s % 6 == 0 ? 30 : 2); g_party_facing = (int)t_rand_n(360); g_sintab_param3 = (int)t_rand_n(4000);
        for (i = 0; i < 4; i++) g_view_sprite_base[i] = (short)(t_rand_n(50) * (i + 1));
        for (i = 0; i < 64; i++) g_level_map[i] = (unsigned short)((t_rand_n(5) ? 0x40 : 0) | (t_rand_n(0x40) & 0x3f));
        n = 1 + (int)t_rand_n(10); g_level_header.n_fixtures = (short)n; memset(g_fixtures, 0, n * 0x16);
        for (i = 0; i < n; i++) {
            f = (struct MO *)g_fixtures + i;
            f->row = (int)(t_rand_n(0x40) << 16 | t_rand_n(0x10000)); f->col = (int)(t_rand_n(0x20) << 16 | t_rand_n(0x10000));
            f->cell = (unsigned short)t_rand_n(64); f->type = (unsigned short)ty[t_rand_n(sizeof ty / sizeof ty[0])];
            f->state = t_rand_n(4); f->face = t_rand_n(8); f->frame = t_rand_n(8);
        }
        count = s % 9 == 0 ? 398 : (int)t_rand_n(6); c0 = count; nproj = nbox = 0;
        count = view_collect_fixtures(count);
        crc = list_crc(count);
        ccol = t_crc(0, g_view_columns, sizeof g_view_columns);
        t_line("fix.%d n=%d count %d -> %d crc=%08lx cols=%08lx proj=%u box=%u", s, n, c0, count, crc, ccol, nproj, nbox);
        all ^= crc; tproj += nproj; tbox += nbox;
    }
    t_line("all crc=%08lx", all);
    t_check("calls to the fakes happened", tproj != 0 && tbox != 0, 1);
    return t_done();
}
