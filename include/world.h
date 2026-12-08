/* Shared declarations of the game state (round 21, docs/MODULES.md "Shared declarations"): one declaration per global,
   as the original's headers had them.  Under -oa only a named scalar global is a register candidate, so whether a
   global is a member of a structure decides code; every entry below carries its evidence in MODULES.md. */
#ifndef _WORLD_H
#define _WORLD_H

#include "p32.h"
/* the level header: one record of 0x2a4 bytes at g_level_header (g_level_header until the test drivers are translated),
   written to and read from the level files as a block (level_save_work: write(g_level_header, 0x2a4)); map size, the
   scenery and the four wall texture tables, the list counts (monsters, floor items, fixtures), the sky set, ceiling and
   floor textures, fog range and music.  Under -oa no member is a register candidate. */
#pragma pack(1)        /* byte packing, as -zp1 (lane 4.T0) */
struct level_header {
    unsigned char unk_0;
    short width, height;            /* +0x01 map width (columns), +0x03 height (rows) */
    short scenery_right, scenery_left;      /* +0x05, +0x07 side scenery resource offsets */
    unsigned char wall_height;      /* +0x09 wall height class (view_draw_walls reads it signed) */
    short wall_tex0[64], wall_tex1[64], wall_tex2[64], wall_tex3[64];   /* +0x0a texture per wall type: 2 the wall,
                                       3 its second layer; 0 / 1 the same for the other orientation (1 = 0 + 6: animated) */
    unsigned char unk_20a[0x80];    /* +0x20a */
    short n_monsters, n_floor_items, n_fixtures;    /* +0x28a records in g_monsters, g_floor_items, g_fixtures */
    unsigned char sky_set, unk_291; /* +0x290 sky set, 0xff = no sky (the ceiling is drawn) */
    short respawn_types[3];         /* +0x292 monster types that respawn after death (combat_damage_monster, rest) */
    unsigned char ceiling_tex, floor_tex;   /* +0x298, +0x299 */
    short fog_range;                /* +0x29a view distance before the Distancing option (g_view_fog_limit) */
    unsigned char music, unk_29d[0x2a4 - 0x29d];    /* +0x29c level music */
};
/* 4.T4: a map cell (g_level_map: one 16-bit word per square, the level file's map rows) */
struct map_cell {
    unsigned short wall : 6,            /* bits 0-5: wall / decoration number (0 open) */
                   in_view : 1,         /* bit 6: in the current view (CELL_IN_VIEW; the ray caster sets it) */
                   door : 1,            /* bit 7: a door */
                   bits_8_9 : 2,
                   seen : 1,            /* bit 10: seen once (automap) */
                   mark : 1,            /* bit 11: marked (automap; a secret door the party may spot) */
                   pass : 1,            /* bit 12 */
                   rest : 3;
};
/* 4.T4: a cell object - a door, switch, lock, picture or decal of a map cell (LEVEL_CELL_OBJECT_BYTES; the level
   file's column lists, level_find_cell_object) */
struct cell_object {
    unsigned char kind;                 /* +0 1 door, 2 switch, 4 lock, 10 picture (interact.c MAP_OBJECT_*); 3 (decals) */
    unsigned char position : 2,         /* +1 bits 0-1: the switch's wall side */
                  enabled : 1,          /*      bit 2: a switch / door that reacts */
                  bit3 : 1,             /*      bit 3: a decal of kind 3 is drawn only with it set */
                  deco : 1,             /*      bit 4: a decal (floor / ceiling picture) */
                  back : 1,             /*      bit 5: the decal is on the ceiling */
                  bit6 : 1, bit7 : 1;
    signed char script;                 /* +2 trigger script a switch runs */
    signed char script_leave;           /* +3 a marker (kind 3): the trigger script run when the party leaves the cell (move.c) */
    unsigned char row, col;             /* +4 / +5 the map cell a switch acts on */
    unsigned char key, unk_7[2];        /* +6 a lock's / door's key item (cast.c); a teleporter's facing flag, a turntable's mode (move.c);
                                           +7 / +8 a teleporter's target (party_teleport), +7 of a door: monsters cannot open it */
    unsigned char pic;                  /* +9 the decal's texture */
};
#pragma pack()
#ifdef TEST_CODE2   /* lane 4.G3: the original global for the test drivers (a state member in the game: include/c2state.h) */
extern struct level_header g_level_header;
#endif

/* party position (0x755d0 x, 0x755d4 y, 16.16 fixed point): no shared declaration.  The original reads the same bytes as
   three independent scalars: the int (script_step changes shape when it is a member or a cast view), the cell short at
   +2 (door_play_sound, mon_think_type8_stalker: a cast or member raises the node count and swaps the operand order) and the fraction
   ushort at +0 (world_step_and_render loses its match as a cast view).  Listed as a contradiction in MODULES.md "Shared
   declarations"; each file keeps its own declaration. */

/* the loaded tables: item records (0x41 bytes each) and object types (7 bytes each).  Both pointers are scalars: under
   -oa inventory_click_doll and hud_draw_hand_button keep the item pointer in a register (as a structure member they reload it at every use
   and grow by 27 and 3 bytes).  struct IT is completed where its fields are used: the files still define different layouts,
   so they read the table through a cast to their own view. */
struct IT;
#ifdef TEST_CODE2   /* lane 4.G3: the original global for the test drivers (a state member in the game: include/c2state.h) */
extern P32S(item_type) g_item_types;   /* 4.T3a: one declaration (struct item_type: records.h) */
extern P32T(uchar) g_fixture_types;
#endif

/* automap size (rows, columns), copied from the map size: plain scalars (automap_build_cells and automap_print match only so) */
extern short g_automap_height, g_automap_width;
/* automap scroll origin (row, column): plain scalars. automap_scroll's original caches both with the store-back and reloads the
   row dead after a call (memmap SB / SD, round 59); automap_centre_on_party writes the row through because it loses the candidate tie
   there (round 60: it reads the party cells as the high halves of the 16.16 positions) */
extern int g_automap_origin_row, g_automap_origin_col;

/* saved live automap 0x56050 (block) / 0x56054 (its size): one record (round 27). fit: automap_load_level under the module's -oa
   matches only with two zero-savings global nodes fewer (the W*H product register tie, tiemodel: 4 memory nodes give W's
   register, 2 give H's); automap_screen unchanged. Only these two functions use them. */
struct automap_notes { P32T(void) data; int size; };
extern struct automap_notes g_automap_saved_notes;

#endif
