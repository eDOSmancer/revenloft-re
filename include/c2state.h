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

/* The engine's state (lane 4.G3): engine-owned objects are state objects of their own, not members of g_game, each
   defined in a file of the engine and linked where the original's neighbours require it.  The camera of the view lies
   in the middle of the original module m307e8 (0x755e0 - 0x75614), between the world tables ahead of it (g_missiles,
   the party position, the type tables: game globals of src/game/world/interact_data.c) and the level header with the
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

#endif
