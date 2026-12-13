/* @modular CODE2 */
#include "c2state.h"
#include "fixes.h"
#if FIX_B1122
extern void rng_draw_seed(unsigned); extern int rng_draw_next(void); extern unsigned short rng_draw_seed_from_ticks(unsigned short);   /* FIX_B1122: the drawing generator (src/core/rng.c) */
#endif
#include "c2lib.h"
#include "c2res.h"
#include "rescodes.h"                  /* FONT_SPRITE_SET (lane 5.X) */
#include "lev_fmt.h"
#include "resfiles.h"
extern short g_automap_width;
extern short g_automap_height;
extern int g_automap_border_seed;
extern int g_automap_level;
extern int g_automap_floor_seed;
extern int g_automap_origin_col;
extern int g_automap_origin_row;
/* @fragment CODE2:m106c0:2 */
#include "c2amap.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2items.h"
#include "c2level.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2spell.h"
#include "c2text.h"
#include "c2world.h"
/* The automap: the map window of the game (cells, party marker, monsters, doors, floor items, player notes),
   its scrolling and note editing, and printing / saving it to a file.
   Entry points: automap_screen (the automap screen loop), automap_click, automap_scroll, automap_print,
   automap_save_file, automap_load_level, automap_redraw_page and the automap_find_*_at lookups.
   The window shows either the live level (g_automap_live set) or a level loaded from a save for viewing. */

#include "codes.h"
#include "keys.h"
#define AUTOMAP_NOTES_SIZE         0x800  /* bytes of the notes buffer g_automap_notes */
#define AUTOMAP_LAST_LEVEL        0x1f
#define AUTOMAP_WINDOW_COLS       0x30    /* cells shown across */
#define AUTOMAP_WINDOW_ROWS       0x2f    /* cells shown down */
#define AUTOMAP_ORIGIN_MIN        (-0x28) /* smallest scroll origin (cells) */
#define AUTOMAP_CENTRE_OFFSET     0x18    /* origin = party cell - 24 centres the party */
#define AUTOMAP_CLASS_NONE         0xff   /* class byte: cell not shown */
#define AUTOMAP_CLASS_WALL_LIMIT   0x20   /* class bytes below this are wall-like classes */
#define AUTOMAP_CLASS_WALL         1      /* plain wall */
#define AUTOMAP_CLASS_DOOR         2      /* wall cell with a door cell object in some state */
#if FIX_B1131 && !defined(__WATCOMC__)
/* FIX_B1131, lane 6.O (docs/gamepad.md 2, 9; include/engpad.h): the automap on the game pad.  Its loop takes clicks from
   the click ring: the targets are its own button rectangles (amt->buttons), A queues the left click there (held on a
   scroll edge: again as a held stick repeats), the right stick clicks the scroll edge it points to, LB / RB the previous /
   next level, B a right click on the map (no button there: the screen is left).  The note modes wait for the mouse: in
   the add mode the D-pad moves a free point over the map window (two cells a step) and A clicks there (the note's text
   on the letter grid), B clicks the add button again (the mode ends); in the delete mode the notes in sight are the
   targets, B the delete button. */
#include "engpad.h"
static int pada_targets(int *out, int max)
{
    static const unsigned edge[4] = { EPAD_RS_LEFT, EPAD_RS_RIGHT, EPAD_RS_UP, EPAD_RS_DOWN };
    int n = 0, k, *e;
    for (k = 0; amt->buttons[k].x0 != -1 && k < AUTOMAP_BTN_PAGE_FIRST && n < max; k++) {
        e = out + EPAD_TINTS * n++;
        e[0] = k; e[1] = amt->buttons[k].x0; e[2] = amt->buttons[k].y0; e[3] = amt->buttons[k].x1 - amt->buttons[k].x0 + 1; e[4] = amt->buttons[k].y1 - amt->buttons[k].y0 + 1;
        e[5] = (amt->buttons[k].x0 + amt->buttons[k].x1) / 2; e[6] = (amt->buttons[k].y0 + amt->buttons[k].y1) / 2;
        e[7] = k < 4 ? EPAD_T_REPEAT | EPAD_T_BUTTON(edge[k]) : k == AUTOMAP_BTN_NEXT_LEVEL ? EPAD_T_BUTTON(EPAD_RB) : k == AUTOMAP_BTN_PREV_LEVEL ? EPAD_T_BUTTON(EPAD_LB) : 0;
    }
    return n;
}
static const struct epad_screen pada_screen = { .kind = EPAD_QUEUE, .back = EPAD_BACK_RIGHT, .back_row = 0x60, .back_col = 0x60, .start_id = AUTOMAP_BTN_EXIT,
                                               .grid_row = -1, .targets = pada_targets };
static int pada_button(int *out, int max, int k, int id)
{
    int *e = out;
    if (max < 1) return 0;
    e[0] = id; e[1] = amt->buttons[k].x0; e[2] = amt->buttons[k].y0; e[3] = amt->buttons[k].x1 - amt->buttons[k].x0; e[4] = amt->buttons[k].y1 - amt->buttons[k].y0;
    e[5] = (amt->buttons[k].x0 + amt->buttons[k].x1) / 2; e[6] = (amt->buttons[k].y0 + amt->buttons[k].y1) / 2; e[7] = 0;
    return 1;
}
static int pada_add_targets(int *out, int max) { return pada_button(out, max, AUTOMAP_BTN_ADD_NOTE, 1000); }
static const struct epad_screen pada_add = { .kind = EPAD_CLICKS, .back = EPAD_BACK_TARGET, .back_id = 1000, .grid_row = -1, .targets = pada_add_targets,
                                             .free_dr = 16, .free_dc = 10, .free_row0 = 0x10, .free_row1 = 0x180, .free_col0 = 0xa, .free_col1 = 0xc4 };
static int pada_del_targets(int *out, int max)
{
    short *note, *next = (short *)g_automap_notes;
    int n = 0, row, col, k = 0, *e;
    for (;;) {
        note = next;
        if (note[2] == 0) break;
        next += 3;
        row = note[0] - g_automap_origin_col * 8; col = note[1] - g_automap_origin_row * 5;
        /* lane 6.P: the click one column into the note - the delete mode's hit test is strictly inside its text, and a text
           of one narrow letter ('.', 'I') is 2 pixels wide (two columns in missed it) */
        if (row + 5 >= 0x20 && row + 5 <= 0x16f && col + 1 >= 0x10 && col + 1 <= 0xe3 && n < max - 1) {
            e = out + EPAD_TINTS * n++;
            e[0] = k; e[1] = row; e[2] = col; e[3] = 11; e[4] = 8; e[5] = row + 5; e[6] = col + 1; e[7] = 0;
        }
        next = (short *)((char *)next + note[2]);
        k++;
    }
    return n + pada_button(out + EPAD_TINTS * n, max - n, AUTOMAP_BTN_DELETE_NOTE, 1000);
}
static const struct epad_screen pada_del = { .kind = EPAD_CLICKS, .back = EPAD_BACK_TARGET, .back_id = 1000, .grid_row = -1, .targets = pada_del_targets };
#endif
#define AUTOMAP_CLASS_DOOR_NO_OBJECT 3    /* wall cell marked as door but without a cell object */
#define AUTOMAP_CLASS_DOOR_8000    4      /* door whose open state is 0x8000 */
#define AUTOMAP_CLASS_MARKED_WALL  5      /* wall cell with the mark bit set */
#define AUTOMAP_FLOOR_INDOOR       '/'    /* open floor of a level with a ceiling (no sky) */
#define AUTOMAP_FLOOR_OUTDOOR      '.'    /* open floor under the sky */
#define MONSTER_TYPE_UNDEAD   0x20     /* undead bit of the monster type flag word (MTYPE_UNDEAD in codes.h) */
#define AUTOMAP_VISIBLE_RADIUS 10      /* cells from the party within which a visible monster shows on the map */

#include "world.h"
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdio.h>
#include "eng_prn.h"
#include "eng_out.h"
/* the party position, the monster types and the resource base of the HUD pictures; their one declaration in a
   header is lane 4.H's (docs/refactor/phase4-lanes.md, "After wave A") */

/* the map cell of a 16.16 position (its high half) and the position inside the cell (its low half) */
#define POS_CELL(v) ((v) >> 16)
#define POS_FRAC(v) ((v) & 0xffff)

/* The player notes at g_automap_notes are a chain of variable-length records: x, y (map pixels), length, then
   length text bytes; a record of length 0 ends the chain. */
#include "c2scrn.h"                     /* struct automap_note (lane 4.U4: in the header of the note rules) */

/* Centres the automap scroll origin on the party: origin = party cell - 24 in both axes, clamped at -40. */
void automap_centre_on_party(void)
{
    g_automap_origin_col = POS_CELL(gw->party_x) - AUTOMAP_CENTRE_OFFSET;
    g_automap_origin_row = POS_CELL(gw->party_y) - AUTOMAP_CENTRE_OFFSET;
    if (g_automap_origin_col < AUTOMAP_ORIGIN_MIN) g_automap_origin_col = AUTOMAP_ORIGIN_MIN;
    if (g_automap_origin_row < AUTOMAP_ORIGIN_MIN) g_automap_origin_row = AUTOMAP_ORIGIN_MIN;
}

/* Index of the first fixture (door record) at map position (col, row), searching from index start on, or -1.
   Searches the live fixture table when g_automap_live is set, otherwise the fixture table of the saved level
   being viewed. */
int automap_find_fixture_at(int col, int row, int start)
{
    const struct placed_object *saved = P32_GET(g_automap_saved_fixtures);
    int k;
    if (g_automap_live) {
        for (k = start; k < gd->level_header.n_fixtures; k++)
            if (POS_CELL(gw->fixtures[k].col) == col && POS_CELL(gw->fixtures[k].row) == row) return k;
    } else {
        for (k = start; k < g_automap_saved_fixture_count; k++)
            if (POS_CELL(saved[k].col) == col && POS_CELL(saved[k].row) == row) return k;
    }
    return -1;
}

/* Index of the first floor item at map position (col, row), searching from index start on, or -1.
   Only the live level has floor items to look up: returns -1 when g_automap_live is clear. */
int automap_find_floor_item_at(int col, int row, int start)
{
    int k;
    if (g_automap_live) {
        for (k = start; k < gd->level_header.n_floor_items; k++)
            if (POS_CELL(g->floor_items[k].col) == col && POS_CELL(g->floor_items[k].row) == row) return k;
    }
    return -1;
}

/* Index of the first secret door (fixture of type 0x54) at map position (col, row), searching from index
   start on, or -1. */
int automap_find_secret_door_at(int col, int row, int start)
{
    int k;
    for (k = start; k < gd->level_header.n_fixtures; k++)
        if (gw->fixtures[k].type == FIXTURE_TYPE_SECRET_DOOR && POS_CELL(gw->fixtures[k].col) == col && POS_CELL(gw->fixtures[k].row) == row) return k;
    return -1;
}

/* Index of the first monster at (col, row), searching from index index on, that the automap may show, or -1.
   A living hostile monster is shown when detect-enemies is active, or when detect-undead is active and the
   monster type has the undead flag, or otherwise when its cell is in view and it is within 10 cells of the
   party in both axes. */
int automap_find_monster_at(int col, int row, int index)
{
    const struct monster *m;
    for (; index < gd->level_header.n_monsters; index++) {
        m = &gh->monsters[index];
        if (m->absent) continue;
        if (!mon_type_is_hostile(m->type) || POS_CELL(m->col) != col || POS_CELL(m->row) != row) continue;
        if (g_detect_enemies_count) return index;
        if (g_detect_undead_count) {
            if (P32_GET(gw->monster_types)[m->type].flags & MONSTER_TYPE_UNDEAD) return index;
        } else if ((g->level_map[m->cell] & CELL_IN_VIEW) && abs(POS_CELL(m->col) - POS_CELL(gw->party_x)) <= AUTOMAP_VISIBLE_RADIUS
                   && abs(POS_CELL(m->row) - POS_CELL(gw->party_y)) <= AUTOMAP_VISIBLE_RADIUS)
            return index;
    }
    return -1;
}

/* Index of the first living monster at (col, row), searching from index start on, whose type is a talk
   target or a bystander (a non-hostile character), or -1. */
int automap_find_ally_at(int col, int row, int start)
{
    const struct monster *m;
    int k;
    for (k = start; k < gd->level_header.n_monsters; k++) {
        m = &gh->monsters[k];
        if (!m->absent && (mon_type_is_talk_target(m->type) || mon_type_is_bystander(m->type))
            && POS_CELL(m->col) == col && POS_CELL(m->row) == row)
            return k;
    }
    return -1;
}
/* Chooses the tile to draw for the wall-class cell at automap index cell_index (column col, row row).
   g_automap_cells holds one class byte per cell (AUTOMAP_CLASS_*): 0xff = not shown, below 0x20 = a wall-like
   class, '/' and '.' = open floor.
   wall_mask collects the neighbours that are wall-like (west 1, north 2, south 4, east 8), open_mask the
   neighbours that are open floor (same bit values).  The tile is amt->wall_tiles[wall_mask], or, for
   the door classes, the mask value itself (tiles 0-15 are the mask-indexed pieces) or a fixed tile chosen by
   the masks (0x20-0x2b, 0x33). */
#include "world.h"
unsigned automap_pick_wall_tile(int cell_index, int col, int row)
{
    unsigned wall_mask, open_mask; int cell_class;
    wall_mask = 0;
    open_mask = 0;
    if (col != 0) {
        if (g_automap_cells[cell_index - 1] < AUTOMAP_CLASS_WALL_LIMIT) wall_mask = 1;
        if (g_automap_cells[cell_index - 1] == AUTOMAP_FLOOR_INDOOR || g_automap_cells[cell_index - 1] == AUTOMAP_FLOOR_OUTDOOR) open_mask++;
    }
    if (col < g_automap_width - 1) {
        if (g_automap_cells[cell_index + 1] < AUTOMAP_CLASS_WALL_LIMIT) wall_mask += 8;
        if (g_automap_cells[cell_index + 1] == AUTOMAP_FLOOR_INDOOR || g_automap_cells[cell_index + 1] == AUTOMAP_FLOOR_OUTDOOR) open_mask += 8;
    }
    if (row != 0) {
        if (g_automap_cells[cell_index - g_automap_width] < AUTOMAP_CLASS_WALL_LIMIT) wall_mask += 2;
        if (g_automap_cells[cell_index - g_automap_width] == AUTOMAP_FLOOR_INDOOR || g_automap_cells[cell_index - g_automap_width] == AUTOMAP_FLOOR_OUTDOOR) open_mask += 2;
    }
    if (row < g_automap_height - 1) {
        if (g_automap_cells[cell_index + g_automap_width] < AUTOMAP_CLASS_WALL_LIMIT) wall_mask += 4;
        if (g_automap_cells[cell_index + g_automap_width] == AUTOMAP_FLOOR_INDOOR || g_automap_cells[cell_index + g_automap_width] == AUTOMAP_FLOOR_OUTDOOR) open_mask += 4;
    }
    cell_class = g_automap_cells[cell_index];
    if (cell_class == AUTOMAP_CLASS_WALL) return amt->wall_tiles[wall_mask];
    if (cell_class == AUTOMAP_CLASS_DOOR) {
        if (wall_mask == 6) wall_mask = 0x29;
        if (wall_mask != 9) return wall_mask;
        return 0x2b;
    }
    if (cell_class == AUTOMAP_CLASS_DOOR_NO_OBJECT) {
        if (open_mask == 1) return 0x21;
        if (open_mask == 2) return 0x23;
        if (open_mask == 4) return 0x22;
        if (open_mask == 8) return 0x20;
        if (open_mask & 9) return 0x20;
        if (open_mask & 6) return 0x22;
        return wall_mask;
    }
    if (cell_class == AUTOMAP_CLASS_DOOR_8000) {
        if (wall_mask == 6) wall_mask = 0x28;
        if (wall_mask != 9) return wall_mask;
        return 0x2a;
    }
    if (cell_class != AUTOMAP_CLASS_MARKED_WALL) return wall_mask;
    if ((open_mask & 6) == 6) return 0x33;
    if ((open_mask & 9) == 9) return 0x33;
    return amt->wall_tiles[wall_mask];
}

/* Draws automap cell (col, row) at screen position (screen_x, screen_y): the tile of its class byte (a wall-class
   byte below 0x20 is first turned into a tile by automap_pick_wall_tile), coloured with the two colours of the
   cell's wall type from the level header; the sprite colours are reset to the default afterwards.
   Does nothing for cells that are not shown (class byte 0xff).
   NOTE (code generation): the product width * row is kept in its own temporary before adding col. */
#include "world.h"

void automap_draw_cell(int col, int row, int screen_x, int screen_y)
{
    int cell_index, tile; unsigned short wall_type;
    tile = g_automap_width * row;
    cell_index = col + tile;
    tile = g_automap_cells[cell_index];
    if (tile == AUTOMAP_CLASS_NONE) return;
    if (tile < AUTOMAP_CLASS_WALL_LIMIT) tile = automap_pick_wall_tile(cell_index, col, row);
    wall_type = g->level_map[cell_index] & 0x3f;
    g_sprite_colour_a = gd->level_header.unk_20a[wall_type * 2];
    g_sprite_colour_b = (gd->level_header.unk_20a + 1)[wall_type * 2];
    gfx_draw_res(tile, screen_x, screen_y, gd->res_base_hud + 0x34, 0);
    g_sprite_colour_a = 0xb1;
    g_sprite_colour_b = 0xb5;
}

/* Draws the party marker at screen position (x, y): the marker sprite, plus a line of 8 steps of the unit step
   vector of the party facing (16.16 fixed point, kept in a union), unless its end lies off the map window.
   NOTE (code generation): the low-word zero stores precede the high-word stores, as in the original. */
union FIX { int v; struct { short lo, hi; } h; };
extern void move_step_vector(int *, int *, int, int);
void automap_draw_facing_marker(int x, int y)
{
    union FIX py, px; int dx, dy, k;
    gfx_draw_res(0x34, x - 2, y, gd->res_base_hud + 0x34, 0);
    move_step_vector(&dx, &dy, 0x10000, gvr->party_facing);
    py.h.lo = 0; px.h.hi = x;
    px.h.lo = 0; py.h.hi = y;
    for (k = 0; k < 8; k++) { px.v += dx; py.v += dy; }
    if (px.h.hi >= 0 && py.h.hi >= 0 && px.h.hi <= 0x18f) gfx_line(x, y, px.h.hi, py.h.hi, 0xff);
}

#include "world.h"

#define AUTOMAP_ICON_SECRET_DOOR 0x30
#define AUTOMAP_ICON_FLOOR_ITEM  0x32
#define AUTOMAP_ICON_MONSTER     0x36
#define AUTOMAP_ICON_ALLY        0x37

/* Draws the objects standing on automap cell (col, row), whose top-left screen position is (screen_x, screen_y):
   fixtures (doors etc.), floor items, secret doors, allies, monsters, and the party marker when the party is on
   the cell.  Each object is placed inside the cell by its 16.16 fraction (column fraction / 0x2000 gives 0-7
   pixels across, row fraction / 0x3333 gives 0-4 pixels down).  Nothing is drawn for cells that are not shown
   (class 0xff), except monsters and the party marker.  Floor items, secret doors, monsters and the party
   are drawn only on the live level (g_automap_live); with a saved level only its fixtures are drawn.
   B031 (original behaviour, kept): for a saved level the icon test for fixture type 0xad reads the live fixture
   table instead of the saved one, and the floor-item icons take their position from the monster table at the
   index automap_find_floor_item_at returns. */
void automap_draw_cell_objects(int col, int row, int screen_x, int screen_y)
{
    const struct placed_object *saved = P32_GET(g_automap_saved_fixtures);
    const struct placed_object *f;
    const struct monster *m;
    int k, icon;
    if (g_automap_cells[col + g_automap_width * row] != AUTOMAP_CLASS_NONE) {
        for (k = automap_find_fixture_at(col, row, 0); k != -1; k = automap_find_fixture_at(col, row, k + 1)) {
            f = g_automap_live ? &gw->fixtures[k] : &saved[k];
            if (f->type >= 0x3c && f->type <= 0x43) icon = 0x35;
            else if (gw->fixtures[k].type == 0xad) icon = 0x31;   /* B031: the live table, also for a saved level */
            else icon = 0x38;
            gfx_draw_res(icon, screen_x - 1 + POS_FRAC(f->col) / 0x2000, POS_FRAC(f->row) / 0x3333 + screen_y, gd->res_base_hud + 0x34, 0);
        }
        if (g_automap_live)
            for (k = automap_find_floor_item_at(col, row, 0); k != -1; k = automap_find_floor_item_at(col, row, k + 1)) {
                m = &gh->monsters[k];                                    /* B031: the monster table */
                gfx_draw_res(AUTOMAP_ICON_FLOOR_ITEM, screen_x - 1 + POS_FRAC(m->col) / 0x2000, POS_FRAC(m->row) / 0x3333 + screen_y, gd->res_base_hud + 0x34, 0);
            }
        if (g_automap_live)
            for (k = automap_find_secret_door_at(col, row, 0); k != -1; k = automap_find_secret_door_at(col, row, k + 1)) {
                f = &gw->fixtures[k];
                gfx_draw_res(AUTOMAP_ICON_SECRET_DOOR, screen_x - 1 + POS_FRAC(f->col) / 0x2000, POS_FRAC(f->row) / 0x3333 + screen_y, gd->res_base_hud + 0x34, 0);
            }
        for (k = automap_find_ally_at(col, row, 0); k != -1; k = automap_find_ally_at(col, row, k + 1)) {
            m = &gh->monsters[k];
            gfx_draw_res(AUTOMAP_ICON_ALLY, screen_x - 1 + POS_FRAC(m->col) / 0x2000, POS_FRAC(m->row) / 0x3333 + screen_y, gd->res_base_hud + 0x34, 0);
        }
    }
    if (g_automap_live)
        for (k = automap_find_monster_at(col, row, 0); k != -1; k = automap_find_monster_at(col, row, k + 1)) {
            m = &gh->monsters[k];
            gfx_draw_res(AUTOMAP_ICON_MONSTER, screen_x - 1 + POS_FRAC(m->col) / 0x2000, POS_FRAC(m->row) / 0x3333 + screen_y, gd->res_base_hud + 0x34, 0);
        }
    if (g_automap_live && POS_CELL(gw->party_x) == col && POS_CELL(gw->party_y) == row)
        automap_draw_facing_marker(screen_x + POS_FRAC(gw->party_x) / 0x2000, POS_FRAC(gw->party_y) / 0x3333 + screen_y);
}
/* Draws the eight frame pieces (corner ornaments and compass marks) over the automap window. */
void automap_draw_overlay_frame(void)
{
    gfx_draw_res(0, 0, 0x67, gd->res_base_hud + 0x3c, 0);
    gfx_draw_res(1, 0x170, 0x67, gd->res_base_hud + 0x3c, 0);
    gfx_draw_res(0, 0xa4, 0, gd->res_base_hud + 0x3d, 0);
    gfx_draw_res(1, 0xa4, 0xe4, gd->res_base_hud + 0x3d, 0);
    gfx_draw_res(0, 8, 0x75, gd->res_base_hud + 0x36, 0);
    gfx_draw_res(1, 0x17a, 0x75, gd->res_base_hud + 0x36, 0);
    gfx_draw_res(2, 0xc0, 4, gd->res_base_hud + 0x36, 0);
    gfx_draw_res(3, 0xc0, 0xe9, gd->res_base_hud + 0x36, 0);
}

/* Clears the automap window (clip rectangle 6,4 - 0x189,0xef) of the current draw page with the tiled backdrop
   picture, then restores the full-screen clip. */
void automap_draw_backdrop(void)
{
    int k;
    gfx_set_clip(6, 4, 0x189, 0xef);
    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < 3; k++) {
        gfx_draw_res_clip(0, 0, k * 0x60, gd->res_base_hud + 0x3e, 0);
        gfx_draw_res_clip(0, 0xc8, k * 0x60, gd->res_base_hud + 0x3e, 0);
    }
    gfx_set_clip(0, 0, 0x18f, 0x13f);
}

/* Draws the player notes that fall inside the visible window.  The window starts at map cell (first_col,
   first_row); a note position is in map pixels (8 per column, 5 per row).  The notes at g_automap_notes are
   records of x, y, length (3 shorts) followed by length characters, ended by a record of length 0.  The text
   runs downwards, one character per its font height; a carriage return starts a new column 12 pixels to the
   right at the note's own top. */
void automap_draw_notes(int first_col, int first_row)
{
    int left, top, right, bottom, x, y, text_height, k, column_top, column_x; char *p, *font; unsigned char *c; struct automap_note *q;
    left = first_col * 8;
    top = first_row * 5;
    right = left + 0x184;
    bottom = top + 0xec;
    p = g_automap_notes;
    font = res_get(1, 0);
    gfx_set_clip(6, 4, 0x189, 0xef);
    while (1) {
        q = (struct automap_note *)p;
        p += 6;
        if (q->len == 0) break;
        x = q->x;
        column_x = x;
        y = q->y;
        column_top = y;
        text_height = text_width_n(p, 1, q->len);
        if (x >= left && x <= right && ((top <= y && bottom >= y) || (y + text_height >= top && y + text_height <= bottom))) {
            y -= top;
            x -= left;
            column_x -= left;
            column_top -= top;
            for (k = 0, c = (unsigned char *)p; k < q->len; c = c + 1, k++) {
                if (*c == '\r') {
                    column_x += 12;
                    y = column_top;
                    x = column_x;
                } else {
                    gfx_draw_image_clipped(*c, x, y, (void *)FONT_SPRITE_SET(font));
                    y += (unsigned char)font[*c + 4];
                }
            }
        }
        p += q->len;
    }
    gfx_set_clip(0, 0, 0x18f, 0x13f);
}

/* Redraws the automap window for the cells col0 .. col0+cols-1, row0 .. row0+rows-1 (cells outside the map
   are skipped): backdrop, all cell tiles (floors and walls), then the objects on the cells, the player notes
   if they are switched on, and, when with_title is set, the level title and the frame. */
#include "world.h"

void automap_redraw_window(int col0, int row0, int cols, int rows, int with_title)
{
    int col, row;
    automap_draw_backdrop();
    for (col = col0; col < col0 + cols; col++) {
        if (col < 0 || col >= g_automap_width) continue;
        for (row = row0; row < row0 + rows; row++) {
            if (row < 0 || row >= g_automap_height) continue;
            automap_draw_cell(col, row, (col - col0) * 8 + 6, (row - row0) * 5 + 4);
        }
    }
    for (col = col0; col < col0 + cols; col++) {
        if (col < 0 || col >= g_automap_width) continue;
        for (row = row0; row < row0 + rows; row++) {
            if (row < 0 || row >= g_automap_height) continue;
            automap_draw_cell_objects(col, row, (col - col0) * 8 + 6, (row - row0) * 5 + 4);
        }
    }
    if (g_automap_show_notes) automap_draw_notes(col0, row0);
    if (with_title) {
        if (!g_automap_title[0]) res_string_get(g_automap_title, g_automap_level + 0x26d);
        text_draw_centred(0x26, 4, 0xec, g_automap_title, 1);
    }
    if (with_title) automap_draw_overlay_frame();
}

#include "world.h"
#define MAP_CELLS ((struct map_cell *)&g->level_map)
#define res_string_get ((void (*)(char *, int))res_string_get)
/* the map word of a cell as bit fields: wall type, in view (bit 6), door (bit 7), seen (bit 10), mark (bit 11) */


#define MAP_COLS g_automap_width
#define MAP_ROWS g_automap_height
#define OPEN_FLOOR(c) (MAP_CELLS[c].seen && !MAP_CELLS[c].wall)

/* Builds the automap class bytes g_automap_cells (one per map cell, AUTOMAP_CLASS_*) from the level map.
   The party cell and every seen open cell become open floor ('/' if the level has no sky, else '.'); a seen
   wall becomes a wall (1), a marked wall (5) or a door (2, 3 or 4 by cell object and open state) unless its
   wall texture is 0x93, which is treated as open floor; an unseen wall becomes a wall only when it touches (in the
   eight neighbours) a seen open cell; everything else stays 0xff (not shown).
   Also takes the map size from the level header.
   NOTE (code generation): this module is one -oa unit; the exits of gfx_print_counted jump to the epilogue of
   automap_build_cells. */
void automap_build_cells(void)
{
    int col, row, index, class_byte;
    struct map_cell *cell;
    MAP_COLS = gd->level_header.width;
    MAP_ROWS = gd->level_header.height;
    for (col = 0; col < MAP_COLS; col++)
        for (row = 0; row < MAP_ROWS; row++) {
            index = MAP_COLS * row + col;
            class_byte = AUTOMAP_CLASS_NONE;
            cell = &MAP_CELLS[index];
            if (row == POS_CELL(gw->party_y) && col == POS_CELL(gw->party_x)) {
                if (gd->level_header.sky_set == 0xff) class_byte = AUTOMAP_FLOOR_INDOOR; else class_byte = AUTOMAP_FLOOR_OUTDOOR;
            } else if (cell->seen) {
                if (cell->wall && gd->level_header.wall_tex0[cell->wall] != 0x93) {
                    if (cell->mark) class_byte = AUTOMAP_CLASS_MARKED_WALL;
                    else if (cell->door) {
                        if (!level_find_cell_object(col, row)) class_byte = AUTOMAP_CLASS_DOOR_NO_OBJECT;
                        else if (level_door_open_state(index) == 0x8000) class_byte = AUTOMAP_CLASS_DOOR_8000;
                        else class_byte = AUTOMAP_CLASS_DOOR;
                    } else class_byte = AUTOMAP_CLASS_WALL;
                } else {
                    if (gd->level_header.sky_set == 0xff) class_byte = AUTOMAP_FLOOR_INDOOR; else class_byte = AUTOMAP_FLOOR_OUTDOOR;
                }
            } else if (cell->wall) {
                if (gd->level_header.wall_tex0[cell->wall] == 0x93) {
                    if (gd->level_header.sky_set == 0xff) class_byte = AUTOMAP_FLOOR_INDOOR; else class_byte = AUTOMAP_FLOOR_OUTDOOR;
                } else {
                    if (col > 0) {
                        if (row > 0 && OPEN_FLOOR(index - 1 - MAP_COLS)) class_byte = AUTOMAP_CLASS_WALL;
                        if (OPEN_FLOOR(index - 1)) class_byte = AUTOMAP_CLASS_WALL;
                        if (row < MAP_ROWS - 1 && OPEN_FLOOR(MAP_COLS + index - 1)) class_byte = AUTOMAP_CLASS_WALL;
                    }
                    if (row > 0 && OPEN_FLOOR(index - MAP_COLS)) class_byte = AUTOMAP_CLASS_WALL;
                    if (row < MAP_ROWS - 1 && OPEN_FLOOR(MAP_COLS + index)) class_byte = AUTOMAP_CLASS_WALL;
                    if (col < MAP_COLS - 1) {
                        if (row > 0 && OPEN_FLOOR(index + 1 - MAP_COLS)) class_byte = AUTOMAP_CLASS_WALL;
                        if (OPEN_FLOOR(index + 1)) class_byte = AUTOMAP_CLASS_WALL;
                        if (row < MAP_ROWS - 1 && OPEN_FLOOR(MAP_COLS + index + 1)) class_byte = AUTOMAP_CLASS_WALL;
                    }
                }
            }
            g_automap_cells[index] = class_byte;
        }
}




#define AUTOMAP_LEGEND_ICONS        13      /* legend icons along the bottom, one string each */
#define AUTOMAP_LEGEND_STRING_BASE  0xe2    /* resource string of the first legend label */
#define AUTOMAP_LEGEND_INDOOR_ONLY  9       /* legend entry shown only on levels without sky */

/* Draws the static part of the automap screen on the current draw page: the tiled backdrop, a strip of randomly
   chosen floor tiles at the bottom (seeded from the clock and the seed saved in g_automap_floor_seed), the 13
   legend icons with their labels, the stone border with randomly chosen edge pieces (seed in
   g_automap_border_seed), the corner pieces and the fixed decorations (buttons and the scroll bar parts). */
void automap_draw_screen_frame(void)
{
    int y, x, k, string_id;
    gfx_set_draw_page(g_draw_page);
    for (y = 0; y != 0x120; y += 0x60) {
        gfx_draw_res(0, 0, y, gd->res_base_hud + 0x3e, 0);
        gfx_draw_res(0, 0xc8, y, gd->res_base_hud + 0x3e, 0);
    }
    g_automap_floor_seed = clock_ticks();
#if FIX_B1122
    /* FIX_B1122 (docs/fixes.md): drawing takes the drawing generator */
    rng_draw_seed_from_ticks(g_automap_floor_seed);
    for (y = 0xf0; y < 0x140; y += 8)
        for (x = 0; x < 0x190; x += 0x10) gfx_draw_res((unsigned)rng_draw_next() * 4 >> 15, x, y, gd->res_base_hud + 0x35, 0);
#else
    rng_seed_from_ticks(g_automap_floor_seed);
    for (y = 0xf0; y < 0x140; y += 8)
        for (x = 0; x < 0x190; x += 0x10) gfx_draw_res((unsigned)rng_next() * 4 >> 15, x, y, gd->res_base_hud + 0x35, 0);
#endif
    for (k = 0, x = 0x1a, string_id = AUTOMAP_LEGEND_STRING_BASE; k < AUTOMAP_LEGEND_ICONS; k++, string_id++) {
        if (k == AUTOMAP_LEGEND_INDOOR_ONLY && gd->level_header.sky_set != 0xff) continue;
        res_string_get(g_automap_text_buf, string_id);
        gfx_draw_res(g_automap_legend_tiles[k], x, 0xf6, gd->res_base_hud + 0x34, 0);
        text_draw_at(x, 0xff, g_automap_text_buf, 1);
        x += 10;
    }
    g_automap_border_seed = clock_ticks();
#if FIX_B1122
    /* FIX_B1122 (docs/fixes.md): drawing takes the drawing generator */
    rng_draw_seed_from_ticks(g_automap_border_seed);
    for (y = 8; y < 0x138; y += 8) {
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 9, 0, y, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 5, 0x180, y, gd->res_base_hud + 0x35, 0);
    }
    for (x = 0x10; x < 0x180; x += 0x10) {
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 0xc, x, 0, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 0x12, x, 0xf0, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_draw_next() * 2 >> 15) + 0xe, x, 0x138, gd->res_base_hud + 0x35, 0);
#else
    rng_seed_from_ticks(g_automap_border_seed);
    for (y = 8; y < 0x138; y += 8) {
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 9, 0, y, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 5, 0x180, y, gd->res_base_hud + 0x35, 0);
    }
    for (x = 0x10; x < 0x180; x += 0x10) {
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 0xc, x, 0, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 0x12, x, 0xf0, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)rng_next() * 2 >> 15) + 0xe, x, 0x138, gd->res_base_hud + 0x35, 0);
#endif
    }
    gfx_draw_res(8, 0, 0, gd->res_base_hud + 0x35, 0);
    gfx_draw_res(0xb, 0, 0x138, gd->res_base_hud + 0x35, 0);
    gfx_draw_res(4, 0x180, 0, gd->res_base_hud + 0x35, 0);
    gfx_draw_res(7, 0x180, 0x138, gd->res_base_hud + 0x35, 0);
    gfx_draw_res(0x10, 0, 0xf0, gd->res_base_hud + 0x35, 0);
    gfx_draw_res(0x11, 0x180, 0xf0, gd->res_base_hud + 0x35, 0);
    gfx_draw_res(0, 0x11d, 0xf0, gd->res_base_hud + 0x37, 0);
    gfx_draw_res(1, 0x11d, 0x130, gd->res_base_hud + 0x37, 0);
    gfx_draw_res(g_automap_show_notes, 0x11a, 0x100, gd->res_base_hud + 0x38, 0);
    for (k = 2, x = 0x136; k != 8; k += 2, x += 0x1c) gfx_draw_res(k, x, 0x100, gd->res_base_hud + 0x38, 0);
    gfx_draw_res(0, 3, 0xf3, gd->res_base_hud + 0x39, 0);
    gfx_draw_res(0, 0xae, 0x120, gd->res_base_hud + 0x3a, 0);
    gfx_draw_res(0, 0xa8, 0xf8, gd->res_base_hud + 0x3b, 0);
    gfx_draw_res(0, 0xf3, 0xf5, gd->res_base_hud + 0x3f, 0);
}




/* The address of the terminating (zero-length) record of the chain of notes (struct automap_note). */
char *automap_notes_tail(void)
{
    char *note = g_automap_notes;
    while (((struct automap_note *)note)->len != 0) note += 6 + ((struct automap_note *)note)->len;
    return note;
}




/* Size in bytes of the chain of notes without its terminating record. */
int automap_notes_size(void)
{
    char *note = g_automap_notes;
    if (*(short *)(note + 4) != 0)
        do { note = note + 6 + *(short *)(note + 4); } while (*(short *)(note + 4) != 0);
    return note - g_automap_notes;
}




/* Prints at most count characters of text at the text cursor in colour, stopping at the terminating zero
   (NULL prints nothing); a carriage return moves the cursor down 12 pixels instead of printing. */
void gfx_print_counted(char *text, int colour, int count)
{
    int text_row, text_col;
    text_row = text_get_row();
    text_col = text_get_col();
    if (text == 0) return;
    while (1) {
        if (*text == 0) return;
        if (count == 0) return;
        if (*text == 0xd) text_set_pos(text_row += 0xc, text_col);
        else text_draw_char(*text, colour);
        text++;
        count--;
    }
}

#undef MAP_CELLS
#undef res_string_get
#undef MAP_COLS
#undef MAP_ROWS
#undef OPEN_FLOOR

/* Pixel width of text in the given font: the sum of the character widths, restarting at 0 after each carriage
   return (so the width of the longest line is not tracked, only the last line). */
int gfx_string_width(unsigned char *text, int font)
{
    int width = 0;
    if (text) {
        while (1) {
            if (*text == 0) break;
            if (*text == '\r') width = 0;
            else width += text_char_width(*text, font);
            text++;
        }
    }
    return width;
}

#include "world.h"



/* Lets the player type a new note at screen position (screen_x, screen_y).  max_lines is the number of text
   lines that fit, saved_image the screen area that is restored before each redraw.
   The new note is appended at the end of the chain of notes (a record with its map-pixel position and its
   length); it is only started while the chain holds fewer than 0x7ee bytes.  Keys: letters, digits,
   punctuation and space append (while the text fits the window and the buffer), Backspace deletes the last
   character, Enter appends a line break (up to max_lines lines), Escape ends the input.  A note left empty is
   removed again. */
void automap_edit_note(int screen_x, int screen_y, int max_lines, void *saved_image)
{
    struct eng_event ev;
    struct automap_note *note;
    char *text;
    int key, redraw, lines;
    note = automap_note_start(screen_x + g_automap_origin_col * 8, screen_y + g_automap_origin_row * 5);   /* the rules: src/game/level/amnotes.c (lane 4.U4) */
    if (note == 0) return;
    text = note->text;
    redraw = 1;
    lines = 0;
#if FIX_B1131 && !defined(__WATCOMC__)
    { struct epad_screen t = { .kind = EPAD_TEXT, .grid_row = screen_x < 0xc8 ? 0x120 : 0x18 }; EPAD_PUSH(&t); }   /* lane 6.O: the letter grid */
#endif
    do {
        if (redraw) {
            gfx_image_blit(0, screen_x, screen_y & ~7, saved_image);
            text_set_pos(screen_x, screen_y);
            gfx_print_counted(text, 1, note->len);
            text_draw_char('|', 1);
            redraw = 0;
            gfx_page_copy_region(g_draw_page, screen_x, screen_y, max_lines * 12, 0x140 - screen_y);
        }
        eng_next_event(&ev, ENG_EVENT_WAIT);
        key = ev.code;
        if (key == '\b') {
            if (note->len != 0) {
                note->len--;
                text[note->len] = 0;
                redraw = 1;
            }
        } else if (key == '\r') {
            if (automap_notes_have_room()) {
                if (lines < max_lines - 1) {
                    text[note->len++] = '\r';
                    redraw = 1;
                    lines++;
                } else key = KEY_ESCAPE;
            }
        } else if ((isalnum(key) || ispunct(key) || key == ' ')
                   && automap_notes_have_room() && gfx_string_width(text, 1) + screen_y < 0xe3) {
            text[note->len++] = key;
            text[note->len] = 0;
            redraw = 1;
        }
    } while (key != KEY_ESCAPE);
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_POP();
#endif
    automap_note_end(note);                     /* an empty note is removed: the record ends the chain again */
    gfx_image_blit(0, screen_x, screen_y & ~7, saved_image);
    text_set_pos(screen_x, screen_y);
    gfx_print_counted(text, 1, note->len);
    gfx_page_copy_region(g_draw_page, screen_x, screen_y, max_lines * 12, 0x140 - screen_y);
}

/* Redraws the whole automap page: the stone border (random pieces re-seeded with g_automap_border_seed so it
   looks the same each time), then the window at the current scroll origin (48 x 47 cells), then shows the
   page and flips the draw page.  with_title is passed on to automap_redraw_window. */
#include "world.h"
void automap_redraw_page(int with_title)
{
    int x, y;
    gfx_set_draw_page(g_draw_page);
#if FIX_B1122
    /* FIX_B1122 (docs/fixes.md): drawing takes the drawing generator */
    rng_draw_seed_from_ticks(g_automap_border_seed);
    for (y = 8; y < 0xb8; y += 8) {
        gfx_draw_res(((unsigned)(rng_draw_next() * 2) >> 15) + 9, 0, y, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)(rng_draw_next() * 2) >> 15) + 5, 0x180, y, gd->res_base_hud + 0x35, 0);
    }
    for (x = 0x10; x < 0x180; x += 0x10) {
        gfx_draw_res(((unsigned)(rng_draw_next() * 2) >> 15) + 12, x, 0, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)(rng_draw_next() * 2) >> 15) + 18, x, 0xf0, gd->res_base_hud + 0x35, 0);
#else
    rng_seed_from_ticks(g_automap_border_seed);
    for (y = 8; y < 0xb8; y += 8) {
        gfx_draw_res(((unsigned)(rng_next() * 2) >> 15) + 9, 0, y, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)(rng_next() * 2) >> 15) + 5, 0x180, y, gd->res_base_hud + 0x35, 0);
    }
    for (x = 0x10; x < 0x180; x += 0x10) {
        gfx_draw_res(((unsigned)(rng_next() * 2) >> 15) + 12, x, 0, gd->res_base_hud + 0x35, 0);
        gfx_draw_res(((unsigned)(rng_next() * 2) >> 15) + 18, x, 0xf0, gd->res_base_hud + 0x35, 0);
#endif
    }
    automap_redraw_window(g_automap_origin_col, g_automap_origin_row, AUTOMAP_WINDOW_COLS, AUTOMAP_WINDOW_ROWS, with_title);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
}








/* The "add note" mode of the automap: waits for mouse clicks until the note button is clicked again.  A click
   inside the map window (not on its top line) opens a text input at that position (automap_edit_note) with up
   to 4 lines, the number of lines being limited by the distance to the window's right edge (12 pixels each);
   the screen area under the input is saved and restored.  Redraws the page when the mode ends. */
void automap_note_mode(void)
{
    int max_lines, grab_y;
    void *saved_image;
    while (mouse_poll_buttons()) ;
    automap_redraw_page(0);
    gfx_set_draw_page(g_draw_page);
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_PUSH(&pada_add);               /* lane 6.O: a free point on the map */
#endif
    for (;;) {
        while (!mouse_poll_buttons()) ;
        if (pnt->mouse.x >= amt->buttons[AUTOMAP_BTN_ADD_NOTE].x0 && pnt->mouse.x < amt->buttons[AUTOMAP_BTN_ADD_NOTE].x1
            && pnt->mouse.y >= amt->buttons[AUTOMAP_BTN_ADD_NOTE].y0 && pnt->mouse.y < amt->buttons[AUTOMAP_BTN_ADD_NOTE].y1)
            break;
        if (pnt->mouse.x >= 8 && pnt->mouse.x <= 0x188 && pnt->mouse.y >= 4 && pnt->mouse.y <= 0xce) {
            cursor_hide();
            pagestack_push(vid->show_page);
            gfx_page_duplicate(vid->show_page ^ 1);
            max_lines = 0x188 - pnt->mouse.x;
            max_lines /= 12;
            if (max_lines == 0) {
                pagestack_pop();
                cursor_show();
            } else {
                if (max_lines > 4) max_lines = 4;
                grab_y = pnt->mouse.y & ~7;
                saved_image = gfx_grab_sprite(pnt->mouse.x, grab_y, max_lines * 12, 0x140 - grab_y, 0xff);
                pagestack_pop();
                automap_edit_note(pnt->mouse.x, pnt->mouse.y, max_lines, saved_image);
                res_sprite_free(saved_image);
                cursor_show();
            }
        }
    }
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_POP();
#endif
    automap_redraw_page(1);
    ui_click_flush();
}

#include "world.h"
#define text_width_n ((int (*)(short *, int, int))text_width_n)
/* The "delete note" mode of the automap: waits for mouse clicks until the delete button is clicked again.  A
   click inside the window deletes the note whose text covers the clicked map pixel (the text is 11 pixels
   wide and as high as its text width): the record is cut out of the chain, the rest of the chain moves up, the
   freed bytes are cleared and the window is redrawn. */
void automap_delete_note_mode(void)
{
    short *note, *next, *found;
    int click_x, click_y, map_x, map_y, note_x, note_y, text_height;
    while (mouse_poll_buttons()) ;
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_PUSH(&pada_del);               /* lane 6.O: the notes in sight */
#endif
    for (;;) {
        while (!mouse_poll_buttons()) ;
        click_x = pnt->mouse.x;
        click_y = pnt->mouse.y;
        if (click_x >= amt->buttons[AUTOMAP_BTN_DELETE_NOTE].x0 && click_x < amt->buttons[AUTOMAP_BTN_DELETE_NOTE].x1 && click_y >= amt->buttons[AUTOMAP_BTN_DELETE_NOTE].y0 && click_y < amt->buttons[AUTOMAP_BTN_DELETE_NOTE].y1)
            break;
        if (click_x >= 0x20 && click_x <= 0x16f && click_y >= 0x10 && click_y <= 0xe3) {
            next = (short *)g_automap_notes;
            map_x = click_x + g_automap_origin_col * 8;
            map_y = click_y + g_automap_origin_row * 5;
            found = 0;
            while (1) {
                note = next;
                if (note[2] == 0) break;
                next += 3;
                note_x = note[0];
                note_y = note[1];
                text_height = text_width_n(next, 1, note[2]);
                if (note_x < map_x && note_x + 11 > map_x && note_y < map_y && text_height + note_y > map_y) found = note;
                next = (short *)((char *)next + note[2]);
            }
            if (found) {
                automap_note_remove((struct automap_note *)found);   /* the rule (src/game/level/amnotes.c, lane 4.U4) */
                automap_redraw_window(g_automap_origin_col, g_automap_origin_row, AUTOMAP_WINDOW_COLS, AUTOMAP_WINDOW_ROWS, 1);
                gfx_page_show(g_draw_page);
                g_draw_page ^= 1;
            }
        }
    }
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_POP();
#endif
    ui_click_flush();
}
/* @modular CODE2 */
#undef text_width_n
/* @fragment CODE2:m106c0:4 */

/* Looks for a note placed on map cell (col, row).  Notes are labelled in chain order with two letters: the first
   letter runs A..Z fastest, the second starts as a space and becomes A, B, ... after each full cycle.  Stores
   the label of the note found (or the label the next note would get) in out[0..1]; returns 1 when a note was
   found on the cell, else 0. */
int automap_note_label_at(int col, int row, char *out)
{
    short *note, *next = (short *)g_automap_notes;
    int found = 0, note_col, note_row; unsigned char first_letter = 'A', second_letter = ' ';
    while (1) {
        note = next;
        next += 3;
        if (note[2] == 0) break;
        note_col = note[0] / 8;
        note_row = note[1] / 5;
        if (note_col == col && note_row == row) { found = 1; break; }
        if (first_letter == 'Z') {
            first_letter = 'A';
            if (second_letter == ' ') second_letter = 'A';
            else second_letter++;
        } else first_letter++;
        next = (short *)((char *)next + note[2]);
    }
    out[0] = first_letter;
    out[1] = second_letter;
    return found;
}

/* Prints the list of all notes to `out`: one text line per note of at most 79 characters, "<label>:" followed by the
   note text, a carriage return inside a note starts a new line (indented to the text column); the lines end in CR LF.
   An empty line ends each note on the printer (CR LF), a bare LF in a file; a final CR LF ends the list.  Lane 4.V5:
   the printer stream and the DOS file are one engine text output (include/eng_out.h); the two arms that wrote the same
   bytes, the one through fputc and the other through res_file_write, are one write. */
void automap_print_note_list(struct eng_out *out)
{
    unsigned char *line, *s;
    char *note, *next;
    unsigned char second_letter, first_letter;
    int i, col, has_text;
    first_letter = 'A';
    second_letter = ' ';
    next = g_automap_notes;
    line = eng_mem_alloc(0x4f);
    while (1) {
        note = next;
        next += 6;
        has_text = 0;
        if (*(short *)(note + 4) == 0) break;
        memset(line, ' ', 0x4f);
        line[0] = first_letter;
        line[1] = second_letter;
        line[2] = ':';
        if (first_letter == 'Z') {
            first_letter = 'A';
            if (second_letter == ' ') second_letter = 'A';
            else second_letter++;
        } else first_letter++;
        col = 4;
        for (i = 0, s = next; i < *(short *)(note + 4); i++, s++) {
            if (*s == '\r') {
                eng_out_write(out, line, 0x4f);
                eng_out_write(out, g_crlf, 2);
                has_text = 0;
                memset(line, ' ', 0x4f);
                col = 4;
            } else {
                line[col++] = *s;
                has_text = 1;
            }
        }
        if (has_text) {
            eng_out_write(out, line, 0x4f);
            eng_out_write(out, g_crlf, 2);
        }
        if (out->kind != ENG_OUT_FILE) eng_out_write(out, g_crlf, 2);
        else {
            line[0] = '\n';
            eng_out_write(out, line, 1);
        }
        next += *(short *)(note + 4);
    }
    eng_out_write(out, g_crlf, 2);
    eng_mem_free(line);
}

/* Prints the automap as text to `out`, the printer or a file (lane 4.V5: one engine text output, include/eng_out.h).
   The map is printed rotated: every map column becomes one text line of one character per map row.  Per
   column three lines are built: lines[1] the cell glyphs (walls chosen with automap_pick_wall_tile, glyph
   tables for the fixed tiles 0x20-0x33), lines[2] a mark for each fixture on a cell ('*' for fixture types
   0x3c-0x41, a solid block otherwise) and lines[0] the two-letter labels of the notes.  On the printer the
   three lines are printed over each other with bare carriage returns; in a file they are merged into one line
   (labels over marks over glyphs).  The note texts follow (automap_print_note_list).  The printer must be
   ready (else beep and return); a map taller than 80 rows switches the printer to condensed print (0x0f) and
   the page ends with a form feed.
   NOTE (code generation): the declaration order of the pointers keeps the registers of the merge loop. */
#include "world.h"


#define MAP_COLS g_automap_width
#define MAP_ROWS g_automap_height
void automap_print(struct eng_out *out)
{
    unsigned char *lines[3]; char label[2];
    unsigned char *merge_dst, *label_src, *cursor, *label_cursor;
    int col, row, cell_class, cell_index, fixture;
    int tofile = out->kind == ENG_OUT_FILE;
    if (!tofile) {
        if (!eng_printer_ready()) {
            sys_beep();
            return;
        }
        if (gd->level_header.height > 0x50) eng_out_put(out, 0xf);
    }
    label[0] = 'A';
    label[1] = ' ';
    lines[1] = eng_mem_alloc(MAP_ROWS);
    lines[2] = eng_mem_alloc(MAP_ROWS);
    lines[0] = eng_mem_alloc(MAP_ROWS);
    for (col = 0; col < MAP_COLS; col++) {
        memset(lines[1], ' ', MAP_ROWS);
        memset(lines[2], ' ', MAP_ROWS);
        memset(lines[0], ' ', MAP_ROWS);
        for (row = 0, cursor = lines[1]; row < MAP_ROWS; cursor++, row++) {
            cell_index = MAP_COLS * row + col;
            cell_class = g_automap_cells[cell_index];
            if (cell_class != AUTOMAP_CLASS_NONE) {
                if (cell_class < AUTOMAP_CLASS_WALL_LIMIT) {
                    cell_class = automap_pick_wall_tile(cell_index, col, row);
                    if (cell_class >= 0x20 && cell_class <= 0x33) *cursor = amt->print_glyphs[cell_class - 0x20];
                    else *cursor = amt->print_glyph_solid;
                    continue;
                }
                if (cell_class >= 0x20 && cell_class <= 0x33) {
                    *cursor = amt->print_glyphs[cell_class - 0x20];
                    continue;
                }
            }
            *cursor = ' ';
        }
        for (row = 0, cursor = lines[2]; row < MAP_ROWS; cursor++, row++)
            if (g_automap_cells[col + MAP_COLS * row] != AUTOMAP_CLASS_NONE)
                for (fixture = automap_find_fixture_at(col, row, 0); fixture != -1; fixture = automap_find_fixture_at(col, row, fixture + 1))
                    if (gw->fixtures[fixture].type >= 0x3c && gw->fixtures[fixture].type <= 0x41) *cursor = '*';
                    else *cursor = 0xfe;
        for (row = 0, label_cursor = lines[0]; row < MAP_ROWS; label_cursor++, row++)
            if (automap_note_label_at(col, row, label)) {
                label_cursor[0] = label[0];
                label_cursor[1] = label[1];
                label_cursor += 2;
            }
        if (!tofile) {
            eng_out_write(out, lines[1], MAP_ROWS);
            eng_out_put(out, '\r');
            eng_out_write(out, lines[2], MAP_ROWS);
            eng_out_put(out, '\r');
            eng_out_write(out, lines[0], MAP_ROWS);
            eng_out_write(out, g_crlf, 2);
        } else {
            for (row = 0, cursor = lines[2], label_src = lines[0], merge_dst = lines[1]; row < MAP_ROWS; cursor++, label_src++, merge_dst++, row++) {
                if (*cursor != ' ') *merge_dst = *cursor;
                if (*label_src != ' ') *merge_dst = *label_src;
            }
            eng_out_write(out, lines[1], MAP_ROWS);
            eng_out_write(out, g_crlf, 2);
        }
    }
    automap_print_note_list(out);
    if (!tofile) {
        eng_out_put(out, 0xc);
        eng_out_flush(out);
    }
    eng_mem_free(lines[1]);
    eng_mem_free(lines[2]);
    eng_mem_free(lines[0]);
}

#undef MAP_COLS
#undef MAP_ROWS
/* Saves the automap of level `level` as a text file AUTOMAPS\AUTOnnn.MAP (an existing file is replaced) by
   running automap_print with the file as output; beeps when the file cannot be opened.
   NOTE (original behaviour): the file name digits are written hundreds, units, tens (positions 0xd, 0xe, 0xf),
   so level 12 is saved as AUTO021.MAP; automap_load_level builds the work file name in the usual order. */
extern void sys_beep(void);
void automap_save_file(int level)
{
    struct eng_out text;
    int file;
    g_automap_file_name[0xd] = level / 100 + '0';
    g_automap_file_name[0xe] = level % 10 + '0';
    g_automap_file_name[0xf] = (level - level / 100 * 100) / 10 + '0';
    file = res_automap_create(g_automap_file_name);
    if (file == -1) { sys_beep(); return; }
    eng_out_file(&text, file);
    automap_print(&text);
    res_automap_close(file);
}

/* Loads the automap data of level `level` into the automap buffers: the class bytes g_automap_cells, the notes,
   the fixture table used by the lookups, the map size and the title.  The notes of the live level are kept in
   g_automap_saved_notes first.  For the current level (g_level) the map is rebuilt from the live level
   (automap_build_cells) and the saved notes are restored; for another level the data come from its work
   file WORK\LEVnnn.DAT through the level file codec (res/level_fmt.c): the fixture table and the automap section
   (width, height, class bytes, note length and notes).
   Returns 0 when the level file cannot be opened, else 1.
   NOTE (code generation): automap_notes_tail is called, not expanded, here (see automap_notes_tail). */
#include "world.h"
int automap_load_level(int level)
{
    int file, hundreds, hundreds_char;
    automap_notes_stash();   /* the live notes kept (src/game/level/amnotes.c, lane 4.U4) */
    memset(g_automap_cells, AUTOMAP_CLASS_NONE, 0x4000);
    memset(g_automap_notes, 0, AUTOMAP_NOTES_SIZE);
    res_string_get(g_automap_title, level + 0x26d);
    if (level == g_level) {
        automap_build_cells();
        automap_notes_restore();
    } else {
        hundreds = level / 100;
        hundreds_char = hundreds + '0';
        g_level_work_path[8] = hundreds_char;
        g_level_work_path[10] = level % 10 + '0';
        g_level_work_path[9] = (level - hundreds * 100) / 10 + '0';
        file = level_fmt_open(g_level_work_path);
        if (file == -1) return 0;
        if (P32_GET(g_automap_saved_fixtures)) {
            eng_mem_free(P32_GET(g_automap_saved_fixtures));
            P32_SET(g_automap_saved_fixtures, 0);
        }
        level_fmt_get_work_fixtures(file, &g_automap_saved_fixture_count, &g_automap_saved_fixtures);
        level_fmt_get_work_automap(file, &g_automap_width, &g_automap_height, g_automap_cells, (unsigned char *)g_automap_notes);
        level_fmt_close(file);
    }
    return 1;
}

/* the buttons of amt->buttons: AUTOMAP_BTN_* (c2amap.h) */

/* Handles a mouse click at screen position (mouse_x, mouse_y) on the automap screen.  buttons holds the mouse
   button bits (2 = right button).  The button rectangles are in amt->buttons.  A left click on one of the
   four scroll arrows (buttons 0-3) sets the one-step scroll command, a right click on one sets the page-scroll
   command (buttons 12-15); a right click anywhere else leaves the screen.
   Other buttons: add note (only when notes are shown and the level is the live one), delete note (same
   conditions), next and previous level that has a map (wrapping over levels 0-0x1f; the origin is centred on
   the party for the live level, else -4/-4), show/hide notes, print to the printer (live level only), save to
   a file (live level only), and leave the automap.  A button is drawn pressed while its action runs. */
#include "world.h"

void automap_click(int mouse_x, int mouse_y, int buttons)
{
    int button;
    for (button = 0; amt->buttons[button].x0 != -1; button++) {
        if (mouse_x >= amt->buttons[button].x0 && mouse_x <= amt->buttons[button].x1 && mouse_y >= amt->buttons[button].y0 && mouse_y <= amt->buttons[button].y1) break;
    }
    if (amt->buttons[button].x0 == -1) {
        if (!(buttons & 2)) return;
        button = AUTOMAP_BTN_EXIT;
    } else if (buttons & 2) {
        if (button < 0 || button > 3) button = AUTOMAP_BTN_EXIT;
        else button += AUTOMAP_BTN_PAGE_FIRST;
    }
    switch (button) {
    case 0: case 1: case 2: case 3: g_automap_scroll_cmd = 1 << button; break;
    case 12: case 13: case 14: case 15: g_automap_scroll_cmd = 1 << (button - 8); break;
    case AUTOMAP_BTN_ADD_NOTE:
        if (g_automap_show_notes && g_automap_live) {
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res_remap(0, amt->buttons[button].x0, amt->buttons[button].y0, gd->res_base_hud + 0x3b, 0, g_status_tint_4);
            gfx_page_copy_region(g_draw_page, amt->buttons[button].x0, amt->buttons[button].y0, 0x3f, 0x28);
            automap_note_mode();
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res(0, amt->buttons[button].x0, amt->buttons[button].y0, gd->res_base_hud + 0x3b, 0);
            gfx_page_copy_region(g_draw_page, amt->buttons[button].x0, amt->buttons[button].y0, 0x3f, 0x28);
        }
        break;
    case AUTOMAP_BTN_DELETE_NOTE:
        if (g_automap_show_notes && g_automap_live) {
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res_remap(0, amt->buttons[button].x0, amt->buttons[button].y0, gd->res_base_hud + 0x3f, 0, g_status_tint_4);
            gfx_page_copy_region(g_draw_page, amt->buttons[button].x0, amt->buttons[button].y0, 0x1a, 0x28);
            automap_delete_note_mode();
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res(0, amt->buttons[button].x0, amt->buttons[button].y0, gd->res_base_hud + 0x3f, 0);
            gfx_page_copy_region(g_draw_page, amt->buttons[button].x0, amt->buttons[button].y0, 0x1a, 0x28);
        }
        break;
    case AUTOMAP_BTN_NEXT_LEVEL:
        do {
            if (++g_automap_level > AUTOMAP_LAST_LEVEL) g_automap_level = 0;
            g_automap_live = g_automap_level == g_level;
            if (g_automap_live) {
                g_automap_origin_col = POS_CELL(gw->party_x) - AUTOMAP_CENTRE_OFFSET;
                g_automap_origin_row = POS_CELL(gw->party_y) - AUTOMAP_CENTRE_OFFSET;
                if (g_automap_origin_col < AUTOMAP_ORIGIN_MIN) g_automap_origin_col = AUTOMAP_ORIGIN_MIN;
                if (g_automap_origin_row < AUTOMAP_ORIGIN_MIN) g_automap_origin_row = AUTOMAP_ORIGIN_MIN;
            } else {
                g_automap_origin_row = -4;
                g_automap_origin_col = -4;
            }
        } while (!automap_load_level(g_automap_level));
        gfx_set_draw_page(g_draw_page);
        automap_redraw_window(g_automap_origin_col, g_automap_origin_row, AUTOMAP_WINDOW_COLS, AUTOMAP_WINDOW_ROWS, 1);
        gfx_page_show(g_draw_page);
        g_draw_page ^= 1;
        break;
    case AUTOMAP_BTN_PREV_LEVEL:
        do {
            if (--g_automap_level < 0) g_automap_level = AUTOMAP_LAST_LEVEL;
            g_automap_live = g_automap_level == g_level;
            if (g_automap_live) {
                g_automap_origin_col = POS_CELL(gw->party_x) - AUTOMAP_CENTRE_OFFSET;
                g_automap_origin_row = POS_CELL(gw->party_y) - AUTOMAP_CENTRE_OFFSET;
                if (g_automap_origin_col < AUTOMAP_ORIGIN_MIN) g_automap_origin_col = AUTOMAP_ORIGIN_MIN;
                if (g_automap_origin_row < AUTOMAP_ORIGIN_MIN) g_automap_origin_row = AUTOMAP_ORIGIN_MIN;
            } else {
                g_automap_origin_row = -4;
                g_automap_origin_col = -4;
            }
        } while (!automap_load_level(g_automap_level));
        gfx_set_draw_page(g_draw_page);
        automap_redraw_window(g_automap_origin_col, g_automap_origin_row, AUTOMAP_WINDOW_COLS, AUTOMAP_WINDOW_ROWS, 1);
        gfx_page_show(g_draw_page);
        g_draw_page ^= 1;
        break;
    case AUTOMAP_BTN_TOGGLE_NOTES:
        g_automap_show_notes ^= 1;
        gfx_set_draw_page(g_draw_page);
        gfx_draw_res(g_automap_show_notes, amt->buttons[button].x0, amt->buttons[button].y0, gd->res_base_hud + 0x38, 0);
        gfx_page_copy_region(g_draw_page, amt->buttons[button].x0, amt->buttons[button].y0, 0x20, 0x30);
        automap_redraw_window(g_automap_origin_col, g_automap_origin_row, AUTOMAP_WINDOW_COLS, AUTOMAP_WINDOW_ROWS, 1);
        gfx_page_show(g_draw_page);
        g_draw_page ^= 1;
        break;
    case AUTOMAP_BTN_PRINT:
        if (g_automap_live) {
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res(3, amt->buttons[button].x0, amt->buttons[button].y0, gd->res_base_hud + 0x38, 0);
            gfx_page_copy_region(g_draw_page, amt->buttons[button].x0, amt->buttons[button].y0, 0x20, 0x30);
            { struct eng_out printer; eng_out_printer(&printer); automap_print(&printer); }
            gfx_draw_res(2, amt->buttons[button].x0, amt->buttons[button].y0, gd->res_base_hud + 0x38, 0);
            gfx_page_copy_region(g_draw_page, amt->buttons[button].x0, amt->buttons[button].y0, 0x20, 0x30);
        }
        break;
    case AUTOMAP_BTN_SAVE_FILE:
        if (g_automap_live) {
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res(5, amt->buttons[button].x0, amt->buttons[button].y0, gd->res_base_hud + 0x38, 0);
            gfx_page_copy_region(g_draw_page, amt->buttons[button].x0, amt->buttons[button].y0, 0x20, 0x30);
            automap_save_file(g_level);
            gfx_draw_res(4, amt->buttons[button].x0, amt->buttons[button].y0, gd->res_base_hud + 0x38, 0);
            gfx_page_copy_region(g_draw_page, amt->buttons[button].x0, amt->buttons[button].y0, 0x20, 0x30);
        }
        break;
    case AUTOMAP_BTN_EXIT:
        gfx_set_draw_page(g_draw_page);
        gfx_draw_res(7, amt->buttons[button].x0, amt->buttons[button].y0, gd->res_base_hud + 0x38, 0);
        gfx_page_copy_region(g_draw_page, amt->buttons[button].x0, amt->buttons[button].y0, 0x20, 0x30);
        g_automap_scroll_cmd = 0;
        view_redraw_screen();
        mouse_poll_move_input();
        break;
    }
}

/* Applies the pending scroll command g_automap_scroll_cmd (bit 0 up, 1 down, 2 left, 3 right: 4 cells; bits 4-7
   the same by a page of 40 cells) to the automap origin, within the map limits, and redraws the window.
   NOTE (code generation): the origin row is a plain scalar here, and the clamps are written without a limit
   local, as the original's register allocation requires. */
#include "world.h"
void automap_scroll(void)
{
    if (g_automap_scroll_cmd & 1) {
        if (g_automap_origin_row > AUTOMAP_ORIGIN_MIN) g_automap_origin_row -= 4;
    } else if (g_automap_scroll_cmd & 2) {
        if (g_automap_origin_row < g_automap_height - 0x2b || g_automap_origin_row < -4) g_automap_origin_row += 4;
    } else if (g_automap_scroll_cmd & 4) {
        if (g_automap_origin_col > AUTOMAP_ORIGIN_MIN) g_automap_origin_col -= 4;
    } else if (g_automap_scroll_cmd & 8) {
        if (g_automap_origin_col < g_automap_width - 0x2c || g_automap_origin_col < -4) g_automap_origin_col += 4;
    } else if (g_automap_scroll_cmd & 0x10) {
        g_automap_origin_row -= 0x28;
        if (g_automap_origin_row < AUTOMAP_ORIGIN_MIN) g_automap_origin_row = AUTOMAP_ORIGIN_MIN;
    } else if (g_automap_scroll_cmd & 0x20) {
        g_automap_origin_row += 0x28;
        if (g_automap_origin_row > g_automap_height - 0x2f) g_automap_origin_row = g_automap_height - 0x2f;
    } else if (g_automap_scroll_cmd & 0x40) {
        g_automap_origin_col -= 0x28;
        if (g_automap_origin_col < AUTOMAP_ORIGIN_MIN) g_automap_origin_col = AUTOMAP_ORIGIN_MIN;
    } else if (g_automap_scroll_cmd & 0x80) {
        g_automap_origin_col += 0x28;
        if (g_automap_origin_col > g_automap_width - 0x30) g_automap_origin_col = g_automap_width - 0x30;
    }
    gfx_set_draw_page(g_draw_page);
    automap_redraw_window(g_automap_origin_col, g_automap_origin_row, AUTOMAP_WINDOW_COLS, AUTOMAP_WINDOW_ROWS, 1);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
}

/* The automap screen: builds the map of the current level from the live data, draws the screen, then runs the
   scroll / click loop until another screen is selected (g_ui_screen leaves 4).  A held mouse button keeps the
   scroll command running; releasing it clears the command.  Afterwards restores the live notes, frees the
   saved-level fixture table and restores the game clock (unused is not read).
   Also fills g_text_buf with the identity table 0..255. */
#include "world.h"
void automap_screen(int unused)
{
    int i;
    (void)unused;
    clock_state_push(0);
    for (i = 0; i < 0x100; i++) g_text_buf[i] = i;
    g_automap_title[0] = 0;
    gfx_page_show_back();
    gfx_set_draw_page(g_draw_page);
    g_automap_origin_col = POS_CELL(gw->party_x) - AUTOMAP_CENTRE_OFFSET;
    g_automap_origin_row = POS_CELL(gw->party_y) - AUTOMAP_CENTRE_OFFSET;
    if (g_automap_origin_col < AUTOMAP_ORIGIN_MIN) g_automap_origin_col = AUTOMAP_ORIGIN_MIN;
    if (g_automap_origin_row < AUTOMAP_ORIGIN_MIN) g_automap_origin_row = AUTOMAP_ORIGIN_MIN;
    g_automap_width = gd->level_header.width;
    g_automap_height = gd->level_header.height;
    g_automap_level = g_level;
    g_automap_live = 1;
    memset(g_automap_cells, AUTOMAP_CLASS_NONE, g_automap_width * g_automap_height);
    automap_build_cells();
    automap_draw_screen_frame();
    automap_redraw_window(g_automap_origin_col, g_automap_origin_row, AUTOMAP_WINDOW_COLS, AUTOMAP_WINDOW_ROWS, 1);
    gfx_page_show_with_item(g_draw_page, pnt->cursor.held_item, pnt->cursor.held_identified);
    g_draw_page ^= 1;
    ui_click_flush();
    g_ui_screen = 4;
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_PUSH(&pada_screen);            /* lane 6.O: the automap on the pad */
#endif
    while (1) {
        if (g_ui_screen != 4) break;
        if ((*(volatile unsigned char *)&g_automap_scroll_cmd)) automap_scroll();
        if (pnt->mouse.buttons == 0) g_automap_scroll_cmd = 0;
        ui_click_dispatch();
    }
#if FIX_B1131 && !defined(__WATCOMC__)
    EPAD_POP();
#endif
    if (P32_GET(g_automap_saved_notes.data)) automap_notes_restore();   /* the live notes back (src/game/level/amnotes.c, lane 4.U4) */
    if (P32_GET(g_automap_saved_fixtures)) {
        eng_mem_free(P32_GET(g_automap_saved_fixtures));
        P32_SET(g_automap_saved_fixtures, 0);
        g_automap_saved_fixture_count = 0;
    }
    clock_state_pop();
}
