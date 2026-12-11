/* Class 3 unit test (call-log fakes), CODE.2 (docs/REFACTOR.md, section 5.5): the automap drawing of module m106c0 from the unmodified
   object build/CODE.2/cc/M106C0.OBJ, the second part after t_amap1 (same fakes, tests/unit/t_fk106c0.c, same real tables: the
   cell grid, the notes, the saved fixtures; the fixture, floor item and monster tables, the level map and the party position are
   data stubs set by field).  Everything the functions draw is logged by the fakes.
   automap_draw_overlay_frame / automap_draw_backdrop  fixed sequences, both draw pages
   automap_draw_facing_marker  the party marker: the step vector (hook) times 8 added to the position, drawn only inside 0..0x18f
   automap_draw_notes  the note records inside the window (x, y, length, text with carriage returns), several windows
   automap_draw_cell_objects  fixtures (live and saved table: the sprite choice by the type), floor items, secret doors, allies, monsters, the party
   automap_redraw_window  cells outside the map skipped, notes on / off, the title (read once), the frame
   Per case the functions leave the module's data and bss and all data stubs unchanged (CRC), without the objects they may write. */
#include <stdio.h>
#include <string.h>
#include "world.h"
#include "t.h"
/* branch-review: automap_draw_cell_objects CODE2 (4.S8)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap2.txt (objects.K: live = K bit 1, cell hidden = K bit 0;
 *           live fixtures 0x3c 0x43 0xad 0x50 0x54, saved fixtures 0x3c 0x44 0x54, one floor item, monsters of types 0 2 3; K = 6 detect enemies, K = 7 party elsewhere)
 *   if#1    cell class != 0xff: taken objects.0 objects.2 objects.4 objects.6; not taken objects.1 objects.3 objects.5 objects.7
 *   loop#1  fixtures: exit when the lookup gives -1 objects.0 objects.2 (5 live / 3 saved fixtures drawn first)
 *   if#2    g_automap_live (fixture): live objects.2 objects.6; saved objects.0 objects.4
 *   if#3    live type >= 0x3c && <= 0x43: both 0x3c 0x43 objects.2; below 0xad 0x50 0x54 fail the upper bound; lower bound: no live type below 0x3c - the mutant is killed (objects.2)
 *   if#4    live type == 0xad: taken objects.2 (fixture 2); not taken objects.2 (0x50, 0x54)
 *   if#5    saved type >= 0x3c && <= 0x43: taken objects.0 (0x3c); upper bound fails objects.0 (0x44, 0x54)
 *   if#6    saved level, live table's type == 0xad (B031): taken objects.0 (index 2: live fixture 2 is 0xad); not taken objects.0 (index 1: 0x43)
 *   if#7    g_automap_live (floor items): taken objects.2 objects.6; not taken objects.0 objects.4
 *   loop#2  floor items: one item drawn, exit at -1 objects.2 objects.6
 *   if#8    g_automap_live (secret doors): taken objects.2 objects.6; not taken objects.0 objects.4
 *   if#9    first secret door != -1: taken objects.2 objects.6 (fixture 4, type 0x54); not taken: every live case has it - the mutant (no secret door drawn) is killed (objects.2)
 *   loop#3  do (secret doors): one door objects.2
 *   loop#4  while (next secret door != -1): exit after the first objects.2 objects.6
 *   loop#5  allies: monster 1 (type 2, a talk target) drawn, exit at -1 objects.0 objects.2
 *   if#10   g_automap_live (monsters): taken objects.2 objects.3 objects.6 objects.7; not taken objects.0 objects.1
 *   loop#6  monsters: monsters 0 2 3 drawn, exit at -1 objects.3 objects.2
 *   if#11   live && party col == col && party row == row: all objects.2 objects.3 objects.6; party elsewhere objects.7; not live objects.0
 *   mutate-branches: 24 of 24 killed (CONFIG=reference)
 *   4.G3: the code as lane 4.S8 left it (rule 2a): the two fixture arms (if#2 .. if#6) are one loop whose table a conditional
 *         expression chooses, with the type tests if#3 / if#5 as one and the 0xad test (if#4 / if#6, B031) on the live table
 *         for both; the secret doors (if#9, loop#3, loop#4) are one for loop; the other branches as above, with the same
 *         cases.  g_res_base_hud is a member of g_world_data (gd->res_base_hud; include/c2state.h): no -oa memory node
 *   cond#1  g_automap_live ? &g_fixtures[k] : &saved[k] (4.G3): live objects.2 objects.6; saved objects.0 objects.4
 *   mutate-branches: 21 of 21 killed (CONFIG=modular)
 *   4.G3: (the second change) g_fixtures, g_party_x and g_party_y are members of g_world (gw->fixtures, gw->party_x,
 *         gw->party_y; include/c2state.h): no -oa memory nodes, other registers and addressing; the text is
 *         otherwise as the g_world_data change left it, the branches are those above (rule 2a)
 *   mutate-branches: 21 of 21 killed (CONFIG=modular; the code after the g_world_data change)
 */
/* branch-review: automap_draw_facing_marker CODE2 (4.V4)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap2.txt (marker.N: row N of ang / px / py in t_amap2.c; the step vector of the
 *   fake: dx = (90 - facing) * 0x300, dy = (facing - 180) * 0x400, eight steps added)
 *   loop#1  for (k = 0; k < 8; k++): exit at the bound marker.0 .. marker.9 marker2.*; no early exit
 *   if#1    px.h.hi >= 0 && py.h.hi >= 0 && px.h.hi <= 0x18f: all true marker.0 marker.2 marker.3 (390, 383: inside); px < 0 marker2.0 (2 - 8);
 *           py < 0 marker.1 marker.4 marker.6; px > 0x18f marker2.1 (395 + 8)
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 *   cases added: marker2.0 marker2.1 (4.V4)
 */
/* covers: automap_draw_overlay_frame automap_draw_backdrop automap_draw_facing_marker automap_draw_notes automap_draw_cell_objects automap_redraw_window */
extern void automap_draw_overlay_frame(void), automap_draw_backdrop(void), automap_draw_facing_marker(int x, int y), automap_draw_notes(int a, int b), automap_draw_cell_objects(int x, int y, int px, int py),
            automap_redraw_window(int x0, int y0, int w, int h, int t);
extern unsigned char g_automap_cells[16384]; extern char g_automap_notes[2048]; extern volatile unsigned char g_automap_live, g_automap_show_notes; extern P32T(char) g_automap_saved_fixtures; extern unsigned char g_automap_title[52];
extern short g_automap_saved_fixture_count, g_automap_width, g_automap_height; extern int g_automap_level, g_draw_page, g_party_facing;
extern unsigned char g_fixtures[450 * 0x16], g_floor_items[300 * 0x16], g_monsters[100 * 0x16]; extern unsigned short g_level_map[128 * 128];
extern int g_party_x, g_party_y, g_res_base_hud; extern P32T(char) g_monster_types; extern short g_detect_enemies_count, g_detect_undead_count; extern unsigned char g_sprite_colour_a, g_sprite_colour_b;
extern unsigned char t_stubdata_lo[], t_stubdata_hi[];
extern char fk_lg[]; extern int fk_len, fk_calls; extern unsigned long fk_crc; extern void fk_reset(void); extern void fk_L(const char *fmt, ...);
extern int (*fk_fn_mon_type_is_hostile)(int, int, int, int, int, int), (*fk_fn_mon_type_is_talk_target)(int, int, int, int, int, int), (*fk_fn_mon_type_is_bystander)(int, int, int, int, int, int),
           (*fk_fn_move_step_vector)(int, int, int, int, int, int), (*fk_fn_res_get)(int, int, int, int, int, int), (*fk_fn_text_width_n)(int, int, int, int, int, int),
           (*fk_fn_res_string_get)(int, int, int, int, int, int), (*fk_fn_level_find_cell_object)(int, int, int, int, int, int), (*fk_fn_level_door_open_state)(int, int, int, int, int, int);

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long snap(const t_span *ex, int n) { return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(blo, bhi, ex, n) ^ t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, n); }
static int h_hostile(int t, int b, int c, int d, int e, int f) { return t % 3 != 1; }
static int h_talk(int t, int b, int c, int d, int e, int f) { return t % 5 == 2; }
static int h_by(int t, int b, int c, int d, int e, int f) { return t % 7 == 3; }
static int h_obj(int x, int y, int c, int d, int e, int f) { return (x + y) % 3 == 0; }
static int h_door(int pos, int b, int c, int d, int e, int f) { return pos % 2 ? 0x8000 : 1; }
static int h_step(int py, int px, int dist, int ang, int e, int f) { *(int *)px = (ang - 180) * 0x400; *(int *)py = (90 - ang) * 0x300; return 0; }
static int font[2 + 64]; static unsigned char *fontb;
static int h_res(int a, int b, int c, int d, int e, int f) { fk_L("[font]"); return (int)font; }
static int h_tw(int s, int font_, int n, int d, int e, int f) { return n * 5; }
static int h_title(int buf, int n, int c, int d, int e, int f) { sprintf((char *)buf, "AREA%d", n); return 0; }
static void rep(const char *tag)
{
    if (fk_len < 700) t_line("%s calls=%d log:%s", tag, fk_calls, fk_lg); else t_line("%s calls=%d crc=%08lx head:%.260s", tag, fk_calls, fk_crc, fk_lg);
}
#define REC(t, i) ((t) + (i) * 0x16)
static void set_rec(unsigned char *r, int x, int y, unsigned type, int xf, int yf)
{ *(short *)(r + 6) = (short)x; *(short *)(r + 4) = (short)xf; *(short *)(r + 2) = (short)y; *(short *)r = (short)yf; *(unsigned short *)(r + 14) = (unsigned short)type; }
static unsigned char saved[40 * 0x16];

int main(void)
{
    int bad = 0, i, k, x, y; unsigned long before, after; t_span ex[4]; char s[100];
    t_check("region m106c0.data known", t_region("m106c0.data", &dlo, &dhi), 1);
    t_check("region m106c0.bss known", t_region("m106c0.bss", &blo, &bhi), 1);
    bhi = (unsigned char *)&g_automap_width + 2;
    t_stub_counting = 1; g_res_base_hud = 1000; fontb = (unsigned char *)font;
    fk_fn_mon_type_is_hostile = h_hostile; fk_fn_mon_type_is_talk_target = h_talk; fk_fn_mon_type_is_bystander = h_by; fk_fn_move_step_vector = h_step; fk_fn_res_get = h_res; fk_fn_text_width_n = h_tw;
    fk_fn_res_string_get = h_title; fk_fn_level_find_cell_object = h_obj; fk_fn_level_door_open_state = h_door;
    font[0] = 0x777; for (i = 0; i < 256; i++) fontb[8 + i - 4 + 4] = (unsigned char)(i % 9 + 3);        /* widths at font + 4 + char */
    ex[0].p = &g_sprite_colour_a; ex[0].n = 1; ex[1].p = &g_sprite_colour_b; ex[1].n = 1; ex[2].p = g_automap_title; ex[2].n = 52;

    for (k = 0; k < 2; k++) { g_draw_page = k; fk_reset(); before = snap(ex, 3); automap_draw_overlay_frame(); automap_draw_backdrop(); after = snap(ex, 3); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); } sprintf(s, "frame.%d", k); rep(s); }
    /* ---- the facing marker */
    for (k = 0; k < 10; k++) {
        static const int ang[10] = { 0, 90, 180, 270, 45, 359, 100, 200, 10, 300 }, px[10] = { 100, 3, 0x18f, 0x190, 0, 200, 50, 300, 120, 60 }, py[10] = { 100, 3, 50, 70, 0, 0, 1, 99, 200, 140 };
        g_party_facing = ang[k]; fk_reset(); before = snap(ex, 3); automap_draw_facing_marker(px[k], py[k]); after = snap(ex, 3); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        sprintf(s, "marker.%d", k); rep(s);
    }
    /* ---- the notes in a window */
    { char *p = g_automap_notes; static const char *txt[6] = { "ab", "x\ry", "hello world", "q", "\r\r", "ZZ" }; static const int nx[6] = { 10, 100, 60, 400, 250, 30 }, ny[6] = { 5, 100, 20, 30, 300, 220 };
      memset(g_automap_notes, 0, sizeof g_automap_notes);
      for (i = 0; i < 6; i++) { int len = (int)strlen(txt[i]); *(short *)p = (short)nx[i]; *(short *)(p + 2) = (short)ny[i]; *(short *)(p + 4) = (short)len; memcpy(p + 6, txt[i], (unsigned)len); p += 6 + len; }
      for (k = 0; k < 6; k++) { static const int wa[6] = { 0, 5, 10, 20, 0, 40 }, wb[6] = { 0, 10, 0, 40, 60, 3 };
          fk_reset(); before = snap(ex, 3); automap_draw_notes(wa[k], wb[k]); after = snap(ex, 3); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); } sprintf(s, "notes.%d", k); rep(s); }
      memset(g_automap_notes, 0, 8); fk_reset(); automap_draw_notes(0, 0); rep("notes.empty"); }
    /* ---- the objects of one cell */
    for (k = 0; k < 8; k++) {
        static unsigned char mtypes[0x60 * 0x45];
        for (i = 0; i < 0x60; i++) *(int *)(mtypes + i * 0x45 + 0x3a) = i % 2 ? 0x20 : 0x10;
        memset(g_fixtures, 0, sizeof g_fixtures); memset(saved, 0, sizeof saved); memset(g_floor_items, 0, sizeof g_floor_items); memset(g_monsters, 0, sizeof g_monsters); memset(g_level_map, 0, 128);
        g_automap_width = 4; g_automap_height = 4; memset(g_automap_cells, 1, 16); if (k & 1) g_automap_cells[1 * 4 + 1] = 0xff; g_automap_live = (unsigned char)((k >> 1) & 1);
        P32_SET(g_monster_types, (char *)mtypes); g_detect_enemies_count = (short)(k == 6); g_detect_undead_count = 0;
        set_rec(REC(g_fixtures, 0), 1, 1, 0x3c, 0x4000, 0x6666); set_rec(REC(g_fixtures, 1), 1, 1, 0x43, 0x2000, 0x3333); set_rec(REC(g_fixtures, 2), 1, 1, 0xad, 0, 0); set_rec(REC(g_fixtures, 3), 1, 1, 0x50, 0x8000, 0x9999);
        set_rec(REC(g_fixtures, 4), 1, 1, 0x54, 0x1000, 0x1111);
        set_rec(REC(saved, 0), 1, 1, 0x3c, 0x4000, 0x6666); set_rec(REC(saved, 1), 1, 1, 0x44, 0x2000, 0x3333); set_rec(REC(saved, 2), 1, 1, 0x54, 0x7000, 0x7777);
        set_rec(REC(g_floor_items, 0), 1, 1, 0, 0x4000, 0x6666); set_rec(REC(g_floor_items, 1), 2, 1, 0, 0, 0);
        set_rec(REC(g_monsters, 0), 1, 1, 0, 0x3000, 0x2222); set_rec(REC(g_monsters, 1), 1, 1, 2, 0x5000, 0x4444); set_rec(REC(g_monsters, 2), 1, 1, 3, 0x1000, 0x5555); g_monsters[2 * 0x16 + 11] = 0; g_monsters[0 * 0x16 + 11] = 0;
        for (i = 0; i < 3; i++) *(unsigned short *)(g_monsters + i * 0x16 + 12) = 1;
        g_level_map[1] = 0x40;
        g_level_header.n_fixtures = 5; g_level_header.n_floor_items = 2; g_level_header.n_monsters = 3; P32_SET(g_automap_saved_fixtures, (char *)saved); g_automap_saved_fixture_count = 3;
        g_party_x = (1 << 16) | 0x5000; g_party_y = (1 << 16) | 0x2800; g_party_facing = 90;
        if (k == 7) { g_party_x = 5 << 16; g_party_y = 5 << 16; }
        fk_reset(); before = snap(ex, 3); automap_draw_cell_objects(1, 1, 50, 60); after = snap(ex, 3); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        sprintf(s, "objects.%d live=%d hidden=%d", k, (k >> 1) & 1, k & 1); rep(s);
    }
    /* ---- the window */
    for (k = 0; k < 6; k++) {
        static const int win[6][5] = { { 0, 0, 3, 3, 0 }, { -1, -1, 4, 4, 1 }, { 1, 1, 5, 5, 1 }, { 2, 0, 2, 3, 0 }, { 0, 0, 0, 3, 1 }, { 3, 2, 3, 3, 1 } };
        memset(g_level_map, 0, 64); g_automap_width = 4; g_automap_height = 4; memset(g_automap_cells, 0x2e, 16); g_automap_cells[5] = 1; g_automap_cells[6] = 0xff; g_automap_cells[10] = 2; g_automap_live = (unsigned char)(k & 1);
        g_automap_show_notes = (unsigned char)(k % 3 == 0); g_automap_level = 3 + k; memset(g_automap_title, 0, 52); if (k == 3) strcpy((char *)g_automap_title, "KEPT"); memset(g_fixtures, 0, 5 * 0x16); g_level_header.n_fixtures = 0; g_level_header.n_floor_items = 0; g_level_header.n_monsters = 0;
        g_automap_saved_fixture_count = 0; g_party_x = (2 << 16); g_party_y = (1 << 16); g_party_facing = 0; fk_reset(); before = snap(ex, 3);
        automap_redraw_window(win[k][0], win[k][1], win[k][2], win[k][3], win[k][4]); after = snap(ex, 3); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        sprintf(s, "window.%d", k); rep(s); t_line("  title=[%s]", (char *)g_automap_title);
    }
    /* ---- cases added by lane 4.V4: the facing marker's line end left of the map (x < 0) and right of it (x > 0x18f) */
    for (k = 0; k < 2; k++) {
        static const int ang[2] = { 180, 0 }, px[2] = { 2, 395 }, py[2] = { 100, 100 };
        g_party_facing = ang[k]; fk_reset(); before = snap(ex, 3); automap_draw_facing_marker(px[k], py[k]); after = snap(ex, 3); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        sprintf(s, "marker2.%d", k); rep(s);
    }
    (void)x; (void)y;
    t_stub_report();
    t_check("property failures", bad, 0);
    return t_done();
}
