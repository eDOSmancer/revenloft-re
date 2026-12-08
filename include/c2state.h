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
#include "p32.h"
#include "records.h"
#include "world.h"     /* struct level_header (struct world_data) */

/* The original's module m2c0c0 (0x64580 - 0x72220, docs/BSS.md) is three state objects that follow each other in the
   original order, each defined in a file of its own and linked one directly behind the other
   (link/modular/CODE2/order.txt): g_head (game: the message text and the monsters), g_view (engine: the ray caster's
   tables) and g_game (game: the floor items, the SINTAB tables, the map, the party, the quest flags).  The order is
   kept whole because the original reads across these tables at run time: what lies next to a table stays there - the
   comments at the members name the defects (docs/refactor/original-bugs.md) and the pairs of
   link/modular/adjacent.txt (lane 4.A1c; the split is that of "Status: 4.X4", docs/REFACTOR.md 6.5). */
/* the message line's text and the monsters of the level (game).  Defined in src/game/ghead.c. */
struct game_head {
    char msg_text[2048];                /* g_msg_text: the text of the message line (view / HUD) */
    /* B201: spell_ray_fan reads the monster record behind the last one - with 100 monsters the first 22 bytes of
     * g_view.scale_table: g_view lies directly behind this object (adjacent.txt g_monsters / g_view_scale_table) */
    struct monster monsters[100];       /* g_monsters: the monsters of the level (level file) */
};
extern struct game_head g_head;
#define gh (&g_head)

/* the view state (docs/REFACTOR.md 4.5; lanes 4.G2, 4.A1c): the tables of the first-person view - the engine's object
   g_view (src/engine/view/viewst.c) and the SINTAB tables, a struct inside the game state (struct view_tiles: B204
   keeps them ahead of the map). */
struct view_state {                     /* the ray caster's output and the projection (engine view) */
    /* B201: g_head.monsters ends directly ahead of scale_table (above).  B203: the sprite drawer reads the columns
     * 256..299 of the 300-column view from the 1232 bytes behind columns: g_game, whose first member is floor_items,
     * lies directly behind this object (adjacent.txt g_view_columns / g_floor_items) */
    int scale_table[256];               /* g_view_scale_table: the projection scale per distance / tile (SINTAB loader) */
    struct view_column columns[256];    /* g_view_columns: one record per screen column, written by the ray caster */
};
extern struct view_state g_view;
#define gv (&g_view)
struct view_tiles {                     /* the view's tables of the SINTAB file (res/sintab.c fills them) */
    P32T(char) tile_data[256];           /* g_tile_data_ptr: the wall tiles (the column scaler code of each), 0 repeats 1 */
    short floor_hm[320];                /* g_sintab_table_hm: floor / ceiling plane factors, 128 read from SINTAB */
    short floor_dl[320];                /* g_sintab_table_dl: floor / ceiling plane factors, 128 read from SINTAB */
};

/* the game state: the tables of the level and the party (the tail of the original's module m2c0c0, behind g_view).
   The order of the members is the original's (B203, B204 below).  The tables of m307e8 (fixtures, missiles, level
   header) are the objects g_world / g_world_data below. */
struct game_state {
    /* B203: the columns 256..299 that the sprite drawer reads behind g_view.columns are the first 1232 bytes of
     * floor_items: floor_items is the first member, and g_view lies directly ahead of this object (adjacent.txt) */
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

/* The objects of the original's module m307e8 (0x72220 - 0x75900, docs/BSS.md; lane 4.G3): three state objects that
   follow each other in the original order - the world tables (game: g_world, src/game/world/wstate.c), the ray caster's
   camera (engine: g_camera, src/engine/view/camera.c) and the level header with the resource bases (game: g_world_data,
   src/game/world/world_data.c).  Not members of g_game: with it they are more than 64 KB (a unit test's state segment),
   the camera is engine state, and the original reads across the block, so its order is kept whole: what lies next to
   a table stays there (the comments at the members name the defects and the pairs of link/modular/adjacent.txt).  Each
   object is defined in a file of its own (WCC386 orders a file's BSS itself), linked one directly behind the other
   (link/modular/CODE2/order.txt). */
/* the world tables of the level: doors and fixtures, missiles, the party position and the type tables (game) */
struct world_state {
    int ray_max_depth;                  /* g_ray_max_depth: the largest wall depth the ray caster found in the last frame (view; see below) */
    int text_fd;                        /* g_text_fd: handle of the string file "t" of the message texts */
    int unused_72228;                   /* g_unused_72228: no code names it (the original's bytes between the two) */
    P32T(void) msgline_saved_rect;       /* g_msgline_saved_rect: the screen block under the message line (HUD) */
    P32S(monster_type) monster_types;   /* g_monster_types: the monster type records of NPCS.DAT */
    P32T(uchar) missile_types;           /* g_missile_types: the 7-byte missile type records of INIT */
    /* fixtures[-1] (automap_draw_cell_objects called with start index -1, outside the callers' domain; test amap1,
     * manifest span=) is the 22 bytes from text_fd on: ray_max_depth .. missile_types stay directly ahead of fixtures,
     * in this order - also why the view's ray_max_depth is a member here and not of struct view_camera */
    struct placed_object fixtures[450]; /* g_fixtures: the doors and fixtures of the level (level file) */
    int ray_aux_x;                      /* g_ray_aux_x: ray caster scratch (16.16; view, kept between the two tables) */
    int ray_aux_y;                      /* g_ray_aux_y: ray caster scratch (view, the same) */
    /* B200: spell_ray_fan appends effect records past the 150 records, over party_x, party_y, item_types,
     * fixture_types and the camera behind them: these stay directly behind missiles, and g_camera directly behind
     * this object (adjacent.txt: g_missiles / g_party_x, g_fixture_types / g_view_param_a) */
    struct placed_object missiles[150]; /* g_missiles: the missiles in flight (save file) */
    int party_x;                        /* g_party_x: the party position, x (16.16; the high word is the map column), saved */
    int party_y;                        /* g_party_y: the party position, y (16.16; the high word is the map row), saved */
    P32S(item_type) item_types;         /* g_item_types: the item type records of OBJECTS.DAT */
    P32T(uchar) fixture_types;           /* g_fixture_types: the 7-byte fixture / door type records of INIT */
};
extern struct world_state g_world;
#define gw (&g_world)

/* The engine's state (lane 4.G3): engine-owned objects are state objects of their own, not members of g_game, each
   defined in a file of the engine and linked where the original's neighbours require it.  The camera of the view lies
   in the middle of the original module m307e8 (0x755e0 - 0x75614), between the world tables ahead of it (g_missiles,
   the party position, the type tables: g_world, src/game/world/wstate.c) and the level header with the
   resource bases behind it (src/game/world/world_data.c), so camera.c is linked between those two definitions files. */
/* the camera of the first-person view: the facing's sine and cosine, the projection and the ray caster's per-column
   values (engine view state, written by view_set_camera / the ray caster, read by the assembler of raycast.asm) */
struct view_camera {
    /* B200: spell_ray_fan's effect records past g_missiles run over the party position, the type tables, these 52 bytes
     * and on into g_snd_base_dialogue and the level header (spl2: four records past the table): g_camera stays directly
     * behind g_fixture_types and ahead of g_snd_base_dialogue (adjacent.txt; link/modular/CODE2/order.txt) */
    int view_param_a;                   /* g_view_param_a: a view metric read from SINTAB */
    int ray_column_base;                /* g_ray_column_base: the screen column base of the column loop */
    int ray_x;                          /* g_ray_x: the ray's sample position x (16.16) */
    int ray_origin_y;                   /* g_ray_origin_y: the ray origin's y offset (16.16) */
    int ray_y;                          /* g_ray_y: the ray's sample position y (16.16) */
    int ray_origin_x;                   /* g_ray_origin_x: the ray origin's x offset (16.16) */
    int view_cos;                       /* g_view_cos: the cosine of the facing (16.16) */
    int view_sin;                       /* g_view_sin: the sine of the facing (16.16) */
    int ray_step_a;                     /* g_ray_step_a: the per-column ray direction from the sine table */
    int ray_step_b;                     /* g_ray_step_b: zeroed at start, no C user */
    int ray_step_c;                     /* g_ray_step_c: the per-column ray direction scaled by view_scale */
    int view_scale;                     /* g_view_scale: the projection factor read from SINTAB */
    int ray_aux_offset;                 /* g_ray_aux_offset: the offset added to the scaled coordinate */
};
extern struct view_camera g_camera;
#define cam (&g_camera)

/* the level header and the resource bases of INIT (game): the header of the level file, the first resource / sound id
   of each family, the type counts, and the movement intent of the input handlers */
struct world_data {
    /* B200: spell_ray_fan's effect records past g_missiles reach snd_base_dialogue and the first bytes of level_header
     * (struct view_camera above); the party position views of the level header (PARTY_X / PARTY_Y: &level_header - 0x48)
     * reach g_party_x across g_camera: this object stays directly behind g_camera (adjacent.txt g_ray_aux_offset /
     * g_snd_base_dialogue; link/modular/CODE2/order.txt), the members in the original order */
    int snd_base_dialogue;              /* g_snd_base_dialogue: INIT 16, the first sound of the dialogue group */
    struct level_header level_header;   /* g_level_header: the level header (level file, 0x2a4 bytes) */
    int snd_base_world;                 /* g_snd_base_world: INIT 11, the first sound of the world effects */
    int snd_base_monster;               /* g_snd_base_monster: INIT 10, the first monster sound */
    P32T(ushort) shade_table;            /* g_shade_table: the shade table of SINTAB (view; kept at its original place) */
    int snd_base_script;                /* g_snd_base_script: INIT 13, the first sound of the dialogue script */
    int res_base_dialogue;              /* g_res_base_dialogue: INIT 15, the first dialogue picture */
    int snd_base_ui;                    /* g_snd_base_ui: INIT 9, the first interface sound */
    int snd_base_combat;                /* g_snd_base_combat: INIT 12, the first combat and spell sound */
    int res_base_item_icons;            /* g_res_base_item_icons: INIT 1, the first item icon */
    int res_base_hud;                   /* g_res_base_hud: INIT 0, the first interface sprite */
    int fixture_type_count;             /* g_fixture_type_count: the number of fixture type records */
    int res_base_portraits;             /* g_res_base_portraits: INIT 2, the first portrait */
    int item_type_count;                /* g_item_type_count: the number of item types (OBJECTS.DAT) */
    int res_base_view_pics;             /* g_res_base_view_pics: INIT 14, the first full-view picture */
    int missile_type_count;             /* g_missile_type_count: the number of missile type records */
    int monster_type_count;             /* g_monster_type_count: the number of monster types (NPCS.DAT) */
    int res_base_textures;              /* g_res_base_textures: INIT 7, the first wall / floor texture */
    short move_intent_a;                /* g_move_intent_a: the movement intent of the input handlers, first word */
    short move_intent_b;                /* g_move_intent_b: the same, second word */
};
extern struct world_data g_world_data;
#define gd (&g_world_data)

/* the video state (engine; lane 4.A1): the record of the graphics front end (src/engine/gfx/draw.c) that
   pf_video_set_mode fills from its first byte on - the mode, the screen's extent, the draw and show page, the clip
   window and the last clipped rectangle.  CODE.1 has the same record as struct video_mode g_vmode (include/vmode.h);
   the original image of CODE.2 names its fields one by one, and the pieces nothing names are members too.  Defined in
   src/engine/gfx/vstate.c.  B400: the mouse callback saves and restores last_clip as one record. */
#pragma pack(1)
struct video_state {
    unsigned char mode;                 /* g_gfx_mode: the video mode (0xff: text) */
    unsigned char unk_5;                /* g_gfx_page_count: written by pf_video_set_mode only */
    unsigned char msgbox_rows;          /* g_gfx_msgbox_rows: the height of the message box strip (12, sys_init) */
    short rows;                         /* g_gfx_rows: the extent of the first coordinate (200 / 400 lines) */
    short cols;                         /* g_gfx_cols: the extent of the second coordinate (320) */
    short colours;                      /* g_gfx_colours: 256 */
    short planar;                       /* g_gfx_planar: 1 = unchained */
    short split_row;                    /* g_gfx_split_row: the line compare row (0xff: none) */
    unsigned char unk_e1[4];            /* g_pad_5ef49: no user */
    unsigned char draw_page;            /* g_gfx_draw_page: the page drawn to */
    unsigned char show_page;            /* g_gfx_show_page: the page shown */
    unsigned char unk_e7[4];            /* g_pad_5ef4f: no user */
    short unk_eb;                       /* g_gfx_unknown_182: set to 0x182 by sys_init */
    int clip_row0;                      /* g_clip_row0: the clip window, first row (gfx_set_clip) */
    int clip_row1;                      /* g_clip_row1: last row */
    int clip_col0;                      /* g_clip_col0: first column */
    int clip_col1;                      /* g_clip_col1: last column */
    unsigned char unk_fd[3];            /* g_pad_5ef65: no user */
    unsigned char unk_400;              /* g_gfx_flag68: set to 1 by sys_init */
    struct clip_rect last_clip;         /* g_last_clip_row, g_last_clip_col, g_last_clip_rows, g_last_clip_cols: the last clipped rectangle (gfx_draw_image_clip) */
};
#pragma pack()
extern struct video_state g_vmode;
#define vid (&g_vmode)

/* Tables that the original image names piece by piece (lane 4.A1c): each is one object here, with its real parts as
   members; a member line names every original piece it stands for (tools/refactor/statemap.py; a `+:` line continues
   the member ahead of it where the original's labels cut the parts otherwise).  Each object is defined in a file of its
   own.  The record types are in records.h. */
/* the environment of each level (game: level): the palette set, the ambient shade and the shade boost, three bytes
   per level number, read by level_enter.  Defined in src/game/level/levelenv.c. */
struct level_env_table {
    struct level_env level[33];         /* g_level_env_table, g_level_env_light, g_level_env_param3: one record per level (the original names the first record's first two bytes and the rest) */
    unsigned char unused_end;           /* +: the byte behind the last record in the original image (0), no user */
};
extern struct level_env_table g_level_env;
#define lenv (&g_level_env)

/* the automap's tables (game: ui): the click rectangles of the map screen, the wall tile per neighbour mask and the
   printer's characters.  Defined in src/game/ui/amtables.c.  The printer characters are indexed by the tile, 0x20 and
   up: the compiler computes that table's address 0x20 bytes ahead of it, inside wall_tiles (the original's label
   g_automap_print_glyphs_low) - wall_tiles, print_glyph_solid and print_glyphs stay in this order (gates b / b4 compare
   that address by the original name it falls into; nothing is read there). */
struct automap_tables {
    struct automap_button buttons[13];  /* g_automap_buttons, g_automap_note_btn_x0, g_automap_note_btn_y0, g_automap_note_btn_x1, g_automap_note_btn_y1, g_automap_del_btn_x0, g_automap_del_btn_y0, g_automap_del_btn_x1, g_automap_del_btn_y1, g_automap_buttons_rest: the click rectangles, ended by x0 = -1 (AUTOMAP_BTN_*: 4 the note field, 5 the delete button) */
    unsigned wall_tiles[16];            /* g_automap_wall_tiles, g_automap_pad_0d, g_automap_print_glyphs_low: the wall tile of a cell by the mask of its walled neighbours (automap_pick_wall_tile; the original names the first eight) */
    unsigned char print_glyph_solid;    /* g_automap_print_glyph_solid: the printer's character of a wall cell without a tile of its own */
    unsigned char print_glyphs[23];     /* g_automap_print_glyphs: the printer's character of the tiles 0x20 .. 0x33 */
};
extern struct automap_tables g_automap_tables;
#define amt (&g_automap_tables)

/* the tables of the combat rules (game: combat): the charges of the charged items, the hit point, hit die and THAC0
   tables of the advancement rules, the strength adjustments - the data of the original's module m1c704 from
   g_item_charges to the end of g_str_dmg_adj, in its order - and the saving throws.  Defined in
   src/game/combat/cmbtable.c.  The tables of a score (constitution, strength) are indexed from 1: the original's
   labels g_con_hp_bonus, g_str_hit_adj and g_str_dmg_adj lie one byte ahead of each table (the address the compiler
   computes), so the original image cuts its pieces one byte early throughout - its 14-byte g_item_charges are the
   first 14 of the 15 charges, the THAC0 table's last byte is g_str_hit_adj's first.  The members are the real tables;
   the `+:` members share the originals of the member ahead (tools/refactor/statemap.py). */
#pragma pack(1)
struct combat_tables {
    unsigned char item_charges[15];     /* g_item_charges, g_con_hp_bonus: the charges left per kind of charged item (the item type's `sub`), 12 each at the start; saved - the save file holds the 15 */
    /* B1062: advance_gain_level_hp is called for an empty class slot (class code -1) when a member with class slot 1
     * empty and slot 2 used gains a level (comb2's seeded members): the hit die is then class_hit_die[-1], the last
     * byte of con_hp_bonus (2), and the bonus that of row 0.  con_hp_bonus stays directly ahead of class_hit_die. */
    signed char con_hp_bonus[2][19];    /* +: the hit point bonus per level of a constitution score 1 .. 19, [score - 1]; row 0 the warriors (fighter, paladin, ranger: class code / 3 == 0), row 1 the others */
    /* B1061: advance_thac0 counts a member with class slot 1 empty and slot 2 used as two classes and may take the
     * empty slot's class code -1: thac0[-1], the last two bytes of class_hit_die (4 points every 6 levels; comb2's
     * seeded members).  class_hit_die stays directly ahead of thac0. */
    signed char class_hit_die[6];       /* g_class_hit_die: the hit die per class code (fighter, paladin, ranger: d10; cleric: d8; mage: d4; thief: d6) */
    struct thac0_step thac0[6];         /* g_thac0_table, g_thac0_table_div0, g_thac0_table_rest, g_str_hit_adj, g_str_dmg_adj: per class code the THAC0 points gained per step and the levels per step (advance_thac0) */
    signed char str_hit_adj[25];        /* +: the to-hit adjustment of a strength score 1 .. 25 (AD&D 2e table 1), [score - 1] */
    signed char str_dmg_adj[25];        /* +: the damage adjustment of a strength score 1 .. 25, [score - 1] */
    signed char con_hp_adj_25[25];      /* +: the hit point adjustment of a constitution score 1 .. 25 (warriors); no code refers to it */
    /* B1104 (lane 5.L): a strength drained below 0 is 255, and party_attack reads str_dmg_adj[254] - 10 bytes behind
     * this table, in save_death, as in the original: the table stays here, between the strength and the saving throw
     * tables (test oob2) */
    unsigned char monster_target_by_dir[10];    /* g_monster_target_by_dir: which member a monster attacks by its facing relative to the party's (0 left front, 1 right front, 4..7: random choices, 5 = front pair; combat_monster_strike) */
    int save_death[6][23];              /* g_save_death_table, g_save_death_table_rest: the saving throw against death, paralysis and poison by class code and level index (combat_saving_throw; the original names the first entry and the rest) */
    int save_spell[6][23];              /* g_save_spell_table, g_save_spell_table_rest: the saving throw against spells, the same layout (combat_saving_throw_spell) */
};
#pragma pack()
extern struct combat_tables g_combat_tables;
#define cmbt (&g_combat_tables)

/* the tables of the wall switches, doors and locks (game: world; interact_click_switch, door_play_sound,
   interact_click_lock): the hit rectangle of each switch texture, the sounds of doors and switches by wall type and the
   wall types that carry a lock.  Defined in src/game/world/swtables.c. */
struct switch_tables {
    /* B139: the scan of the hit table does not end at its terminator; a texture that is no switch is looked up in what
     * lies behind the table - door_sound, then lock_wall_types and sound (inter2 sw.overrun: texture 0x195 is found in
     * door_sound[0]): the four tables stay in the original order, directly behind each other */
    struct switch_hit hit[18];          /* g_switch_hit_table, g_switch_hit_u0, g_switch_hit_v0, g_switch_hit_u1, g_switch_hit_v1, g_switch_hit_table_rest: per switch texture the rectangle a click must hit, ended by the texture 0xffff (the original names the first record's fields and the rest) */
    struct wall_sound door_sound[34];   /* g_door_sound_table: the sound of a door by the wall type of its cell, DOOR_SOUND_ENTRIES pairs */
    short lock_wall_types[24];          /* g_lock_wall_types: the wall types that carry a lock, ended by -1 */
    struct wall_sound sound[17];        /* g_switch_sound_table, g_switch_sound_table_e0, g_switch_sound_table_rest: the sound of a switch by the wall type of its cell, SWITCH_SOUND_ENTRIES pairs */
};
extern struct switch_tables g_switch_tables;
#define swt (&g_switch_tables)

/* the dialogue's text colour map (game: script): the identity but for the highlight colour, built by
   dialogue_start_encounter and handed to the text output for the selected answer.  Defined in
   src/game/script/dlgstate.c. */
struct dialogue_state {
    unsigned char text_remap[256];      /* g_dialogue_text_remap, g_dialogue_text_remap_hi, g_dialogue_text_remap_tail: the colour map of the selected answer (the original names entry 0x1b, the highlight colour, and what lies ahead of and behind it) */
};
extern struct dialogue_state g_dialogue;
#define dlgs (&g_dialogue)

/* the spell lists of the two spell panels (game: ui; spellpanel_build_list fills them, spellpanel_draw and
   spellpanel_click read them).  Defined in src/game/ui/splists.c, uninitialised.  A click above the first line of a
   panel reads the line ahead of its list (B500, pinned: for panel 0 what lies ahead of this object). */
struct spell_lists {
    struct spellpanel_line line[2][90]; /* g_spell_list, g_spell_list_tail: per panel the lines of the member's spell level (SPELLPANEL_LINES each) */
    unsigned char unused_end[8];        /* +: the 8 bytes behind the lists in the original image, no user */
};
extern struct spell_lists g_spell_lists;
#define spls (&g_spell_lists)

/* the scalars of the game state (game; lanes 4.A1c, 4.A1d): what the save file holds besides the tables, as members of
   one initialised object.  Defined in src/game/gvars.c.  The level number g_level is not among them: it lies directly
   behind the plane mask tables g_sintab_block_a_part, and the wall drawing reads past those tables into it and the
   SINTAB parameters behind it (B161, link/modular/adjacent.txt) - it stays where it is, in src/app/code2/main_data.c. */
struct game_vars {
    unsigned time_of_day;               /* g_time_of_day: the time of day, the hour in the high word (0 .. 23), the fraction of the hour below; saved */
    int party_facing;                   /* g_party_facing: the direction the party faces, in degrees, 0 .. 359; saved */
    int missile_count;                  /* g_missile_count: the number of missiles in flight, the used records of gw->missiles; saved */
};
extern struct game_vars g_vars;
#define gvr (&g_vars)

/* the mouse pointer (engine; lane 4.A1): the cursor record, the cursor's pictures, the rectangles saved for the two
   pages and the mouse record - the initialised data of the original's module m29c80 from 0x585fc to 0x59e3a, in its
   order.  The original image names the records field by field (g_held_item, g_mouse_col, ...: the names the game's
   files used) while the engine's code reads and writes them as records (B400, docs/refactor/original-bugs.md); here
   each record is one member, read by everyone through its members.  Defined in src/engine/input/pstate.c.  The mouse
   callback (mouse_on_event) reads and writes `mouse` at interrupt level: docs/refactor/isr_shared.csv. */
#pragma pack(1)
struct pointer_state {
    struct cursor_state cursor;         /* g_cursor, g_held_item, g_held_item_flag: mouse present, the sprite shown, the item carried on the cursor (saved) and whether its magic is known */
    unsigned char item_image[522];      /* g_cursor_item_image: the icon of the carried item (cursor_set_held_item) */
    unsigned char shapes[5652];         /* g_cursor_shapes: the cursor shapes (resource RES_CURSOR_SHAPES; recoloured by the title screen and the spell book) */
    struct clip_rect save_rects[2];     /* g_cursor_save_rects, g_cursor_save_rects_1, g_cursor_save_rects_2, g_cursor_save_rects_3, g_cursor_save_rects_4: one rectangle per page, set to -1 by mouse_init_cursor (the first also by ui_click_dispatch); nothing reads them */
    struct mouse_state mouse;           /* g_mouse, g_mouse_col, g_mouse_buttons, g_cursor_shown_count, g_cursor_page: the pointer position (x the row, y the column), the buttons, the show count and the page the cursor is drawn on */
};
#pragma pack()
extern struct pointer_state g_pointer;
#define pnt (&g_pointer)

/* the panels of the game screen (game UI; lane 4.A1): the redraw flags of the four portraits and the two spell panels
   (the left one for members 0 and 1, the right one for members 2 and 3).  The original image has one object per
   element (g_portrait_dirty, _1, _2, _3; g_spellpanel_member, _1 ...), in three modules; the code indexes them as
   arrays, which they are here.  Defined in src/game/ui/panstate.c.
   Lane 5.L: the portrait flags are indexed outside 0..3 (B1102, B1103): the bytes ahead of and behind them are the
   original's - msg_pending directly ahead, the two spill bytes and hand_glyph_mask directly behind (packed: the mask
   lies at an odd offset, as the original's flags did not). */
#pragma pack(1)
struct panel_state {
    int spellpanel_member[2];           /* g_spellpanel_member, g_spellpanel_member_1: the member whose spells the panel lists (saved) */
    unsigned spellpanel_busy_until[2];  /* g_spellpanel_busy_until, g_spellpanel_busy_until_1: the game clock tick until which the panel is busy after a cast, 0: not busy */
    int member_sheet_mode[4];           /* g_member_sheet_mode, g_member_sheet_mode_1, g_member_sheet_mode_2, g_member_sheet_mode_3: member k's panel shows the character sheet (1) or the pack grid (0) */
    unsigned char spellpanel_open[2];   /* g_spellpanel_open, g_spellpanel_open_1: 0 closed, 1 open and drawn, 2 open and to be redrawn */
    /* B1103 (lane 5.L): party_break_invisibility(-1) of a monster missile sets portrait_dirty[-1] - this byte, directly
     * ahead of the flags as in the original */
    unsigned char msg_pending;          /* g_msg_pending: a message is waiting to be drawn on the message line (hud_msg_post, hud_msg_draw) */
    unsigned char portrait_dirty[4];    /* g_portrait_dirty, g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3: portrait k has to be redrawn (hud_draw_party_panels) */
    /* B202 (docs/refactor/original-bugs.md): story_possess_member sets flag 4 when no member qualifies - the first of
     * these two bytes, which lay behind the four flags in the original and which nothing reads; they stay directly
     * behind portrait_dirty (link/modular/adjacent.txt) */
    unsigned char portrait_dirty_spill[2];  /* g_pad_0005cf5e: the bytes behind the four flags (B202) */
    /* B1102 (lane 5.L): a returning weapon thrown from the cursor (owner 7) sets portrait_dirty[7] - byte 1 of
     * hand_glyph_mask[0], directly behind the spill bytes as in the original */
    int hand_glyph_mask[2];             /* g_hand_glyph_mask: per sex, the portrait faces (bit per face) drawn with the other hand glyph (hud_draw_party_panels) */
};
#pragma pack()
extern struct panel_state g_panels;
#define pnl (&g_panels)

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
    short unused;                       /* g_mouse_unused: a word nothing writes (the status record's second word) */
    short col;                          /* g_mouse_status_col: the pointer column, the driver's x / 2 */
    short row;                          /* g_mouse_status_row: the pointer row, the driver's y */
};
extern struct mouse_record g_mouse_driver;

#endif
