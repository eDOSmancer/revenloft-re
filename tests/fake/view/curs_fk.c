/* Helpers of the cursor-shape test (tests/integ/curs2.txt, docs/REFACTOR.md 6.4 step 3.12), linked into that relinked
   program only.  Every function returns 0, so the log shows no stray eax of a void game function.
     fk_c_level N   for the current level: the objects that decide the cursor shape - up to N monsters of each kind
                    (hostile: mon_type_is_hostile; talk target; bystander; other) and up to N fixtures of each kind
                    (clickable: fixture_type_is_clickable; two-layer; other), present ones only - each "aimed at":
                    the party is put on a cell one, then two cells away from the object (west, east, north, south, in
                    that order) with facing 0, 90, 180, 270, and one world_step_and_render is drawn for each, until the object is in the
                    draw list with a distance (then that placement is kept; "not in view" if none).  Then the probes
                    of fk_c_probes with the object's own box centre and the two points just outside its box first.
                    Before the search the object's line names the kind, index, type and cell.
     fk_c_decals N  the cells of the map whose wall-object record has the decal bit (count, CRC of their positions),
                    then for the first N of them the party on each of the four neighbour cells with the four facings:
                    the page drawn (four plane CRCs) per placement
   A probe at screen position (row, col): the shape the cursor takes there, as cursor_show draws it on the page shown
   (the draw list of the frame drawn last is made the shown page's list: g_draw_page is flipped for the probes): the
   cursor is hidden (g_mouse.on = 0) at the probe position, the 32 x 16 block there is saved and cleared to colour 0,
   cursor_show is called and the block is read back: the number of non-zero pixels and the CRC of the block identify
   the shape drawn; then cursor_hide and the saved block restore the page.  view_target_at_cursor (the value cursor_show
   chooses the shape by: 2 talk / click, 1 hostile, 0 none) is printed as well.  The probes besides the object's: a
   grid of 4 rows x 3 columns over the 3D window and one point outside it.  The generator is pinned before each
   frame (srand 77), the world is frozen (g_world_active = 0) during the search and restored afterwards. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <conio.h>
#include "script.h"
#include "vram.h"
struct fk_rec22 { int row, col; unsigned int flags; unsigned short cell, type; short timer, count; unsigned short bits; };
struct fk_lev { unsigned char unk_0; short width, height, scenery_right, scenery_left; unsigned char wall_height;
                short wall_tex0[64], wall_tex1[64], wall_tex2[64], wall_tex3[64]; unsigned char unk_20a[0x80];
                short n_monsters, n_floor_items, n_fixtures; };
struct fk_de { short column; unsigned short dist; unsigned short image; short idx, kind, order, unk_0c, box_x0, box_x1, box_y0, box_y1; };
struct fk_mouse { short x, y, buttons, on; unsigned char page; };
extern struct fk_lev g_level_header;
extern struct fk_rec22 g_monsters[100], g_fixtures[450];
extern int g_party_x, g_party_y, g_party_facing, g_draw_page;
extern unsigned char g_world_active, g_view_draw_list[];
extern unsigned short g_view_draw_count[];
extern struct fk_mouse g_mouse;
extern short g_cursor[2], g_cursor_shapes_enabled, g_mouse_cb_row, g_mouse_cb_col, g_move_panel_active, g_view_zone_active;
extern void world_step_and_render(void), cursor_show(void), cursor_hide(void), pagestack_push(int), pagestack_pop(void), gfx_get_block(unsigned char *, int, int, int, int),
    gfx_put_block(unsigned char *, int, int, int, int);
extern int view_target_at_cursor(int, int), mon_type_is_hostile(int), mon_type_is_talk_target(int), mon_type_is_bystander(int);
extern int fixture_type_is_clickable(int), fixture_type_is_two_layer(int);
extern unsigned char *level_find_cell_object(int, int);

#define DE(page, i) ((struct fk_de *)(g_view_draw_list + (page) * 400 * 22) + (i))
static unsigned char before[0x400], after[0x400], blank[0x400];

static void probe(const char *what, int row, int col)
{
    int on = g_mouse.on, en = g_cursor_shapes_enabled, t, k, n = 0; unsigned long c = 0;
    g_mouse_cb_row = (short)row; g_mouse_cb_col = (short)col; g_move_panel_active = 0; g_view_zone_active = 0;
    g_cursor_shapes_enabled = 1; g_mouse.on = 0;
    memset(blank, 0, sizeof blank); memset(after, 0, sizeof after);
    pagestack_push(g_mouse.page); gfx_get_block(before, row, col, 32, 16); gfx_put_block(blank, row, col, 32, 16); pagestack_pop();
    cursor_show();
    pagestack_push(g_mouse.page); gfx_get_block(after, g_mouse.x, g_mouse.y, 32, 16); pagestack_pop();
    cursor_hide();
    pagestack_push(g_mouse.page); gfx_put_block(before, row, col, 32, 16); pagestack_pop();
    for (k = 0; k < 32 * 16; k++) if (after[k]) n++;
    c = fk_crc(0, after, sizeof after);
    t = view_target_at_cursor(row, col);
    fk_out("    probe %s %d,%d: target %d, cursor at %d,%d: %d pixels, crc %08lx", what, row, col, t, g_mouse.x, g_mouse.y, n, c);
    g_mouse.on = (short)on; g_cursor_shapes_enabled = (short)en;
}

static void probes(void)
{
    static const int R[4] = { 0x20, 0x60, 0xa0, 0xe8 }, C[3] = { 0x40, 0xa0, 0x100 };
    int i, j;
    for (i = 0; i < 4; i++) for (j = 0; j < 3; j++) probe("grid", R[i], C[j]);
    probe("outside", 0x150, 0xa0);
}

static int find(int kind, int idx)
{
    int i, p = g_draw_page;
    for (i = 0; i < g_view_draw_count[p]; i++) if (DE(p, i)->kind == kind && DE(p, i)->idx == idx && DE(p, i)->dist) return i;
    return -1;
}

static int aim(int kind, int idx, int col, int row)
{
    static const int dc[8] = { -1, 1, 0, 0, -2, 2, 0, 0 }, dr[8] = { 0, 0, -1, 1, 0, 0, -2, 2 };
    int d, f, e;
    for (d = 0; d < 8; d++) {
        if (col + dc[d] < 0 || row + dr[d] < 0 || col + dc[d] >= g_level_header.width || row + dr[d] >= g_level_header.height) continue;
        for (f = 0; f < 4; f++) {
            g_party_x = ((col + dc[d]) << 16) | 0x8000; g_party_y = ((row + dr[d]) << 16) | 0x8000; g_party_facing = f * 90;
            srand(77); world_step_and_render();
            if ((e = find(kind, idx)) >= 0) {
                struct fk_de *x = DE(g_draw_page, e);
                fk_out("    from %d,%d facing %d: entry %d of %d, dist %u image %u box rows %d..%d cols %d..%d", col + dc[d], row + dr[d], f * 90, e,
                       g_view_draw_count[g_draw_page], x->dist, x->image, x->box_x0, x->box_x1, x->box_y0, x->box_y1);
                g_draw_page ^= 1;                              /* the list just drawn is the shown page's for the probes */
                probe("centre", (x->box_x0 + x->box_x1) / 2, (x->box_y0 + x->box_y1) / 2);
                probe("above", x->box_x0 - 1, (x->box_y0 + x->box_y1) / 2);
                probe("left", (x->box_x0 + x->box_x1) / 2, x->box_y0 - 1);
                probes();
                g_draw_page ^= 1;
                return 1;
            }
        }
    }
    fk_out("    not in view");
    return 0;
}

static int mkind(int t) { return mon_type_is_hostile(t) ? 0 : mon_type_is_talk_target(t) ? 1 : mon_type_is_bystander(t) ? 2 : 3; }
static int fkind(int t) { return fixture_type_is_clickable(t) ? 0 : fixture_type_is_two_layer(t) ? 1 : 2; }

int fk_c_level(int n)
{
    static const char *MK[4] = { "hostile", "talk", "bystander", "other" }, *FK[3] = { "clickable", "two-layer", "other" };
    int k, i, got; unsigned char wa = g_world_active; long px = g_party_x, py = g_party_y; int pf = g_party_facing;
    g_world_active = 0;
    fk_out("  level: %d monsters, %d fixtures; cursor enabled %d shapes %d", g_level_header.n_monsters, g_level_header.n_fixtures, g_cursor[0], g_cursor_shapes_enabled);
    for (k = 0; k < 4; k++)
        for (i = got = 0; i < g_level_header.n_monsters && got < n; i++) {
            if (g_monsters[i].flags & 0x2000000 || mkind(g_monsters[i].type) != k) continue;
            got++;
            fk_out("  monster %d %s type 0x%x cell %d,%d", i, MK[k], g_monsters[i].type, g_monsters[i].col >> 16, g_monsters[i].row >> 16);
            aim(0, i, g_monsters[i].col >> 16, g_monsters[i].row >> 16);
        }
    for (k = 0; k < 3; k++)
        for (i = got = 0; i < g_level_header.n_fixtures && got < n; i++) {
            if (fkind(g_fixtures[i].type) != k) continue;
            got++;
            fk_out("  fixture %d %s type 0x%x cell %d,%d", i, FK[k], g_fixtures[i].type, g_fixtures[i].col >> 16, g_fixtures[i].row >> 16);
            aim(1, i, g_fixtures[i].col >> 16, g_fixtures[i].row >> 16);
        }
    g_world_active = wa; g_party_x = px; g_party_y = py; g_party_facing = pf;
    return 0;
}

extern unsigned char g_gfx_draw_page;
static void drawn(const char *what)
{
    int p, oldidx, oldmap; unsigned long c[4]; unsigned char *page = (unsigned char *)0xa0000 + g_gfx_draw_page * 0x8000;
    oldidx = inp(0x3ce); outp(0x3ce, 4); oldmap = inp(0x3cf);
    for (p = 0; p < 4; p++) { outp(0x3cf, p); c[p] = fk_crc(0, VBLOCK(page, 32000), 32000); }
    outp(0x3cf, oldmap); outp(0x3ce, oldidx);
    fk_out("    %s drawn %08lx %08lx %08lx %08lx", what, c[0], c[1], c[2], c[3]);
}

int fk_c_decals(int n)
{
    static const int dc[4] = { -1, 1, 0, 0 }, dr[4] = { 0, 0, -1, 1 };
    int c, r, d, f, cnt = 0, done = 0; unsigned long crc = 0; unsigned char *m, wa = g_world_active; long px = g_party_x, py = g_party_y; int pf = g_party_facing;
    char what[40];
    g_world_active = 0;
    for (c = 0; c < g_level_header.width; c++)
        for (r = 0; r < g_level_header.height; r++)
            if ((m = level_find_cell_object(c, r)) != 0 && (m[1] & 0x10)) { cnt++; crc = fk_crc(crc, (unsigned char *)&c, 2); crc = fk_crc(crc, (unsigned char *)&r, 2); }
    fk_out("  decal cells: %d, crc %08lx", cnt, crc);
    for (c = 0; c < g_level_header.width && done < n; c++)
        for (r = 0; r < g_level_header.height && done < n; r++) {
            if (!(m = level_find_cell_object(c, r)) || !(m[1] & 0x10)) continue;
            done++;
            fk_out("  decal cell %d,%d kind %d byte1 %02x pic %d", c, r, m[0], m[1], m[9]);
            for (d = 0; d < 4; d++) {
                if (c + dc[d] < 0 || r + dr[d] < 0 || c + dc[d] >= g_level_header.width || r + dr[d] >= g_level_header.height) continue;
                for (f = 0; f < 4; f++) {
                    g_party_x = ((c + dc[d]) << 16) | 0x8000; g_party_y = ((r + dr[d]) << 16) | 0x8000; g_party_facing = f * 90;
                    srand(77); world_step_and_render();
                    sprintf(what, "from %d,%d facing %d", c + dc[d], r + dr[d], f * 90);
                    drawn(what);
                }
            }
        }
    g_world_active = wa; g_party_x = px; g_party_y = py; g_party_facing = pf;
    return 0;
}
