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

/* the game state: the shared tables of the original's module m2c0c0 (0x64580 - 0x72220, docs/BSS.md), one object in the
   original order.  The order is kept whole because the original reads across these tables at run time (the record
   behind the last monster, B201; a map cell at a negative index reads the table ahead of the map): what lies next to a
   table must stay there.  So the block also holds what is view state by section 4.5 (the column records, the scale
   and tile tables, the floor tables of the sintab file, the message text); they move to struct view_state when the
   reads across are bounded (phase 4).  The tables of m307e8 (fixtures, missiles, level header) lie between named
   scalars, which cannot be members (above), and stay globals (B200). */
struct game_state {
    char msg_text[2048];                /* g_msg_text: the text of the message line (view / HUD) */
    struct monster monsters[100];       /* g_monsters: the monsters of the level (level file) */
    int view_scale_table[256];          /* g_view_scale_table: the projection scale per distance (view) */
    struct view_column view_columns[256];   /* g_view_columns: the column records of the ray caster (view) */
    struct placed_object floor_items[300];  /* g_floor_items: the items lying or thrown on the level (level file) */
    char *tile_data_ptr[256];           /* g_tile_data_ptr: the wall tile pointers (view) */
    char sintab_table_hm[640];          /* g_sintab_table_hm: a floor table of the sintab file (view) */
    char sintab_table_dl[640];          /* g_sintab_table_dl: a floor table of the sintab file (view) */
    unsigned short level_map[128 * 128];    /* g_level_map: the map, one cell word per square (level file) */
    struct party_member party[4];       /* g_party: the four character records (CHARS, the save file) */
    int quest_flags[8];                 /* g_quest_flags: the 256 quest flags (story.h), saved */
};
extern struct game_state g_game;
#define g (&g_game)

#endif
