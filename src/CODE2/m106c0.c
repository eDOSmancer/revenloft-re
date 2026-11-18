#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
short g_automap_width;
short g_automap_height;
int g_automap_border_seed;
int g_automap_level;
int g_automap_floor_seed;
int g_automap_origin_col;
int g_automap_origin_row;
/* BSS end */
/* Module: automap_centre_on_party, automap_find_fixture_at, automap_find_floor_item_at, automap_find_secret_door_at, automap_find_monster_at, automap_find_ally_at, automap_pick_wall_tile,
   automap_draw_cell, automap_draw_facing_marker, automap_draw_cell_objects, automap_draw_overlay_frame, automap_draw_backdrop, automap_draw_notes, automap_redraw_window,
   automap_build_cells, automap_draw_screen_frame, automap_notes_tail, automap_notes_size, gfx_print_counted, gfx_string_width, automap_edit_note,
   automap_redraw_page, automap_note_mode, automap_delete_note_mode, pf_printer_ready, automap_note_label_at, automap_print_note_list, automap_print,
   automap_save_file, automap_load_level, automap_click, automap_scroll, automap_screen */
/* ---- from build/var/mod/parts/p106c0.c */
/* automap_centre_on_party @ 000106c0: centre the automap scroll origin on the party (24 cells up/left), clamped at -40; -oa caches the column g_automap_origin_col in edx, the row is written through (it loses the candidate tie) */
/* Round 60: the row is a scalar (world.h); with the party cells read as the high halves of the 16.16 positions 0x755d0 / 0x755d4
   (the cast view automap_find_monster_at uses for y) the two party nodes are one each and the column wins the row / column tie at savings 4 as
   in the original; with the short scalars 0x755d2 / 0x755d6 the row wins (11 lines). */
#include "world.h"
extern unsigned short g_party_x, g_party_y;
void automap_centre_on_party(void)
{
    g_automap_origin_col = ((short *)&g_party_x)[1] - 0x18;
    g_automap_origin_row = ((short *)&g_party_y)[1] - 0x18;
    if (g_automap_origin_col < -0x28) g_automap_origin_col = -0x28;
    if (g_automap_origin_row < -0x28) g_automap_origin_row = -0x28;
}

/* ---- from build/var/mod/parts/p10700.c */
/* Round 57 (module 0x106c0, -3s -ox -oe -oa -ot, 4 compiles + trace): real gap -15 -> 0, 29 -> 7 lines. The gap was the return temp
   coalesced with k: with one `return -1` after the if/else every exit fed one return temp (2 moves from k, so it took k's EDX and the
   exit copied it); `return -1;` written at the end of the first branch as well gives each branch its own exit, the return value goes
   straight to EAX (`mov eax,edx` at each `return k`, the second loop's own epilogue copy) as in the original. Structure now equal; left:
   x / y in EDI / ESI (orig ESI / EDI), a pass-1 tie at savings 118 (tw.py: 40 single edits, among them removing the g_automap_live memory
   node). Recorded, not kept: g_automap_live declared volatile (as f12db0 / f13634 declare it) gives MATCH with no other function of the
   module lost; as a non-volatile record with 0x55fca it matches too but f12db0 / f13634 then fail. */
/* Round 41 (3 compiles): the 14 bytes are the return value: the original moves k to eax at each `return k` (the second with its own epilogue copy), ours keeps the return temp in edx with one move at the exit. Separate counters per loop and a named entry pointer compile identically. Note: both write g_automap_saved_fixtures back from ebp at the exits (-oa). */
/* NEAR MISS (round 40: both loops count a local k = i (module 0x106c0, -3s -ox -oe -oa -ot): block layout now the original's (je to the else loop, jmp to the first loop's test, the else preheader mov ebx,eax ahead of its body), k in edx, k*0x16 in eax; 61 -> 46 masked lines, 132/146 unchanged. Left, both allocation: (1) x/y in edi/esi, the original esi/edi (tie t3(y), t1(x) at savings 118: x first gives 37 lines; old-style definition, operand order of the compares, register k: no change); (2) the return temp: ours coalesces it with k in edx (mov edx,-1; shared mov eax,edx - the 14 missing bytes), the original has it in eax (mov eax,edx in each found block, the second with the duplicated epilogue, mov eax,-1 at the end); r / break forms put r in memory (148-152), k = -1; return k is the same code as return -1. tietrace class C (no forced order of the four tie groups).) */
/* NEAR MISS (round 23, module 0x106c0 -oa, 37 worklist lines) a. first difference: block layout - ours places the else loop first (jne to the first loop), the loop tests are N > i (cmp N,i; jg) where the original has i < N (cmp i,N; jl), i in eax (orig edx); decision: the operand order of the loop conditions (recipe 61) and the layout of the two found-returns. c. i < N in both loops: 37 -> 31 lines (1 real); the found tests as != ... continue: same code. Left: the else loop placed first and the shared found-return tail. automap_find_fixture_at near miss (127-129/146, -oa): the original gives the second loop its own epilogue and does not thread the entry jump of the first loop. 2026-11-08: one counter k = i for both loops gives the shared i*0x16 and the frame (131/146, -oa); left: the compiler threads both found-returns into one mov eax,edx tail, the original jumps from the first loop to the store/epilogue and gives the second loop its own. Mixed counters, r/break forms tried */
/* automap_find_fixture_at @ 00010700: find the door/entry at (x, y) starting from index i (-oa module: the table pointer is cached in EBP) */
#include "world.h"
extern unsigned short g_fixtures;
#define g_fixture0_row (*(short *)((char *)&g_fixtures + 2)) /* STANDIN: view, g_fixtures + 0x2 */
#define g_fixture0_col (*(short *)((char *)&g_fixtures + 6)) /* STANDIN: view, g_fixtures + 0x6 */
extern volatile unsigned char g_automap_live; extern short g_automap_saved_fixture_count; extern char *g_automap_saved_fixtures;
#define DR_X(i) (*(short *)((char *)&g_fixture0_col + (i) * 0x16))
#define DR_Y(i) (*(short *)((char *)&g_fixture0_row + (i) * 0x16))
int automap_find_fixture_at(int x, int y, int i)
{
    int k;
    if (g_automap_live) {
        for (k = i; k < B00075618_b1.n_fixtures; k++)
            if (DR_X(k) == x && DR_Y(k) == y) return k;
        return -1;
    } else {
        for (k = i; k < g_automap_saved_fixture_count; k++)
            if (*(short *)(g_automap_saved_fixtures + k * 0x16 + 6) == x && *(short *)(g_automap_saved_fixtures + k * 0x16 + 2) == y) return k;
    }
    return -1;
}

#undef DR_X
#undef DR_Y
/* ---- from build/var/mod/parts/p10794.c */
/* automap_find_floor_item_at @ 00010794: index of the first floor object at (x, y) from object i on, or -1 (a separate loop counter k = i, not i itself) (the count is a member of struct LCNT, recipe 27: not cached under the module's -oa) */
 
#include "world.h"
extern unsigned char g_floor_items[];
#define g_floor_item0_row (*(short *)((char *)&g_floor_items + 2)) /* STANDIN: view, g_floor_items + 0x2 */
#define g_floor_item0_col_frac (*(unsigned char (*)[])((char *)&g_floor_items + 4)) /* STANDIN: view, g_floor_items + 0x4 */

#define g_floor_item0_col (*(short *)((char *)&g_floor_item0_col_frac + 2)) /* STANDIN: view, g_floor_item0_col_frac + 0x2 */
extern volatile unsigned char g_automap_live; 
#define OBJ_Y(i) (*(short *)((char *)&g_floor_item0_row + (i) * 0x16))
#define OBJ_X(i) (*(short *)((char *)&g_floor_item0_col + (i) * 0x16))
int automap_find_floor_item_at(int x, int y, int i)
{
    int k;
    if (g_automap_live) {
        for (k = i; k < B00075618_b1.n_floor_items; k++)
            if (OBJ_X(k) == x && OBJ_Y(k) == y) return k;
    }
    return -1;
}

#undef OBJ_Y
#undef OBJ_X
/* ---- from build/var/mod/parts/p107e4.c */
/* automap_find_secret_door_at @ 000107e4: index of the first door of kind 0x54 at (x, y) from door i on, or -1 (separate loop counter k = i) (the count is a member of struct LCNT, recipe 27: not cached under the module's -oa) */
 
#include "world.h"
#define g_fixture0_type (*(unsigned short *)((char *)&g_fixtures + 14)) /* STANDIN: view, g_fixtures + 0xe */
 
#define DR_KIND(i) (*(unsigned short *)((char *)&g_fixture0_type + (i) * 0x16))
#define DR_X(i)    (*(short *)((char *)&g_fixture0_col + (i) * 0x16))
#define DR_Y(i)    (*(short *)((char *)&g_fixture0_row + (i) * 0x16))
int automap_find_secret_door_at(int x, int y, int i)
{
    int k;
    for (k = i; k < B00075618_b1.n_fixtures; k++)
        if (DR_KIND(k) == 0x54 && DR_X(k) == x && DR_Y(k) == y) return k;
    return -1;
}

#undef DR_KIND
#undef DR_X
#undef DR_Y
/* ---- from build/var/mod/parts/p1083c.c */
/* MATCH (round 22): alone and in module 0x106c0. The party y in the second distance test is the cast view ((short *)&g_party_y)[1] of the int (more nodes, so it changes the conflict list the way the original's declaration did), the party x stays the short scalar g_party_col - the same split as missile_play_sound (MODULES.md contradiction 1). 1 real compile. Round 21 note: lost with the shared level header (nent as a member); best was 18 lines. */
/* automap_find_monster_at matches in module 0x106c0 (round 15): `int ok = 0;` - the initialiser (a dead store, removed) is a statement
   of its own ahead of the loop, so the parameter loads stay in the entry block in their own order (y, then i) and the
   induction multiply i * 0x16 is scheduled in the next block; without it all three share one block and the bottom-up
   scheduler puts the y load next to the imul. Found with the instrument, confirmed by 10.0a. */
/* NEAR MISS 2 instr with -oa (flags.csv): only the parameter load order (orig ebp=y before edi=i). Tried: loop copy k, while, early return, break, no ok, compare operand order; a local copy of i (any declaration order) fixes the load order but then x is cached in ebp instead of y, compare operand orders do not change that */
/* automap_find_monster_at near miss (242-246/245): the parameters y and i are assigned the other callee-saved registers (original y=EBP, i=EDI) and the second abs() loads the global before the entity field */
/* automap_find_monster_at @ 0001083c: find a visible, reachable map entity at (x, y) starting from index i */
#include "world.h"
int abs(int);
#pragma intrinsic(abs)
extern int mon_type_is_hostile(int);
#define g_monster0_type (*(unsigned short *)((char *)&g_monsters + 14)) /* STANDIN: view, g_monsters + 0xe */
#define g_monster0_cell (*(unsigned short *)((char *)&g_monsters + 12)) /* STANDIN: view, g_monsters + 0xc */
#define g_monster_flags (*(int *)((char *)&g_monsters + 11)) /* STANDIN: view, g_monsters + 0xb */
extern unsigned short g_monsters;
#define g_monster0_row (*(short *)((char *)&g_monsters + 2)) /* STANDIN: view, g_monsters + 0x2 */
#define g_monster0_col (*(short *)((char *)&g_monsters + 6)) /* STANDIN: view, g_monsters + 0x6 */
#define g_party_col (*(short *)((char *)&g_party_x + 2)) /* STANDIN: view, g_party_x + 0x2 */
extern short g_detect_enemies_count, g_detect_undead_count; extern unsigned short g_party_y;  extern unsigned short g_level_map; extern char *g_monster_types;
#define ENT_Y(i)  (*(short *)((char *)&g_monster0_row + (i) * 0x16))
#define ENT_X(i)  (*(short *)((char *)&g_monster0_col + (i) * 0x16))
#define ENT_FL(i) (*(int *)((char *)&g_monster_flags + (i) * 0x16))
#define ENT_ID(i) (*(unsigned short *)((char *)&g_monster0_type + (i) * 0x16))
#define ENT_CELL(i) (*(unsigned short *)((char *)&g_monster0_cell + (i) * 0x16))
#define CELLF(c) (*(int *)((char *)&g_level_map + (c) * 2))
int automap_find_monster_at(int x, int y, int i)
{
    int ok = 0;
    { extern int g_view_param_a; int d; d = g_view_param_a; } /* STANDIN: dead reads of scalars this function does not use - zero-savings -oa memory nodes in the pass-1 conflict list, in place of the nodes the party cell words 0x755d2 / 0x755d6 had as globals of their own (they are views of the position ints) */
    for (; i < B00075618_b1.n_monsters; i++) {
        ok = 0;
        if (!(ENT_FL(i) & 2)) {
            if (mon_type_is_hostile(ENT_ID(i)) && ENT_X(i) == x && ENT_Y(i) == y) {
                if (g_detect_enemies_count) ok = 1;
                else if (g_detect_undead_count) {
                    if (*(int *)(g_monster_types + ENT_ID(i) * 0x45 + 0x3a) & 0x20) ok = 1;
                } else {
                    if ((CELLF(ENT_CELL(i)) & 0x40) && abs(ENT_X(i) - g_party_col) <= 10 && abs(ENT_Y(i) - ((short *)&g_party_y)[1]) <= 10) ok = 1;
                }
            }
            if (ok) return i;
        }
    }
    return -1;
}

#undef ENT_Y
#undef ENT_X
#undef ENT_FL
#undef ENT_ID
#undef ENT_CELL
#undef CELLF
/* ---- from build/var/mod/parts/p10934.c */
/* automap_find_ally_at @ 00010934: find a visible map entity at (x, y) starting from index i (the count is a member of struct LCNT, recipe 27: not cached under the module's -oa) */
 
#include "world.h"
extern int mon_type_is_talk_target(int), mon_type_is_bystander(int);
  
#define ENT_Y(k)  (*(short *)((char *)&g_monster0_row + (k) * 0x16))
#define ENT_X(k)  (*(short *)((char *)&g_monster0_col + (k) * 0x16))
#define ENT_FL(k) (*(int *)((char *)&g_monster_flags + (k) * 0x16))
#define ENT_ID(k) (*(unsigned short *)((char *)&g_monster0_type + (k) * 0x16))
int automap_find_ally_at(int x, int y, int i)
{
    int k;
    for (k = i; k < B00075618_b1.n_monsters; k++) {
        if (!(ENT_FL(k) & 2)) {
            if (mon_type_is_talk_target(ENT_ID(k)) || mon_type_is_bystander(ENT_ID(k))) {
                if (ENT_X(k) == x && ENT_Y(k) == y) return k;
            }
        }
    }
    return -1;
}

#undef ENT_Y
#undef ENT_X
#undef ENT_FL
#undef ENT_ID
/* ---- from build/var/mod/parts/p109b0.c */
/* automap_pick_wall_tile @ 000109b0: automap tile picker: from the four neighbours of map cell p (x,y) choose the wall/door tile to draw */
#include "world.h"
extern unsigned char g_automap_cells[];  extern unsigned g_automap_wall_tiles[];
unsigned automap_pick_wall_tile(int p, int x, int y)
{
    unsigned m, n; int c;
    m = 0;
    n = 0;
    if (x != 0) {
        if (g_automap_cells[p - 1] < 0x20) m = 1;
        if (g_automap_cells[p - 1] == '/' || g_automap_cells[p - 1] == '.') n++;
    }
    if (x < g_automap_width - 1) {
        if (g_automap_cells[p + 1] < 0x20) m += 8;
        if (g_automap_cells[p + 1] == '/' || g_automap_cells[p + 1] == '.') n += 8;
    }
    if (y != 0) {
        if (g_automap_cells[p - g_automap_width] < 0x20) m += 2;
        if (g_automap_cells[p - g_automap_width] == '/' || g_automap_cells[p - g_automap_width] == '.') n += 2;
    }
    if (y < g_automap_height - 1) {
        if (g_automap_cells[p + g_automap_width] < 0x20) m += 4;
        if (g_automap_cells[p + g_automap_width] == '/' || g_automap_cells[p + g_automap_width] == '.') n += 4;
    }
    c = g_automap_cells[p];
    if (c == 1) return g_automap_wall_tiles[m];
    if (c == 2) {
        if (m == 6) m = 0x29;
        if (m != 9) return m;
        return 0x2b;
    }
    if (c == 3) {
        if (n == 1) return 0x21;
        if (n == 2) return 0x23;
        if (n == 4) return 0x22;
        if (n == 8) return 0x20;
        if (n & 9) return 0x20;
        if (n & 6) return 0x22;
        return m;
    }
    if (c == 4) {
        if (m == 6) m = 0x28;
        if (m != 9) return m;
        return 0x2a;
    }
    if (c != 5) return m;
    if ((n & 6) == 6) return 0x33;
    if ((n & 9) == 9) return 0x33;
    return g_automap_wall_tiles[m];
}

/* ---- from build/var/mod/parts/p10b6c.c */
extern unsigned automap_pick_wall_tile(int p, int x, int y); /* module prototype */
/* Round 54: MATCH in module 0x106c0 (-oa): the product W * y is first kept in t (`t = g_automap_width * y; i = x + t;`), so x is loaded into the sum's own register (mov ebx,[x] / add ebx,eax); with `i = W * y; i += x;` the rest of the function was right already (4 lines), with the expression form the product took the sum's register and w / the two height bytes moved to other registers. Earlier notes (rounds 22 and before) described that cascade. */
/* automap_draw_cell @ 00010b6c: draw automap cell (x, y) at screen (sx, sy) with the colours of its wall type */
#include "world.h"
#define M000698e0_b7 ((unsigned short *)&g_level_map)
 extern void gfx_draw_res(int, int, int, int, int);
extern unsigned char g_automap_cells[], g_sprite_colour_a, g_sprite_colour_b;
  extern int g_res_base_hud;
void automap_draw_cell(int x, int y, int sx, int sy)
{
    int i, t; unsigned short w;
    t = g_automap_width * y;
    i = x + t;
    t = g_automap_cells[i];
    if (t == 0xff) return;
    if (t < 0x20) t = automap_pick_wall_tile(i, x, y);
    w = M000698e0_b7[i] & 0x3f;
    g_sprite_colour_a = B00075618_b1.unk_20a[w * 2];
    g_sprite_colour_b = (B00075618_b1.unk_20a + 1)[w * 2];
    gfx_draw_res(t, sx, sy, g_res_base_hud + 0x34, 0);
    g_sprite_colour_a = 0xb1;
    g_sprite_colour_b = 0xb5;
}

#undef M000698e0_b7
/* ---- from build/var/mod/parts/p10bfc.c */
/* automap_draw_facing_marker @ 00010bfc: draw the facing-direction marker on the automap (16.16 fixed point kept in a
   union; the zero stores precede the high-word stores in the original order) */
/* automap_draw_facing_marker @ 00010bfc: draw the facing-direction marker on the automap */
union FIX { int v; struct { short lo, hi; } h; };
extern void gfx_draw_res(int, int, int, int, int), move_step_vector(int *, int *, int, int), pf_video_draw_line(int, int, int, int, int);
extern int g_res_base_hud, g_party_facing;
void automap_draw_facing_marker(int x, int y)
{
    union FIX py, px; int dx, dy, k;
    gfx_draw_res(0x34, x - 2, y, g_res_base_hud + 0x34, 0);
    move_step_vector(&dx, &dy, 0x10000, g_party_facing);
    py.h.lo = 0; px.h.hi = x;
    px.h.lo = 0; py.h.hi = y;
    for (k = 0; k < 8; k++) { px.v += dx; py.v += dy; }
    if (px.h.hi >= 0 && py.h.hi >= 0 && px.h.hi <= 0x18f) pf_video_draw_line(x, y, px.h.hi, py.h.hi, 0xff);
}

/* ---- from build/var/mod/parts/p10cb0.c */
extern int automap_find_fixture_at(int x, int y, int i); /* module prototype */
extern int automap_find_floor_item_at(int x, int y, int i); /* module prototype */
extern int automap_find_secret_door_at(int x, int y, int i); /* module prototype */
extern int automap_find_monster_at(int x, int y, int i); /* module prototype */
extern int automap_find_ally_at(int x, int y, int i); /* module prototype */
extern void automap_draw_facing_marker(int x, int y); /* module prototype */
/* automap_draw_cell_objects (module 0x106c0, -3s -ox -oe -oa -ot -j -w0): MATCH with stand-ins (round 63 lane AG): the k loop written as a guarded do-while with the hoisted px - 1 as a block-scoped local qk; see the STANDIN comments */
#include "world.h"
extern void gfx_draw_res(int, int, int, int, int);

extern volatile unsigned char g_automap_live;
extern unsigned char g_automap_cells[];
#define g_party_row (*(short *)((char *)&g_party_y + 2)) /* STANDIN: view, g_party_y + 0x2 */


extern char *g_automap_saved_fixtures;
#define g_monster0_col_frac (*(unsigned short *)((char *)&g_monsters + 4)) /* STANDIN: view, g_monsters + 0x4 */
#define g_fixture0_col_frac (*(unsigned short *)((char *)&g_fixtures + 4)) /* STANDIN: view, g_fixtures + 0x4 */
extern unsigned short g_fixtures, g_monsters;
#define IT(o, i) (*(unsigned short *)((char *)&o + (i) * 0x16))
#define PT(o, i) (*(unsigned short *)(g_automap_saved_fixtures + (i) * 0x16 + (o)))
void automap_draw_cell_objects(int x, int y, int px, int py)
{
    int i, j, k, m, n, s1, s2;
    { extern int g_view_param_a, g_ray_column_base, g_ray_x, g_ray_origin_y; int d; d = g_view_param_a; d = g_ray_column_base; d = g_ray_x; d = g_ray_origin_y; } /* STANDIN: dead reads of scalars this function does not use - zero-savings -oa memory nodes in the pass-1 conflict list, in place of the nodes the party cell words 0x755d2 / 0x755d6 had as globals of their own (they are views of the position ints) */
    if (g_automap_cells[x + g_automap_width * y] != 0xff) {
        for (i = automap_find_fixture_at(x, y, 0); i != -1; i = automap_find_fixture_at(x, y, i + 1)) {
            if (g_automap_live) {
                if (IT(g_fixture0_type, i) >= 0x3c && IT(g_fixture0_type, i) <= 0x43) s1 = 0x35;
                else if (IT(g_fixture0_type, i) == 0xad) s1 = 0x31;
                else s1 = 0x38;
                gfx_draw_res(s1, px - 1 + IT(g_fixture0_col_frac, i) / 0x2000, IT(g_fixtures, i) / 0x3333 + py, (int)(*(char **)&g_res_base_hud + 0x34), 0);
            } else {
                if (PT(0xe, i) >= 0x3c && PT(0xe, i) <= 0x43) s2 = 0x35;
                else if (IT(g_fixture0_type, i) == 0xad) s2 = 0x31;
                else s2 = 0x38;
                gfx_draw_res(s2, px - 1 + PT(4, i) / 0x2000, PT(0, i) / 0x3333 + py, (int)(*(char **)&g_res_base_hud + 0x34), 0);
            }
        }
        if (g_automap_live)
            for (j = automap_find_floor_item_at(x, y, 0); j != -1; j = automap_find_floor_item_at(x, y, j + 1))
                gfx_draw_res(0x32, px - 1 + IT(g_monster0_col_frac, j) / 0x2000, IT(g_monsters, j) / 0x3333 + py, (int)(*(char **)&g_res_base_hud + 0x34), 0);
        if (g_automap_live)
            if ((k = automap_find_secret_door_at(x, y, 0)) != -1) { /* STANDIN: the k loop as guard + do-while (same as the for) so qk can sit in the preheader */
                int qk = px - 1; /* STANDIN: the hoisted px - 1 of the k loop as a block-scoped local: its id comes after the compiler's own temps, which moves it (and k) in the RoughSortTemps order - frame slots k/n (0x18/0x14) and the k/n-loop px - 1 temps (0xc/8) as in the original */
                do gfx_draw_res(0x30, qk + IT(g_fixture0_col_frac, k) / 0x2000, IT(g_fixtures, k) / 0x3333 + py, (int)(*(char **)&g_res_base_hud + 0x34), 0); /* STANDIN: qk for px - 1 */
                while ((k = automap_find_secret_door_at(x, y, k + 1)) != -1); /* STANDIN: do-while half of the guarded loop */
            }
        for (m = automap_find_ally_at(x, y, 0); m != -1; m = automap_find_ally_at(x, y, m + 1))
            gfx_draw_res(0x37, px - 1 + IT(g_monster0_col_frac, m) / 0x2000, IT(g_monsters, m) / 0x3333 + py, (int)(*(char **)&g_res_base_hud + 0x34), 0);
    }
    if (g_automap_live)
        for (n = automap_find_monster_at(x, y, 0); n != -1; n = automap_find_monster_at(x, y, n + 1))
            gfx_draw_res(0x36, px - 1 + IT(g_monster0_col_frac, n) / 0x2000, IT(g_monsters, n) / 0x3333 + py, (int)(*(char **)&g_res_base_hud + 0x34), 0);
    if (g_automap_live && g_party_col == x && g_party_row == y)
        automap_draw_facing_marker(px + g_party_x / 0x2000, g_party_y / 0x3333 + py);
}

#undef IT
#undef PT
/* ---- from build/var/mod/parts/p110c4.c */
/* automap_draw_overlay_frame @ 000110c4: draw the eight compass/frame pieces of the main view */
extern void gfx_draw_res(int, int, int, int, int); extern int g_res_base_hud;
void automap_draw_overlay_frame(void)
{
    gfx_draw_res(0, 0, 0x67, g_res_base_hud + 0x3c, 0);
    gfx_draw_res(1, 0x170, 0x67, g_res_base_hud + 0x3c, 0);
    gfx_draw_res(0, 0xa4, 0, g_res_base_hud + 0x3d, 0);
    gfx_draw_res(1, 0xa4, 0xe4, g_res_base_hud + 0x3d, 0);
    gfx_draw_res(0, 8, 0x75, g_res_base_hud + 0x36, 0);
    gfx_draw_res(1, 0x17a, 0x75, g_res_base_hud + 0x36, 0);
    gfx_draw_res(2, 0xc0, 4, g_res_base_hud + 0x36, 0);
    gfx_draw_res(3, 0xc0, 0xe9, g_res_base_hud + 0x36, 0);
}

/* ---- from build/var/mod/parts/p111a8.c */
/* automap_draw_backdrop @ 000111a8 */
extern void gfx_set_clip(int, int, int, int); extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_res_clip(int, int, int, int, int);
extern int g_draw_page, g_res_base_hud;
void automap_draw_backdrop(void)
{
    int k;
    gfx_set_clip(6, 4, 0x189, 0xef);
    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < 3; k++) {
        gfx_draw_res_clip(0, 0, k * 0x60, g_res_base_hud + 0x3e, 0);
        gfx_draw_res_clip(0, 0xc8, k * 0x60, g_res_base_hud + 0x3e, 0);
    }
    gfx_set_clip(0, 0, 0x18f, 0x13f);
}

/* ---- from build/var/mod/parts/p11228.c */
/* automap_draw_notes @ 00011228: draw the scroll text records that fall inside the visible window (vertical text, CR = next column) */
struct REC { short x, y, n; };
extern char *res_get(int, int); extern void gfx_set_clip(int, int, int, int), gfx_draw_image_clipped(int, int, int, int); extern int text_width_n(char *, int, int);
extern char g_automap_notes[];
void automap_draw_notes(int a, int b)
{
    int x0, b5, x1, y1, x, y, h, k, ys, xs; char *p, *font; unsigned char *c; struct REC *q;
    x0 = a * 8;
    b5 = b * 5;
    x1 = x0 + 0x184;
    y1 = b5 + 0xec;
    p = g_automap_notes;
    font = res_get(1, 0);
    gfx_set_clip(6, 4, 0x189, 0xef);
    while (1) {
        q = (struct REC *)p;
        p += 6;
        if (q->n == 0) break;
        x = q->x;
        xs = x;
        y = q->y;
        ys = y;
        h = text_width_n(p, 1, q->n);
        if (x >= x0 && x <= x1 && ((b5 <= y && y1 >= y) || (y + h >= b5 && y + h <= y1))) {
            y -= b5;
            x -= x0;
            xs -= x0;
            ys -= b5;
            for (k = 0, c = (unsigned char *)p; k < q->n; c = c + 1, k++) {
                if (*c == '\r') {
                    xs += 12;
                    y = ys;
                    x = xs;
                } else {
                    gfx_draw_image_clipped(*c, x, y, *(int *)font);
                    y += (unsigned char)font[*c + 4];
                }
            }
        }
        p += q->n;
    }
    gfx_set_clip(0, 0, 0x18f, 0x13f);
}

/* ---- from build/var/mod/parts/p1139c.c */
extern void automap_draw_cell(int x, int y, int sx, int sy); /* module prototype */
extern void automap_draw_cell_objects(int x, int y, int px, int py); /* module prototype */
extern void automap_draw_overlay_frame(void); /* module prototype */
extern void automap_draw_backdrop(void); /* module prototype */
extern void automap_draw_notes(int a, int b); /* module prototype */
/* automap_redraw_window @ 0001139c: redraw automap cells x0..x0+w-1, y0..y0+h-1 (floors, then walls), the coordinates, and with t the area title */
#include "world.h"
extern void res_string_get(unsigned char *, int), text_draw_centred(int, int, int, unsigned char *, int);
 extern unsigned char g_automap_show_notes, g_automap_title[]; extern int g_automap_level;
void automap_redraw_window(int x0, int y0, int w, int h, int t)
{
    int x, y;
    automap_draw_backdrop();
    for (x = x0; x < x0 + w; x++) {
        if (x < 0 || x >= g_automap_width) continue;
        for (y = y0; y < y0 + h; y++) {
            if (y < 0 || y >= g_automap_height) continue;
            automap_draw_cell(x, y, (x - x0) * 8 + 6, (y - y0) * 5 + 4);
        }
    }
    for (x = x0; x < x0 + w; x++) {
        if (x < 0 || x >= g_automap_width) continue;
        for (y = y0; y < y0 + h; y++) {
            if (y < 0 || y >= g_automap_height) continue;
            automap_draw_cell_objects(x, y, (x - x0) * 8 + 6, (y - y0) * 5 + 4);
        }
    }
    if (g_automap_show_notes) automap_draw_notes(x0, y0);
    if (t) {
        if (!g_automap_title[0]) res_string_get(g_automap_title, g_automap_level + 0x26d);
        text_draw_centred(0x26, 4, 0xec, g_automap_title, 1);
    }
    if (t) automap_draw_overlay_frame();
}

/* ---- from build/var/mod/parts/p11558.c */
/* module automap_build_cells .. gfx_print_counted (one -oa file: gfx_print_counted's exits jump to automap_build_cells's epilogue) */
/* automap_build_cells @ 00011558: build the automap: classify every cell (party marker, unexplored, wall kinds, doors, open floor next to explored floor) into g_automap_cells */
#include "world.h"
#define M000698e0_b7 ((struct T *)&g_level_map)
#define res_string_get ((void (*)(char *, int))res_string_get)
struct T { unsigned short wall : 6, b6 : 1, door : 1, b8 : 2, seen : 1, mark : 1, rest : 4; };


extern unsigned char g_automap_cells[];
extern int level_find_cell_object(int, int);
extern unsigned short level_door_open_state(int);
#define W g_automap_width
#define H g_automap_height
#define OPEN(c) (M000698e0_b7[c].seen && !M000698e0_b7[c].wall)
void automap_build_cells(void)
{
    int x, y, i, v;
    struct T *t;
    W = B00075618_b1.width;
    H = B00075618_b1.height;
    for (x = 0; x < W; x++)
        for (y = 0; y < H; y++) {
            i = W * y + x;
            v = 0xff;
            t = &M000698e0_b7[i];
            if (y == g_party_row && x == g_party_col) {
                if (B00075618_b1.sky_set == 0xff) v = 0x2f; else v = 0x2e;
            } else if (t->seen) {
                if (t->wall && B00075618_b1.wall_tex0[t->wall] != 0x93) {
                    if (t->mark) v = 5;
                    else if (t->door) {
                        if (!level_find_cell_object(x, y)) v = 3;
                        else if (level_door_open_state(i) == 0x8000) v = 4;
                        else v = 2;
                    } else v = 1;
                } else {
                    if (B00075618_b1.sky_set == 0xff) v = 0x2f; else v = 0x2e;
                }
            } else if (t->wall) {
                if (B00075618_b1.wall_tex0[t->wall] == 0x93) {
                    if (B00075618_b1.sky_set == 0xff) v = 0x2f; else v = 0x2e;
                } else {
                    if (x > 0) {
                        if (y > 0 && OPEN(i - 1 - W)) v = 1;
                        if (OPEN(i - 1)) v = 1;
                        if (y < H - 1 && OPEN(W + i - 1)) v = 1;
                    }
                    if (y > 0 && OPEN(i - W)) v = 1;
                    if (y < H - 1 && OPEN(W + i)) v = 1;
                    if (x < W - 1) {
                        if (y > 0 && OPEN(i + 1 - W)) v = 1;
                        if (OPEN(i + 1)) v = 1;
                        if (y < H - 1 && OPEN(W + i + 1)) v = 1;
                    }
                }
            }
            g_automap_cells[i] = v;
        }
}



extern unsigned char g_automap_cells[];
extern int level_find_cell_object(int, int);
extern unsigned short level_door_open_state(int);

/* automap_draw_screen_frame @ 00011834: draw the automap screen frame: backdrop, random floor strip, the 13 legend icons with their labels, the stone border and the fixed decorations */
int rand(void);
extern unsigned short rng_seed_from_ticks(unsigned short); extern void gfx_set_draw_page(unsigned char), gfx_draw_res(int, int, int, int, int), text_draw_at(int, int, char *, int);
extern int pf_ticks(void);
extern unsigned char g_automap_legend_tiles[], g_automap_show_notes;
extern int g_res_base_hud, g_automap_floor_seed, g_automap_border_seed;
extern char g_automap_text_buf[];
void automap_draw_screen_frame(void)
{
    int y, x, k, n;
    gfx_set_draw_page(g_draw_page);
    for (y = 0; y != 0x120; y += 0x60) {
        gfx_draw_res(0, 0, y, g_res_base_hud + 0x3e, 0);
        gfx_draw_res(0, 0xc8, y, g_res_base_hud + 0x3e, 0);
    }
    g_automap_floor_seed = pf_ticks();
    rng_seed_from_ticks(g_automap_floor_seed);
    for (y = 0xf0; y < 0x140; y += 8)
        for (x = 0; x < 0x190; x += 0x10) gfx_draw_res((unsigned)rand() * 4 >> 15, x, y, g_res_base_hud + 0x35, 0);
    for (k = 0, x = 0x1a, n = 0xe2; k < 0xd; k++, n++) {
        if (k == 9 && B00075618_b1.sky_set != 0xff) continue;
        res_string_get(g_automap_text_buf, n);
        gfx_draw_res(g_automap_legend_tiles[k], x, 0xf6, g_res_base_hud + 0x34, 0);
        text_draw_at(x, 0xff, g_automap_text_buf, 1);
        x += 10;
    }
    g_automap_border_seed = pf_ticks();
    rng_seed_from_ticks(g_automap_border_seed);
    for (y = 8; y < 0x138; y += 8) {
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 9, 0, y, g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 5, 0x180, y, g_res_base_hud + 0x35, 0);
    }
    for (x = 0x10; x < 0x180; x += 0x10) {
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0xc, x, 0, g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0x12, x, 0xf0, g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rand() * 2 >> 15) + 0xe, x, 0x138, g_res_base_hud + 0x35, 0);
    }
    gfx_draw_res(8, 0, 0, g_res_base_hud + 0x35, 0);
    gfx_draw_res(0xb, 0, 0x138, g_res_base_hud + 0x35, 0);
    gfx_draw_res(4, 0x180, 0, g_res_base_hud + 0x35, 0);
    gfx_draw_res(7, 0x180, 0x138, g_res_base_hud + 0x35, 0);
    gfx_draw_res(0x10, 0, 0xf0, g_res_base_hud + 0x35, 0);
    gfx_draw_res(0x11, 0x180, 0xf0, g_res_base_hud + 0x35, 0);
    gfx_draw_res(0, 0x11d, 0xf0, g_res_base_hud + 0x37, 0);
    gfx_draw_res(1, 0x11d, 0x130, g_res_base_hud + 0x37, 0);
    gfx_draw_res(g_automap_show_notes, 0x11a, 0x100, g_res_base_hud + 0x38, 0);
    for (k = 2, x = 0x136; k != 8; k += 2, x += 0x1c) gfx_draw_res(k, x, 0x100, g_res_base_hud + 0x38, 0);
    gfx_draw_res(0, 3, 0xf3, g_res_base_hud + 0x39, 0);
    gfx_draw_res(0, 0xae, 0x120, g_res_base_hud + 0x3a, 0);
    gfx_draw_res(0, 0xa8, 0xf8, g_res_base_hud + 0x3b, 0);
    gfx_draw_res(0, 0xf3, 0xf5, g_res_base_hud + 0x3f, 0);
}



extern unsigned char g_automap_cells[];
extern int level_find_cell_object(int, int);
extern unsigned short level_door_open_state(int);

/* automap_notes_tail, automap_notes_size: walk a chain of variable-length records at g_automap_notes.
   TODO types: the (int) cast in automap_notes_tail only lifts its node count from 20 to 21 (tools/nodecount.py), so -oe
   does not expand it into its callers in the module (the original calls it from automap_edit_note, automap_delete_note_mode,
   automap_load_level and level_save_work); the original spelling with more than 20 nodes is not known. */
extern char g_automap_notes[];
char *automap_notes_tail(void)
{
    char *p = g_automap_notes;
    if (*(short *)(p + 4) != 0)
        do { p = p + 6 + (int)*(short *)(p + 4); } while (*(short *)(p + 4) != 0);
    return p;
}



extern unsigned char g_automap_cells[];
extern int level_find_cell_object(int, int);
extern unsigned short level_door_open_state(int);

int automap_notes_size(void)
{
    char *p = g_automap_notes;
    if (*(short *)(p + 4) != 0)
        do { p = p + 6 + *(short *)(p + 4); } while (*(short *)(p + 4) != 0);
    return p - g_automap_notes;
}



extern unsigned char g_automap_cells[];
extern int level_find_cell_object(int, int);
extern unsigned short level_door_open_state(int);

extern int text_get_row(void), text_get_col(void); extern void text_set_pos(int, int), text_draw_char(int, int);
/* gfx_print_counted @ 00011c50: print n characters of s at the text cursor (CR moves down 12 pixels) */
void gfx_print_counted(char *s, int c, int n)
{
    int x, y;
    x = text_get_row();
    y = text_get_col();
    if (s == 0) return;
    while (1) {
        if (*s == 0) return;
        if (n == 0) return;
        if (*s == 0xd) text_set_pos(x += 0xc, y);
        else text_draw_char(*s, c);
        s++;
        n--;
    }
}

#undef M000698e0_b7
#undef res_string_get
#undef W
#undef H
#undef OPEN
/* ---- from build/var/mod/parts/p11ca8.c */
/* gfx_string_width @ 00011ca8: pixel width of a string (while(1)/break keeps the loop top-tested) */
extern int text_char_width(char, int);
int gfx_string_width(unsigned char *s, int font)
{
    int w = 0;
    if (s) {
        while (1) {
            if (*s == 0) break;
            if (*s == '\r') w = 0;
            else w += text_char_width(*s, font);
            s++;
        }
    }
    return w;
}

/* ---- from build/var/mod/parts/p11ce4.c */
extern char *automap_notes_tail(void); /* module prototype */
extern void gfx_print_counted(char *s, int c, int n); /* module prototype */
extern int gfx_string_width(unsigned char *s, int font); /* module prototype */
/* automap_edit_note (module 0x106c0, -3s -ox -oe -oa -ot -j -w0): MATCH (round 66 lane BC). The frame slots needed a size-2 register temp created between the 0xd branch's call result and its subtraction: the call is a statement of its own, the test and body sit in an inner block whose short local s holds the old e->len; block-local order ht, ym, nm, wd. */
#include <ctype.h>
#include "world.h"
struct NOTE { short x, y, len; char p[1]; };
extern char g_automap_notes[];
extern int g_draw_page;

extern int pf_key_get(void);
extern void pf_video_blit(int, int, int, void *), text_set_pos(int, int), text_draw_char(int, int);
extern void gfx_page_copy_region(int, int, int, int, int);
void automap_edit_note(int x, int y, int n, void *save)
{
    struct NOTE *e;
    char *p;
    int key, redraw, lines;
    key = 0;
    redraw = 1;
    p = g_automap_notes;
    lines = 0;
    if (*(short *)(p + 4) != 0)
        do { p = p + 6 + *(short *)(p + 4); } while (*(short *)(p + 4) != 0);
    if (automap_notes_tail() - g_automap_notes < 0x7ee) {
        e = (struct NOTE *)p;
        e->x = x + g_automap_origin_col * 8;
        e->y = y + g_automap_origin_row * 5;
        e->len = 0;
        p += 6;
        p[0] = 0;
        if (key != 0x1b) {
            int ht, ym, nm, wd; /* STANDIN: declaration order decides the nm/wd/ym/ht slot tie */
            nm = n - 1;
            ym = y & ~7;
            wd = 0x140 - y;
            ht = n * 12;
            do {
                if (redraw) {
                    pf_video_blit(0, x, ym, save);
                    text_set_pos(x, y);
                    gfx_print_counted(p, 1, e->len);
                    text_draw_char(0x7c, 1);
                    redraw = 0;
                    gfx_page_copy_region(g_draw_page, x, y, ht, wd);
                }
                key = pf_key_get();
                if (key == 8) {
                    if (e->len != 0) {
                        e->len--;
                        p[e->len] = 0;
                        redraw = 1;
                    }
                } else if (key == 0xd) {
                    char *c; /* STANDIN: call result named so the call temp is made before the inner block */
                    c = automap_notes_tail(); /* STANDIN: call split from the test (same code) */
                    { /* STANDIN: inner block so s takes its id after the call temp */
                        short s; /* STANDIN: size-2 register temp between call and subtraction (frame slot order) */
                        if (c - g_automap_notes < 0x7ee) {
                            if (lines < nm) {
                                s = e->len; /* STANDIN: p[e->len++] = 0xd through s (same code) */
                                e->len++;
                                p[s] = 0xd;
                                redraw = 1;
                                lines++;
                            } else key = 0x1b;
                        }
                    }
                } else if ((isalnum(key) || ispunct(key) || key == ' ')
                           && automap_notes_tail() - g_automap_notes < 0x7ee && gfx_string_width(p, 1) + y < 0xe3) {
                    p[e->len++] = key;
                    p[e->len] = 0;
                    redraw = 1;
                }
            } while (key != 0x1b);
        }
        if (e->len == 0) {
            p[0] = 0;
            e->len = 0;
            e->x = e->y = e->len;
        }
        pf_video_blit(0, x, y & ~7, save);
        text_set_pos(x, y);
        gfx_print_counted(p, 1, e->len);
        gfx_page_copy_region(g_draw_page, x, y, n * 12, 0x140 - y);
    }
}

/* ---- from build/var/mod/parts/p11f6c.c */
extern void automap_redraw_window(int x0, int y0, int w, int h, int t); /* module prototype */
/* automap_redraw_page @ 00011f6c: draw the random stone border of the automap window */
#include "world.h"
int rand(void);
extern unsigned short rng_seed_from_ticks(unsigned short); extern void gfx_set_draw_page(unsigned char), gfx_draw_res(int, int, int, int, int), gfx_page_show(int);
extern int g_draw_page, g_res_base_hud;
void automap_redraw_page(int a)
{
    int x, y;
    gfx_set_draw_page(g_draw_page);
    rng_seed_from_ticks(g_automap_border_seed);
    for (y = 8; y < 0xb8; y += 8) {
        gfx_draw_res(((unsigned)(rand() * 2) >> 15) + 9, 0, y, g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)(rand() * 2) >> 15) + 5, 0x180, y, g_res_base_hud + 0x35, 0);
    }
    for (x = 0x10; x < 0x180; x += 0x10) {
        gfx_draw_res(((unsigned)(rand() * 2) >> 15) + 12, x, 0, g_res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)(rand() * 2) >> 15) + 18, x, 0xf0, g_res_base_hud + 0x35, 0);
    }
    automap_redraw_window(g_automap_origin_col, g_automap_origin_row, 0x30, 0x2f, a);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
}

/* ---- from build/var/mod/parts/p1207c.c */
extern void automap_edit_note(int x, int y, int n, void *save); /* module prototype */
extern void automap_redraw_page(int a); /* module prototype */
extern int mouse_poll_buttons(void);
extern void gfx_set_draw_page(unsigned char), ui_click_flush(void), cursor_hide(void);
extern void pagestack_push(unsigned char), pf_video_copy_page(unsigned char), pagestack_pop(void), cursor_show(void);
extern void *gfx_grab_sprite(int, int, int, int, int);
extern void res_sprite_free(void *);

extern short g_mouse, g_mouse_col;
extern short g_automap_note_btn_x0, g_automap_note_btn_y0, g_automap_note_btn_x1, g_automap_note_btn_y1;
extern int g_draw_page;
extern unsigned char g_gfx_show_page;
void automap_note_mode(void)
{
    int n, y;
    void *p;
    while (mouse_poll_buttons()) ;
    automap_redraw_page(0);
    gfx_set_draw_page(g_draw_page);
    for (;;) {
        while (!mouse_poll_buttons()) ;
        if (g_mouse >= g_automap_note_btn_x0 && g_mouse < g_automap_note_btn_x1
            && g_mouse_col >= g_automap_note_btn_y0 && g_mouse_col < g_automap_note_btn_y1)
            break;
        if (g_mouse >= 8 && g_mouse <= 0x188 && g_mouse_col >= 4 && g_mouse_col <= 0xce) {
            cursor_hide();
            pagestack_push(g_gfx_show_page);
            pf_video_copy_page(g_gfx_show_page ^ 1);
            n = 0x188 - g_mouse;
            n /= 12;
            if (n == 0) {
                pagestack_pop();
                cursor_show();
            } else {
                if (n > 4) n = 4;
                y = g_mouse_col & ~7;
                p = gfx_grab_sprite(g_mouse, y, n * 12, 0x140 - y, 0xff);
                pagestack_pop();
                automap_edit_note(g_mouse, g_mouse_col, n, p);
                res_sprite_free(p);
                cursor_show();
            }
        }
    }
    automap_redraw_page(1);
    ui_click_flush();
}

/* ---- from build/var/mod/parts/p121d8.c */
extern void automap_redraw_window(int x0, int y0, int w, int h, int t); /* module prototype */
extern char *automap_notes_tail(void); /* module prototype */
#include "world.h"
#define text_width_n ((int (*)(short *, int, int))text_width_n)
void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);
extern short g_automap_del_btn_x0, g_automap_del_btn_y0, g_automap_del_btn_x1, g_automap_del_btn_y1;
extern short g_mouse, g_mouse_col;

extern int g_draw_page;
extern int mouse_poll_buttons(void);

extern void ui_click_flush(void), gfx_page_show(int);
void automap_delete_note_mode(void)
{
    short *p, *q, *found;
    int used, off, mx, my, x, y, px, py, h, size, n;
    while (mouse_poll_buttons()) ;
    for (;;) {
        while (!mouse_poll_buttons()) ;
        mx = g_mouse;
        my = g_mouse_col;
        if (mx >= g_automap_del_btn_x0 && mx < g_automap_del_btn_x1 && my >= g_automap_del_btn_y0 && my < g_automap_del_btn_y1)
            break;
        if (mx >= 0x20 && mx <= 0x16f && my >= 0x10 && my <= 0xe3) {
            q = (short *)g_automap_notes;
            x = mx + g_automap_origin_col * 8;
            y = my + g_automap_origin_row * 5;
            found = 0;
            while (1) {
                p = q;
                if (p[2] == 0) break;
                q += 3;
                px = p[0];
                py = p[1];
                h = text_width_n(q, 1, p[2]);
                if (px < x && px + 11 > x && py < y && h + py > y) found = p;
                q = (short *)((char *)q + p[2]);
            }
            if (found) {
                size = found[2] + 6;
                used = automap_notes_tail() - g_automap_notes;
                off = (char *)found + size - g_automap_notes;
                n = used - off;
                memmove(found, (char *)found + size, n);
                memset((char *)found + n, 0, size);
                automap_redraw_window(g_automap_origin_col, g_automap_origin_row, 0x30, 0x2f, 1);
                gfx_page_show(g_draw_page);
                g_draw_page ^= 1;
            }
        }
    }
    ui_click_flush();
}

#undef text_width_n
/* ---- from build/var/mod/parts/p12354.c */
/* pf_printer_ready @ 00012354: printer ready? (INT 17h, AH=2) */
#include <i86.h>
int pf_printer_ready(void)
{
    union REGS r;
    r.w.ax = 0x200;
    r.w.dx = 0;
    int386(0x17, &r, &r);
    if ((r.h.ah & 0x80) && !(r.h.ah & 0x20) && (r.h.ah & 0x10) && !(r.h.ah & 8)) return 1;
    return 0;
}

/* ---- from build/var/mod/parts/p123b8.c */
/* automap_note_label_at @ 000123b8: find the automap note at (x, y) and produce its two-letter label */

int automap_note_label_at(int x, int y, char *out)
{
    short *p, *q = (short *)g_automap_notes;
    int found = 0, q1, q2; unsigned char c1 = 'A', c2 = ' ';
    while (1) {
        p = q;
        q += 3;
        if (p[2] == 0) break;
        q1 = p[0] / 8;
        q2 = p[1] / 5;
        if (q1 == x && q2 == y) { found = 1; break; }
        if (c1 == 'Z') {
            c1 = 'A';
            if (c2 == ' ') c2 = 'A';
            else c2++;
        } else c1++;
        q = (short *)((char *)q + p[2]);
    }
    out[0] = c1;
    out[1] = c2;
    return found;
}

/* ---- from build/var/mod/parts/p12474.c */
/* MATCH (round 65, lane AZ): slots of line / i from loop-weighted copy-out-and-back stand-ins (rough savings of i above line's, s raised with it so the register allocation stays); flags -3s -ox -oe -oa -ot -j -w0 */
#include <stdio.h>
void *memset(void *, int, unsigned);
extern char *mem_alloc(int);
extern void mem_free(void *), pf_file_write(void *, int, FILE *);
extern unsigned char g_crlf[];
extern char g_automap_notes[];
void automap_print_note_list(FILE *fp, FILE *out, int tofile)
{
    unsigned char *line, *s;
    char *p, *q;
    unsigned char c2, c1;
    int i, k, col, had;
    c1 = 'A';
    c2 = ' ';
    q = g_automap_notes;
    line = mem_alloc(0x4f);
    while (1) {
        p = q;
        q += 6;
        had = 0;
        if (*(short *)(p + 4) == 0) break;
        memset(line, ' ', 0x4f);
        line[0] = c1;
        line[1] = c2;
        line[2] = ':';
        if (c1 == 'Z') {
            c1 = 'A';
            if (c2 == ' ') c2 = 'A';
            else c2++;
        } else c1++;
        col = 4;
        for (i = 0, s = q; i < *(short *)(p + 4); i++, s++) {
            if (*s == '\r') {
                if (!tofile) {
                    for (k = 0; k < 0x4f; k++) fputc(line[k], fp);
                    fputc(g_crlf[0], fp);
                    fputc(g_crlf[1], fp);
                    had = 0;
                } else {
                    pf_file_write(line, 0x4f, out);
                    pf_file_write(g_crlf, 2, out);
                    had = 0;
                }
                memset(line, ' ', 0x4f);
                { int c; c = i; i = c; } /* STANDIN: copy out and back, +2 depth-2 refs of i (rough 1220 -> 2820 with the other one), no code */
                { unsigned char *c; c = s; s = c; } /* STANDIN: copy out and back, s's savings +800 so s keeps EBP against i, no code */
                col = 4;
            } else {
                { int c; c = i; i = c; } /* STANDIN: copy out and back, +2 depth-2 refs of i (rough 1220 -> 2820 with the other one), no code */
                line[col++] = *s;
                had = 1;
            }
        }
        if (!tofile) {
            if (had) {
                for (k = 0; k < 0x4f; k++) fputc(line[k], fp);
                fputc(g_crlf[0], fp);
                fputc(g_crlf[1], fp);
            }
            fputc(g_crlf[0], fp);
            fputc(g_crlf[1], fp);
        } else {
            if (had) {
                pf_file_write(line, 0x4f, out);
                pf_file_write(g_crlf, 2, out);
            }
            line[0] = '\n';
            pf_file_write(line, 1, out);
        }
        q += *(short *)(p + 4);
    }
    if (!tofile) {
        fputc(g_crlf[0], fp);
        fputc(g_crlf[1], fp);
    } else pf_file_write(g_crlf, 2, out);
    mem_free(line);
}

/* ---- from build/var/mod/parts/p126e8.c */
extern int automap_find_fixture_at(int x, int y, int i); /* module prototype */
extern unsigned automap_pick_wall_tile(int p, int x, int y); /* module prototype */
extern int pf_printer_ready(void); /* module prototype */
extern int automap_note_label_at(int x, int y, char *out); /* module prototype */
extern void automap_print_note_list(FILE *fp, FILE *out, int tofile); /* module prototype */
/* automap_print @ 000126e8: print the automap to the printer (fp) or write it to a file (out); under the module's -oa the merge loop walks ln[2] with p and ln[0] with a; with the shared declarations (world.h) b declared before a gives the original registers of the merge loop (round 21; the old fit copied fp into a local) */
#include <stdio.h>
#include "world.h"
#define M00072246_dJ ((unsigned short *)&g_fixture0_type)
 
extern void sys_beep(void), mem_free(void *), pf_file_write(void *, int, FILE *);
extern char *mem_alloc(int);
void *memset(void *, int, unsigned);

extern unsigned char g_automap_cells[], g_automap_print_glyphs_low[], g_automap_print_glyph_solid, g_crlf[];

#define W g_automap_width
#define H g_automap_height
void automap_print(FILE *fp, FILE *out, int tofile)
{
    unsigned char *ln[3]; char ch[2];
    unsigned char *b, *a, *p, *q;
    int x, y, v, i, k;
    if (!tofile) {
        if (!pf_printer_ready()) {
            sys_beep();
            return;
        }
        if (B00075618_b1.height > 0x50) fputc(0xf, fp);
    }
    ch[0] = 'A';
    ch[1] = ' ';
    ln[1] = mem_alloc(H);
    ln[2] = mem_alloc(H);
    ln[0] = mem_alloc(H);
    for (x = 0; x < W; x++) {
        memset(ln[1], ' ', H);
        memset(ln[2], ' ', H);
        memset(ln[0], ' ', H);
        for (y = 0, p = ln[1]; y < H; p++, y++) {
            i = W * y + x;
            v = g_automap_cells[i];
            if (v != 0xff) {
                if (v < 0x20) {
                    v = automap_pick_wall_tile(i, x, y);
                    if (v >= 0x20 && v <= 0x33) *p = g_automap_print_glyphs_low[v];
                    else *p = g_automap_print_glyph_solid;
                    continue;
                }
                if (v >= 0x20 && v <= 0x33) {
                    *p = g_automap_print_glyphs_low[v];
                    continue;
                }
            }
            *p = ' ';
        }
        for (y = 0, p = ln[2]; y < H; p++, y++)
            if (g_automap_cells[x + W * y] != 0xff)
                for (k = automap_find_fixture_at(x, y, 0); k != -1; k = automap_find_fixture_at(x, y, k + 1))
                    if (*(unsigned short *)((char *)M00072246_dJ + k * 0x16) >= 0x3c && *(unsigned short *)((char *)M00072246_dJ + k * 0x16) <= 0x41) *p = '*';
                    else *p = 0xfe;
        for (y = 0, q = ln[0]; y < H; q++, y++)
            if (automap_note_label_at(x, y, ch)) {
                q[0] = ch[0];
                q[1] = ch[1];
                q += 2;
            }
        if (!tofile) {
            for (y = 0, p = ln[1]; y < H; y++) fputc(*p++, fp);
            fputc('\r', fp);
            for (y = 0, p = ln[2]; y < H; y++) fputc(*p++, fp);
            fputc('\r', fp);
            for (y = 0, p = ln[0]; y < H; y++) fputc(*p++, fp);
            fputc(g_crlf[0], fp);
            fputc(g_crlf[1], fp);
        } else {
            for (y = 0, p = ln[2], a = ln[0], b = ln[1]; y < H; p++, a++, b++, y++) {
                if (*p != ' ') *b = *p;
                if (*a != ' ') *b = *a;
            }
            pf_file_write(ln[1], H, out);
            pf_file_write(g_crlf, 2, out);
        }
    }
    automap_print_note_list(fp, out, tofile);
    if (!tofile) {
        fputc(0xc, fp);
        fflush(fp);
    }
    mem_free(ln[1]);
    mem_free(ln[2]);
    mem_free(ln[0]);
}

#undef M00072246_dJ
#undef W
#undef H
/* ---- from build/var/mod/parts/p12a34.c */
extern void automap_print(FILE *fp, FILE *out, int tofile); /* module prototype */
#define automap_print ((void (*)(int, int, int))automap_print)
/* automap_save_file @ 00012a34: save automap n to AUTOMAPS\AUTOnnn.MAP */
extern void pf_file_delete(char *), pf_file_close(int), sys_beep(void); extern int pf_file_create(char *), pf_file_open_rw(char *);
extern char g_automap_file_name[];
void automap_save_file(int n)
{
    int h;
    g_automap_file_name[0xd] = n / 100 + '0';
    g_automap_file_name[0xe] = n % 10 + '0';
    g_automap_file_name[0xf] = (n - n / 100 * 100) / 10 + '0';
    pf_file_delete(g_automap_file_name);
    pf_file_close(pf_file_create(g_automap_file_name));
    h = pf_file_open_rw(g_automap_file_name);
    if (h == -1) { sys_beep(); return; }
    automap_print(0, h, 1);
    pf_file_close(h);
}

#undef automap_print
/* ---- from build/var/mod/parts/p12ae8.c */
extern void automap_build_cells(void); /* module prototype */
extern char *automap_notes_tail(void); /* module prototype */
/* automap_load_level @ 00012ae8: load the automap of level lev from WORK\LEVnnn.DAT (or restore the current level's live map); 0 when the file is missing */
/* In module 0x106c0 (-ox -oe -oa -ot, 2026-11-10): the module defines automap_notes_tail (20 nodes) and -oe expanded it
   here; the original calls it (f11558.c now spells it with 21 nodes, TODO there). Left under -oa: in the level size
   g_automap_width * g_automap_height the original loads w into edx and h into eax (result in h's register); ours puts the
   result in w's register, and with the operands swapped the loads come in the other order. Q1 no; Q2 no; Q3 the
   register of a commutative product (without -oa the original form matches); Q4 -. Tried: operands swapped,
   struct WH for the two shorts (recipe 27). Round 27: matches in the module with the saved map 0x56050/0x56054 as one
   record (world.h struct automap_notes): two zero-savings -oa nodes fewer flip the tie of the two loads (instrument, tiemodel). */
#include "world.h"
#define g_automap_cells ((char *)g_automap_cells)
void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);
 extern void *mem_alloc(int); extern void res_string_get(unsigned char *, int), mem_free(void *), pf_file_read(void *, unsigned, int), pf_file_seek(int, int, int), pf_file_close(int); extern int pf_file_open_read(char *);
extern int g_level; extern char g_automap_notes[], g_level_work_path[]; extern unsigned char g_automap_title[]; extern short g_automap_saved_fixture_count;
int automap_load_level(int lev)
{
    int fd, n, q, c;
    if (g_automap_saved_notes.data == 0) {
        g_automap_saved_notes.size = automap_notes_tail() - g_automap_notes;
        g_automap_saved_notes.data = mem_alloc(g_automap_saved_notes.size);
        memmove(g_automap_saved_notes.data, g_automap_notes, g_automap_saved_notes.size);
    }
    memset(g_automap_cells, 0xff, 0x4000);
    memset(g_automap_notes, 0, 0x800);
    res_string_get(g_automap_title, lev + 0x26d);
    if (lev == g_level) {
        automap_build_cells();
        memset(g_automap_notes, 0, 0x800);
        memmove(g_automap_notes, g_automap_saved_notes.data, g_automap_saved_notes.size);
        g_automap_saved_notes.size = 0;
        mem_free(g_automap_saved_notes.data);
        g_automap_saved_notes.data = 0;
    } else {
        q = lev / 100;
        c = q + '0';
        g_level_work_path[8] = c;
        g_level_work_path[10] = lev % 10 + '0';
        g_level_work_path[9] = (lev - q * 100) / 10 + '0';
        fd = pf_file_open_read(g_level_work_path);
        if (fd == -1) return 0;
        if (g_automap_saved_fixtures) {
            mem_free(g_automap_saved_fixtures);
            g_automap_saved_fixtures = 0;
        }
        pf_file_seek(0xd, 0, fd);
        pf_file_read(&n, 4, fd);
        pf_file_seek(n, 0, fd);
        pf_file_read(&g_automap_saved_fixture_count, 2, fd);
        if (g_automap_saved_fixture_count) {
            g_automap_saved_fixtures = mem_alloc(g_automap_saved_fixture_count * 0x16);
            pf_file_read(g_automap_saved_fixtures, g_automap_saved_fixture_count * 0x16, fd);
        }
        pf_file_seek(0x19, 0, fd);
        pf_file_read(&n, 4, fd);
        pf_file_seek(n, 0, fd);
        pf_file_read(&g_automap_width, 2, fd);
        pf_file_read(&g_automap_height, 2, fd);
        pf_file_read(g_automap_cells, g_automap_width * g_automap_height, fd);
        pf_file_read(&n, 4, fd);
        if (n < 0x7ff) pf_file_read(g_automap_notes, n, fd);
        pf_file_close(fd);
    }
    return 1;
}

#undef g_automap_cells
/* ---- from build/var/mod/parts/p12db0.c */
extern void automap_redraw_window(int x0, int y0, int w, int h, int t); /* module prototype */
extern void automap_note_mode(void); /* module prototype */
extern void automap_delete_note_mode(void); /* module prototype */
extern void automap_print(FILE *fp, FILE *out, int tofile); /* module prototype */
extern void automap_save_file(int n); /* module prototype */
extern int automap_load_level(int lev); /* module prototype */
/* automap_click @ 00012db0: automap screen: button under (x, y) with mouse buttons m: zoom level, notes, previous/next level, marks, exit */
#include "world.h"
struct B { short x0, y0, x1, y1; };
extern struct B g_automap_buttons[];
extern volatile unsigned char g_automap_live; extern unsigned char g_automap_scroll_cmd, g_automap_show_notes, g_status_tint_4[];
extern int g_automap_level, g_level, g_draw_page, g_res_base_hud; 
extern void gfx_set_draw_page(unsigned char), gfx_draw_res_remap(int, int, int, int, int, unsigned char *), gfx_draw_res(int, int, int, int, int), gfx_page_copy_region(int, int, int, int, int);
extern void gfx_page_show(int), view_redraw_screen(void), mouse_poll_move_input(void);

void automap_click(int x, int y, int m)
{
    int k;
    { extern int g_view_param_a, g_ray_column_base; int d; d = g_view_param_a; d = g_ray_column_base; } /* STANDIN: dead reads of scalars this function does not use - zero-savings -oa memory nodes in the pass-1 conflict list, in place of the nodes the party cell words 0x755d2 / 0x755d6 had as globals of their own (they are views of the position ints) */
    for (k = 0; g_automap_buttons[k].x0 != -1; k++) {
        if (x >= g_automap_buttons[k].x0 && x <= g_automap_buttons[k].x1 && y >= g_automap_buttons[k].y0 && y <= g_automap_buttons[k].y1) break;
    }
    if (g_automap_buttons[k].x0 == -1) {
        if (!(m & 2)) return;
        k = 11;
    } else if (m & 2) {
        if (k < 0 || k > 3) k = 11;
        else k += 12;
    }
    switch (k) {
    case 0: case 1: case 2: case 3: g_automap_scroll_cmd = 1 << k; break;
    case 12: case 13: case 14: case 15: g_automap_scroll_cmd = 1 << (k - 8); break;
    case 4:
        if (g_automap_show_notes && g_automap_live) {
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res_remap(0, g_automap_buttons[k].x0, g_automap_buttons[k].y0, g_res_base_hud + 0x3b, 0, g_status_tint_4);
            gfx_page_copy_region(g_draw_page, g_automap_buttons[k].x0, g_automap_buttons[k].y0, 0x3f, 0x28);
            automap_note_mode();
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res(0, g_automap_buttons[k].x0, g_automap_buttons[k].y0, g_res_base_hud + 0x3b, 0);
            gfx_page_copy_region(g_draw_page, g_automap_buttons[k].x0, g_automap_buttons[k].y0, 0x3f, 0x28);
        }
        break;
    case 5:
        if (g_automap_show_notes && g_automap_live) {
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res_remap(0, g_automap_buttons[k].x0, g_automap_buttons[k].y0, g_res_base_hud + 0x3f, 0, g_status_tint_4);
            gfx_page_copy_region(g_draw_page, g_automap_buttons[k].x0, g_automap_buttons[k].y0, 0x1a, 0x28);
            automap_delete_note_mode();
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res(0, g_automap_buttons[k].x0, g_automap_buttons[k].y0, g_res_base_hud + 0x3f, 0);
            gfx_page_copy_region(g_draw_page, g_automap_buttons[k].x0, g_automap_buttons[k].y0, 0x1a, 0x28);
        }
        break;
    case 6:
        do {
            if (++g_automap_level > 0x1f) g_automap_level = 0;
            g_automap_live = g_automap_level == g_level;
            if (g_automap_live) {
                g_automap_origin_col = g_party_col - 0x18;
                g_automap_origin_row = g_party_row - 0x18;
                if (g_automap_origin_col < -40) g_automap_origin_col = -40;
                if (g_automap_origin_row < -40) g_automap_origin_row = -40;
            } else {
                g_automap_origin_row = -4;
                g_automap_origin_col = -4;
            }
        } while (!automap_load_level(g_automap_level));
        gfx_set_draw_page(g_draw_page);
        automap_redraw_window(g_automap_origin_col, g_automap_origin_row, 0x30, 0x2f, 1);
        gfx_page_show(g_draw_page);
        g_draw_page ^= 1;
        break;
    case 7:
        do {
            if (--g_automap_level < 0) g_automap_level = 0x1f;
            g_automap_live = g_automap_level == g_level;
            if (g_automap_live) {
                g_automap_origin_col = g_party_col - 0x18;
                g_automap_origin_row = g_party_row - 0x18;
                if (g_automap_origin_col < -40) g_automap_origin_col = -40;
                if (g_automap_origin_row < -40) g_automap_origin_row = -40;
            } else {
                g_automap_origin_row = -4;
                g_automap_origin_col = -4;
            }
        } while (!automap_load_level(g_automap_level));
        gfx_set_draw_page(g_draw_page);
        automap_redraw_window(g_automap_origin_col, g_automap_origin_row, 0x30, 0x2f, 1);
        gfx_page_show(g_draw_page);
        g_draw_page ^= 1;
        break;
    case 8:
        g_automap_show_notes ^= 1;
        gfx_set_draw_page(g_draw_page);
        gfx_draw_res(g_automap_show_notes, g_automap_buttons[k].x0, g_automap_buttons[k].y0, g_res_base_hud + 0x38, 0);
        gfx_page_copy_region(g_draw_page, g_automap_buttons[k].x0, g_automap_buttons[k].y0, 0x20, 0x30);
        automap_redraw_window(g_automap_origin_col, g_automap_origin_row, 0x30, 0x2f, 1);
        gfx_page_show(g_draw_page);
        g_draw_page ^= 1;
        break;
    case 9:
        if (g_automap_live) {
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res(3, g_automap_buttons[k].x0, g_automap_buttons[k].y0, g_res_base_hud + 0x38, 0);
            gfx_page_copy_region(g_draw_page, g_automap_buttons[k].x0, g_automap_buttons[k].y0, 0x20, 0x30);
            automap_print(stdprn, 0, 0);
            gfx_draw_res(2, g_automap_buttons[k].x0, g_automap_buttons[k].y0, g_res_base_hud + 0x38, 0);
            gfx_page_copy_region(g_draw_page, g_automap_buttons[k].x0, g_automap_buttons[k].y0, 0x20, 0x30);
        }
        break;
    case 10:
        if (g_automap_live) {
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res(5, g_automap_buttons[k].x0, g_automap_buttons[k].y0, g_res_base_hud + 0x38, 0);
            gfx_page_copy_region(g_draw_page, g_automap_buttons[k].x0, g_automap_buttons[k].y0, 0x20, 0x30);
            automap_save_file(g_level);
            gfx_draw_res(4, g_automap_buttons[k].x0, g_automap_buttons[k].y0, g_res_base_hud + 0x38, 0);
            gfx_page_copy_region(g_draw_page, g_automap_buttons[k].x0, g_automap_buttons[k].y0, 0x20, 0x30);
        }
        break;
    case 11:
        gfx_set_draw_page(g_draw_page);
        gfx_draw_res(7, g_automap_buttons[k].x0, g_automap_buttons[k].y0, g_res_base_hud + 0x38, 0);
        gfx_page_copy_region(g_draw_page, g_automap_buttons[k].x0, g_automap_buttons[k].y0, 0x20, 0x30);
        g_automap_scroll_cmd = 0;
        view_redraw_screen();
        mouse_poll_move_input();
        break;
    }
}

/* ---- from build/var/mod/parts/p134b0.c */
extern void automap_redraw_window(int x0, int y0, int w, int h, int t); /* module prototype */
/* MATCH (round 60, module 0x106c0 -3s -ox -oe -oa -ot): the row g_automap_origin_row a plain scalar as the original's store-back / dead reload
   show (world.h, every file of the module), and the two clamps written without the `lim` local (its cross-block node, savings 6, put
   the column ahead of the row in the savings-8 tie: tietrace class A, row first needed). */
/* Round 57 (real gap +29, 6 compiles + trace): with the row a scalar in the whole module (world.h `int g_automap_origin_row`) this function is
   385/385 (61 lines: row / column EBX / ESI swapped, extern order no help) and only automap_centre_on_party is lost: its row and column tie at
   savings 4 and the row wins; tw.py: removing the g_party_col memory node fixes it, and with the party position 0x755d0..0x755d7 as one
   record (unsigned short fx; short x; unsigned short fy; short y) automap_centre_on_party matches, but automap_find_monster_at and automap_click then flip
   their ties (contradiction 1). Not changed. */
/* NEAR MISS (round 23, module 0x106c0 -oa, 68 worklist lines: a. first difference: the original caches the automap row g_automap_origin_row in ebx (load at entry, store back) where world.h's element form keeps it in memory; decision: contradiction 2 of "Shared declarations" (automap_centre_on_party needs the element form); no compile spent) 385/385 with -oa (-3s -ox -oe -oa -ot): the two cached globals swap registers (orig g_automap_origin_row in ebx, g_automap_origin_col in esi); automap module is -oa; 2026-11-08: extern order, symbol names and the module context (after automap_click, which matches with the same caching) do not change the cache registers; explicit locals y = g_automap_origin_row, x = g_automap_origin_col get ebx/esi right but lose the reloads at the automap_redraw_window call (29 lines) */
/* automap_scroll @ 000134b0: scroll the automap by the arrow/page keys and redraw it */
#include "world.h"
extern void gfx_set_draw_page(unsigned char), gfx_page_show(int);
extern unsigned char g_automap_scroll_cmd; extern int g_draw_page; 
void automap_scroll(void)
{
    if (g_automap_scroll_cmd & 1) {
        if (g_automap_origin_row > -0x28) g_automap_origin_row -= 4;
    } else if (g_automap_scroll_cmd & 2) {
        if (g_automap_origin_row < g_automap_height - 0x2b || g_automap_origin_row < -4) g_automap_origin_row += 4;
    } else if (g_automap_scroll_cmd & 4) {
        if (g_automap_origin_col > -0x28) g_automap_origin_col -= 4;
    } else if (g_automap_scroll_cmd & 8) {
        if (g_automap_origin_col < g_automap_width - 0x2c || g_automap_origin_col < -4) g_automap_origin_col += 4;
    } else if (g_automap_scroll_cmd & 0x10) {
        g_automap_origin_row -= 0x28;
        if (g_automap_origin_row < -0x28) g_automap_origin_row = -0x28;
    } else if (g_automap_scroll_cmd & 0x20) {
        g_automap_origin_row += 0x28;
        if (g_automap_origin_row > g_automap_height - 0x2f) g_automap_origin_row = g_automap_height - 0x2f;
    } else if (g_automap_scroll_cmd & 0x40) {
        g_automap_origin_col -= 0x28;
        if (g_automap_origin_col < -0x28) g_automap_origin_col = -0x28;
    } else if (g_automap_scroll_cmd & 0x80) {
        g_automap_origin_col += 0x28;
        if (g_automap_origin_col > g_automap_width - 0x30) g_automap_origin_col = g_automap_width - 0x30;
    }
    gfx_set_draw_page(g_draw_page);
    automap_redraw_window(g_automap_origin_col, g_automap_origin_row, 0x30, 0x2f, 1);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
}

/* ---- from build/var/mod/parts/p13634.c */
extern void automap_redraw_window(int x0, int y0, int w, int h, int t); /* module prototype */
extern void automap_build_cells(void); /* module prototype */
extern void automap_draw_screen_frame(void); /* module prototype */
extern void automap_scroll(void); /* module prototype */
/* automap_screen @ 00013634: the automap screen: build the map, run the scroll/click loop, then free the note buffers */
#include "world.h"
void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);
extern void clock_state_push(int), gfx_page_show_back(void), gfx_set_draw_page(unsigned char), gfx_page_show_with_item(int, short, unsigned char), ui_click_flush(void), ui_click_dispatch(void), mem_free(void *), clock_state_pop(void);
extern unsigned char g_text_buf[], g_ui_screen; extern volatile unsigned char g_automap_live; extern unsigned char g_held_item_flag, g_automap_cells[]; extern int g_automap_level, g_level, g_draw_page; extern short g_held_item, g_mouse_buttons, g_automap_saved_fixture_count; extern char g_automap_notes[];
void automap_screen(int unused)
{
    int k;
    clock_state_push(0);
    for (k = 0; k < 0x100; k++) g_text_buf[k] = k;
    g_automap_title[0] = 0;
    gfx_page_show_back();
    gfx_set_draw_page(g_draw_page);
    g_automap_origin_col = g_party_col - 0x18;
    g_automap_origin_row = g_party_row - 0x18;
    if (g_automap_origin_col < -0x28) g_automap_origin_col = -0x28;
    if (g_automap_origin_row < -0x28) g_automap_origin_row = -0x28;
    g_automap_width = B00075618_b1.width;
    g_automap_height = B00075618_b1.height;
    g_automap_level = g_level;
    g_automap_live = 1;
    memset(g_automap_cells, 0xff, g_automap_width * g_automap_height);
    automap_build_cells();
    automap_draw_screen_frame();
    automap_redraw_window(g_automap_origin_col, g_automap_origin_row, 0x30, 0x2f, 1);
    gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
    g_draw_page ^= 1;
    ui_click_flush();
    g_ui_screen = 4;
    while (1) {
        if (g_ui_screen != 4) break;
        if ((*(volatile unsigned char *)&g_automap_scroll_cmd)) automap_scroll();
        if (g_mouse_buttons == 0) g_automap_scroll_cmd = 0;
        ui_click_dispatch();
    }
    if (g_automap_saved_notes.data) {
        memset(g_automap_notes, 0, 0x800);
        memmove(g_automap_notes, g_automap_saved_notes.data, g_automap_saved_notes.size);
        mem_free(g_automap_saved_notes.data);
        g_automap_saved_notes.data = 0;
        g_automap_saved_notes.size = 0;
    }
    if (g_automap_saved_fixtures) {
        mem_free(g_automap_saved_fixtures);
        g_automap_saved_fixtures = 0;
        g_automap_saved_fixture_count = 0;
    }
    clock_state_pop();
}

/* ---- module data _DATA 00051760-0005608c (docs/data/dataown.CODE2.csv: range given by hand, see docs/MODULES.md Data round), generated by tools/data2c.py */
unsigned char g_automap_cells[16384] = { 0 };
char g_automap_notes[2048] = { 0 };
unsigned char g_crlf[2] = { 0xd, 10 };
struct B g_automap_buttons[4] = { 0xb4, 3, 0xda, 0xc, 0xb4, 0xe7, 0xda, 0xf0, 6, 0x6e, 0x18, 0x84, 0x177, 0x6e, 0x18a, 0x84 };
short g_automap_note_btn_x0 = 0xa8;
short g_automap_note_btn_y0 = 0xf8;
short g_automap_note_btn_x1 = 0xe5;
short g_automap_note_btn_y1 = 0x119;
short g_automap_del_btn_x0 = 0xf3;
short g_automap_del_btn_y0 = 0xf5;
short g_automap_del_btn_x1 = 0x10e;
short g_automap_del_btn_y1 = 0x11e;
unsigned char g_automap_buttons_rest[56] = { 0xae, 0, 0x24, 1, 0xbb, 0, 0x2e, 1, 0xf3, 0, 0x24, 1, 0, 1, 0x2e, 1, 0x1a, 1, 0, 1, 0x32, 1, 0x2f, 1, 0x36, 1, 0, 1, 0x4e, 1, 0x2f, 1, 0x52, 1, 0, 1, 0x6a, 1, 0x2f, 1, 0x6e, 1, 0, 1, 0x86, 1, 0x2f, 1, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };   /* no name in the sources */
unsigned char g_automap_scroll_cmd = 0;
volatile unsigned char g_automap_live = 1;
unsigned char g_automap_legend_tiles[13] = { 6, 0x22, 0x2a, 0x2f, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38 };
unsigned char g_automap_show_notes = 1;
char g_automap_file_name[22] = {
    0x41, 0x55, 0x54, 0x4f, 0x4d, 0x41, 0x50, 0x53, 0x5c, 0x41, 0x55, 0x54, 0x4f, 0x3f, 0x3f, 0x3f,
    0x2e, 0x4d, 0x41, 0x50, 0, 0x6f
};
unsigned g_automap_wall_tiles[8] = { 6, 0xf, 0xe, 5, 0xc, 4, 0, 10 };
unsigned char g_automap_pad_0d[1] = { 0xd };   /* no name in the sources */
unsigned char g_automap_print_glyphs_low[31] = { 0, 0, 0, 1, 0, 0, 0, 3, 0, 0, 0, 9, 0, 0, 0, 2, 0, 0, 0, 7, 0, 0, 0, 8, 0, 0, 0, 0xb };
unsigned char g_automap_print_glyph_solid = 0xdb;
unsigned char g_automap_print_glyphs[23] = { 0xdf, 0xdc, 0xdd, 0xde, 0xdf, 0xdc, 0xdd, 0xde, 0xcd, 0xcd, 0xba, 0xba, 0xfa, 0xfa, 0xfa, 0xfa, 0xe9, 0xb0, 9, 0xb2, 1, 0xf3, 0 };   /* no name in the sources */
char *g_automap_saved_fixtures = 0;
short g_automap_saved_fixture_count = 0;
unsigned char g_automap_pad_4e[2] = { 0x1a, 1 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
struct automap_notes g_automap_saved_notes = { 0 };
unsigned char g_automap_title[52] = { 0 };
/* ---- end of module data _DATA */
