/* c1state.h: the state object of CODE.1, character generation (docs/REFACTOR.md 4.5; phase 4, lane 4.G1).  The globals of
   the character generator are members of one struct, as CODE.2's game state is (include/c2state.h, step 3.10): a member
   keeps the original object's type and size (tools/refactor/statemap.py checks both and writes link/modular/statemap.txt,
   which gate b reads), and the struct is packed to one byte by WCC386's default, so no padding lies between members.
   Code reaches a member through the object's pointer, a constant expression: `cg->party[cg->slot].sex`.  Unlike
   c2state.h's tables the scalars are members too (phase 4 gives up byte equivalence for their users: a member is no
   register candidate under -oa, docs/TYPES.md).  Each member line names the original global (`g_name`): statemap.py and
   tools/refactor/stateconv.py read it.  The object is initialised data (src/game/chargen/state.c): the member, the
   current screen and the text file handle start as the original's did.
   Not members (lane 4.A1, the data layout): g_chargen_made / g_chargen_made_1 (one 2-byte table), g_card_sprites,
   g_card_sprite_name, g_member_card_0 / _1 (one table of four sprite pointers), g_chargen_buttons (entry 0 of
   CON_HP_TABLE), g_text_colour_map / _hi (one 256-byte table), g_draw_page; the engine's g_palette, g_cursor_res_base and
   g_chargen_msg (cursor_data.c). */
#ifndef _C1STATE_H
#define _C1STATE_H
#include "records.h"
#include "c1chgen.h"     /* struct card_slot */

/* the state of character generation: the two members being made, the screen, the cards, the files and resources it
   loads, and the colour tables it builds.  One original access crosses from one of these objects into another:
   the fade tables (B800, at fade_tables); the order is free otherwise. */
struct chargen_state {
    struct party_member party[4];       /* g_chargen_party: the four character records (file CHARS; members 0 and 1 are made) */
    int slot;                           /* g_chargen_slot: the member (0 or 1) being created, -1 when the selection screen was left */
    int step;                           /* g_chargen_step: the current screen, CHARGEN_STEP_* (index of g_step_table) */
    struct card_slot card_state[12];    /* g_card_state: per card the sprite shown and the next one; 9 and 10 the captions */
    int stat_selected;                  /* g_stat_selected: the highlighted line of the stat panel (0..5, 10 hit points, -1) */
    int hp_min;                         /* g_hp_min: the least hit points of the member (chargen_apply_limits) */
    int hp_max;                         /* g_hp_max: the most hit points of the member (chargen_apply_limits) */
    int text_fd;                        /* g_chargen_text_fd: handle of the text file T, or -1 */
    char text_buf[1024];                /* g_chargen_text_buf: a text of T, or a line of the stat panel */
    unsigned char *item_types;          /* g_chargen_item_types: the item type records of OBJECTS.DAT (ITEM_TYPE_SIZE bytes each) */
    int item_type_count;                /* g_item_type_count: their number */
    int face_res_base;                  /* g_face_res_base: resource id of the first portrait (INIT entry 2) */
    int sfx_base;                       /* g_sfx_base: resource id of the first sound effect (INIT entry 0xb) */
    void *title_sprite;                 /* g_title_sprite: the title picture grabbed by the title animation */
    /* B800: chargen_build_fade_tables writes five 256-byte tables into g_fade_tables, which has four, and
     * chargen_pick_card_anim reads the five so: the fifth is g_card_edge_colour, the object behind g_fade_tables in the
     * original.  Keep the two members adjacent, in this order (c1stchk.h checks the offsets). */
    unsigned char fade_tables[1024];    /* g_fade_tables: the card fade tables 0..3, the palette lightened by 0..3 quarters */
    unsigned char card_edge_colour[256];    /* g_card_edge_colour: fade table 4; entry 0 is the colour of a card's middle line */
    unsigned char grey_tables[1280];    /* g_grey_tables: five remap tables, the palette in grey lightened by 0..4 quarters */
};
extern struct chargen_state g_chargen;
#define cg (&g_chargen)

#endif
