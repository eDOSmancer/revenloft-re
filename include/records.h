/* Record layouts of the game tables (round 46, docs/MODULES.md "Shared declarations" / record inventory).  One struct per
   record family, so that every field of a record is a member of ONE symbol (recipe 150: under -or the scheduler orders
   accesses through different symbols independently, under -oa they do not alias).  Field names are neutral (f_xx by
   offset) where the meaning is not known; the evidence per field is in the inventory table of MODULES.md.
   The structures are packed (ints at odd offsets: 0x10b, 0x113, ...). */
/* The tags (PC, SPM, SPL, ITEM, CONT, ...) are not used by any file's own structures: tools/mergemod.py renames a tag
   that two PARTS define differently but cannot do that for a header's. */
#ifndef _RECORDS_H
#define _RECORDS_H
#include "p32.h"
/* byte packing (lane 4.T0): the layout the original compilers give by default (-zp1), explicit for every compiler;
   the #pragma pack(1) / pack() form, which Watcom 9.5b and 10.0a accept (not push / pop), and no #include inside */
#pragma pack(1)

/* one spell cell of a member's spell book (struct party_member mage_spell / priest_spell): the number of times the spell
   is memorised and the number of casts left until the next rest; memorised == 0xf marks a spell the member does not know */
struct spell_cell { unsigned char memorised : 4, left : 4; };

/* party member: 4 records of 0x248 bytes at g_party (file CHARS, 0x920 bytes), NPC templates of the same layout at
   g_npc_member_templates; CODE.1 builds the same record in g_chargen_party.  Codes: chars.h. */
struct party_member {
    char name[0x10];                    /* +0x00 */
    unsigned short status;              /* +0x10 MEMBER_* state bits (chars.h): 0x8000 slot empty, 0x4000 dead, ... */
    signed char face; unsigned char sex, race;   /* +0x12 portrait index (read signed), +0x13 SEX_*, +0x14 RACE_* */
    signed char cls[3];                 /* +0x15 CLASS_* per class slot, -1 none */
    unsigned short age;                 /* +0x18 age in years (CODE.1 rolls it) */
    unsigned char alignment;            /* +0x1a ALIGN_* */
    signed char ac_base;                /* +0x1b base armour class (10 at creation) */
    short hp, hp_max;                   /* +0x1c +0x1e */
    short level[3];                     /* +0x20 per class slot */
    int xp[3];                          /* +0x26 per class slot */
    unsigned char ability[7][2];        /* +0x32 [ABIL_*][0] rolled score, [ABIL_*][1] current score (what the rules read);
                                           [ABIL_STR_PCT] exceptional strength percentile */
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

/* spell panel line: 2 panels of 90 lines of 0x22 bytes (spls->line, include/c2state.h; 0xbf4 per panel); spellpanel_build_list fills,
   spellpanel_click reads */
struct spellpanel_line { char name[0x1e]; signed char level, slot, member, kind; };   /* level - 1, index in the level, member, 0 mage / 1 priest */

/* item type: 0x41 bytes each in the block g_item_types points to (OBJECTS.DAT; the pointer itself is a scalar, world.h) */
struct item_type {
    char name[0x28];                    /* +0x00 */
    short sprite;                       /* +0x28 sprite base on the floor and in flight */
    unsigned char frames, light, unk_2c;    /* +0x2a +0x2b */
    short icon;                         /* +0x2d inventory icon */
    unsigned char cls, weight;          /* +0x2f ITEM_CLASS_* (chars.h), +0x30 weight in half pounds (also the throw range) */
    signed char sub;                    /* +0x31 container type (index of g_container_types) or charges */
    short magic;                        /* +0x32 non-zero for a magic item (with the enchantment: Detect Magic) */
    signed char ac_bonus;               /* +0x34 armour class bonus (shown negated) */
    unsigned short grip : 2, speed : 4, unk_35_6 : 10;  /* +0x35 grip 2 = two-handed; speed * 9 ticks between blows */
    unsigned char enchantment, dmg_dice, dmg_sides, dmg_add, dmg_large_dice, dmg_large_sides, dmg_large_add, unk_3e[3];   /* +0x3b..+0x3d: damage against large
                                           targets (dice, sides, add; perfile s3); +0x37 enchantment (added to the damage
                                           roll and shown when identified), damage dmg_dice d dmg_sides + dmg_add */
};
#ifdef TEST_CODE2   /* lane 4.G3: the original global for the test drivers (a state member in the game: include/c2state.h) */
#define ITEMS ((struct item_type *)P32_GET(g_item_types))    /* world.h leaves struct IT incomplete: unconverted files define their own */
#else
#define ITEMS (P32_GET(gw->item_types))    /* world.h leaves struct IT incomplete: unconverted files define their own */
#endif

/* monster type: 0x45 bytes each in the block g_monster_types points to (NPCS.DAT; the pointer is a scalar; files declare
   it char * / unsigned char * / void *) */
struct monster_type {
    char name[0x14];                    /* +0x00 */
    unsigned short image_base;          /* +0x14 first sprite image (4.S17: view_collect_monsters) */
    unsigned short radius;              /* +0x16 */
    char dir_frames;                    /* +0x18 images per direction */
    unsigned char frames;               /* +0x19 animation frames (4.S10) */
    unsigned char unk_1a;               /* +0x1a images of the attack states (view_collect_monsters) */
    unsigned char light;                /* +0x1b light it gives the view columns */
    unsigned char flee;                 /* +0x1c flee threshold (state 3); view_collect_monsters: images of state 3 */
    unsigned char hit_dice;             /* +0x1d (4.S3: turn undead; 4.S10: mon_cannot_see_party) */
    unsigned char attack_count, attack_sides, attack_add;   /* +0x1e..+0x20 attack dice: count d sides + add */
    signed char ac;                     /* +0x21 armour class */
    unsigned char to_hit;               /* +0x22 */
    unsigned short xp;                  /* +0x23 xp award */
    short wait;                         /* +0x25 ticks between actions (4.S10) */
    unsigned short lift;                /* +0x27 vertical offset of the sprite (the draw list entry's lift) */
    unsigned short step[4];             /* +0x29 step length per frame (mon_move); for a type with a frame table the
                                           bytes from +0x29 are its frame sequence instead (MTYPE_FRAME_SEQ) */
    unsigned char flags_31;             /* +0x31 bit 7: Death Spell cannot slay it (4.S3); MTYPE_WORD_31: the dword
                                           spell_ray_fan, spell_cast and spell_turn_undead read (overlaps immunity) */
    int immunity;                       /* +0x32 bits per attack kind */
    unsigned char unk_36[3];            /* +0x35..+0x38 (from +0x35: MTYPE_MONSTER_FLAGS, the flag word of a new monster) */
    unsigned char unk_39 : 6, opens_doors : 1, ghost : 1;   /* +0x39 (move.c); MTYPE_WORD_39: the dword
                                           combat_monster_attack tests (bit 0 poison, bit 5) */
    int flags;                          /* +0x3a MTYPE_UNDEAD 0x20 */
    unsigned char unk_3e;               /* +0x3e (with the top byte of flags: MTYPE_GROWL, the growl sound at +0x3d) */
    unsigned short snd_attack;          /* +0x3f sound of its attack (+ g_snd_base_monster) */
    unsigned short snd_hurt;            /* +0x41 sound when it is hurt (+ g_snd_base_monster) */
    unsigned short snd_death;           /* +0x43 sound of its death (+ g_snd_base_world; 0 none) */
};
/* 4.H: the fields of the monster type that overlap others (the code reads them so; one definition here, not per file) */
#define MTYPE_GROWL(t)          (*(unsigned short *)((char *)(t) + 0x3d))   /* +0x3d growl sound (monster.c) */
#define MTYPE_WORD_31(t)        (*(unsigned *)&(t)->flags_31)               /* the dword at +0x31 */
#define MTYPE_MONSTER_FLAGS(t)  (*(int *)((char *)(t) + 0x35))              /* the flag word +8 of a new struct monster */
#define MTYPE_WORD_39(t)        (*(int *)((char *)(t) + 0x39))              /* the dword at +0x39 */
#define MTYPE_FRAME_SEQ(t)      ((unsigned char *)(t)->step)                /* the frame sequence bytes at +0x29 */

/* container type: 10 bytes each at g_container_types */
struct container_type {
    unsigned char capacity, slots_per_col, max_weight, slot_y0, kind;   /* slots, slots per column (columns 0x22 apart), weight limit, y of the first slot in the panel, kind (CONTAINER_KIND_*) */
    P32T(short) slots;                   /* +5 the slot list */
    unsigned char id_mask;              /* +9 */
};

/* open container of a member: 4 records of 4 bytes at g_open_container (hud_click_hand fills, inventory_draw_open_container /
   inventory_draw_paper_doll / inventory_click_container read) */
struct open_container { signed char kind, type, state, item; };

/* monster: g_level_header.nent records of 0x16 bytes at g_monsters.  The 16.16 coordinates are row (+0) and column (+4):
   the code compares the high half at +2 with a row and the one at +6 with a column (lane notes c2a). */
struct monster {
    int row, col;                       /* +0x00 +0x04 16.16 */
    unsigned char flags, unk_9, unk_a;  /* +0x08 flags: MONSTER_GLOW 0x08, MONSTER_FLEES 0x10, MONSTER_SLOW 0x80 (codes.h); the
                                           int at +8 is the flag word (MONSTER_FLAG_WORD) */
    unsigned char unk_b0 : 1, absent : 1, ambient : 1, unk_b3 : 1, ai : 2, erratic : 1, unk_b7 : 1;  /* +0x0b; absent = MONSTER_ABSENT of the flag word +8 (ambient, erratic: MONSTER_AMBIENT, _ERRATIC, 4.S10); ai 1: aggressive
                                           (combat_damage_monster), bit 0: a target for the party (combat_find_target_on_side) */
    unsigned short cell, type;          /* +0x0c map cell, +0x0e type (index of struct monster_type) */
    short timer, hp;                    /* +0x10, +0x12 */
    unsigned short move_pending : 1, state : 2, face : 3, frame : 3, unk_bits9 : 5, top : 2;    /* +0x14 the cut of struct placed_object:
                                           state 3 flees (combat_damage_monster), face 0..7, top: type 8's mode (2 shoots) */
};
#define MONSTER_FLAG_WORD(m)    (*(int *)&(m)->flags)   /* 4.H: the flag word +8..+0xb (MONSTER_*; set from MTYPE_MONSTER_FLAGS) */

/* screen column: 256 records of 7 ints (28 bytes) at g_view_columns, filled by the ray caster (a42620.asm) per screen
   column: interact_wall_hit_far reads tex_wall, tex_col and the cell, view_add_light_source cell and shade */
struct view_column {
    int height;                         /* +0x00 projected wall height (0: no hit) */
    int tex_overlay;                    /* +0x04 texture of the second layer (level header wall_tex3 / wall_tex1) */
    int tex_wall;                       /* +0x08 texture of the wall (wall_tex2 / wall_tex0; 0x93 sky / nothing) */
    int see_through;                    /* +0x0c the cell's see-through bit */
    int tex_col;                        /* +0x10 texture column (0..63) * 64 */
    int cell;                           /* +0x14 map cell index */
    int shade;                          /* +0x18 shade class 0..3 of the cell */
};

/* placed object: 0x16 bytes, the record of the three tables that share the monster record's frame - 300 floor items
   (lying or thrown) at g_floor_items, 450 fixtures (doors and wall objects) at g_fixtures (g_level_header.ndoor of them
   go to the level file as n * 0x16 bytes), 150 missiles at g_missiles.  Position 16.16 (row, column as in struct monster),
   cell, type, timer, a count and a state word of bit-fields; the files that need other field cuts of the state word keep
   their own view of the record (docs/TYPES.md). */
struct placed_object {
    int row, col;                       /* +0x00 +0x04 16.16 */
    int dir;                            /* +0x08 direction of a missile / thrown item (degrees) */
    unsigned short cell, type;          /* +0x0c, +0x0e */
    short timer, count;                 /* +0x10, +0x12 */
    unsigned short unk_bit0 : 1, state : 2, face : 3, frame : 3, flying : 1, identified : 1, owner : 3, top : 2;   /* +0x14
                                           flying: a missile or thrown item in flight; identified: the item is; top: a
                                           returning weapon's return state */
};

/* sorted draw list: 2 lists (one per page) of 400 entries of 0x16 bytes at g_view_draw_list (0x2260 per list) */
struct draw_entry {
    unsigned short col;                 /* +0x00 screen column */
    unsigned short distance;            /* +0x02 distance (+0x7d00 once drawn) */
    unsigned short image;               /* +0x04 sprite image number */
    unsigned short index;               /* +0x06 index in the table of its kind */
    short kind;                         /* +0x08 0 monster, 1 fixture, 2 floor item, 3 missile */
    unsigned short order;               /* +0x0a draw order */
    unsigned short lift;                /* +0x0c vertical offset of the sprite (the type's lift; read unsigned) */
    unsigned short top, bottom, left, right;    /* +0x0e click box: rows top .. bottom - 1, columns left .. right - 1 */
};

/* cursor record (g_pointer.cursor, include/c2state.h; the original's g_cursor, g_held_item, g_held_item_flag): cursor
   enabled, sprite shown, held item and its identified flag. Round 47: with the four as members of ONE symbol gfx_page_show_with_item and
   gfx_page_copy_region_with_item match (as scalars they are four -oa memory nodes that order the allocator's ties);
   dialogue_speak_answer needs at least held_item + held_identified in it. */
struct cursor_state { short enabled, sprite, held_item; unsigned char held_identified; };

/* mouse record (g_pointer.mouse, include/c2state.h; the original's g_mouse, g_mouse_col, g_mouse_buttons,
   g_cursor_shown_count, g_cursor_page): position (x the row, y the column, as everywhere in the drawing code), buttons,
   pointer shown, the page it is drawn on (the saved background that follows it in the original is g_cursor_save_under). Round 47:
   dialogue_choose_member_to_drop (x, y, buttons), gfx_page_show_with_item / gfx_page_copy_region_with_item (x, y, on, page).
   struct MS in f1a254 / f195c0 is the first three members. */
struct mouse_state { short x, y, buttons, on; unsigned char page; };   /* x = row (0..399, the first screen coordinate), y = column (0..319) */

/* last clipped draw rectangle at g_last_clip_row (gfx_draw_image_clip writes x, y and the clipped width / height; the
   mouse callback pf_mouse_event_callback saves and restores it around the cursor redraw). Round 49: as one symbol the
   module 0x29c80 object reproduces the original's record cuts (as four scalars their 14-byte import entries fill the
   import buffer at 0x29fcd, where the original has no cut); code-neutral there and in m390d0 (which keeps the scalars). */
struct clip_rect { short x, y, w, h; };

/* 4.T3a: dialogue timer at g_dialogue_timers (5 of them, script op 15): script position (-1 unused), period and due
   tick in raw ticks */
struct dialogue_timer { int script, period, due; };

/* 4.T4: the configuration block at g_cfg (CONFIG_SIZE bytes, both programs: CODE.1 allocates it and passes its address
   to CODE.2 on the command line).  The first SOUND_CFG_SIZE (0x3b) bytes are the setup program's SOUND.CFG, read once
   (loaded); sys_init hands the ports and driver names to the sound drivers. */
struct game_config {
    short music_port[4];                /* +0x00 io address, irq, dma, drq of the music card (snd_music_init) */
    short device;                       /* +0x08 CONFIG_NO_DEVICE: no sound hardware */
    short sfx_port[4];                  /* +0x0a io address, irq, dma, drq of the digital card (snd_sfx_init) */
    short unk_12;                       /* +0x12 */
    short sfx_present;                  /* +0x14 non-zero: a digital driver is configured */
    char music_driver[0xe];             /* +0x16 file name of the music driver */
    char sfx_driver[0xe];               /* +0x24 file name of the digital driver */
    short mode;                         /* +0x32 music device kind (3: volume at 90%; 3 and 4: the alternative songs) */
    char unk_34[0x30];                  /* +0x34 (SOUND.CFG ends at +0x3b) */
    unsigned char loaded;               /* +0x64 SOUND.CFG has been read */
    unsigned char unk_65;
    unsigned char flag_66;              /* +0x66 set with loaded */
    char unk_67[5];
    unsigned char brightness;           /* +0x6c palette intensity (options screen; pal_apply_brightness) */
    char unk_6d[5];
    unsigned char intro_done;           /* +0x72 the front end's manual check / intro has run (CODE.2 then skips the disk check) */
    char unk_73[0x8d];
};

/* 4.T4: one projected cell corner of the decal pass (g_decal_near_corner / g_decal_far_corner, 32 each, CODE.2):
   screen row y and projected distance d (0: behind the viewer) */
struct decal_corner { short y; unsigned short d; };

/* 4.T4: the view's run masks at g_sintab_block_a_part (100 bytes, CODE.2): the pointer to the cosine table that
   sintab_load sets (a quarter turn into the SINTAB sine table g_sintab_block_a) and the VGA plane masks of a wall /
   sprite run by its first column & 3 and length (first, middle, last byte of the run; view_draw_walls, the scaler) */
struct sintab_masks {
    P32T(int) cos_table;                 /* +0x00 g_sintab_block_a + 0x168 (move_step_vector) */
    unsigned char run_mask_first[0x20]; /* +0x04 */
    unsigned char run_mask_mid[0x20];   /* +0x24 */
    unsigned char run_mask_last[0x20];  /* +0x44 */
};

/* 4.T4: resource files.  A resource of a RESn file starts with 5 bytes - magic RES_MAGIC, type RES_TYPE_* (rescodes.h)
   and the data length; res_read_entry reads them into a struct res_header and the data into a new buffer (data, 0 when
   empty), and res_load hands the header to the loader of the type (res_sprite_load, res_font_load, ...) */
struct res_header { unsigned short magic; unsigned char type; short len; P32T(char) data; };
/* the table entry of one resource of a group (RES_ENTRY_SIZE bytes): type (4 bits, 15 = not read yet), locked bit,
   state (0 not loaded, 1 loaded), use stamp (ticks / 32) and the object the type's loader made */
struct res_entry { unsigned short type : 4, locked : 1, unk_bits5 : 3, unk_byte1 : 8; unsigned char state; unsigned short last_used; P32T(void) data; };
/* one resource group, the file RESn (RES_GROUP_SIZE bytes; g_res_group_count of them at g_res_groups) */
struct res_group { int fh, loaded_count, count; P32S(res_entry) entries; };
/* the header of a sprite set in memory (res_sprite_load, SPRITE_SET_HEADER_SIZE bytes): sprite size, count, width,
   height / 8, flags (bit 7: a key colour byte precedes each sprite's pixels); count sprites of size bytes follow */
struct sprite_set { short size, count, width; unsigned char height_div8, flags; };

#pragma pack()
/* the record types of the tables of include/c2state.h (lane 4.A1c) */
struct level_env { unsigned char palette_set, ambient, boost; };   /* a level's palette set (0..4), ambient shade (0..10) and shade boost (0..8) */
struct automap_button { short x0, y0, x1, y1; };                   /* a click rectangle of the automap screen */
struct switch_hit { unsigned short tex; unsigned char u0, v0, u1, v1; };   /* a switch texture (tex and tex + 1: its two positions) and the rectangle a click must hit */
struct thac0_step { unsigned char points, levels; };               /* a class gains `points` of THAC0 every `levels` levels */
struct wall_sound { short wall_type, sound; };                     /* the sound of a door or a switch on a wall of this type */

#endif
