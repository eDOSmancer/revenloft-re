/* Class 2 unit test, CODE.2: the sprite collectors of the 3D view that draw from the random generator,
   view_collect_monsters (a monster in state 3 picks its frame from a generator seeded with the monster number and
   then reseeds it from the tick count; type 8 has frames at random) and view_collect_missiles (flame missiles flicker
   between three images), from the unmodified object of m3ac80 (view_pick_sprite_frame and view_add_light_source
   are the real ones).  Fakes: view_project_point and view_sprite_screen_box (deterministic functions of the position
   and the distance), pf_ticks (a counter).  Per case: the returned count, a CRC of the draw list entries written,
   and the generator's next value, which pins how many values were drawn and the final reseeding.  The records are
   random (t_rand) but fixed: the cases are the input space of the original (types, states, frames, seen bit, fog). */
/* branch-review: view_collect_monsters CODE2 (4.G4)
 *   source: src/engine/view/sprites.c at phase3; case ids of tests/expected/code2/vcol.txt (120 seeded cases mon.*, a CRC
 *           of the draw list and the generator's next value each; the lights in `lights`)
 *   loop#1  i < n_monsters: exit at the bound mon.*; no early exit
 *   if#1    the record's absent bit (first test): skipped mon.* (absent 1 in 8); present mon.0
 *   if#2    the cell's in_view bit: seen mon.0; not seen mon.5 (proj=0)
 *   if#3    absent (second test, the same bit): not taken mon.0; unreached: taken - the first test already skipped
 *           the record with the same bit set (the jump is killed: inverted, every present monster is skipped)
 *   if#4    type 8: mon.* (type 8 one of 8 types); other types mon.0
 *   if#5    top == 3 (type 8): mon.*; the switch otherwise mon.*
 *   case#1  state 3 (type 8, random frame): mon.* (next= pins the draw)
 *   case#2  state 1: mon.*
 *   case#3  state 2: mon.*
 *   case#4  state 0: mon.*
 *   if#6    state 3 (other types: reseeded from the monster number, then the ticks): mon.* (next=); not mon.0
 *   if#7    state 1 / 2: mon.*; state 0 mon.*
 *   if#8    has_frame_table: mon.*; not mon.*
 *   if#9    big: mon.*; not mon.*
 *   if#10   type 0x51 (big): mon.*; other big types mon.*
 *   if#11   dist > fog limit: mon.0; not (fog 20 every 7th seed) mon.7 mon.14
 *   if#12   dist != 0: mon.0; dist 0 (row & 7 == 7) mon.*
 *   if#13   count != 400: mon.0 (398 -> 400); at 400 (stays) mon.0
 *   if#14   state != 3 (frame by angle): mon.*; state 3 mon.*
 *   if#15   the type's light: lights (column records); no light mon.*
 *   mutate-branches: 20 of 20 killed (CONFIG=reference)
 *   cases added: lights (4.G4)
 */
/* branch-review: view_collect_missiles CODE2 (4.G4)
 *   source: src/engine/view/sprites.c at phase3; case ids of tests/expected/code2/vcol.txt (120 seeded cases mis.*)
 *   loop#1  i < g_missile_count: exit at the bound mis.*; no early exit
 *   if#1    the cell's in_view bit: seen mis.1; not seen mis.*
 *   if#2    dist != 0 && dist > fog limit: dist mis.1, fog (every 7th seed) mis.7; dist 0 mis.*
 *   if#3    count != 400: mis.1 (399 -> 400); at 400 mis.1
 *   if#4    type 0 || 3 || 4 || 7 (flames): one operand per type mis.* (flame types drawn half the time); other types mis.*
 *   if#5    the image is the flame base + 4: mis.* (frame 4 half the time); other frames mis.*
 *   if#6    the generator's value > 5 (switch to + 8 / + 9): mis.* (next= pins the draws); not mis.*
 *   if#7    the type's light: lights; no light mis.*
 *   mutate-branches: 12 of 12 killed (CONFIG=reference)
 *   cases added: lights (4.G4)
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "world.h"
#include "codes.h"
#include "records.h"
#include "t.h"
/* covers: view_collect_monsters view_collect_missiles */
struct DE { short column; unsigned short dist; unsigned short image; short idx, kind, order, unk_0c, box_x0, box_x1, box_y0, box_y1; };
struct OC { int row, col; unsigned char unk_8, unk_9, unk_a; unsigned char unk_b0 : 1, absent : 1, big : 1, has_frame_table : 1, unk_b4 : 4; unsigned short cell, type; short timer, unk_12; unsigned short unk_bit0 : 1, state : 2, face : 3, frame : 3, unk_bits9 : 5, top : 2; };
struct MO { int row, col; unsigned char unk_8, unk_9, unk_a, unk_b; unsigned short cell, type; short timer, unk_12; unsigned short unk_bits0 : 6, frame : 3, unk_bits9 : 7; };
#pragma pack(1)
struct TY { unsigned char unk_00[0x14]; unsigned short image_base; unsigned char unk_16[2]; unsigned char dir_frames, unk_19, unk_1a, light, unk_1c; unsigned char unk_1d[0xa]; unsigned short unk_27; unsigned char frame_table[0x1c]; };
#pragma pack()
extern int view_collect_monsters(int), view_collect_missiles(int);
extern unsigned char g_monsters[], g_missiles[], g_view_draw_list[];
extern unsigned short g_level_map[];
extern unsigned char g_view_fog_limit; extern P32T(uchar) g_monster_types; extern P32T(uchar) g_missile_types;
extern int g_draw_page, g_missile_count, g_party_facing, g_sintab_param3;
extern short g_view_sprite_base[4];
extern struct view_column g_view_columns[256];   /* lane 4.G4: the lights (view_add_light_source) */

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

static unsigned tk, nproj, nbox;
unsigned pf_ticks(void) { return tk; }
void view_project_point(int row, int col, void *e, unsigned short *dist)
{
    struct DE *d = (struct DE *)e; nproj++;
    d->column = (short)((col >> 14) + 40);
    *dist = (unsigned short)((((row >> 16) & 0x3f) * 5 + ((col >> 16) & 0x1f)) & 0xff);
    if (((row >> 16) & 7) == 7) *dist = 0;                       /* behind the party / not visible */
}
void view_sprite_screen_box(void *e, int n)
{
    struct DE *d = (struct DE *)e; nbox++;
    d->box_x0 = d->column - n; d->box_x1 = d->column + n; d->box_y0 = d->dist & 0xf; d->box_y1 = (d->dist & 0xf) + 9;
}

static struct TY types[0x60]; static unsigned char mtypes[16 * OBJECT_TYPE_SIZE];

extern void scene_ops_register(void);   /* step 3.9z (modular build only) */
int main(void)
{
    int s, i, k, n, count, c0, nrand = 0; unsigned long crc, all, lights = 0; struct OC *m; struct MO *q; struct TY *ty;
    static const int dirs[] = { 1, 2, 4, 8, 16 }, flame[] = { 0, 3, 4, 7 }; static const int mt[] = { 0, 1, 2, 5, 8, 0x10, 0x21, 0x51 };
#ifdef TEST_MODULAR
    scene_ops_register();   /* the game registers its scene with the engine at start-up (lane 4.G4: also the scene description) */
#endif
    P32_SET(g_monster_types, (unsigned char *)types); P32_SET(g_missile_types, mtypes);
    all = 0;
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
        /* monsters */
        n = 1 + (int)t_rand_n(8); g_level_header.n_monsters = (short)n; memset(g_monsters, 0, n * 0x16);
        for (i = 0; i < n; i++) {
            m = (struct OC *)g_monsters + i;
            m->row = (int)(t_rand_n(0x40) << 16 | t_rand_n(0x10000)); m->col = (int)(t_rand_n(0x20) << 16 | t_rand_n(0x10000));
            m->absent = t_rand_n(8) == 0; m->big = t_rand_n(3) == 0; m->has_frame_table = t_rand_n(3) == 0;
            m->cell = (unsigned short)t_rand_n(64); m->type = (unsigned short)mt[t_rand_n(8)]; m->state = t_rand_n(4);
            m->face = t_rand_n(8); m->frame = t_rand_n(8); m->top = t_rand_n(4);
        }
        count = s % 5 == 0 ? 398 : (int)t_rand_n(6); c0 = count; tk = 1000 + s * 17; nproj = nbox = 0;
        srand(s * 3 + 1);
        count = view_collect_monsters(count);
        lights = t_crc(lights, g_view_columns, sizeof g_view_columns);
        crc = list_crc(count);
        k = rand(); nrand += k & 1;
        t_line("mon.%d n=%d count %d -> %d crc=%08lx proj=%u box=%u next=%d", s, n, c0, count, crc, nproj, nbox, k);
        all ^= crc;
        /* missiles */
        n = 1 + (int)t_rand_n(6); g_missile_count = n; memset(g_missiles, 0, n * 0x16); memset(mtypes, 0, sizeof mtypes);
        for (i = 0; i < 16; i++) { *(unsigned short *)(mtypes + i * OBJECT_TYPE_SIZE) = (unsigned short)t_rand_n(300); mtypes[i * OBJECT_TYPE_SIZE + 4] = (unsigned char)(t_rand_n(2) ? 1 : dirs[t_rand_n(5)]);
                                         mtypes[i * OBJECT_TYPE_SIZE + 6] = (unsigned char)(t_rand_n(4) ? 0 : 1 + t_rand_n(4)); }
        for (i = 0; i < n; i++) {
            q = (struct MO *)g_missiles + i;
            q->row = (int)(t_rand_n(0x40) << 16 | t_rand_n(0x10000)); q->col = (int)(t_rand_n(0x20) << 16 | t_rand_n(0x10000));
            q->cell = (unsigned short)t_rand_n(64); q->type = (unsigned short)(t_rand_n(2) ? flame[t_rand_n(4)] : (int)t_rand_n(16)); q->frame = t_rand_n(2) ? 4 : t_rand_n(8);
        }
        count = s % 5 == 1 ? 399 : (int)t_rand_n(4); c0 = count; nproj = 0;
        srand(s * 5 + 2);
        count = view_collect_missiles(count);
        lights = t_crc(lights, g_view_columns, sizeof g_view_columns);
        crc = list_crc(count);
        k = rand(); nrand += k & 1;
        t_line("mis.%d n=%d count %d -> %d crc=%08lx proj=%u next=%d", s, n, c0, count, crc, nproj, k);
        all ^= crc;
    }
    t_line("all crc=%08lx", all);
    t_line("lights crc=%08lx", lights);   /* lane 4.G4: the column records the monsters' and missiles' lights wrote */
    t_check("calls to the fakes happened", nproj != 0 && nrand != 0, 1);
    return t_done();
}
