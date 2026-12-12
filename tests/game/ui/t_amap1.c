/* Class 2 / 3 unit test (state fixtures, fakes with a call log), CODE.2 (docs/REFACTOR.md, section 5.5): the state side of the
   automap module m106c0: the origin, the table searches, the tile choice, the cell grid, the notes list and the text helpers,
   from the unmodified object build/CODE.2/cc/M106C0.OBJ.  Callees are the generated fakes of tests/unit/t_fk106c0.c (log
   of the calls, hooks for the answers); the module's own data (the cell grid, the notes, the wall tile table, the saved
   fixtures, the live flag) is real; the tables of other modules (fixtures, floor items, monsters, map, party position, level
   header, detect counters) are data stubs set by name.
   automap_centre_on_party   origin = party cell - 24 clamped at -40 (row and column)
   automap_find_fixture_at / automap_find_floor_item_at / automap_find_secret_door_at   next table entry at (x, y) from an index, live or from the saved copy
   automap_find_monster_at   visible and hostile monster at (x, y): the three detection cases (enemies, undead by type flag, line of sight within 10 cells)
   automap_find_ally_at   monster at (x, y) that is a talk target or bystander
   automap_pick_wall_tile   tile from the four neighbours and the cell kind (1 wall, 2 / 4 doors, 3 secret, 5 marked)
   automap_build_cells   the cell grid from the level map (seen / wall / door / mark bits, the sky, the party cell)
   automap_draw_cell   one cell: tile choice, the two sprite colours from the level header, restored afterwards
   automap_notes_tail / automap_notes_size   end of the notes list (records of x, y, length, text)
   automap_note_label_at   the label (A..Z, then AA..) of the note at a cell
   gfx_print_counted / gfx_string_width   text with carriage returns and a length limit, widths
   Per case the read-only functions leave the module's data and bss and all data stubs unchanged (CRC), the writers are
   checked against the objects they may write. */
#include <stdio.h>
#include <string.h>
#include "world.h"
#include "t.h"
/* branch-review: automap_centre_on_party CODE2 (4.S8)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap1.txt
 *   if#1    g_automap_origin_col < -40: not taken centre (party cells -3 .. 87); unreached: taken - the party's cell is >= 0 in the game, so
 *           the origin is >= -24 (the mutant, which always clamps, is killed by centre)
 *   if#2    g_automap_origin_row < -40: not taken centre; unreached: taken - as if#1
 *   mutate-branches: 2 of 2 killed (CONFIG=reference)
 *   4.G3: g_party_x and g_party_y are members of g_world (gw->party_x, gw->party_y; include/c2state.h): no -oa
 *         memory nodes, other registers and addressing; the text is otherwise as the earlier lanes left it, the
 *         branches are those above (rule 2a)
 *   mutate-branches: 2 of 2 killed (CONFIG=modular)
 */
/* branch-review: automap_find_fixture_at CODE2 (4.S8)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap1.txt (find.sN: live=1 the live table, live=0 the saved one)
 *   if#1    g_automap_live: taken find.s* (live=1) find.hand; not taken find.s* (live=0)
 *   loop#1  live table: exit at the count find.s* find.hand (no match); early exit (return k) find.s* find.hand
 *   if#2    FIXTURE_COL(k) == col && FIXTURE_ROW(k) == row: both find.hand find.s*; col only / col differs find.hand (swapped xy)
 *   loop#2  saved table: exit at the count find.s* (live=0); early exit find.s1 find.s2 find.s3 (live=0)
 *   if#3    saved col && row: taken / not taken find.s1 find.s2 find.s3 (live=0)
 *   mutate-branches: 7 of 7 killed (CONFIG=reference)
 */
/* branch-review: automap_find_floor_item_at CODE2 (4.S8)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap1.txt
 *   if#1    g_automap_live: taken find.s* (live=1) find.hand; not taken find.s* (live=0: -1)
 *   loop#1  exit at the count find.s* find.hand; early exit (return k) find.hand find.s1 find.s2 find.s3
 *   if#2    FLOOR_ITEM_COL(k) == col && FLOOR_ITEM_ROW(k) == row: both / col only / neither find.hand find.s*
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 */
/* branch-review: automap_find_secret_door_at CODE2 (4.S8)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap1.txt
 *   loop#1  exit at the count find.s* find.hand; early exit (return k) find.hand find.s1 find.s2 find.s3
 *   if#1    type == 0x54 && col && row: all three find.hand (fixture 0); type differs find.hand (fixture 2, type 0x10); col / row differ find.hand find.s*
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 */
/* branch-review: automap_find_monster_at CODE2 (4.S8)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap1.txt (mon.sN.cC: C % 3 = 0 detect enemies, 1 detect undead, 2 neither; C >= 3 party far)
 *   loop#1  exit at the count mon.s* mon.distance; early exit (return index) mon.s* mon.distance
 *   if#1    !(flags & absent): living mon.s*; absent (1 in 5) mon.s*
 *   if#2    hostile && col && row: all mon.s*; not hostile (type % 3 == 1) mon.s*; col / row differ mon.s* mon.distance
 *   if#3    g_detect_enemies_count: taken mon.s0.c0 mon.s1.c0 mon.s2.c0 mon.s3.c0 mon.s0.c3 mon.s1.c3 mon.s2.c3 mon.s3.c3; not taken mon.s0.c1 mon.s1.c1 mon.s2.c1 mon.s3.c1 mon.s0.c2 mon.s1.c2 mon.s2.c2 mon.s3.c2
 *   if#4    g_detect_undead_count: taken mon.s0.c1 mon.s1.c1 mon.s2.c1 mon.s3.c1 mon.s0.c4 mon.s1.c4 mon.s2.c4 mon.s3.c4; not taken mon.s0.c2 mon.s1.c2 mon.s2.c2 mon.s3.c2 mon.s0.c5 mon.s1.c5 mon.s2.c5 mon.s3.c5 mon.distance
 *   if#5    type flag & undead: set / clear mon.s0.c1 mon.s1.c1 mon.s2.c1 mon.s3.c1 mon.s0.c4 mon.s1.c4 mon.s2.c4 mon.s3.c4 (random flags 0x20 / 0x10)
 *   if#6    in view && |dx| <= 10 && |dy| <= 10: all mon.s0.c2 mon.s1.c2 mon.s2.c2 mon.s3.c2 mon.distance; out of view mon.s0.c2 mon.s1.c2 mon.s2.c2 mon.s3.c2; dx / dy beyond 10 mon.distance mon.s0.c5 mon.s1.c5 mon.s2.c5 mon.s3.c5
 *   if#7    found: taken mon.s* mon.distance; not taken mon.s* mon.distance
 *   mutate-branches: 12 of 12 killed (CONFIG=reference)
 *   4.G3: g_monster_types, g_party_x and g_party_y are members of g_world (gw->monster_types, gw->party_x,
 *         gw->party_y; include/c2state.h): no -oa memory nodes, other registers and addressing; the text is
 *         otherwise as the earlier lanes left it, the branches are those above (rule 2a)
 *   mutate-branches: 11 of 11 killed (CONFIG=modular)
 */
/* branch-review: automap_find_ally_at CODE2 (4.S8)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap1.txt
 *   loop#1  exit at the count mon.s*; early exit (return k) mon.s*
 *   if#1    !(flags & absent): living / absent mon.s*
 *   if#2    talk target || bystander: talk target (type % 5 == 2) mon.s*; bystander only (type % 7 == 3) mon.s*; neither mon.s*
 *   if#3    col && row: both / col only / col differs mon.s*
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 */
/* branch-review: automap_build_cells CODE2 (4.S8)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap1.txt (build.sN: random maps of 3..11 x 3..9 cells, seen / wall / door / mark bits, sky 0xff on odd N)
 *   loop#1  for col: exit at the width build.s*
 *   loop#2  for row: exit at the height build.s*
 *   if#1    party cell (row && col): taken build.s* (one cell each); not taken build.s* (row matches, col differs and the rest)
 *   if#2    sky_set == 0xff (party cell): taken build.s1 build.s3 build.s5 build.s7 build.s9; not taken build.s0 build.s2 build.s4 build.s6 build.s8
 *   if#3    cell->seen: taken / not taken build.s*
 *   if#4    wall && wall_tex0[wall] != 0x93: taken build.s*; no wall build.s*; texture 0x93 build.s*
 *   if#5    mark: taken / not taken build.s*
 *   if#6    door: taken / not taken build.s*
 *   if#7    !level_find_cell_object: taken (no object, (x + y) % 3 != 0) / not taken build.s*
 *   if#8    level_door_open_state == 0x8000: taken (odd cell) / not taken build.s*
 *   if#9    sky_set == 0xff (seen open cell): taken build.s1 build.s3 build.s5 build.s7 build.s9; not taken build.s0 build.s2 build.s4 build.s6 build.s8
 *   if#10   unseen cell->wall: taken / not taken build.s*
 *   if#11   wall_tex0[wall] == 0x93: taken / not taken build.s*
 *   if#12   sky_set == 0xff (unseen 0x93 wall): taken build.s1 build.s3 build.s5 build.s7 build.s9; not taken build.s0 build.s2 build.s4 build.s6 build.s8
 *   if#13   col > 0: taken / not taken (column 0) build.s*
 *   if#14   row > 0 && OPEN_FLOOR(north-west): row 0 / open / not open build.s*
 *   if#15   OPEN_FLOOR(west): taken / not taken build.s*
 *   if#16   row < height - 1 && OPEN_FLOOR(south-west): last row / open / not open build.s*
 *   if#17   row > 0 && OPEN_FLOOR(north): row 0 / open / not open build.s*
 *   if#18   row < height - 1 && OPEN_FLOOR(south): last row / open / not open build.s*
 *   if#19   col < width - 1: taken / not taken (last column) build.s*
 *   if#20   row > 0 && OPEN_FLOOR(north-east): row 0 / open / not open build.s*
 *   if#21   OPEN_FLOOR(east): taken / not taken build.s*
 *   if#22   row < height - 1 && OPEN_FLOOR(south-east): last row / open / not open build.s*
 *   mutate-branches: 41 of 41 killed (CONFIG=reference)
 */
/* branch-review: automap_notes_tail CODE2 (4.S8)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap1.txt
 *   if#1    first record's length != 0: taken notes.k1 .. notes.k6; not taken notes.k0 notes.empty
 *   loop#1  do-while to the zero-length record: one record notes.k1; several notes.k2 .. notes.k6
 *   mutate-branches: 2 of 2 killed (CONFIG=reference)
 */
/* branch-review: automap_draw_cell CODE2 (4.G3)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap1.txt (cell.<class of the cell>)
 *   if#1    tile == AUTOMAP_CLASS_NONE: taken cell.ff (nothing drawn, the colours kept); not taken cell.2e
 *   if#2    tile < AUTOMAP_CLASS_WALL_LIMIT (the wall picker): taken cell.01 cell.1f; not taken cell.20 cell.2e cell.2f
 *   mutate-branches: 2 of 2 killed (CONFIG=reference)
 */
/* covers: automap_centre_on_party automap_find_fixture_at automap_find_floor_item_at automap_find_secret_door_at automap_find_monster_at automap_find_ally_at automap_pick_wall_tile automap_build_cells automap_draw_cell automap_notes_tail automap_notes_size automap_note_label_at gfx_print_counted gfx_string_width */
extern void automap_centre_on_party(void), automap_build_cells(void), automap_draw_cell(int x, int y, int sx, int sy), gfx_print_counted(char *s, int c, int n);
extern int automap_find_fixture_at(int x, int y, int i), automap_find_floor_item_at(int x, int y, int i), automap_find_secret_door_at(int x, int y, int i),
           automap_find_monster_at(int x, int y, int i), automap_find_ally_at(int x, int y, int i), automap_notes_size(void), automap_note_label_at(int x, int y, char *out), gfx_string_width(unsigned char *s, int font);
extern unsigned automap_pick_wall_tile(int p, int x, int y);
extern char *automap_notes_tail(void);
/* module data */
extern unsigned char g_automap_cells[16384]; extern char g_automap_notes[2048]; extern volatile unsigned char g_automap_live; extern P32T(char) g_automap_saved_fixtures;
extern short g_automap_saved_fixture_count, g_automap_width, g_automap_height; extern int g_automap_origin_col, g_automap_origin_row; extern unsigned g_automap_wall_tiles[8];
/* stubs */
extern unsigned char g_fixtures[450 * 0x16], g_floor_items[300 * 0x16], g_monsters[100 * 0x16]; extern unsigned short g_level_map[128 * 128];
extern int g_party_x, g_party_y, g_res_base_hud; extern P32T(char) g_monster_types; extern short g_detect_enemies_count, g_detect_undead_count;
extern unsigned char g_sprite_colour_a, g_sprite_colour_b;
extern unsigned char t_stubdata_lo[], t_stubdata_hi[];
/* fakes (t_fk106c0.c) */
extern char fk_lg[]; extern int fk_len, fk_calls; extern unsigned long fk_crc; extern void fk_reset(void);
extern int (*fk_fn_mon_type_is_hostile)(int, int, int, int, int, int), (*fk_fn_mon_type_is_talk_target)(int, int, int, int, int, int), (*fk_fn_mon_type_is_bystander)(int, int, int, int, int, int);
extern int (*fk_fn_level_find_cell_object)(int, int, int, int, int, int), (*fk_fn_level_door_open_state)(int, int, int, int, int, int), (*fk_fn_text_get_row)(int, int, int, int, int, int);
extern int (*fk_fn_text_get_col)(int, int, int, int, int, int), (*fk_fn_text_char_width)(int, int, int, int, int, int);
extern int fk_ret_text_get_row, fk_ret_text_get_col;

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long snap(const t_span *ex, int n)
{ return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(blo, bhi, ex, n) ^ t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, n); }

static int h_hostile(int t, int b, int c, int d, int e, int f) { return t % 3 != 1; }
static int h_talk(int t, int b, int c, int d, int e, int f) { return t % 5 == 2; }
static int h_by(int t, int b, int c, int d, int e, int f) { return t % 7 == 3; }
static int h_obj(int x, int y, int c, int d, int e, int f) { return (x + y) % 3 == 0 ? 1 : 0; }
static int h_door(int pos, int b, int c, int d, int e, int f) { return pos % 2 ? 0x8000 : 0x0001; }
static int h_cw(int c, int font, int x, int d, int e, int f) { return (c % 5) + font * 2; }

#define FIX(i) (g_fixtures + (i) * 0x16)
static void set_rec(unsigned char *r, int x, int y, unsigned type) { *(short *)(r + 6) = (short)x; *(short *)(r + 2) = (short)y; *(unsigned short *)(r + 14) = (unsigned short)type; }
/* the saved fixture table, with one zeroed record ahead of it: the searches are also called with start index -1 (the
   game never does), and from the saved table that reads record -1 - pinned here instead of whatever the linker put
   ahead of the table (the result depended on the layout of the test program) */
static unsigned char saved_area[0x16 + 40 * 0x16];
#define saved (saved_area + 0x16)

int main(void)
{
    int bad = 0, i, j, k, x, y, n, c, r, seed; unsigned long before, after, crc; t_span ex[8];
    t_check("region m106c0.data known", t_region("m106c0.data", &dlo, &dhi), 1);
    t_check("region m106c0.bss known", t_region("m106c0.bss", &blo, &bhi), 1);
    bhi = (unsigned char *)&g_automap_width + 2;        /* the generated region is 8 bytes longer than the last variable: it would reach the next object (the fakes) */
    t_stub_counting = 1;
    fk_fn_mon_type_is_hostile = h_hostile; fk_fn_mon_type_is_talk_target = h_talk; fk_fn_mon_type_is_bystander = h_by;
    fk_fn_level_find_cell_object = h_obj; fk_fn_level_door_open_state = h_door; fk_fn_text_char_width = h_cw;

    /* ---- automap_centre_on_party */
    ex[0].p = &g_automap_origin_col; ex[0].n = 4; ex[1].p = &g_automap_origin_row; ex[1].n = 4;
    { char w[300]; w[0] = 0; crc = 0;
      for (x = -3; x < 90; x += 3) for (y = -3; y < 90; y += 5) {
          g_party_x = (x << 16) | (x * 977 & 0xffff); g_party_y = (y << 16) | (y * 331 & 0xffff);
          before = snap(ex, 2); automap_centre_on_party(); after = snap(ex, 2); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
          crc = t_crc_long(t_crc_long(crc, g_automap_origin_col), g_automap_origin_row);
          if (y == 7 && x % 9 == 0) sprintf(w + strlen(w), " (%d,%d)>(%d,%d)", x, y, g_automap_origin_col, g_automap_origin_row);
      }
      t_line("centre crc=%08lx samples:%s", crc, w); }

    /* ---- automap_find_fixture_at / automap_find_secret_door_at / automap_find_floor_item_at */
    for (seed = 0; seed < 4; seed++) {
        unsigned long cf = 0, cs = 0, cl = 0, cd = 0; int nf = seed * 7, ns = seed * 5, nl = seed * 6;
        t_seed(seed + 77); memset(g_fixtures, 0, sizeof g_fixtures); memset(saved_area, 0, sizeof saved_area); memset(g_floor_items, 0, sizeof g_floor_items);
        /* lane 5.E: the draws of each record in the order the original compiler evaluates the arguments (right to left) */
        for (i = 0; i < nf; i++) { int ty = t_rand_n(3) ? 0x54 : t_rand_n(0x60), b = (int)t_rand_n(4), a = (int)t_rand_n(4); set_rec(FIX(i), a, b, ty); }
        for (i = 0; i < ns; i++) { int b = (int)t_rand_n(4), a = (int)t_rand_n(4); set_rec(saved + i * 0x16, a, b, 0); }
        for (i = 0; i < nl; i++) { int b = (int)t_rand_n(4), a = (int)t_rand_n(4); set_rec(g_floor_items + i * 0x16, a, b, 0); }
        g_level_header.n_fixtures = (short)nf; g_level_header.n_floor_items = (short)nl; P32_SET(g_automap_saved_fixtures, (char *)saved); g_automap_saved_fixture_count = (short)ns;
        for (c = 0; c < 2; c++) {
            g_automap_live = (unsigned char)c;
            for (x = 0; x < 4; x++) for (y = 0; y < 4; y++) for (i = -1; i <= 8 * seed + 2; i++) {
                before = snap(0, 0);
                r = automap_find_fixture_at(x, y, i); cf = t_crc_long(cf, r);
                r = automap_find_floor_item_at(x, y, i); cl = t_crc_long(cl, r);
                r = automap_find_secret_door_at(x, y, i); cs = t_crc_long(cs, r);
                after = snap(0, 0); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
            }
            t_line("find.s%d live=%d fixtures=%08lx floor=%08lx secret=%08lx", seed, c, cf, cl, cs); cf = cl = cs = 0; (void)cd;
        }
    }
    {   /* a hand-made table: first match and the start index */
        char w[200]; w[0] = 0; g_automap_live = 1; memset(g_fixtures, 0, sizeof g_fixtures); g_level_header.n_fixtures = 6; g_level_header.n_floor_items = 3;
        set_rec(FIX(0), 1, 1, 0x54); set_rec(FIX(1), 2, 1, 0x54); set_rec(FIX(2), 1, 1, 0x10); set_rec(FIX(3), 1, 1, 0x54); set_rec(FIX(4), 1, 2, 0x54); set_rec(FIX(5), 1, 1, 0x54);
        set_rec(g_floor_items, 3, 3, 0); set_rec(g_floor_items + 0x16, 3, 3, 0); set_rec(g_floor_items + 0x2c, 3, 4, 0);
        for (i = 0; i < 7; i++) sprintf(w + strlen(w), " %d/%d/%d", automap_find_fixture_at(1, 1, i), automap_find_secret_door_at(1, 1, i), automap_find_floor_item_at(3, 3, i));
        t_line("find.hand from 0..6 (fixture/secret/floor):%s; swapped xy: %d %d", w, automap_find_fixture_at(2, 1, 0), automap_find_fixture_at(1, 2, 0));
    }

    /* ---- automap_find_monster_at / automap_find_ally_at */
    for (seed = 0; seed < 4; seed++) {
        unsigned long cm = 0, ca = 0; int nm = 10 + seed;
        static unsigned char mtypes[0x60 * 0x45];
        t_seed(seed * 17 + 5); memset(g_monsters, 0, sizeof g_monsters); memset(g_level_map, 0, 64 * 2); memset(mtypes, 0, sizeof mtypes);
        for (i = 0; i < 0x60; i++) *(int *)(mtypes + i * 0x45 + 0x3a) = t_rand_n(2) ? 0x20 : 0x10;
        P32_SET(g_monster_types, (char *)mtypes); g_level_header.n_monsters = (short)nm;
        for (i = 0; i < nm; i++) {
            unsigned char *m = g_monsters + i * 0x16;
            *(short *)(m + 6) = (short)(10 + t_rand_n(4)); *(short *)(m + 2) = (short)(10 + t_rand_n(4));
            m[11] = (unsigned char)(t_rand_n(5) == 0 ? 2 : 0); *(unsigned short *)(m + 12) = (unsigned short)t_rand_n(60); *(unsigned short *)(m + 14) = (unsigned short)t_rand_n(0x60);
        }
        for (i = 0; i < 64; i++) g_level_map[i] = (unsigned short)(t_rand_n(2) ? 0x40 : 0);
        for (c = 0; c < 6; c++) {                        /* detection: enemies / undead / neither, party near or far */
            g_detect_enemies_count = (short)(c % 3 == 0); g_detect_undead_count = (short)(c % 3 == 1);
            g_party_x = (int)(((c >= 3 ? 40 : 12) << 16) | 0x4000); g_party_y = (int)(((c >= 3 ? 30 : 11) << 16) | 0x4000);
            for (x = 9; x <= 14; x++) for (y = 9; y <= 14; y++) for (i = -1; i <= nm + 1; i += 2) {
                before = snap(0, 0);
                r = automap_find_monster_at(x, y, i); cm = t_crc_long(cm, r); r = automap_find_ally_at(x, y, i); ca = t_crc_long(ca, r);
                after = snap(0, 0); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
            }
            t_line("mon.s%d.c%d monster=%08lx ally=%08lx", seed, c, cm, ca); cm = ca = 0;
        }
    }
    {   /* distance limit 10 (inclusive) in both axes, the party cell is the high half of the 16.16 position */
        char w[300]; static unsigned char mtypes[0x60 * 0x45]; w[0] = 0; memset(g_monsters, 0, sizeof g_monsters); P32_SET(g_monster_types, (char *)mtypes);
        g_detect_enemies_count = 0; g_detect_undead_count = 0; g_level_header.n_monsters = 1; g_party_x = 20 << 16; g_party_y = 20 << 16; g_level_map[3] = 0x40;
        *(unsigned short *)(g_monsters + 12) = 3; *(unsigned short *)(g_monsters + 14) = 0; g_monsters[11] = 0;
        for (i = -12; i <= 12; i += 2) { for (j = 9; j <= 11; j++) { *(short *)(g_monsters + 6) = (short)(20 + i); *(short *)(g_monsters + 2) = (short)(20 + (i % 4 ? j : -j));
            sprintf(w + strlen(w), "%d", automap_find_monster_at(20 + i, 20 + (i % 4 ? j : -j), 0) == 0); } sprintf(w + strlen(w), " "); }
        t_line("mon.distance (per dx -12..12 step 2: dy +-9..11) visible:%s", w);
    }

    /* ---- automap_pick_wall_tile: a 5 x 4 grid of random cell values, every position, several grids, widths 1..6 */
    {
        static const unsigned char vals[] = { 0, 1, 2, 3, 4, 5, 6, 0x1f, 0x20, '.', '/', 0x2e, 0x2f, 0xff, 0x80 };
        for (seed = 0; seed < 12; seed++) {
            int w = 1 + seed % 6, h = 1 + (seed * 3) % 5; unsigned long cp = 0; char s[200]; s[0] = 0;
            t_seed(seed + 900); memset(g_automap_cells, 0xff, 64); g_automap_width = (short)w; g_automap_height = (short)h;
            for (i = 0; i < w * h; i++) g_automap_cells[i] = (unsigned char)(seed < 4 ? 1 + t_rand_n(5) : vals[t_rand_n(15)]);
            for (y = 0; y < h; y++) for (x = 0; x < w; x++) {
                before = snap(0, 0); r = (int)automap_pick_wall_tile(y * w + x, x, y); after = snap(0, 0); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
                cp = t_crc_long(cp, r); if (strlen(s) < 150) sprintf(s + strlen(s), " %x", r);
            }
            t_line("tile.s%d %dx%d crc=%08lx tiles:%s", seed, w, h, cp, s);
        }
        /* each kind of the centre cell with each neighbour pattern: 4 neighbours in {wall 1, '/', plain 0x2e} = 81 patterns, kinds 0..6 */
        for (c = 0; c < 7; c++) {
            unsigned long cp = 0; static const unsigned char nb[3] = { 1, '/', 0x2e };
            for (i = 0; i < 81; i++) {
                g_automap_width = 3; g_automap_height = 3; memset(g_automap_cells, 0xff, 16);
                g_automap_cells[4] = (unsigned char)c; g_automap_cells[3] = nb[i % 3]; g_automap_cells[5] = nb[i / 3 % 3]; g_automap_cells[1] = nb[i / 9 % 3]; g_automap_cells[7] = nb[i / 27 % 3];
                r = (int)automap_pick_wall_tile(4, 1, 1); cp = t_crc_long(cp, r);
            }
            t_line("tile.kind%d crc=%08lx", c, cp);
        }
        { char s[200]; s[0] = 0; for (i = 0; i < 8; i++) sprintf(s + strlen(s), " %x", g_automap_wall_tiles[i]); t_line("tile.table%s", s); }
    }

    /* ---- automap_notes_tail / automap_notes_size / automap_note_label_at on lists of notes */
    {
        static const int counts[] = { 0, 1, 2, 5, 26, 27, 60 };
        for (k = 0; k < 7; k++) {
            char *p = g_automap_notes; char lab[2]; unsigned long cl = 0; int found = 0, np = 0; char w[160]; w[0] = 0;
            memset(g_automap_notes, 0, sizeof g_automap_notes); t_seed(k * 3 + 1);
            for (i = 0; i < counts[k]; i++) {
                int len = 1 + (int)t_rand_n(6); *(short *)p = (short)(8 * (int)(i % 5)); *(short *)(p + 2) = (short)(5 * (int)(i % 7) + 1); *(short *)(p + 4) = (short)len;
                for (j = 0; j < len; j++) p[6 + j] = (char)('a' + (i + j) % 26);
                p += 6 + len;
            }
            before = snap(0, 0); r = automap_notes_size(); np = (int)(automap_notes_tail() - g_automap_notes); after = snap(0, 0); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
            for (x = 0; x < 6; x++) for (y = 0; y < 8; y++) {
                lab[0] = lab[1] = '?'; found = automap_note_label_at(x, y, lab); cl = t_crc_long(cl, found * 65536 + (lab[0] & 255) * 256 + (lab[1] & 255));
                if (counts[k] >= 27 && x == 4 && y == 1) sprintf(w, " (4,1)>%d %c%c", found, lab[0], lab[1]);
            }
            t_line("notes.k%d count=%d size=%d tail=%d labels=%08lx%s", k, counts[k], r, np, cl, w);
        }
        /* a corrupt list is read as far as the zero length: first record with length 0 */
        memset(g_automap_notes, 0, sizeof g_automap_notes); t_line("notes.empty size=%d tail=%d", automap_notes_size(), (int)(automap_notes_tail() - g_automap_notes));
    }

    /* ---- gfx_string_width */
    {
        static const char *strs[] = { "", "a", "hello", "ab\rcde", "\r", "x\ry\rzzz", "abc\r" }; char w[200]; w[0] = 0;
        for (i = 0; i < 7; i++) { for (k = 0; k < 3; k++) { before = snap(0, 0); r = gfx_string_width((unsigned char *)strs[i], k); after = snap(0, 0); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); } sprintf(w + strlen(w), " %d", r); } strcat(w, " |"); }
        t_line("width (fonts 0..2) per string:%s null:%d", w, gfx_string_width(0, 1));
    }

    /* ---- gfx_print_counted: the position read first (row, column), newline moves by 12, the characters, the limit and the terminator */
    {
        static const char *strs[] = { "", "ab", "a\rb", "\r\r", "abcdef" }; static const int lim[] = { -1, 0, 1, 2, 3, 9 };
        fk_ret_text_get_row = 40; fk_ret_text_get_col = 7;
        for (i = 0; i < 5; i++) for (k = 0; k < 6; k++) {
            before = snap(0, 0); fk_reset(); gfx_print_counted((char *)strs[i], 3, lim[k]); after = snap(0, 0); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
            t_line("print.%d.lim%d calls=%d log:%s", i, lim[k], fk_calls, fk_lg);
        }
        fk_reset(); gfx_print_counted(0, 3, 5); t_line("print.null log:%s", fk_lg);
    }

    /* ---- automap_build_cells: random maps */
    {
        for (seed = 0; seed < 10; seed++) {
            int w = 3 + seed % 5 * 2, h = 3 + seed % 4 * 2, sky = seed % 2 ? 0xff : 3, px, py; unsigned long cc = 0; char s[200]; s[0] = 0;
            t_seed(seed * 31 + 4); memset(g_automap_cells, 0x77, 400); memset(g_level_map, 0, 64 * 64 * 2);
            g_level_header.width = (short)w; g_level_header.height = (short)h; g_level_header.sky_set = (unsigned char)sky;
            for (i = 0; i < 64; i++) g_level_header.wall_tex0[i] = (short)(t_rand_n(4) == 0 ? 0x93 : 0x40 + (int)i);
            for (i = 0; i < w * h; i++) { unsigned v = t_rand_n(3) ? (t_rand_n(4) ? (t_rand_n(8)) : 0) : t_rand_n(64); if (t_rand_n(3) == 0) v |= 0x80; if (t_rand_n(2)) v |= 0x400; if (t_rand_n(7) == 0) v |= 0x800; if (t_rand_n(5) == 0) v |= 0x40 + 0x300; g_level_map[i] = (unsigned short)v; }
            px = (int)t_rand_n(w); py = (int)t_rand_n(h); g_party_x = (px << 16) | 0x1234; g_party_y = (py << 16) | 0x4321;
            ex[0].p = g_automap_cells; ex[0].n = sizeof g_automap_cells; ex[1].p = &g_automap_width; ex[1].n = 2; ex[2].p = &g_automap_height; ex[2].n = 2;
            before = snap(ex, 3); automap_build_cells(); after = snap(ex, 3); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
            for (y = 0; y < h; y++) for (x = 0; x < w; x++) { cc = t_crc_long(cc, g_automap_cells[y * w + x]); if (y < 3 && strlen(s) < 120) sprintf(s + strlen(s), " %02x", g_automap_cells[y * w + x]); }
            for (i = w * h; i < w * h + 16; i++) if (g_automap_cells[i] != 0x77) bad++;
            t_line("build.s%d %dx%d sky=%x party=%d,%d size=%dx%d crc=%08lx first rows:%s", seed, w, h, sky, px, py, g_automap_width, g_automap_height, cc, s);
        }
    }

    /* ---- automap_draw_cell: tiles >= 0x20 as stored, < 0x20 through the picker, 0xff nothing; the sprite colours */
    {
        static const int cells[] = { 0xff, 0x2e, 0x2f, 1, 2, 3, 4, 5, 0, 6, 0x20, 0x1f };
        g_res_base_hud = 1000; g_automap_width = 4; g_automap_height = 3;
        for (i = 0; i < 128; i++) { g_level_header.unk_20a[i * 2 % 0x80] = (unsigned char)(i * 3 + 1); }
        for (k = 0; k < 12; k++) {
            g_sprite_colour_a = 9; g_sprite_colour_b = 8; memset(g_automap_cells, 1, 16); g_automap_cells[1 * 4 + 2] = (unsigned char)cells[k]; g_automap_cells[1 * 4 + 1] = 0x2e;
            memset(g_level_map, 0, 64); g_level_map[1 * 4 + 2] = (unsigned short)(0xffc0 | (k * 5 % 40));
            ex[0].p = &g_sprite_colour_a; ex[0].n = 1; ex[1].p = &g_sprite_colour_b; ex[1].n = 1;
            fk_reset(); before = snap(ex, 2); automap_draw_cell(2, 1, 100 + k, 50 + k); after = snap(ex, 2); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
            t_line("cell.%02x log:%s colours=%d,%d", cells[k], fk_lg, g_sprite_colour_a, g_sprite_colour_b);
        }
    }
    t_stub_report();
    t_check("property failures", bad, 0);
    return t_done();
}
