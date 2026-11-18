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
#include "c2amap.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2items.h"
#include "c2mon.h"
#include "c2pf.h"
#include "c2spell.h"
#include "c2text.h"
#include "c2world.h"
/* The automap: the map window of the game (cells, party marker, monsters, doors, floor items, player notes),
   its scrolling and note editing, and printing / saving it to a file.
   Entry points: automap_screen (the automap screen loop), automap_click, automap_scroll, automap_print,
   automap_save_file, automap_load_level, automap_redraw_page and the automap_find_*_at lookups.
   The window shows either the live level (g_automap_live set) or a level loaded from a save for viewing. */

#define FIXTURE_RECORD_SIZE   0x16     /* bytes per fixture, floor item and monster record */
#define FIXTURE_TYPE_SECRET_DOOR 0x54  /* fixture type of a secret door */
#define MONSTER_TYPE_SIZE     0x45     /* bytes per monster type record */
#define MONSTER_TYPE_FLAGS_OFFSET 0x3a /* flag word inside a monster type record (MTYPE_* bits) */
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
#define AUTOMAP_CLASS_DOOR_NO_OBJECT 3    /* wall cell marked as door but without a cell object */
#define AUTOMAP_CLASS_DOOR_8000    4      /* door whose open state is 0x8000 */
#define AUTOMAP_CLASS_MARKED_WALL  5      /* wall cell with the mark bit set */
#define AUTOMAP_FLOOR_INDOOR       '/'    /* open floor of a level with a ceiling (no sky) */
#define AUTOMAP_FLOOR_OUTDOOR      '.'    /* open floor under the sky */
#define MONSTER_TYPE_UNDEAD   0x20     /* undead bit of the monster type flag word (MTYPE_UNDEAD in codes.h) */
#define MONSTER_DEAD          2        /* bit in the monster flag byte */
#define CELL_IN_VIEW          0x40     /* bit 6 of a map cell word: the cell is currently in view */
#define AUTOMAP_VISIBLE_RADIUS 10      /* cells from the party within which a visible monster shows on the map */

/* Centres the automap scroll origin on the party: origin = party cell - 24 in both axes, clamped at -40.
   (-oa: the column origin is cached in edx; the row is written through.) */
#include "world.h"
extern unsigned short g_party_x, g_party_y;
void automap_centre_on_party(void)
{
    g_automap_origin_col = ((short *)&g_party_x)[1] - AUTOMAP_CENTRE_OFFSET;
    g_automap_origin_row = ((short *)&g_party_y)[1] - AUTOMAP_CENTRE_OFFSET;
    if (g_automap_origin_col < AUTOMAP_ORIGIN_MIN) g_automap_origin_col = AUTOMAP_ORIGIN_MIN;
    if (g_automap_origin_row < AUTOMAP_ORIGIN_MIN) g_automap_origin_row = AUTOMAP_ORIGIN_MIN;
}

#include "world.h"
extern unsigned short g_fixtures;
#define g_fixture0_row (*(short *)((char *)&g_fixtures + 2)) /* STANDIN: view of the row field of fixture 0, exists only to reproduce the original code generation */
#define g_fixture0_col (*(short *)((char *)&g_fixtures + 6)) /* STANDIN: view of the column field of fixture 0, exists only to reproduce the original code generation */
extern volatile unsigned char g_automap_live; extern short g_automap_saved_fixture_count; extern char *g_automap_saved_fixtures;
#define FIXTURE_COL(i) (*(short *)((char *)&g_fixture0_col + (i) * FIXTURE_RECORD_SIZE))
#define FIXTURE_ROW(i) (*(short *)((char *)&g_fixture0_row + (i) * FIXTURE_RECORD_SIZE))

/* Index of the first fixture (door record) at map position (col, row), searching from index start on, or -1.
   Searches the live fixture table when g_automap_live is set, otherwise the fixture table of the saved level
   being viewed.
   NOTE (code generation): each exit returns k directly and the failure return is written at the end of the first
   branch as well as after the if/else; with a single return the compiler merges the return temporary with k. */
int automap_find_fixture_at(int col, int row, int start)
{
    int k;
    if (g_automap_live) {
        for (k = start; k < B00075618_b1.n_fixtures; k++)
            if (FIXTURE_COL(k) == col && FIXTURE_ROW(k) == row) return k;
        return -1;
    } else {
        for (k = start; k < g_automap_saved_fixture_count; k++)
            if (*(short *)(g_automap_saved_fixtures + k * FIXTURE_RECORD_SIZE + 6) == col && *(short *)(g_automap_saved_fixtures + k * FIXTURE_RECORD_SIZE + 2) == row) return k;
    }
    return -1;
}

#undef FIXTURE_COL
#undef FIXTURE_ROW

#include "world.h"
extern unsigned char g_floor_items[];
#define g_floor_item0_row (*(short *)((char *)&g_floor_items + 2)) /* STANDIN: view of the row field of floor item 0, exists only to reproduce the original code generation */
#define g_floor_item0_col_frac (*(unsigned char (*)[])((char *)&g_floor_items + 4)) /* STANDIN: view of the column fraction of floor item 0, exists only to reproduce the original code generation */

#define g_floor_item0_col (*(short *)((char *)&g_floor_item0_col_frac + 2)) /* STANDIN: view of the column of floor item 0 (through the fraction view), exists only to reproduce the original code generation */

#define FLOOR_ITEM_ROW(i) (*(short *)((char *)&g_floor_item0_row + (i) * FIXTURE_RECORD_SIZE))
#define FLOOR_ITEM_COL(i) (*(short *)((char *)&g_floor_item0_col + (i) * FIXTURE_RECORD_SIZE))

/* Index of the first floor item at map position (col, row), searching from index start on, or -1.
   Only the live level has floor items to look up: returns -1 when g_automap_live is clear.
   (The loop counter k is a copy of start; the count is a member of the level header, so it is not cached.) */
int automap_find_floor_item_at(int col, int row, int start)
{
    int k;
    if (g_automap_live) {
        for (k = start; k < B00075618_b1.n_floor_items; k++)
            if (FLOOR_ITEM_COL(k) == col && FLOOR_ITEM_ROW(k) == row) return k;
    }
    return -1;
}

#undef FLOOR_ITEM_ROW
#undef FLOOR_ITEM_COL

#include "world.h"
#define g_fixture0_type (*(unsigned short *)((char *)&g_fixtures + 14)) /* STANDIN: view of the type field of fixture 0, exists only to reproduce the original code generation */

#define FIXTURE_TYPE(i) (*(unsigned short *)((char *)&g_fixture0_type + (i) * FIXTURE_RECORD_SIZE))
#define FIXTURE_COL(i)  (*(short *)((char *)&g_fixture0_col + (i) * FIXTURE_RECORD_SIZE))
#define FIXTURE_ROW(i)  (*(short *)((char *)&g_fixture0_row + (i) * FIXTURE_RECORD_SIZE))

/* Index of the first secret door (fixture of type 0x54) at map position (col, row), searching from index
   start on, or -1.  (The loop counter k is a copy of start; the count is not cached.) */
int automap_find_secret_door_at(int col, int row, int start)
{
    int k;
    for (k = start; k < B00075618_b1.n_fixtures; k++)
        if (FIXTURE_TYPE(k) == FIXTURE_TYPE_SECRET_DOOR && FIXTURE_COL(k) == col && FIXTURE_ROW(k) == row) return k;
    return -1;
}

#undef FIXTURE_TYPE
#undef FIXTURE_COL
#undef FIXTURE_ROW

#include "world.h"
int abs(int);
#pragma intrinsic(abs)

#define g_monster0_type (*(unsigned short *)((char *)&g_monsters + 14)) /* STANDIN: view of the type field of monster 0, exists only to reproduce the original code generation */
#define g_monster0_cell (*(unsigned short *)((char *)&g_monsters + 12)) /* STANDIN: view of the cell field of monster 0, exists only to reproduce the original code generation */
#define g_monster_flags (*(int *)((char *)&g_monsters + 11)) /* STANDIN: view of the flag byte of monster 0 (read as an int), exists only to reproduce the original code generation */
extern unsigned short g_monsters;
#define g_monster0_row (*(short *)((char *)&g_monsters + 2)) /* STANDIN: view of the row field of monster 0, exists only to reproduce the original code generation */
#define g_monster0_col (*(short *)((char *)&g_monsters + 6)) /* STANDIN: view of the column field of monster 0, exists only to reproduce the original code generation */
#define g_party_col (*(short *)((char *)&g_party_x + 2)) /* STANDIN: view of the column (high half) of the party x position, exists only to reproduce the original code generation */
extern short g_detect_enemies_count, g_detect_undead_count; extern unsigned short g_party_y;  extern unsigned short g_level_map; extern char *g_monster_types;
#define MONSTER_ROW(i)   (*(short *)((char *)&g_monster0_row + (i) * FIXTURE_RECORD_SIZE))
#define MONSTER_COL(i)   (*(short *)((char *)&g_monster0_col + (i) * FIXTURE_RECORD_SIZE))
#define MONSTER_FLAGS(i) (*(int *)((char *)&g_monster_flags + (i) * FIXTURE_RECORD_SIZE))
#define MONSTER_TYPE(i)  (*(unsigned short *)((char *)&g_monster0_type + (i) * FIXTURE_RECORD_SIZE))
#define MONSTER_CELL(i)  (*(unsigned short *)((char *)&g_monster0_cell + (i) * FIXTURE_RECORD_SIZE))
#define CELL_WORD(c) (*(int *)((char *)&g_level_map + (c) * 2))

/* Index of the first monster at (col, row), searching from index index on, that the automap may show, or -1.
   A living hostile monster is shown when detect-enemies is active, or when detect-undead is active and the
   monster type has the undead flag, or otherwise when its cell is in view and it is within 10 cells of the
   party in both axes. */
int automap_find_monster_at(int col, int row, int index)
{
    int found = 0; /* STANDIN: the initialiser is a separate dead store that keeps the parameter loads in the entry block in their original order; exists only to reproduce the original code generation */
    { extern int g_view_param_a; int d; d = g_view_param_a; } /* STANDIN: dead read of a scalar this function does not use; a zero-savings memory node that steers the register allocator, exists only to reproduce the original code generation */
    for (; index < B00075618_b1.n_monsters; index++) {
        found = 0;
        if (!(MONSTER_FLAGS(index) & MONSTER_DEAD)) {
            if (mon_type_is_hostile(MONSTER_TYPE(index)) && MONSTER_COL(index) == col && MONSTER_ROW(index) == row) {
                if (g_detect_enemies_count) found = 1;
                else if (g_detect_undead_count) {
                    if (*(int *)(g_monster_types + MONSTER_TYPE(index) * MONSTER_TYPE_SIZE + MONSTER_TYPE_FLAGS_OFFSET) & MONSTER_TYPE_UNDEAD) found = 1;
                } else {
                    if ((CELL_WORD(MONSTER_CELL(index)) & CELL_IN_VIEW) && abs(MONSTER_COL(index) - g_party_col) <= AUTOMAP_VISIBLE_RADIUS && abs(MONSTER_ROW(index) - ((short *)&g_party_y)[1]) <= AUTOMAP_VISIBLE_RADIUS) found = 1;
                }
            }
            if (found) return index;
        }
    }
    return -1;
}

#undef MONSTER_ROW
#undef MONSTER_COL
#undef MONSTER_FLAGS
#undef MONSTER_TYPE
#undef MONSTER_CELL
#undef CELL_WORD

#include "world.h"

#define MONSTER_ROW(k)   (*(short *)((char *)&g_monster0_row + (k) * FIXTURE_RECORD_SIZE))
#define MONSTER_COL(k)   (*(short *)((char *)&g_monster0_col + (k) * FIXTURE_RECORD_SIZE))
#define MONSTER_FLAGS(k) (*(int *)((char *)&g_monster_flags + (k) * FIXTURE_RECORD_SIZE))
#define MONSTER_TYPE(k)  (*(unsigned short *)((char *)&g_monster0_type + (k) * FIXTURE_RECORD_SIZE))

/* Index of the first living monster at (col, row), searching from index start on, whose type is a talk
   target or a bystander (a non-hostile character), or -1.  (The count is not cached.) */
int automap_find_ally_at(int col, int row, int start)
{
    int k;
    for (k = start; k < B00075618_b1.n_monsters; k++) {
        if (!(MONSTER_FLAGS(k) & MONSTER_DEAD)) {
            if (mon_type_is_talk_target(MONSTER_TYPE(k)) || mon_type_is_bystander(MONSTER_TYPE(k))) {
                if (MONSTER_COL(k) == col && MONSTER_ROW(k) == row) return k;
            }
        }
    }
    return -1;
}

#undef MONSTER_ROW
#undef MONSTER_COL
#undef MONSTER_FLAGS
#undef MONSTER_TYPE
/* Chooses the tile to draw for the wall-class cell at automap index cell_index (column col, row row).
   g_automap_cells holds one class byte per cell (AUTOMAP_CLASS_*): 0xff = not shown, below 0x20 = a wall-like
   class, '/' and '.' = open floor.
   wall_mask collects the neighbours that are wall-like (west 1, north 2, south 4, east 8), open_mask the
   neighbours that are open floor (same bit values).  The tile is g_automap_wall_tiles[wall_mask], or, for
   the door classes, the mask value itself (tiles 0-15 are the mask-indexed pieces) or a fixed tile chosen by
   the masks (0x20-0x2b, 0x33). */
#include "world.h"
extern unsigned char g_automap_cells[];  extern unsigned g_automap_wall_tiles[];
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
    if (cell_class == AUTOMAP_CLASS_WALL) return g_automap_wall_tiles[wall_mask];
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
    return g_automap_wall_tiles[wall_mask];
}

/* Draws automap cell (col, row) at screen position (screen_x, screen_y): the tile of its class byte (a wall-class
   byte below 0x20 is first turned into a tile by automap_pick_wall_tile), coloured with the two colours of the
   cell's wall type from the level header; the sprite colours are reset to the default afterwards.
   Does nothing for cells that are not shown (class byte 0xff).
   NOTE (code generation): the product width * row is kept in its own temporary before adding col. */
#include "world.h"
#define MAP_WORDS ((unsigned short *)&g_level_map)

extern unsigned char g_automap_cells[];
  extern int g_res_base_hud;
void automap_draw_cell(int col, int row, int screen_x, int screen_y)
{
    int cell_index, tile; unsigned short wall_type;
    tile = g_automap_width * row;
    cell_index = col + tile;
    tile = g_automap_cells[cell_index];
    if (tile == AUTOMAP_CLASS_NONE) return;
    if (tile < AUTOMAP_CLASS_WALL_LIMIT) tile = automap_pick_wall_tile(cell_index, col, row);
    wall_type = MAP_WORDS[cell_index] & 0x3f;
    g_sprite_colour_a = B00075618_b1.unk_20a[wall_type * 2];
    g_sprite_colour_b = (B00075618_b1.unk_20a + 1)[wall_type * 2];
    gfx_draw_res(tile, screen_x, screen_y, g_res_base_hud + 0x34, 0);
    g_sprite_colour_a = 0xb1;
    g_sprite_colour_b = 0xb5;
}

#undef MAP_WORDS
/* Draws the party marker at screen position (x, y): the marker sprite, plus a line of 8 steps of the unit step
   vector of the party facing (16.16 fixed point, kept in a union), unless its end lies off the map window.
   NOTE (code generation): the low-word zero stores precede the high-word stores, as in the original. */
union FIX { int v; struct { short lo, hi; } h; };
extern void move_step_vector(int *, int *, int, int);
extern int g_res_base_hud;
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

#include "world.h"

#define AUTOMAP_ICON_SECRET_DOOR 0x30
#define AUTOMAP_ICON_FLOOR_ITEM  0x32
#define AUTOMAP_ICON_MONSTER     0x36
#define AUTOMAP_ICON_ALLY        0x37

extern unsigned char g_automap_cells[];
#define g_party_row (*(short *)((char *)&g_party_y + 2)) /* STANDIN: view of the row (high half) of the party y position, exists only to reproduce the original code generation */

#define g_monster0_col_frac (*(unsigned short *)((char *)&g_monsters + 4)) /* STANDIN: view of the column fraction of monster 0, exists only to reproduce the original code generation */
#define g_fixture0_col_frac (*(unsigned short *)((char *)&g_fixtures + 4)) /* STANDIN: view of the column fraction of fixture 0, exists only to reproduce the original code generation */
extern unsigned short g_fixtures, g_monsters;
#define RECORD_USHORT(rec0, i) (*(unsigned short *)((char *)&rec0 + (i) * FIXTURE_RECORD_SIZE))
#define SAVED_FIXTURE_USHORT(off, i) (*(unsigned short *)(g_automap_saved_fixtures + (i) * FIXTURE_RECORD_SIZE + (off)))

/* Draws the objects standing on automap cell (col, row), whose top-left screen position is (screen_x, screen_y):
   fixtures (doors etc.), floor items, secret doors, allies, monsters, and the party marker when the party is on
   the cell.  Each object is placed inside the cell by its 16.16 fraction (column fraction / 0x2000 gives 0-7
   pixels across, row fraction / 0x3333 gives 0-4 pixels down).  Nothing is drawn for cells that are not shown
   (class 0xff), except monsters and the party marker.  Floor items, secret doors, monsters and the party
   are drawn only on the live level (g_automap_live); with a saved level only its fixtures are drawn.
   NOTE (original behaviour): for a saved level the icon test for fixture type 0xad reads the live fixture
   table instead of the saved one.
   NOTE (original behaviour): the floor-item icons read their position from the monster table symbols
   (g_monsters, g_monster0_col_frac) although the index comes from automap_find_floor_item_at.
   NOTE (code generation): the secret-door loop is written as a guarded do-while with the hoisted
   screen_x - 1 in a block-scoped local; see the STANDIN comments. */
void automap_draw_cell_objects(int col, int row, int screen_x, int screen_y)
{
    int fixture, floor_item, secret_door, ally, monster, fixture_icon, saved_fixture_icon;
    { extern int g_view_param_a, g_ray_column_base, g_ray_x, g_ray_origin_y; int d; d = g_view_param_a; d = g_ray_column_base; d = g_ray_x; d = g_ray_origin_y; } /* STANDIN: dead reads of scalars this function does not use; zero-savings memory nodes that steer the register allocator, exist only to reproduce the original code generation */
    if (g_automap_cells[col + g_automap_width * row] != AUTOMAP_CLASS_NONE) {
        for (fixture = automap_find_fixture_at(col, row, 0); fixture != -1; fixture = automap_find_fixture_at(col, row, fixture + 1)) {
            if (g_automap_live) {
                if (RECORD_USHORT(g_fixture0_type, fixture) >= 0x3c && RECORD_USHORT(g_fixture0_type, fixture) <= 0x43) fixture_icon = 0x35;
                else if (RECORD_USHORT(g_fixture0_type, fixture) == 0xad) fixture_icon = 0x31;
                else fixture_icon = 0x38;
                gfx_draw_res(fixture_icon, screen_x - 1 + RECORD_USHORT(g_fixture0_col_frac, fixture) / 0x2000, RECORD_USHORT(g_fixtures, fixture) / 0x3333 + screen_y, (int)(*(char **)&g_res_base_hud + 0x34), 0);
            } else {
                if (SAVED_FIXTURE_USHORT(0xe, fixture) >= 0x3c && SAVED_FIXTURE_USHORT(0xe, fixture) <= 0x43) saved_fixture_icon = 0x35;
                else if (RECORD_USHORT(g_fixture0_type, fixture) == 0xad) saved_fixture_icon = 0x31;
                else saved_fixture_icon = 0x38;
                gfx_draw_res(saved_fixture_icon, screen_x - 1 + SAVED_FIXTURE_USHORT(4, fixture) / 0x2000, SAVED_FIXTURE_USHORT(0, fixture) / 0x3333 + screen_y, (int)(*(char **)&g_res_base_hud + 0x34), 0);
            }
        }
        if (g_automap_live)
            for (floor_item = automap_find_floor_item_at(col, row, 0); floor_item != -1; floor_item = automap_find_floor_item_at(col, row, floor_item + 1))
                gfx_draw_res(AUTOMAP_ICON_FLOOR_ITEM, screen_x - 1 + RECORD_USHORT(g_monster0_col_frac, floor_item) / 0x2000, RECORD_USHORT(g_monsters, floor_item) / 0x3333 + screen_y, (int)(*(char **)&g_res_base_hud + 0x34), 0);
        if (g_automap_live)
            if ((secret_door = automap_find_secret_door_at(col, row, 0)) != -1) { /* STANDIN: the secret-door loop as guard + do-while (same as the for) so the hoisted column can sit in the preheader */
                int column_x = screen_x - 1; /* STANDIN: the hoisted screen_x - 1 of the secret-door loop as a block-scoped local: its id comes after the compiler's own temporaries, which moves it in the register-allocation order, exists only to reproduce the original code generation */
                do gfx_draw_res(AUTOMAP_ICON_SECRET_DOOR, column_x + RECORD_USHORT(g_fixture0_col_frac, secret_door) / 0x2000, RECORD_USHORT(g_fixtures, secret_door) / 0x3333 + screen_y, (int)(*(char **)&g_res_base_hud + 0x34), 0); /* STANDIN: column_x for screen_x - 1 */
                while ((secret_door = automap_find_secret_door_at(col, row, secret_door + 1)) != -1); /* STANDIN: do-while half of the guarded loop */
            }
        for (ally = automap_find_ally_at(col, row, 0); ally != -1; ally = automap_find_ally_at(col, row, ally + 1))
            gfx_draw_res(AUTOMAP_ICON_ALLY, screen_x - 1 + RECORD_USHORT(g_monster0_col_frac, ally) / 0x2000, RECORD_USHORT(g_monsters, ally) / 0x3333 + screen_y, (int)(*(char **)&g_res_base_hud + 0x34), 0);
    }
    if (g_automap_live)
        for (monster = automap_find_monster_at(col, row, 0); monster != -1; monster = automap_find_monster_at(col, row, monster + 1))
            gfx_draw_res(AUTOMAP_ICON_MONSTER, screen_x - 1 + RECORD_USHORT(g_monster0_col_frac, monster) / 0x2000, RECORD_USHORT(g_monsters, monster) / 0x3333 + screen_y, (int)(*(char **)&g_res_base_hud + 0x34), 0);
    if (g_automap_live && g_party_col == col && g_party_row == row)
        automap_draw_facing_marker(screen_x + g_party_x / 0x2000, g_party_y / 0x3333 + screen_y);
}

#undef RECORD_USHORT
#undef SAVED_FIXTURE_USHORT
/* Draws the eight frame pieces (corner ornaments and compass marks) over the automap window. */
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

/* Clears the automap window (clip rectangle 6,4 - 0x189,0xef) of the current draw page with the tiled backdrop
   picture, then restores the full-screen clip. */
extern void gfx_set_clip(int, int, int, int); extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_res_clip(int, int, int, int, int);
extern int g_res_base_hud;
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

/* Draws the player notes that fall inside the visible window.  The window starts at map cell (first_col,
   first_row); a note position is in map pixels (8 per column, 5 per row).  The notes at g_automap_notes are
   records of x, y, length (3 shorts) followed by length characters, ended by a record of length 0.  The text
   runs downwards, one character per its font height; a carriage return starts a new column 12 pixels to the
   right at the note's own top. */
struct NOTE_HEADER { short x, y, len; };
extern char *res_get(int, int); extern void gfx_set_clip(int, int, int, int), gfx_draw_image_clipped(int, int, int, int); extern int text_width_n(char *, int, int);
extern char g_automap_notes[];
void automap_draw_notes(int first_col, int first_row)
{
    int left, top, right, bottom, x, y, text_height, k, column_top, column_x; char *p, *font; unsigned char *c; struct NOTE_HEADER *q;
    left = first_col * 8;
    top = first_row * 5;
    right = left + 0x184;
    bottom = top + 0xec;
    p = g_automap_notes;
    font = res_get(1, 0);
    gfx_set_clip(6, 4, 0x189, 0xef);
    while (1) {
        q = (struct NOTE_HEADER *)p;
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
                    gfx_draw_image_clipped(*c, x, y, *(int *)font);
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
extern void res_string_get(unsigned char *, int), text_draw_centred(int, int, int, unsigned char *, int);
 extern unsigned char g_automap_show_notes, g_automap_title[]; extern int g_automap_level;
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
#define MAP_CELLS ((struct map_cell *)&g_level_map)
#define res_string_get ((void (*)(char *, int))res_string_get)
/* the map word of a cell as bit fields: wall type, in view (bit 6), door (bit 7), seen (bit 10), mark (bit 11) */
struct map_cell { unsigned short wall : 6, in_view : 1, door : 1, b8 : 2, seen : 1, mark : 1, rest : 4; };


extern unsigned char g_automap_cells[];
extern int level_find_cell_object(int, int);
extern unsigned short level_door_open_state(int);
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
    MAP_COLS = B00075618_b1.width;
    MAP_ROWS = B00075618_b1.height;
    for (col = 0; col < MAP_COLS; col++)
        for (row = 0; row < MAP_ROWS; row++) {
            index = MAP_COLS * row + col;
            class_byte = AUTOMAP_CLASS_NONE;
            cell = &MAP_CELLS[index];
            if (row == g_party_row && col == g_party_col) {
                if (B00075618_b1.sky_set == 0xff) class_byte = AUTOMAP_FLOOR_INDOOR; else class_byte = AUTOMAP_FLOOR_OUTDOOR;
            } else if (cell->seen) {
                if (cell->wall && B00075618_b1.wall_tex0[cell->wall] != 0x93) {
                    if (cell->mark) class_byte = AUTOMAP_CLASS_MARKED_WALL;
                    else if (cell->door) {
                        if (!level_find_cell_object(col, row)) class_byte = AUTOMAP_CLASS_DOOR_NO_OBJECT;
                        else if (level_door_open_state(index) == 0x8000) class_byte = AUTOMAP_CLASS_DOOR_8000;
                        else class_byte = AUTOMAP_CLASS_DOOR;
                    } else class_byte = AUTOMAP_CLASS_WALL;
                } else {
                    if (B00075618_b1.sky_set == 0xff) class_byte = AUTOMAP_FLOOR_INDOOR; else class_byte = AUTOMAP_FLOOR_OUTDOOR;
                }
            } else if (cell->wall) {
                if (B00075618_b1.wall_tex0[cell->wall] == 0x93) {
                    if (B00075618_b1.sky_set == 0xff) class_byte = AUTOMAP_FLOOR_INDOOR; else class_byte = AUTOMAP_FLOOR_OUTDOOR;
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



extern unsigned char g_automap_cells[];
extern int level_find_cell_object(int, int);
extern unsigned short level_door_open_state(int);

#define AUTOMAP_LEGEND_ICONS        13      /* legend icons along the bottom, one string each */
#define AUTOMAP_LEGEND_STRING_BASE  0xe2    /* resource string of the first legend label */
#define AUTOMAP_LEGEND_INDOOR_ONLY  9       /* legend entry shown only on levels without sky */

/* Draws the static part of the automap screen on the current draw page: the tiled backdrop, a strip of randomly
   chosen floor tiles at the bottom (seeded from the clock and the seed saved in g_automap_floor_seed), the 13
   legend icons with their labels, the stone border with randomly chosen edge pieces (seed in
   g_automap_border_seed), the corner pieces and the fixed decorations (buttons and the scroll bar parts). */
int rand(void);
extern unsigned short rng_seed_from_ticks(unsigned short); extern void gfx_set_draw_page(unsigned char), gfx_draw_res(int, int, int, int, int), text_draw_at(int, int, char *, int);
extern int pf_ticks(void);
extern unsigned char g_automap_legend_tiles[];
extern int g_res_base_hud;
extern char g_automap_text_buf[];
void automap_draw_screen_frame(void)
{
    int y, x, k, string_id;
    gfx_set_draw_page(g_draw_page);
    for (y = 0; y != 0x120; y += 0x60) {
        gfx_draw_res(0, 0, y, g_res_base_hud + 0x3e, 0);
        gfx_draw_res(0, 0xc8, y, g_res_base_hud + 0x3e, 0);
    }
    g_automap_floor_seed = pf_ticks();
    rng_seed_from_ticks(g_automap_floor_seed);
    for (y = 0xf0; y < 0x140; y += 8)
        for (x = 0; x < 0x190; x += 0x10) gfx_draw_res((unsigned)rand() * 4 >> 15, x, y, g_res_base_hud + 0x35, 0);
    for (k = 0, x = 0x1a, string_id = AUTOMAP_LEGEND_STRING_BASE; k < AUTOMAP_LEGEND_ICONS; k++, string_id++) {
        if (k == AUTOMAP_LEGEND_INDOOR_ONLY && B00075618_b1.sky_set != 0xff) continue;
        res_string_get(g_automap_text_buf, string_id);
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

/* The player notes at g_automap_notes are a chain of variable-length records: 3 shorts (x, y, length) followed
   by length text bytes; a record of length 0 ends the chain.
   automap_notes_tail returns the address of the terminating (zero-length) record.
   NOTE (code generation): STANDIN - the (int) cast in automap_notes_tail only lifts its node count from 20 to
   21 so that -oe does not expand it into its callers; the original spelling is not known. */
extern char g_automap_notes[];
char *automap_notes_tail(void)
{
    char *note = g_automap_notes;
    if (*(short *)(note + 4) != 0)
        do { note = note + 6 + (int)*(short *)(note + 4); } while (*(short *)(note + 4) != 0);
    return note;
}



extern unsigned char g_automap_cells[];
extern int level_find_cell_object(int, int);
extern unsigned short level_door_open_state(int);

/* Size in bytes of the chain of notes without its terminating record. */
int automap_notes_size(void)
{
    char *note = g_automap_notes;
    if (*(short *)(note + 4) != 0)
        do { note = note + 6 + *(short *)(note + 4); } while (*(short *)(note + 4) != 0);
    return note - g_automap_notes;
}



extern unsigned char g_automap_cells[];
extern int level_find_cell_object(int, int);
extern unsigned short level_door_open_state(int);

extern int text_get_row(void), text_get_col(void); extern void text_set_pos(int, int), text_draw_char(int, int);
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
extern int text_char_width(char, int);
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

#include <ctype.h>
#include "world.h"
struct automap_note { short x, y, len; char text[1]; };   /* x, y in map pixels */
extern char g_automap_notes[];


extern int pf_key_get(void);
extern void pf_video_blit(int, int, int, void *);

/* Lets the player type a new note at screen position (screen_x, screen_y).  max_lines is the number of text
   lines that fit, saved_image the screen area that is restored before each redraw.
   The new note is appended at the end of the chain of notes (a record with its map-pixel position and its
   length); it is only started while the chain holds fewer than 0x7ee bytes.  Keys: letters, digits,
   punctuation and space append (while the text fits the window and the buffer), Backspace deletes the last
   character, Enter appends a line break (up to max_lines lines), Escape ends the input.  A note left empty is
   removed again.
   NOTE (code generation): the frame slots needed a size-2 register temporary created between the call result
   and the subtraction of the Enter branch; see the STANDIN comments. */
void automap_edit_note(int screen_x, int screen_y, int max_lines, void *saved_image)
{
    struct automap_note *note;
    char *text;
    int key, redraw, lines;
    key = 0;
    redraw = 1;
    text = g_automap_notes;
    lines = 0;
    if (*(short *)(text + 4) != 0)
        do { text = text + 6 + *(short *)(text + 4); } while (*(short *)(text + 4) != 0);
    if (automap_notes_tail() - g_automap_notes < 0x7ee) {
        note = (struct automap_note *)text;
        note->x = screen_x + g_automap_origin_col * 8;
        note->y = screen_y + g_automap_origin_row * 5;
        note->len = 0;
        text += 6;
        text[0] = 0;
        if (key != 0x1b) {
            int copy_height, blit_y, newline_limit, copy_width; /* STANDIN: declaration order decides the slot tie of these four temporaries; exists only to reproduce the original code generation */
            newline_limit = max_lines - 1;
            blit_y = screen_y & ~7;
            copy_width = 0x140 - screen_y;
            copy_height = max_lines * 12;
            do {
                if (redraw) {
                    pf_video_blit(0, screen_x, blit_y, saved_image);
                    text_set_pos(screen_x, screen_y);
                    gfx_print_counted(text, 1, note->len);
                    text_draw_char(0x7c, 1);
                    redraw = 0;
                    gfx_page_copy_region(g_draw_page, screen_x, screen_y, copy_height, copy_width);
                }
                key = pf_key_get();
                if (key == 8) {
                    if (note->len != 0) {
                        note->len--;
                        text[note->len] = 0;
                        redraw = 1;
                    }
                } else if (key == 0xd) {
                    char *tail; /* STANDIN: call result named so the call temporary is made before the inner block; exists only to reproduce the original code generation */
                    tail = automap_notes_tail(); /* STANDIN: call split from the test (same code) */
                    { /* STANDIN: inner block so old_len takes its id after the call temporary */
                        short old_len; /* STANDIN: size-2 register temporary between call and subtraction (frame slot order) */
                        if (tail - g_automap_notes < 0x7ee) {
                            if (lines < newline_limit) {
                                old_len = note->len; /* STANDIN: text[note->len++] = 0xd through old_len (same code) */
                                note->len++;
                                text[old_len] = 0xd;
                                redraw = 1;
                                lines++;
                            } else key = 0x1b;
                        }
                    }
                } else if ((isalnum(key) || ispunct(key) || key == ' ')
                           && automap_notes_tail() - g_automap_notes < 0x7ee && gfx_string_width(text, 1) + screen_y < 0xe3) {
                    text[note->len++] = key;
                    text[note->len] = 0;
                    redraw = 1;
                }
            } while (key != 0x1b);
        }
        if (note->len == 0) {
            text[0] = 0;
            note->len = 0;
            note->x = note->y = note->len;
        }
        pf_video_blit(0, screen_x, screen_y & ~7, saved_image);
        text_set_pos(screen_x, screen_y);
        gfx_print_counted(text, 1, note->len);
        gfx_page_copy_region(g_draw_page, screen_x, screen_y, max_lines * 12, 0x140 - screen_y);
    }
}

/* Redraws the whole automap page: the stone border (random pieces re-seeded with g_automap_border_seed so it
   looks the same each time), then the window at the current scroll origin (48 x 47 cells), then shows the
   page and flips the draw page.  with_title is passed on to automap_redraw_window. */
#include "world.h"
int rand(void);
extern unsigned short rng_seed_from_ticks(unsigned short); extern void gfx_set_draw_page(unsigned char), gfx_draw_res(int, int, int, int, int), gfx_page_show(int);
extern int g_res_base_hud;
void automap_redraw_page(int with_title)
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
    automap_redraw_window(g_automap_origin_col, g_automap_origin_row, AUTOMAP_WINDOW_COLS, AUTOMAP_WINDOW_ROWS, with_title);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
}



extern void pagestack_push(unsigned char), pf_video_copy_page(unsigned char);
extern void *gfx_grab_sprite(int, int, int, int, int);
extern void res_sprite_free(void *);

extern short g_mouse, g_mouse_col;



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
    for (;;) {
        while (!mouse_poll_buttons()) ;
        if (g_mouse >= g_automap_note_btn_x0 && g_mouse < g_automap_note_btn_x1
            && g_mouse_col >= g_automap_note_btn_y0 && g_mouse_col < g_automap_note_btn_y1)
            break;
        if (g_mouse >= 8 && g_mouse <= 0x188 && g_mouse_col >= 4 && g_mouse_col <= 0xce) {
            cursor_hide();
            pagestack_push(g_gfx_show_page);
            pf_video_copy_page(g_gfx_show_page ^ 1);
            max_lines = 0x188 - g_mouse;
            max_lines /= 12;
            if (max_lines == 0) {
                pagestack_pop();
                cursor_show();
            } else {
                if (max_lines > 4) max_lines = 4;
                grab_y = g_mouse_col & ~7;
                saved_image = gfx_grab_sprite(g_mouse, grab_y, max_lines * 12, 0x140 - grab_y, 0xff);
                pagestack_pop();
                automap_edit_note(g_mouse, g_mouse_col, max_lines, saved_image);
                res_sprite_free(saved_image);
                cursor_show();
            }
        }
    }
    automap_redraw_page(1);
    ui_click_flush();
}

#include "world.h"
#define text_width_n ((int (*)(short *, int, int))text_width_n)
void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);

extern short g_mouse, g_mouse_col;




extern void gfx_page_show(int);
/* The "delete note" mode of the automap: waits for mouse clicks until the delete button is clicked again.  A
   click inside the window deletes the note whose text covers the clicked map pixel (the text is 11 pixels
   wide and as high as its text width): the record is cut out of the chain, the rest of the chain moves up, the
   freed bytes are cleared and the window is redrawn. */
void automap_delete_note_mode(void)
{
    short *note, *next, *found;
    int used_bytes, after_off, click_x, click_y, map_x, map_y, note_x, note_y, text_height, record_size, tail_bytes;
    while (mouse_poll_buttons()) ;
    for (;;) {
        while (!mouse_poll_buttons()) ;
        click_x = g_mouse;
        click_y = g_mouse_col;
        if (click_x >= g_automap_del_btn_x0 && click_x < g_automap_del_btn_x1 && click_y >= g_automap_del_btn_y0 && click_y < g_automap_del_btn_y1)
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
                record_size = found[2] + 6;
                used_bytes = automap_notes_tail() - g_automap_notes;
                after_off = (char *)found + record_size - g_automap_notes;
                tail_bytes = used_bytes - after_off;
                memmove(found, (char *)found + record_size, tail_bytes);
                memset((char *)found + tail_bytes, 0, record_size);
                automap_redraw_window(g_automap_origin_col, g_automap_origin_row, AUTOMAP_WINDOW_COLS, AUTOMAP_WINDOW_ROWS, 1);
                gfx_page_show(g_draw_page);
                g_draw_page ^= 1;
            }
        }
    }
    ui_click_flush();
}

#undef text_width_n
/* True when the first printer is ready: BIOS INT 17h function 2 (printer status) reports not busy, not out of
   paper, selected and no I/O error. */
#include <i86.h>
int pf_printer_ready(void)
{
    union REGS regs;
    regs.w.ax = 0x200;
    regs.w.dx = 0;
    int386(0x17, &regs, &regs);
    if ((regs.h.ah & 0x80) && !(regs.h.ah & 0x20) && (regs.h.ah & 0x10) && !(regs.h.ah & 8)) return 1;
    return 0;
}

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

#include <stdio.h>
void *memset(void *, int, unsigned);
extern char *mem_alloc(int);
extern void pf_file_write(void *, int, FILE *);
extern unsigned char g_crlf[];
extern char g_automap_notes[];
/* Prints the list of all notes: one text line per note of at most 79 characters, "<label>:" followed by the
   note text, a carriage return inside a note starts a new line (indented to the text column); an empty line
   ends each note and a final one ends the list.  With tofile clear the lines go to the stdio stream fp (the
   printer) with CR LF endings; otherwise they are written to the DOS file out.
   NOTE (code generation): the copy-out-and-back blocks are STANDIN constructs that weight the loop counter
   and the text pointer in the register allocator. */
void automap_print_note_list(FILE *fp, FILE *out, int tofile)
{
    unsigned char *line, *s;
    char *note, *next;
    unsigned char second_letter, first_letter;
    int i, k, col, has_text;
    first_letter = 'A';
    second_letter = ' ';
    next = g_automap_notes;
    line = mem_alloc(0x4f);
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
                if (!tofile) {
                    for (k = 0; k < 0x4f; k++) fputc(line[k], fp);
                    fputc(g_crlf[0], fp);
                    fputc(g_crlf[1], fp);
                    has_text = 0;
                } else {
                    pf_file_write(line, 0x4f, out);
                    pf_file_write(g_crlf, 2, out);
                    has_text = 0;
                }
                memset(line, ' ', 0x4f);
                { int c; c = i; i = c; } /* STANDIN: copy out and back; raises the allocation weight of i, generates no code */
                { unsigned char *c; c = s; s = c; } /* STANDIN: copy out and back; raises the allocation weight of s, generates no code */
                col = 4;
            } else {
                { int c; c = i; i = c; } /* STANDIN: copy out and back; raises the allocation weight of i, generates no code */
                line[col++] = *s;
                has_text = 1;
            }
        }
        if (!tofile) {
            if (has_text) {
                for (k = 0; k < 0x4f; k++) fputc(line[k], fp);
                fputc(g_crlf[0], fp);
                fputc(g_crlf[1], fp);
            }
            fputc(g_crlf[0], fp);
            fputc(g_crlf[1], fp);
        } else {
            if (has_text) {
                pf_file_write(line, 0x4f, out);
                pf_file_write(g_crlf, 2, out);
            }
            line[0] = '\n';
            pf_file_write(line, 1, out);
        }
        next += *(short *)(note + 4);
    }
    if (!tofile) {
        fputc(g_crlf[0], fp);
        fputc(g_crlf[1], fp);
    } else pf_file_write(g_crlf, 2, out);
    mem_free(line);
}

extern void automap_print_note_list(FILE *fp, FILE *out, int tofile); /* module prototype */
/* Prints the automap as text, either to the printer stream fp (tofile clear) or to the DOS file out (tofile set).
   The map is printed rotated: every map column becomes one text line of one character per map row.  Per
   column three lines are built: lines[1] the cell glyphs (walls chosen with automap_pick_wall_tile, glyph
   tables for the fixed tiles 0x20-0x33), lines[2] a mark for each fixture on a cell ('*' for fixture types
   0x3c-0x41, a solid block otherwise) and lines[0] the two-letter labels of the notes.  On the printer the
   three lines are printed over each other with bare carriage returns; in a file they are merged into one line
   (labels over marks over glyphs).  The note texts follow (automap_print_note_list).  The printer must be
   ready (else beep and return); a map taller than 80 rows switches the printer to condensed print (0x0f) and
   the page ends with a form feed.
   NOTE (code generation): the declaration order of the pointers keeps the registers of the merge loop. */
#include <stdio.h>
#include "world.h"
#define FIXTURE_TYPES ((unsigned short *)&g_fixture0_type)
 
extern void pf_file_write(void *, int, FILE *);
extern char *mem_alloc(int);
void *memset(void *, int, unsigned);

extern unsigned char g_automap_cells[], g_automap_print_glyphs_low[], g_crlf[];

#define MAP_COLS g_automap_width
#define MAP_ROWS g_automap_height
void automap_print(FILE *fp, FILE *out, int tofile)
{
    unsigned char *lines[3]; char label[2];
    unsigned char *merge_dst, *label_src, *cursor, *label_cursor;
    int col, row, cell_class, cell_index, fixture;
    if (!tofile) {
        if (!pf_printer_ready()) {
            sys_beep();
            return;
        }
        if (B00075618_b1.height > 0x50) fputc(0xf, fp);
    }
    label[0] = 'A';
    label[1] = ' ';
    lines[1] = mem_alloc(MAP_ROWS);
    lines[2] = mem_alloc(MAP_ROWS);
    lines[0] = mem_alloc(MAP_ROWS);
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
                    if (cell_class >= 0x20 && cell_class <= 0x33) *cursor = g_automap_print_glyphs_low[cell_class];
                    else *cursor = g_automap_print_glyph_solid;
                    continue;
                }
                if (cell_class >= 0x20 && cell_class <= 0x33) {
                    *cursor = g_automap_print_glyphs_low[cell_class];
                    continue;
                }
            }
            *cursor = ' ';
        }
        for (row = 0, cursor = lines[2]; row < MAP_ROWS; cursor++, row++)
            if (g_automap_cells[col + MAP_COLS * row] != AUTOMAP_CLASS_NONE)
                for (fixture = automap_find_fixture_at(col, row, 0); fixture != -1; fixture = automap_find_fixture_at(col, row, fixture + 1))
                    if (*(unsigned short *)((char *)FIXTURE_TYPES + fixture * FIXTURE_RECORD_SIZE) >= 0x3c && *(unsigned short *)((char *)FIXTURE_TYPES + fixture * FIXTURE_RECORD_SIZE) <= 0x41) *cursor = '*';
                    else *cursor = 0xfe;
        for (row = 0, label_cursor = lines[0]; row < MAP_ROWS; label_cursor++, row++)
            if (automap_note_label_at(col, row, label)) {
                label_cursor[0] = label[0];
                label_cursor[1] = label[1];
                label_cursor += 2;
            }
        if (!tofile) {
            for (row = 0, cursor = lines[1]; row < MAP_ROWS; row++) fputc(*cursor++, fp);
            fputc('\r', fp);
            for (row = 0, cursor = lines[2]; row < MAP_ROWS; row++) fputc(*cursor++, fp);
            fputc('\r', fp);
            for (row = 0, cursor = lines[0]; row < MAP_ROWS; row++) fputc(*cursor++, fp);
            fputc(g_crlf[0], fp);
            fputc(g_crlf[1], fp);
        } else {
            for (row = 0, cursor = lines[2], label_src = lines[0], merge_dst = lines[1]; row < MAP_ROWS; cursor++, label_src++, merge_dst++, row++) {
                if (*cursor != ' ') *merge_dst = *cursor;
                if (*label_src != ' ') *merge_dst = *label_src;
            }
            pf_file_write(lines[1], MAP_ROWS, out);
            pf_file_write(g_crlf, 2, out);
        }
    }
    automap_print_note_list(fp, out, tofile);
    if (!tofile) {
        fputc(0xc, fp);
        fflush(fp);
    }
    mem_free(lines[1]);
    mem_free(lines[2]);
    mem_free(lines[0]);
}

#undef FIXTURE_TYPES
#undef MAP_COLS
#undef MAP_ROWS
extern void automap_print(FILE *fp, FILE *out, int tofile); /* module prototype */
#define automap_print ((void (*)(int, int, int))automap_print)
/* Saves the automap of level `level` as a text file AUTOMAPS\AUTOnnn.MAP (an existing file is replaced) by
   running automap_print with the file as output; beeps when the file cannot be opened.
   NOTE (original behaviour): the file name digits are written hundreds, units, tens (positions 0xd, 0xe, 0xf),
   so level 12 is saved as AUTO021.MAP; automap_load_level builds the work file name in the usual order. */
extern void pf_file_delete(char *), pf_file_close(int), sys_beep(void); extern int pf_file_create(char *), pf_file_open_rw(char *);
extern char g_automap_file_name[];
void automap_save_file(int level)
{
    int file;
    g_automap_file_name[0xd] = level / 100 + '0';
    g_automap_file_name[0xe] = level % 10 + '0';
    g_automap_file_name[0xf] = (level - level / 100 * 100) / 10 + '0';
    pf_file_delete(g_automap_file_name);
    pf_file_close(pf_file_create(g_automap_file_name));
    file = pf_file_open_rw(g_automap_file_name);
    if (file == -1) { sys_beep(); return; }
    automap_print(0, file, 1);
    pf_file_close(file);
}

#undef automap_print
/* Loads the automap data of level `level` into the automap buffers: the class bytes g_automap_cells, the notes,
   the fixture table used by the lookups, the map size and the title.  The notes of the live level are kept in
   g_automap_saved_notes first.  For the current level (g_level) the map is rebuilt from the live level
   (automap_build_cells) and the saved notes are restored; for another level the data come from its work
   file WORK\LEVnnn.DAT: the fixture table at the offset stored at byte 0xd, the map section at the offset
   stored at byte 0x19 (width, height, class bytes, note length and notes).
   Returns 0 when the level file cannot be opened, else 1.
   NOTE (code generation): automap_notes_tail is called, not expanded, here (see automap_notes_tail). */
#include "world.h"
#define g_automap_cells ((char *)g_automap_cells)
void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);
 extern void *mem_alloc(int); extern void res_string_get(unsigned char *, int), mem_free(void *), pf_file_read(void *, unsigned, int), pf_file_seek(int, int, int), pf_file_close(int); extern int pf_file_open_read(char *);
extern int g_level; extern char g_automap_notes[], g_level_work_path[]; extern unsigned char g_automap_title[]; extern short g_automap_saved_fixture_count;
int automap_load_level(int level)
{
    int file, offset_or_length, hundreds, hundreds_char;
    if (g_automap_saved_notes.data == 0) {
        g_automap_saved_notes.size = automap_notes_tail() - g_automap_notes;
        g_automap_saved_notes.data = mem_alloc(g_automap_saved_notes.size);
        memmove(g_automap_saved_notes.data, g_automap_notes, g_automap_saved_notes.size);
    }
    memset(g_automap_cells, AUTOMAP_CLASS_NONE, 0x4000);
    memset(g_automap_notes, 0, AUTOMAP_NOTES_SIZE);
    res_string_get(g_automap_title, level + 0x26d);
    if (level == g_level) {
        automap_build_cells();
        memset(g_automap_notes, 0, AUTOMAP_NOTES_SIZE);
        memmove(g_automap_notes, g_automap_saved_notes.data, g_automap_saved_notes.size);
        g_automap_saved_notes.size = 0;
        mem_free(g_automap_saved_notes.data);
        g_automap_saved_notes.data = 0;
    } else {
        hundreds = level / 100;
        hundreds_char = hundreds + '0';
        g_level_work_path[8] = hundreds_char;
        g_level_work_path[10] = level % 10 + '0';
        g_level_work_path[9] = (level - hundreds * 100) / 10 + '0';
        file = pf_file_open_read(g_level_work_path);
        if (file == -1) return 0;
        if (g_automap_saved_fixtures) {
            mem_free(g_automap_saved_fixtures);
            g_automap_saved_fixtures = 0;
        }
        pf_file_seek(0xd, 0, file);
        pf_file_read(&offset_or_length, 4, file);
        pf_file_seek(offset_or_length, 0, file);
        pf_file_read(&g_automap_saved_fixture_count, 2, file);
        if (g_automap_saved_fixture_count) {
            g_automap_saved_fixtures = mem_alloc(g_automap_saved_fixture_count * FIXTURE_RECORD_SIZE);
            pf_file_read(g_automap_saved_fixtures, g_automap_saved_fixture_count * FIXTURE_RECORD_SIZE, file);
        }
        pf_file_seek(0x19, 0, file);
        pf_file_read(&offset_or_length, 4, file);
        pf_file_seek(offset_or_length, 0, file);
        pf_file_read(&g_automap_width, 2, file);
        pf_file_read(&g_automap_height, 2, file);
        pf_file_read(g_automap_cells, g_automap_width * g_automap_height, file);
        pf_file_read(&offset_or_length, 4, file);
        if (offset_or_length < 0x7ff) pf_file_read(g_automap_notes, offset_or_length, file);
        pf_file_close(file);
    }
    return 1;
}

#undef g_automap_cells
#define AUTOMAP_BTN_ADD_NOTE      4
#define AUTOMAP_BTN_DELETE_NOTE   5
#define AUTOMAP_BTN_NEXT_LEVEL    6
#define AUTOMAP_BTN_PREV_LEVEL    7
#define AUTOMAP_BTN_TOGGLE_NOTES  8
#define AUTOMAP_BTN_PRINT         9
#define AUTOMAP_BTN_SAVE_FILE     10
#define AUTOMAP_BTN_EXIT          11
#define AUTOMAP_BTN_PAGE_FIRST    12      /* 12-15: the four scroll buttons used with the right mouse button */

/* Handles a mouse click at screen position (mouse_x, mouse_y) on the automap screen.  buttons holds the mouse
   button bits (2 = right button).  The button rectangles are in g_automap_buttons.  A left click on one of the
   four scroll arrows (buttons 0-3) sets the one-step scroll command, a right click on one sets the page-scroll
   command (buttons 12-15); a right click anywhere else leaves the screen.
   Other buttons: add note (only when notes are shown and the level is the live one), delete note (same
   conditions), next and previous level that has a map (wrapping over levels 0-0x1f; the origin is centred on
   the party for the live level, else -4/-4), show/hide notes, print to the printer (live level only), save to
   a file (live level only), and leave the automap.  A button is drawn pressed while its action runs. */
#include "world.h"
struct automap_button { short x0, y0, x1, y1; };
extern struct automap_button g_automap_buttons[];
extern volatile unsigned char g_automap_live; extern unsigned char g_automap_scroll_cmd, g_automap_show_notes, g_status_tint_4[];
extern int g_level, g_res_base_hud;
extern void gfx_draw_res_remap(int, int, int, int, int, unsigned char *);
extern void gfx_page_show(int);

void automap_click(int mouse_x, int mouse_y, int buttons)
{
    int button;
    { extern int g_view_param_a, g_ray_column_base; int d; d = g_view_param_a; d = g_ray_column_base; } /* STANDIN: dead reads of scalars this function does not use; zero-savings memory nodes that steer the register allocator, exist only to reproduce the original code generation */
    for (button = 0; g_automap_buttons[button].x0 != -1; button++) {
        if (mouse_x >= g_automap_buttons[button].x0 && mouse_x <= g_automap_buttons[button].x1 && mouse_y >= g_automap_buttons[button].y0 && mouse_y <= g_automap_buttons[button].y1) break;
    }
    if (g_automap_buttons[button].x0 == -1) {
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
            gfx_draw_res_remap(0, g_automap_buttons[button].x0, g_automap_buttons[button].y0, g_res_base_hud + 0x3b, 0, g_status_tint_4);
            gfx_page_copy_region(g_draw_page, g_automap_buttons[button].x0, g_automap_buttons[button].y0, 0x3f, 0x28);
            automap_note_mode();
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res(0, g_automap_buttons[button].x0, g_automap_buttons[button].y0, g_res_base_hud + 0x3b, 0);
            gfx_page_copy_region(g_draw_page, g_automap_buttons[button].x0, g_automap_buttons[button].y0, 0x3f, 0x28);
        }
        break;
    case AUTOMAP_BTN_DELETE_NOTE:
        if (g_automap_show_notes && g_automap_live) {
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res_remap(0, g_automap_buttons[button].x0, g_automap_buttons[button].y0, g_res_base_hud + 0x3f, 0, g_status_tint_4);
            gfx_page_copy_region(g_draw_page, g_automap_buttons[button].x0, g_automap_buttons[button].y0, 0x1a, 0x28);
            automap_delete_note_mode();
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res(0, g_automap_buttons[button].x0, g_automap_buttons[button].y0, g_res_base_hud + 0x3f, 0);
            gfx_page_copy_region(g_draw_page, g_automap_buttons[button].x0, g_automap_buttons[button].y0, 0x1a, 0x28);
        }
        break;
    case AUTOMAP_BTN_NEXT_LEVEL:
        do {
            if (++g_automap_level > AUTOMAP_LAST_LEVEL) g_automap_level = 0;
            g_automap_live = g_automap_level == g_level;
            if (g_automap_live) {
                g_automap_origin_col = g_party_col - AUTOMAP_CENTRE_OFFSET;
                g_automap_origin_row = g_party_row - AUTOMAP_CENTRE_OFFSET;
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
                g_automap_origin_col = g_party_col - AUTOMAP_CENTRE_OFFSET;
                g_automap_origin_row = g_party_row - AUTOMAP_CENTRE_OFFSET;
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
        gfx_draw_res(g_automap_show_notes, g_automap_buttons[button].x0, g_automap_buttons[button].y0, g_res_base_hud + 0x38, 0);
        gfx_page_copy_region(g_draw_page, g_automap_buttons[button].x0, g_automap_buttons[button].y0, 0x20, 0x30);
        automap_redraw_window(g_automap_origin_col, g_automap_origin_row, AUTOMAP_WINDOW_COLS, AUTOMAP_WINDOW_ROWS, 1);
        gfx_page_show(g_draw_page);
        g_draw_page ^= 1;
        break;
    case AUTOMAP_BTN_PRINT:
        if (g_automap_live) {
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res(3, g_automap_buttons[button].x0, g_automap_buttons[button].y0, g_res_base_hud + 0x38, 0);
            gfx_page_copy_region(g_draw_page, g_automap_buttons[button].x0, g_automap_buttons[button].y0, 0x20, 0x30);
            automap_print(stdprn, 0, 0);
            gfx_draw_res(2, g_automap_buttons[button].x0, g_automap_buttons[button].y0, g_res_base_hud + 0x38, 0);
            gfx_page_copy_region(g_draw_page, g_automap_buttons[button].x0, g_automap_buttons[button].y0, 0x20, 0x30);
        }
        break;
    case AUTOMAP_BTN_SAVE_FILE:
        if (g_automap_live) {
            gfx_set_draw_page(g_draw_page);
            gfx_draw_res(5, g_automap_buttons[button].x0, g_automap_buttons[button].y0, g_res_base_hud + 0x38, 0);
            gfx_page_copy_region(g_draw_page, g_automap_buttons[button].x0, g_automap_buttons[button].y0, 0x20, 0x30);
            automap_save_file(g_level);
            gfx_draw_res(4, g_automap_buttons[button].x0, g_automap_buttons[button].y0, g_res_base_hud + 0x38, 0);
            gfx_page_copy_region(g_draw_page, g_automap_buttons[button].x0, g_automap_buttons[button].y0, 0x20, 0x30);
        }
        break;
    case AUTOMAP_BTN_EXIT:
        gfx_set_draw_page(g_draw_page);
        gfx_draw_res(7, g_automap_buttons[button].x0, g_automap_buttons[button].y0, g_res_base_hud + 0x38, 0);
        gfx_page_copy_region(g_draw_page, g_automap_buttons[button].x0, g_automap_buttons[button].y0, 0x20, 0x30);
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
extern void gfx_page_show(int);
extern unsigned char g_automap_scroll_cmd; extern int g_draw_page; 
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
void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);
extern void gfx_page_show_back(void), gfx_page_show_with_item(int, short, unsigned char);
extern unsigned char g_text_buf[], g_ui_screen; extern volatile unsigned char g_automap_live; extern unsigned char g_held_item_flag, g_automap_cells[]; extern int g_automap_level, g_level, g_draw_page; extern short g_held_item, g_mouse_buttons, g_automap_saved_fixture_count; extern char g_automap_notes[];
void automap_screen(int unused)
{
    int i;
    clock_state_push(0);
    for (i = 0; i < 0x100; i++) g_text_buf[i] = i;
    g_automap_title[0] = 0;
    gfx_page_show_back();
    gfx_set_draw_page(g_draw_page);
    g_automap_origin_col = g_party_col - AUTOMAP_CENTRE_OFFSET;
    g_automap_origin_row = g_party_row - AUTOMAP_CENTRE_OFFSET;
    if (g_automap_origin_col < AUTOMAP_ORIGIN_MIN) g_automap_origin_col = AUTOMAP_ORIGIN_MIN;
    if (g_automap_origin_row < AUTOMAP_ORIGIN_MIN) g_automap_origin_row = AUTOMAP_ORIGIN_MIN;
    g_automap_width = B00075618_b1.width;
    g_automap_height = B00075618_b1.height;
    g_automap_level = g_level;
    g_automap_live = 1;
    memset(g_automap_cells, AUTOMAP_CLASS_NONE, g_automap_width * g_automap_height);
    automap_build_cells();
    automap_draw_screen_frame();
    automap_redraw_window(g_automap_origin_col, g_automap_origin_row, AUTOMAP_WINDOW_COLS, AUTOMAP_WINDOW_ROWS, 1);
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
        memset(g_automap_notes, 0, AUTOMAP_NOTES_SIZE);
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

/* Initialised data of the module: the map class bytes, the notes buffer, the button rectangles, the legend
   tiles, the file name template AUTOMAPS\AUTO???.MAP, the wall tile and printer glyph tables and the saved-level
   state. */
unsigned char g_automap_cells[16384] = { 0 };
char g_automap_notes[2048] = { 0 };
unsigned char g_crlf[2] = { 0xd, 10 };
struct automap_button g_automap_buttons[4] = { 0xb4, 3, 0xda, 0xc, 0xb4, 0xe7, 0xda, 0xf0, 6, 0x6e, 0x18, 0x84, 0x177, 0x6e, 0x18a, 0x84 };
short g_automap_note_btn_x0 = 0xa8;
short g_automap_note_btn_y0 = 0xf8;
short g_automap_note_btn_x1 = 0xe5;
short g_automap_note_btn_y1 = 0x119;
short g_automap_del_btn_x0 = 0xf3;
short g_automap_del_btn_y0 = 0xf5;
short g_automap_del_btn_x1 = 0x10e;
short g_automap_del_btn_y1 = 0x11e;
unsigned char g_automap_buttons_rest[56] = { 0xae, 0, 0x24, 1, 0xbb, 0, 0x2e, 1, 0xf3, 0, 0x24, 1, 0, 1, 0x2e, 1, 0x1a, 1, 0, 1, 0x32, 1, 0x2f, 1, 0x36, 1, 0, 1, 0x4e, 1, 0x2f, 1, 0x52, 1, 0, 1, 0x6a, 1, 0x2f, 1, 0x6e, 1, 0, 1, 0x86, 1, 0x2f, 1, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };   /* unnamed data */
unsigned char g_automap_scroll_cmd = 0;
volatile unsigned char g_automap_live = 1;
unsigned char g_automap_legend_tiles[13] = { 6, 0x22, 0x2a, 0x2f, 0x30, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38 };
unsigned char g_automap_show_notes = 1;
char g_automap_file_name[22] = {
    0x41, 0x55, 0x54, 0x4f, 0x4d, 0x41, 0x50, 0x53, 0x5c, 0x41, 0x55, 0x54, 0x4f, 0x3f, 0x3f, 0x3f,
    0x2e, 0x4d, 0x41, 0x50, 0, 0x6f
};
unsigned g_automap_wall_tiles[8] = { 6, 0xf, 0xe, 5, 0xc, 4, 0, 10 };
unsigned char g_automap_pad_0d[1] = { 0xd };   /* unnamed data */
unsigned char g_automap_print_glyphs_low[31] = { 0, 0, 0, 1, 0, 0, 0, 3, 0, 0, 0, 9, 0, 0, 0, 2, 0, 0, 0, 7, 0, 0, 0, 8, 0, 0, 0, 0xb };
unsigned char g_automap_print_glyph_solid = 0xdb;
unsigned char g_automap_print_glyphs[23] = { 0xdf, 0xdc, 0xdd, 0xde, 0xdf, 0xdc, 0xdd, 0xde, 0xcd, 0xcd, 0xba, 0xba, 0xfa, 0xfa, 0xfa, 0xfa, 0xe9, 0xb0, 9, 0xb2, 1, 0xf3, 0 };   /* unnamed data */
char *g_automap_saved_fixtures = 0;
short g_automap_saved_fixture_count = 0;
unsigned char g_automap_pad_4e[2] = { 0x1a, 1 };   /* STANDIN: bytes before the next name; alignment filler in the original (compiler buffer contents), reproduced only to keep the data layout */
struct automap_notes g_automap_saved_notes = { 0 };
unsigned char g_automap_title[52] = { 0 };

