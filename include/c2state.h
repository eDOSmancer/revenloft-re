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
#include "world.h"     /* struct level_header (struct world_data) */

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
    void *msgline_saved_rect;           /* g_msgline_saved_rect: the screen block under the message line (HUD) */
    struct monster_type *monster_types; /* g_monster_types: the monster type records of NPCS.DAT */
    unsigned char *missile_types;       /* g_missile_types: the 7-byte missile type records of INIT */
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
    struct item_type *item_types;       /* g_item_types: the item type records of OBJECTS.DAT */
    unsigned char *fixture_types;       /* g_fixture_types: the 7-byte fixture / door type records of INIT */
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
    unsigned short *shade_table;        /* g_shade_table: the shade table of SINTAB (view; kept at its original place) */
    int snd_base_script;                /* g_snd_base_script: INIT 13, the first sound of the dialogue script */
    int res_base_dialogue;              /* g_res_base_dialogue: INIT 15, the first dialogue picture */
    int snd_base_ui;                    /* g_snd_base_ui: INIT 9, the first interface sound */
    int snd_base_combat;                /* g_snd_base_combat: INIT 12, the first combat and spell sound */
    int res_base_item_icons[1];         /* g_res_base_item_icons: INIT 1, the first item icon (one element, as the original) */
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
   arrays, which they are here.  Defined in src/game/ui/panstate.c. */
struct panel_state {
    int spellpanel_member[2];           /* g_spellpanel_member, g_spellpanel_member_1: the member whose spells the panel lists (saved) */
    unsigned spellpanel_busy_until[2];  /* g_spellpanel_busy_until, g_spellpanel_busy_until_1: the game clock tick until which the panel is busy after a cast, 0: not busy */
    unsigned char spellpanel_open[2];   /* g_spellpanel_open, g_spellpanel_open_1: 0 closed, 1 open and drawn, 2 open and to be redrawn */
    unsigned char portrait_dirty[4];    /* g_portrait_dirty, g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3: portrait k has to be redrawn (hud_draw_party_panels) */
    /* B202 (docs/refactor/original-bugs.md): story_possess_member sets flag 4 when no member qualifies - the first of
     * these two bytes, which lay behind the four flags in the original and which nothing reads; they stay directly
     * behind portrait_dirty (link/modular/adjacent.txt) */
    unsigned char portrait_dirty_spill[2];  /* g_pad_0005cf5e: the bytes behind the four flags (B202) */
};
extern struct panel_state g_panels;
#define pnl (&g_panels)

#endif
