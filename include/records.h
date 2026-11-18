/* Record layouts of the game tables (round 46, docs/MODULES.md "Shared declarations" / record inventory).  One struct per
   record family, so that every field of a record is a member of ONE symbol (recipe 150: under -or the scheduler orders
   accesses through different symbols independently, under -oa they do not alias).  Field names are neutral (f_xx by
   offset) where the meaning is not known; the evidence per field is in the inventory table of MODULES.md.
   The structures are packed (ints at odd offsets: 0x10b, 0x113, ...). */
/* The tags (PC, SPM, SPL, ITEM, CONT, ...) are not used by any file's own structures: tools/mergemod.py renames a tag
   that two PARTS define differently but cannot do that for a header's. */
#ifndef _RECORDS_H
#define _RECORDS_H

/* one spell cell of a member's spell book (struct party_member mage_spell / priest_spell): the number of times the spell
   is memorised and the number of casts left until the next rest; memorised == 0xf marks a spell the member does not know */
struct spell_cell { unsigned char memorised : 4, left : 4; };

/* party member: 4 records of 0x248 bytes at g_party (file CHARS, 0x920 bytes), NPC templates of the same layout at
   g_npc_member_templates; CODE.1 builds the same record in g_chargen_party.  Codes: chars.h. */
struct party_member {
    char name[0x10];                    /* +0x00 */
    unsigned short status;              /* +0x10 MEMBER_* state bits (chars.h): 0x8000 slot empty, 0x4000 dead, ... */
    unsigned char face, sex, race;      /* +0x12 portrait index, +0x13 SEX_*, +0x14 RACE_* */
    signed char cls[3];                 /* +0x15 CLASS_* per class slot, -1 none */
    unsigned short age;                 /* +0x18 age in years (CODE.1 rolls it) */
    unsigned char alignment;            /* +0x1a ALIGN_* */
    signed char ac_base;                /* +0x1b base armour class (10 at creation) */
    short hp, hp_max;                   /* +0x1c +0x1e */
    short level[3];                     /* +0x20 per class slot */
    int xp[3];                          /* +0x26 per class slot */
#if defined(TEST_CODE1) || defined(TEST_CODE2)
    unsigned char f32, ab[12], f3f;     /* the earlier view of ability[][] the test drivers use (see the end of this file) */
#else
    unsigned char ability[7][2];        /* +0x32 [ABIL_*][0] rolled score, [ABIL_*][1] current score (what the rules read);
                                           [ABIL_STR_PCT] exceptional strength percentile */
#endif
    short inv[21];                      /* +0x40 item per SLOT_* (chars.h), -1 empty */
    struct spell_cell mage_spell[8][10];    /* +0x6a [level - 1][index] */
    struct spell_cell priest_spell[8][10];  /* +0xba */
    unsigned char thac0;                /* +0x10a to hit armour class 0 */
    /* the run-time part starts here: CODE.1 and party_load_npc_template clear hand_cooldown .. the end */
    int hand_cooldown[2];               /* +0x10b game tick until which hand 0 / 1 cannot be used, 0 = ready */
    int temp_hp;                        /* +0x113 temporary hit points (taken before hp) */
    int armour_absorb;                  /* +0x117 damage the armour spell still absorbs */
    int unk_11b[2];                     /* +0x11b */
    int strength_boost;                 /* +0x123 strength added by spell 0x5e, taken back when it ends */
    int dex_boost;                      /* +0x127 dexterity added by spell 0x5f, taken back when it ends */
    int identified;                     /* +0x12b bit n: the item in inv[n] is identified */
    signed char spell_level_shown;      /* +0x12f spell panel: level shown */
    unsigned char spell_first_shown;    /* +0x130 spell panel: first line shown */
    unsigned char caster;               /* +0x131 CASTER_* bits (chars.h) */
    int effects;                        /* +0x132 EFFECT_* bits (chars.h), one per spell effect */
    int effect_timer[26];               /* +0x136 game tick at which effect bit n ends */
    int hand_ready[3];                  /* +0x19e game tick at which hand 0 / 1 is ready again; [2] hurt until */
    int last_damage[3];                 /* +0x1aa last damage dealt per hand (party_attack); [2] last damage taken */
    int item_strength_saved[2];         /* +0x1b6 [0] strength saved while item 0x54 is worn */
    int giant_strength_saved;           /* +0x1be strength saved while the giant strength effect lasts */
    int item_effects;                   /* +0x1c2 bits of the nine effects of the spell items 0x7e..0x86 */
    int item_timer[9];                  /* +0x1c6 game tick at which item effect bit n ends */
    int absorb_extra;                   /* +0x1ea second damage absorbing pool (1d8 per effect bit 11) */
    int str_drain_tick;                 /* +0x1ee game tick of the next strength drain recovery */
    int unk_1f2;                        /* +0x1f2 raised by spell 0x20 (effect bit 6) */
    char unk_1f6[0x52];
};
/* each file declares `extern struct party_member g_party[];` itself: tools/mergemod.py turns a file-level declaration that
   differs from an earlier part's into a cast view of the one symbol, which it cannot do for a header's */

/* spell panel line: 2 panels of 90 lines of 0x22 bytes at 0x75900 (0xbf4 per panel); spellpanel_build_list fills, spellpanel_click reads */
struct SPL { char name[0x1e]; signed char lvl, idx, who, kind; };

/* item record: 0x41 bytes each in the block g_item_types points to (the pointer itself is a scalar, world.h) */
struct ITEM {
    char name[0x28];                    /* +0x00 */
    short f28;                          /* +0x28 */
    unsigned char f2a, f2b, f2c;        /* +0x2a */
    short f2d;                          /* +0x2d */
    unsigned char cls, wt;              /* +0x2f class (1 container, 0xc..0xf ...), +0x30 weight */
    signed char sub;                    /* +0x31 container type / charges */
    unsigned char p0, p1;               /* +0x32 */
    signed char acb;                    /* +0x34 */
    unsigned short kind : 2, speed : 4, rest : 10;      /* +0x35 */
    unsigned char ac, nd, ds, add, y[6];                /* +0x37 */
};
#define ITEMS ((struct ITEM *)g_item_types)      /* world.h leaves struct IT incomplete: unconverted files define their own */

/* monster type: 0x45 bytes each in the block g_monster_types points to (the pointer is a scalar; files declare it char * / unsigned char * / void *) */
struct MTYPE { char name[0x16]; unsigned short rad; char p18[0x1a]; int imm; char p36[4]; int f3a; char p3e[7]; };

/* container type: 10 bytes each at 0x57330 */
struct CONT { unsigned char n, cols, maxw, y0, kind; short *slots; unsigned char mask; };

/* open container of a character: 4 records of 4 bytes at 0x56fa0 (hud_click_hand fills, inventory_draw_open_container / inventory_draw_paper_doll / inventory_click_container read) */
struct OPENC { signed char kind, type, st, item; };

/* monster / entity: B00075618_b1.nent records of 0x16 bytes at 0x64d80 (position 16.16, cell, type, timer, hit points) */
struct MONR {
    int a, b;                           /* +0x00 x, +0x04 y */
    unsigned char f8, f9, fa;           /* +0x08 */
    unsigned char fb0 : 1, dead : 1, fb2 : 6;   /* +0x0b */
    unsigned short s, type;             /* +0x0c cell, +0x0e type (index of struct MTYPE) */
    short timer, hp;                    /* +0x10, +0x12 */
    unsigned short w14;                 /* +0x14 */
};

/* screen column: 256 records of 7 ints (28 bytes) at 0x65a18, filled by the renderer (a42620.asm) per screen column:
   interact_wall_hit_far reads h (+8), d (+0x10) and the map cell (+0x14), view_add_light_source cell and val (+0x18) for i < 0x100 */
struct COL { int a, w, h, c, d, cell, val; };

/* placed object: 0x16 bytes, the record of the three tables that share the monster record's frame - 300 objects on the
   floor / in flight at 0x67618, 450 doors and fixtures at 0x72238 (B00075618_b1.ndoor of them go to the level file as
   n * 0x16 bytes), 150 at 0x748ec.  Position 16.16, cell, type, timer, a count and a state word of bit-fields; the files
   that need other field cuts of the state word keep their own view of the record (docs/TYPES.md). */
struct OBJR {
    int a, b;                           /* +0x00 x, +0x04 y */
    unsigned char f8, f9, fa, fb;       /* +0x08 */
    unsigned short cell, type;          /* +0x0c, +0x0e */
    short timer, w12;                   /* +0x10, +0x12 */
    unsigned short b0 : 1, st : 2, face : 3, frame : 3, b9 : 1, b10 : 1, own : 3, top : 2;   /* +0x14 */
};

/* sorted draw list: 2 lists (one per page) of 400 entries of 0x16 bytes at 0x77148 (0x2260 per list) */
struct DRAWE { unsigned short id; char p2[4]; unsigned short mon; short f8; unsigned short ord; char pc[10]; };

/* cursor record at 0x585fc: cursor enabled, sprite shown, held item and its identified flag (the image buffer at 0x58603
   follows and stays its own array symbol). Round 47: with on / spr / id / f as members of ONE symbol gfx_page_show_with_item and
   gfx_page_copy_region_with_item match (as scalars they are four -oa memory nodes that order the allocator's ties); dialogue_speak_answer needs at
   least id + f in it. */
struct CURSOR { short on, spr, id; unsigned char f; };

/* mouse record at 0x59e31: position, buttons, pointer shown, the page it is drawn on (the saved background at 0x59e3a
   stays its own array symbol). Round 47: dialogue_choose_member_to_drop (x, y, b), gfx_page_show_with_item / gfx_page_copy_region_with_item (x, y, on, pg).
   struct MS in f1a254 / f195c0 is the first three members. */
struct MOUSE { short x, y, b, on; unsigned char pg; };

/* last clipped draw rectangle at 0x5ef69 (gfx_draw_image_clip writes x, y and the clipped width / height; the mouse callback
   mouse_event_callback saves and restores it around the cursor redraw). Round 49: as one symbol the module 0x29c80 object
   reproduces the original's record cuts (as four scalars their 14-byte import entries fill the import buffer at 0x29fcd,
   where the original has no cut); code-neutral there and in m390d0 (which keeps the scalars). */
struct CLIPR { short x, y, w, h; };

/* The drivers of tests/unit still use the earlier tags and member names; they get the new ones when the test runner
   translates tests/ through the symbol database.  Only the test drivers see these (-dTEST_CODE1 / -dTEST_CODE2). */
#if defined(TEST_CODE1) || defined(TEST_CODE2)
#define PC party_member
#define lvl level
#define maxhp hp_max
#define f18 age
#endif

#endif
