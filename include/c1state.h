/* c1state.h: the state object of CODE.1, character generation (docs/REFACTOR.md 4.5; phase 4, lane 4.G1).  The globals of
   the character generator are members of one struct, as CODE.2's game state is (include/c2state.h, step 3.10): a member
   keeps the original object's type and size (tools/refactor/statemap.py checks both and writes link/modular/statemap.txt,
   which gate b reads), and the struct is packed to one byte by WCC386's default, so no padding lies between members.
   Code reaches a member through the object's pointer, a constant expression: `cg->party[cg->slot].sex`.  Unlike
   c2state.h's tables the scalars are members too (phase 4 gives up byte equivalence for their users: a member is no
   register candidate under -oa, docs/TYPES.md).  Each member line names the original global (`g_name`): statemap.py and
   tools/refactor/stateconv.py read it.  The object is initialised data (src/game/chargen/state.c): the member, the
   current screen and the text file handle start as the original's did.
   Not members: g_draw_page; the engine's g_palette, g_cursor_res_base and g_chargen_msg (cursor_data.c).  Lane 4.A1c: the made flags, the card sprites and the text colour map, which the original image
   names piece by piece, are one member each; the rule tables of struct chargen_rules and the run buffer of the RLE
   reader (struct rle_buffer, res) are objects of their own below. */
#ifndef _C1STATE_H
#define _C1STATE_H
#include "p32.h"
#include "records.h"
#include "c1chgen.h"     /* struct card_slot */

/* the state of character generation: the two members being made, the screen, the cards, the files and resources it
   loads, and the colour tables it builds.  One original access crosses from one of these objects into another:
   the fade tables (B800, at fade_tables); the order is free otherwise. */
#pragma pack(1)     /* the members cover the object without padding (the made flags end it on an odd word): link/modular/statemap.txt */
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
    P32T(uchar) item_types;              /* g_chargen_item_types: the item type records of OBJECTS.DAT (ITEM_TYPE_SIZE bytes each) */
    int item_type_count;                /* g_item_type_count: their number */
    int face_res_base;                  /* g_face_res_base: resource id of the first portrait (INIT entry 2) */
    int sfx_base;                       /* g_sfx_base: resource id of the first sound effect (INIT entry 0xb) */
    P32T(void) title_sprite;             /* g_title_sprite: the title picture grabbed by the title animation */
    /* B800: chargen_build_fade_tables writes five 256-byte tables into g_fade_tables, which has four, and
     * chargen_pick_card_anim reads the five so: the fifth is g_card_edge_colour, the object behind g_fade_tables in the
     * original.  Keep the two members adjacent, in this order (c1stchk.h checks the offsets). */
    unsigned char fade_tables[1024];    /* g_fade_tables: the card fade tables 0..3, the palette lightened by 0..3 quarters */
    unsigned char card_edge_colour[256];    /* g_card_edge_colour: fade table 4; entry 0 is the colour of a card's middle line */
    unsigned char grey_tables[1280];    /* g_grey_tables: five remap tables, the palette in grey lightened by 0..4 quarters */
    /* B1060: the card drawing indexes card_sprites by the card's number when a card shows sprite 1 on the selection
     * screen - cards 2 and 3 in the game; for another card (chgen4's seeded card states) it reads behind the table:
     * cards 4 .. 8 the flyer tables as pointers.  flyer_frames and flyer_flip stay directly behind card_sprites. */
    P32T(void) card_sprites[4];          /* g_card_sprites, g_card_sprite_name, g_member_card_0, g_member_card_1: the sprites grabbed for the cards, CARD_SPRITE_* (lane 4.A1c: one table, the original names each pointer) */
    unsigned char flyer_frames[12];     /* g_flyer_frames: the sprite of each frame of the flyer that deals the cards (a table, kept here for B1060) */
    unsigned char flyer_flip[12];       /* g_flyer_flip: whether the frame is drawn mirrored (the same) */
    unsigned char text_colour_map[256]; /* g_text_colour_map, g_text_colour_map_hi: the text colour map of the stat panel, the identity but for entry TEXT_MAP_HIGHLIGHT (lane 4.A1c: the original names the first 8 bytes and the rest) */
    unsigned char made[2];              /* g_chargen_made, g_chargen_made_1: 1 once member 0 / member 1 has been created (lane 4.A1c: the original names each byte) */
};
#pragma pack()
extern struct chargen_state g_chargen;
#define cg (&g_chargen)
#define CARD_SPRITE_OLD_STATS 0     /* cg->card_sprites: the stat sprite of the roll before (chargen_step_roll) */
#define CARD_SPRITE_STATS     1     /* the name or stat sprite that card 7 shows */
#define CARD_SPRITE_MEMBER    2     /* 2, 3: the cards of member 0 and 1 on the selection screen (the cards 2 and 3) */
#define TEXT_MAP_HIGHLIGHT    8     /* cg->text_colour_map: the text colour of the selected line of the stat panel */

/* rule tables of character generation that the original image names otherwise than they are (lane 4.A1c).  Defined in
   src/game/chargen/cgrules.c.  The constitution table is indexed by the score, 1 and up: the compiler computes its
   address one entry ahead of it, and what lies there in the original is the int g_chargen_buttons, the mouse buttons
   of the last click - no rule, but kept as the member ahead of the table, so that the address is this object's (gates
   b / b4 compare it as g_chargen_buttons + 0; nothing reads the table through it: the scores are 3 and more).
   Lane 4.A1d: the limits of the abilities per race, the starting ages and the dexterity table - the last cut as the
   constitution table (its label one byte ahead, on the last byte of the age table). */
#pragma pack(1)
struct chargen_rules {
    int buttons;                        /* g_chargen_buttons: the mouse buttons of the last click on a card (bit 0 = left button; chargen_wait_choice) */
    int con_hp_adjust[2][19];           /* g_con_hp_adjust: the hit point adjustment per level of a constitution score 1 .. 19, [score - 1]; row 0 the warriors (fighter, paladin, ranger), row 1 the others */
    unsigned char thac0[6][2];          /* +: per class code the THAC0 points per step and the levels per step (CODE.2's cmbt->thac0); no code of CODE.1 refers to it */
    struct ability_limit race_ability[6][6];    /* g_race_ability_min_max, g_race_ability_max: the least and the most of each ability per race, [race][ability], before the racial adjustment (the original names the first byte and the rest) */
    struct age_roll age[6];             /* g_age_base, g_age_dice_count, g_age_dice_sides, g_dex_ac_adjust: the starting age per race, base + dice (the original names the first record's bytes; its last byte is counted to the label of the table behind) */
    signed char dex_ac_adjust[19];      /* +: the armour class adjustment of a dexterity score 1 .. 19, [score - 1] (the original's label g_dex_ac_adjust lies one byte ahead of it) */
};
#pragma pack()
extern struct chargen_rules g_chargen_rules;
#define cgr (&g_chargen_rules)

/* the run buffer of the RLE reader (res: stream_get_rle_byte, src/res/sprite.c): the literal bytes or the repeated
   byte of the current run.  Defined in src/res/rlebuf.c.  CODE.2 has it as one object, g_rle_run. */
struct rle_buffer {
    unsigned char run[132];             /* g_rle_run, g_rle_run_tail: the current run (the original names the first byte and the rest) */
};
extern struct rle_buffer g_rle;
#define rlb (&g_rle)

/* the mouse driver record of the DOS backend (lane 5.J): what int 33h last answered, in two parts that the code reads
   as arrays through one address each.  pf_mouse_reset (src/platform/dos/mouse.c) returns &present, which sys_init keeps
   as g_mouse_state and src/platform/dos/mousedrv.c reads as short[3] ([0] present, [1] the button count, [2] the swift
   byte); pf_mouse_read_status returns &buttons, which cursor_init / mouse_init_cursor read as short[4] ([2] the column,
   [3] the row: the cursor's start position).  The original image has seven objects in this order; as seven, their
   order was the compilers' name-hash order (lane 4.A1 dropped the second status word as a filler, and Open Watcom 2
   orders them otherwise in CODE.1: column, the second word, row, buttons, swift, present, button count), so they are one
   object here.  Defined in src/platform/dos/mouse_data.c; the fake backend has records of its own. */
struct mouse_record {
    short present;                      /* g_mouse_present: int 33h function 0's ax, nonzero when a driver is installed */
    short button_count;                 /* g_mouse_button_count: function 0's bx, the number of buttons */
    short swift;                        /* g_mouse_swift: the first byte of the SWIFT probe's answer, 0 without it */
    short buttons;                      /* g_mouse_status_buttons: function 3's button bits (bit 0 left, bit 1 right) */
    short unused;                       /* g_pad_00038a62: a word nothing writes (the status record's second word) */
    short col;                          /* g_mouse_status_col: the pointer column, the driver's x / 2 */
    short row;                          /* g_mouse_status_row: the pointer row, the driver's y */
};
extern struct mouse_record g_mouse_driver;

#endif
