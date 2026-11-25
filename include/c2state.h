/* c2state.h: the state objects of CODE.2 (docs/REFACTOR.md 4.5, step 3.10).  Globals of the original become members of
   one struct per owner; a member keeps the original object's type and size (tools/refactor/statemap.py checks both and
   writes link/modular/statemap.txt, which gate b reads), and the members follow each other in the order the original
   objects had (the default packing of WCC386 is one byte: no padding is inserted).  Code reaches a member through
   the owner's pointer, which is a constant expression: `g->party[k].hp` compiles to the instructions of the old
   `g_party[k].hp`, with the relocation pointing at g_game + the member's offset.  Only arrays and records are members:
   a named scalar global is a register candidate under -oa and a member is not (docs/TYPES.md), so the scalars of the
   game state stay named globals of their owner file.  Each member line names the original global (`g_name`):
   statemap.py and tools/refactor/stateconv.py read it. */
#ifndef _C2STATE_H
#define _C2STATE_H
#include "records.h"

/* the view state (docs/REFACTOR.md 4.5; lane 4.G2): the tables of the first-person view that lie in the m2c0c0 block,
   as two structs of their own.  They stay members of g_game, each at the place its tables had in the original, because
   the original reads across from and into its neighbours at run time, and a separate object would change what lies
   there (see the members of struct game_state below; docs/REFACTOR.md 6.5 "Status: 4.G2" for the split that this
   blocks).  Code reaches them as g->view.columns[i], g->tiles.floor_dl[k]: the same instructions and relocations as
   the flat members had. */
struct view_state {                     /* the ray caster's output and the projection (engine view) */
    int scale_table[256];               /* g_view_scale_table: the projection scale per distance / tile (SINTAB loader) */
    struct view_column columns[256];    /* g_view_columns: one record per screen column, written by the ray caster */
};
struct view_tiles {                     /* the view's tables of the SINTAB file (res/sintab.c fills them) */
    char *tile_data[256];               /* g_tile_data_ptr: the wall tiles (the column scaler code of each), 0 repeats 1 */
    short floor_hm[320];                /* g_sintab_table_hm: floor / ceiling plane factors, 128 read from SINTAB */
    short floor_dl[320];                /* g_sintab_table_dl: floor / ceiling plane factors, 128 read from SINTAB */
};

/* the game state: the shared tables of the original's module m2c0c0 (0x64580 - 0x72220, docs/BSS.md), one object in the
   original order.  The order is kept whole because the original reads across these tables at run time: what lies next
   to a table must stay there - the comments at the members name the defects (docs/refactor/original-bugs.md) and the
   pairs of link/modular/adjacent.txt.  So the block also holds the view state of section 4.5 (view, tiles) and the
   message text.  The tables of m307e8 (fixtures, missiles, level header) lie between named scalars, which cannot be
   members (above), and stay globals (B200). */
struct game_state {
    char msg_text[2048];                /* g_msg_text: the text of the message line (view / HUD) */
    /* B201: spell_ray_fan reads the monster record behind the last one - with 100 monsters view.scale_table's first
     * 22 bytes: view stays directly behind monsters (adjacent.txt) */
    struct monster monsters[100];       /* g_monsters: the monsters of the level (level file) */
    /* B203: the sprite drawer reads the columns 256..299 of the 300-column view from the 1232 bytes behind
     * view.columns: floor_items stays directly behind view (adjacent.txt) */
    struct view_state view;             /* the column records and the scale table (struct view_state above) */
    struct placed_object floor_items[300];  /* g_floor_items: the items lying or thrown on the level (level file) */
    /* B204: a fan ray that leaves the map at the top or the left reads (and may open) the cells ahead of level_map -
     * tiles.floor_dl and what lies ahead of it; automap_cells' relocations ahead of the map land there too: tiles stays
     * directly ahead of level_map (adjacent.txt) */
    struct view_tiles tiles;            /* the SINTAB tables of the view (struct view_tiles above) */
    unsigned short level_map[128 * 128];    /* g_level_map: the map, one cell word per square (level file) */
    /* B202: the status word of a fifth party record is quest_flags[4] */
    struct party_member party[4];       /* g_party: the four character records (CHARS, the save file) */
    int quest_flags[8];                 /* g_quest_flags: the 256 quest flags (story.h), saved */
};
extern struct game_state g_game;
#define g (&g_game)

#endif
