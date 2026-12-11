/* Class 2 unit test, CODE.2: the sprite pass of the 3D view, view_draw_sprites (src/engine/view/sprites.c), from the
   unmodified object of m3ac80 (the four collectors, view_pick_sprite_frame, view_add_light_source, the type
   predicates and view_label_row are the real ones, as in t_vcol.c / t_vfix.c).  Fakes: view_project_point and
   view_sprite_screen_box (deterministic functions of the position, as in t_vfix.c), pf_ticks (a counter), and,
   logged with all their arguments: view_draw_walls, view_draw_scaled_sprite, gfx_get_clip (returns 11, 22, 33,
   44), gfx_set_clip, gfx_draw_res_clip.  Per case: the draw counts of both pages, a CRC of both draw lists (the
   list is filled with 0x5a first: the clear of the first 0x1130 bytes of the page shows), the number of logged
   calls, the CRC of the log and its head.  The records are random (t_rand) but fixed: monsters of the hostile
   types (below 0x22), type 8 (two layers), type 0x50, talk targets, with the glow bit (+8 bit 3) and the type's
   no-label bit (+0x31 bit 0) and a vertical offset (type +0x27) above 0x8000; fixtures of the two-layer types
   0x3c .. 0x43 and others; floor items with the big bit (+0x14 bit 9) or not; missiles; Detect Undead / Detect
   Enemies counts 0 / 0, 1 / 0, 0 / 1, 2 / 3; nothing in view (count 0).  The line "draw.all" sums the arms taken.
   covers: view_draw_sprites */
/* branch-review: view_draw_sprites CODE2 (4.S17)
 *   source: src/engine/view/sprites.c at phase3; case ids of tests/expected/code2/vdraw.txt (160 seeded cases, the arms
 *           counted in draw.all: two-layer=, big=, halo=, labels=, clips=, empty=)
 *   if#1    g_view_draw_count[page] != 0: entries drawn draw.0; nothing in view draw.9 draw.19 (empty=17)
 *   if#2    detect undead || enemies (clip widened): undead draw.1, enemies draw.2; neither draw.0 draw.4
 *   loop#1  rank < count: exit at the bound draw.0 (every entry drawn once: list CRC, order); no early exit
 *   loop#2  j < count (the nearest undrawn entry): exit at the bound draw.0; no early exit
 *   if#3    entry->dist < best_dist: a nearer entry draw.0 (draw order in the log); not nearer / drawn draw.4
 *   if#4    kind 0 && type 8 (two layers, sizes scaled): monster type 8 draw.0 draw.5 (940 / 922); kind 0 other type draw.4; kind != 0 draw.2
 *   if#5    kind 1: fixture draw.2; other kinds draw.0
 *   if#6    fixture_type_is_two_layer: second image, cut 0x58 draw.2 draw.3 (two-layer=96); one layer draw.0
 *   if#7    kind 2: floor item draw.0; other kinds draw.2
 *   if#8    the floor item's big bit (+0x14 bit 9): cut 0x3c draw.0 draw.1 (big=75); not big draw.4
 *   if#9    kind 0 (the halo test): monster draw.0; other kinds draw.2
 *   if#10   the glow bit (+8 bit 3): halo at the missile base + 0x41 draw* (halo=59); no glow draw.4
 *   if#11   detect undead || enemies (the label): draw.6 draw.17 (labels=87); neither draw.0
 *   if#12   kind 0: draw.6; other kinds draw.7 (big floor item, no label)
 *   if#13   type < 0x22: draw.6; type 0x22 and above draw* (types 0x22 0x3b 0x48 0x50 0x51)
 *   if#14   enemies || !no-label bit (+0x31 bit 0): enemies draw.6, undead only draw.17; neither (label bit set, undead only) draw.1
 *   if#15   detect undead || enemies (clip restored): draw.1 (setclip(11,33,22,44)); neither draw.0
 *   unreached: best_index unassigned (B631) - every rank finds an undrawn entry below 0x7d00: the projection gives
 *           distances below 0x7d00 (view_project_point, at most 0xff in this test), so the pinned path is not probed
 *   mutate-branches: 24 of 24 killed (CONFIG=reference)
 *   4.G4: the monsters, fixtures, floor items, the monster types and the HUD base read through the scene description
 *           (g_view_scene, registered by scene_ops_register, which the driver calls); the branches are those above
 *   mutate-branches: 21 of 21 killed (CONFIG=modular)
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "world.h"
#include "codes.h"
#include "records.h"
#include "t.h"
struct DE { short column; unsigned short dist; unsigned short image; short idx, kind, order, unk_0c, box_x0, box_x1, box_y0, box_y1; };
struct OC { int row, col; unsigned char unk_8, unk_9, unk_a; unsigned char unk_b0 : 1, absent : 1, big : 1, has_frame_table : 1, unk_b4 : 4; unsigned short cell, type; short timer, unk_12; unsigned short unk_bit0 : 1, state : 2, face : 3, frame : 3, unk_bits9 : 5, top : 2; };
struct MO { int row, col; unsigned char unk_8, unk_9, unk_a, unk_b; unsigned short cell, type; short timer, unk_12; unsigned short unk_bits0 : 1, state : 2, face : 3, frame : 3, unk_bits9 : 7; };
#pragma pack(1)
struct TY { unsigned char unk_00[0x14]; unsigned short image_base; unsigned char unk_16[2]; unsigned char dir_frames, unk_19, unk_1a, light, unk_1c; unsigned char unk_1d[0xa]; unsigned short unk_27; unsigned char frame_table[0x1c]; };
#pragma pack()
extern void view_draw_sprites(void);
extern unsigned char g_monsters[], g_fixtures[], g_floor_items[], g_missiles[], g_view_draw_list[];
extern unsigned short g_level_map[], g_view_draw_count[2];
extern unsigned char g_view_fog_limit; extern P32T(uchar) g_monster_types; extern P32T(uchar) g_missile_types; extern P32T(uchar) g_fixture_types;
extern P32S(item_type) g_item_types;
extern int g_draw_page, g_missile_count, g_party_facing, g_sintab_param3, g_res_base_hud;
extern short g_view_sprite_base[4], g_detect_undead_count, g_detect_enemies_count;
extern struct view_column g_view_columns[256];

static unsigned tk, nlog; static unsigned long lcrc; static char L[400];
static unsigned hits_walls, hits_sprite, hits_label, hits_clip, hits_two, hits_big, hits_halo, hits_empty;
static void R(const char *fmt, int a, int b, int c, int d, int e, int f)
{
    char t[80]; int n = sprintf(t, fmt, a, b, c, d, e, f);
    lcrc = t_crc(lcrc, t, (unsigned)n + 1); nlog++;
    if (strlen(L) + (unsigned)n + 2 < sizeof L) { if (L[0]) strcat(L, " "); strcat(L, t); }
}
unsigned pf_ticks(void) { return tk++; }
void view_project_point(int row, int col, void *e, unsigned short *dist)
{
    struct DE *d = (struct DE *)e;
    d->column = (short)((col >> 14) + 40);
    *dist = (unsigned short)((((row >> 16) & 0x3f) * 5 + ((col >> 16) & 0x1f)) & 0xff);
    if (((row >> 16) & 7) == 7) *dist = 0;
}
void view_sprite_screen_box(void *e, int n)
{
    struct DE *d = (struct DE *)e;
    d->box_x0 = (short)(d->column - n); d->box_x1 = (short)(d->column + n); d->box_y0 = (short)(d->dist & 0xff); d->box_y1 = (short)((d->dist & 0xff) + 9);
}
void view_draw_walls(void) { hits_walls++; R("walls", 0, 0, 0, 0, 0, 0); }
void view_draw_scaled_sprite(int col, int pic, int size, int shade_add, int cut, int depth)
{
    hits_sprite++; hits_two += cut == 0x58; hits_big += cut == 0x3c; hits_halo += pic == g_view_sprite_base[3] + 0x41;
    R("spr(%d,%d,%d,%d,%d,%d)", col, pic, size, shade_add, cut, depth);
}
void gfx_get_clip(void *p) { int *r = (int *)p; r[0] = 11; r[1] = 22; r[2] = 33; r[3] = 44; R("getclip", 0, 0, 0, 0, 0, 0); }
void gfx_set_clip(int a, int b, int c, int d) { hits_clip++; R("setclip(%d,%d,%d,%d)", a, b, c, d, 0, 0); }
int gfx_draw_res_clip(int a, int b, int c, int d, int e) { hits_label++; R("label(%d,%d,%d,%d,%d)", a, b, c, d, e, 0); return 0; }

static struct TY types[0x60]; static unsigned char mtypes[16 * OBJECT_TYPE_SIZE], ftypes[0xa0 * OBJECT_TYPE_SIZE], itypes[0x40 * ITEM_TYPE_SIZE];

extern void scene_ops_register(void);   /* step 3.9z (modular build only) */
int main(void)
{
    static const int dirs[] = { 1, 2, 4, 8, 16 }, mt[] = { 0, 2, 8, 8, 0x10, 0x21, 0x22, 0x3b, 0x48, 0x50, 0x51 };
    static const int fty[] = { 0x3c, 0x40, 0x43, 0x3b, 0x44, 0x52, 2, 5, 31, 0x90 };
    static const int du[4] = { 0, 1, 0, 2 }, de[4] = { 0, 0, 1, 3 };
    int s, i, k, n; unsigned long all = 0, crc; struct OC *m; struct MO *q; struct TY *ty;
#ifdef TEST_MODULAR
    scene_ops_register();
#endif
    P32_SET(g_monster_types, (unsigned char *)types); P32_SET(g_missile_types, mtypes); P32_SET(g_fixture_types, ftypes); P32_SET(g_item_types, (struct item_type *)itypes);
    for (s = 0; s < 160; s++) {
        t_seed(7300 + s); memset(g_view_draw_list, 0x5a, 2 * DRAW_LIST_PAGE_BYTES); g_view_draw_count[0] = g_view_draw_count[1] = 0x77;
        for (i = 0; i < 0x60; i++) {
            ty = types + i; memset(ty, 0, sizeof *ty);
            ty->image_base = (unsigned short)t_rand_n(900); ty->dir_frames = (unsigned char)dirs[t_rand_n(5)];
            ty->unk_19 = (unsigned char)t_rand_n(4); ty->unk_1a = (unsigned char)t_rand_n(3); ty->unk_1c = (unsigned char)t_rand_n(3);
            ty->light = (unsigned char)(t_rand_n(4) ? 0 : 1 + t_rand_n(3)); ty->unk_27 = (unsigned short)(t_rand_n(3) ? t_rand_n(200) : 0xff00 + t_rand_n(0x100));
            for (k = 0; k < 0x1c; k++) ty->frame_table[k] = (unsigned char)t_rand_n(5);
            k = (int)t_rand_n(3);                 /* lane 5.E: the high bits drawn first, as the original compiler does */
            ty->frame_table[8] = (unsigned char)(t_rand_n(2) | (k << 1));   /* +0x31: bit 0 no label */
        }
        for (i = 0; i < 16; i++) { *(unsigned short *)(mtypes + i * OBJECT_TYPE_SIZE) = (unsigned short)t_rand_n(300); mtypes[i * OBJECT_TYPE_SIZE + 4] = 1; mtypes[i * OBJECT_TYPE_SIZE + 6] = 0; }
        for (i = 0; i < 0xa0; i++) { *(unsigned short *)(ftypes + i * OBJECT_TYPE_SIZE) = (unsigned short)t_rand_n(700); ftypes[i * OBJECT_TYPE_SIZE + 4] = (unsigned char)dirs[t_rand_n(5)]; ftypes[i * OBJECT_TYPE_SIZE + 6] = 0; }
        for (i = 0; i < 0x40; i++) { *(short *)(itypes + i * ITEM_TYPE_SIZE + 0x28) = (short)t_rand_n(500); itypes[i * ITEM_TYPE_SIZE + 0x2a] = 1; itypes[i * ITEM_TYPE_SIZE + 0x2b] = 0; }
        for (i = 0; i < 256; i++) { g_view_columns[i].cell = (short)t_rand_n(64); g_view_columns[i].shade = (short)t_rand_n(8); }
        g_draw_page = s & 1; g_view_fog_limit = 2; g_party_facing = (int)t_rand_n(360); g_sintab_param3 = (int)t_rand_n(4000); g_res_base_hud = 3000 + s;
        for (k = 0; k < 4; k++) g_view_sprite_base[k] = (short)(t_rand_n(50) * (k + 1) + 100 * k);
        g_detect_undead_count = (short)du[s % 4]; g_detect_enemies_count = (short)de[s % 4];
        for (i = 0; i < 64; i++) g_level_map[i] = (unsigned short)((s % 10 == 9 ? 0 : t_rand_n(3) ? 0x40 : 0) | (t_rand_n(0x40) & 0x3f));
        n = (int)t_rand_n(7); g_level_header.n_monsters = (short)n; memset(g_monsters, 0, 8 * 0x16);
        for (i = 0; i < n; i++) {
            m = (struct OC *)g_monsters + i;
            m->row = (int)(t_rand_n(0x40) << 16 | t_rand_n(0x10000)); m->col = (int)(t_rand_n(0x20) << 16 | t_rand_n(0x10000));
            m->unk_8 = (unsigned char)(t_rand_n(3) ? 0 : 8); m->absent = t_rand_n(10) == 0; m->has_frame_table = t_rand_n(3) == 0;
            m->cell = (unsigned short)t_rand_n(64); m->type = (unsigned short)mt[t_rand_n(sizeof mt / sizeof mt[0])]; m->state = t_rand_n(3);
            m->face = t_rand_n(8); m->frame = t_rand_n(4); m->top = t_rand_n(3);
        }
        n = (int)t_rand_n(5); g_level_header.n_fixtures = (short)n; memset(g_fixtures, 0, 8 * 0x16);
        for (i = 0; i < n; i++) {
            q = (struct MO *)g_fixtures + i;
            q->row = (int)(t_rand_n(0x40) << 16 | t_rand_n(0x10000)); q->col = (int)(t_rand_n(0x20) << 16 | t_rand_n(0x10000));
            q->cell = (unsigned short)t_rand_n(64); q->type = (unsigned short)fty[t_rand_n(sizeof fty / sizeof fty[0])]; q->state = t_rand_n(4); q->face = t_rand_n(8); q->frame = t_rand_n(4);
        }
        n = (int)t_rand_n(5); g_level_header.n_floor_items = (short)n; memset(g_floor_items, 0, 8 * 0x16);
        for (i = 0; i < n; i++) {
            q = (struct MO *)g_floor_items + i;
            q->row = (int)(t_rand_n(0x40) << 16 | t_rand_n(0x10000)); q->col = (int)(t_rand_n(0x20) << 16 | t_rand_n(0x10000));
            q->cell = (unsigned short)t_rand_n(64); q->type = (unsigned short)t_rand_n(0x40); q->face = t_rand_n(8); q->frame = t_rand_n(2);
            q->unk_bits9 = t_rand_n(4);                                                     /* bit 9 of the state word: big */
        }
        n = (int)t_rand_n(4); g_missile_count = n; memset(g_missiles, 0, 8 * 0x16);
        for (i = 0; i < n; i++) {
            q = (struct MO *)g_missiles + i;
            q->row = (int)(t_rand_n(0x40) << 16 | t_rand_n(0x10000)); q->col = (int)(t_rand_n(0x20) << 16 | t_rand_n(0x10000));
            q->cell = (unsigned short)t_rand_n(64); q->type = (unsigned short)(5 + t_rand_n(10)); q->face = t_rand_n(8);
        }
        tk = 1000 + s; srand(s + 11); L[0] = 0; nlog = 0; lcrc = 0;
        view_draw_sprites();
        crc = t_crc(0, g_view_draw_list, 2 * DRAW_LIST_PAGE_BYTES);
        t_line("draw.%d detect=%d,%d counts=%d,%d list=%08lx calls=%u log=%08lx head:%.160s", s, g_detect_undead_count, g_detect_enemies_count,
               g_view_draw_count[0], g_view_draw_count[1], crc, nlog, lcrc, L);
        all ^= crc ^ lcrc; hits_empty += g_view_draw_count[g_draw_page] == 0;
    }
    t_line("draw.all crc=%08lx walls=%u sprites=%u two-layer=%u big=%u halo=%u labels=%u clips=%u empty=%u", all, hits_walls, hits_sprite, hits_two, hits_big, hits_halo,
           hits_label, hits_clip, hits_empty);
    t_check("every arm of the fakes reached", hits_walls == 160 && hits_sprite != 0 && hits_label != 0 && hits_clip != 0, 1);
    return t_done();
}
