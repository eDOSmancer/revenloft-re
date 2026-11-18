#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
#include "records.h"
short g_move_intent_b;
short g_move_intent_a;
int g_res_base_textures;
int g_monster_type_count;
int g_missile_type_count;
int g_res_base_view_pics;
int g_item_type_count;
int g_res_base_portraits;
int g_fixture_type_count;
char *g_res_base_hud;
int g_res_base_item_icons[1];
int g_snd_base_combat;
char *g_snd_base_ui;
int g_res_base_dialogue;
int g_snd_base_script;
char *g_shade_table;
int g_snd_base_monster;
int g_snd_base_world;
struct level_header B00075618_b1;
int g_snd_base_dialogue;
int g_ray_aux_offset;
int g_view_scale;
int g_ray_step_c;
int g_ray_step_b;
int g_ray_step_a;
int g_view_sin;
int g_view_cos;
int g_ray_origin_x;
int g_ray_y;
int g_ray_origin_y;
int g_ray_x;
int g_ray_column_base;
int g_view_param_a;
unsigned char *g_fixture_types;
struct IT *g_item_types;
unsigned char g_party_y[4];
unsigned char g_party_x[4];
struct placed_object g_missiles[150];
int g_ray_aux_y;
int g_ray_aux_x;
struct placed_object g_fixtures[450];   /* doors and fixtures; 0x7223a ... 0x7224c are members of record 0 (docs/TYPES.md) */
void *g_missile_types;
char *g_monster_types;
int g_msgline_saved_rect;
int g_unused_72228;   /* no code references it */
int g_text_fd;
int g_ray_max_depth;
/* BSS end */
#include "codes.h"
#include "c2amap.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2inv.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
extern unsigned char g_party_y[4];
extern unsigned char g_party_x[4];
/* Interaction with the first-person view. Main entry points: interact_click (the click handler of the 3D view and the
   HUD, fed through the click ring by ui_click_push and drained by ui_click_dispatch), door_anim_step (door animation),
   door_try_toggle, interact_click_lock and interact_click_switch (doors, locks and wall switches), floor_item_take and
   floor_item_drop, interact_click_sprites (monsters, fixtures, floor items under the mouse), ui_show_picture and the
   end-game scene story_gather_relics_scene. The initialised data of the module closes the file. */
#define OBJECT_RECORD_SIZE      0x16    /* monster, fixture, floor item and missile records are 0x16 bytes (struct placed_object) */
#define MONSTER_DEAD            2       /* monster flag bit: the monster is dead / out of play */
#define CELL_CENTRE             0x8000  /* fraction word of a 16.16 position: the middle of the cell */
#define ANGLE_FULL              0x168   /* degrees in a circle; facings are degrees */
#define FLOOR_ITEM_MAX          300     /* capacity of the floor item list */
#define ITEM_RECORD_SIZE        0x41    /* bytes of one item type record (the name is at +0) */
#define ITEM_CLASS_OFFSET       0x2f    /* item type record: item class (ITEM_CLASS_*) */
#define ITEM_CONTAINER_OFFSET   0x31    /* item type record: container type index of a container item (signed char) */
#define ITEM_BONUS_OFFSET       0x37    /* item type record: magic bonus, shown as " +N" once the item is identified */
#define DOOR_PHASE_CLOSED       0       /* door animation phase: 0 closed ... 8 fully open */
#define DOOR_PHASE_OPEN         8
#define DOOR_STEP_OPENING       1       /* door animation step per tick: +1 opening, 0xff (-1) closing */
#define DOOR_STEP_CLOSING       0xff
#define DOOR_SOUND_ENTRIES      0x22    /* (wall type, sound) pairs of g_door_sound_table */
#define DOOR_SOUND_DEFAULT      0xe     /* sound of a wall type that is not in the table */
#define SWITCH_SOUND_ENTRIES    0x11    /* (wall type, sound) pairs of g_switch_sound_table */
#define SWITCH_SOUND_DEFAULT    3
#define MAP_OBJECT_DOOR         1       /* kind byte of the objects level_find_cell_object returns */
#define MAP_OBJECT_SWITCH       2
#define MAP_OBJECT_LOCK         4
#define MAP_OBJECT_PICTURE      10
#define UI_SCREEN_VIEW          0       /* g_ui_screen: the 3D view */
#define UI_SCREEN_INVENTORY     1
#define UI_SCREEN_PICTURE       2
#define UI_SCREEN_AUTOMAP       4
#define ITEM_THIEVES_TOOLS      0x32U   /* the unsigned constant keeps the original's reload of the held item */
#define ITEM_PUZZLE_MARKER      0x89    /* the four marker objects of the seed puzzle */
#define QUEST_SEED_PUZZLE_SOLVED 0x44
#define LEVEL_SEED_PUZZLE       16
/* view of the high word of g_time_of_day */
#define g_time_of_day_hi (*(short *)((char *)&g_time_of_day + 0x2))
/* view of the kind byte of container type 0 */
#define g_container_type0_kind ((unsigned char *)((char *)g_container_types + 0x4))
/* view of the second message pointer of g_msg_inventory_full */
#define g_msg_you_pick_up (*(char * *)((char *)&g_msg_inventory_full + 0x4))
extern void move_step_vector(int, int, int, int);
struct monster_facing_bits { unsigned short unused_low : 3, dir : 3, rest : 10; };
extern char g_monsters[];
#define g_monster0_facing (*(struct monster_facing_bits *)((char *)&g_monsters + 20)) /* STANDIN: view, g_monsters + 0x14 */

#define MONSTER_FACING(monster) ((struct monster_facing_bits *)((char *)&g_monster0_facing + (monster) * OBJECT_RECORD_SIZE))
/* Step vector for monster `monster`: one step in the direction given by its facing (3-bit field, 45 degree units)
   turned by `turn` eighths of a circle. The two results are stored through out_col / out_row (pointers handed in as
   ints; mon_snap_to_grid casts the call); step_dist 0 asks move_step_vector for the unit step. */
void mon_grid_step_vector(int monster, int turn, int out_row, int out_col)
{
    int step_dist = 0;
    int angle = ((8 - MONSTER_FACING(monster)->dir + 4 + turn) & 7) * 45;
    if (angle >= ANGLE_FULL) angle -= ANGLE_FULL;
    move_step_vector(out_col, out_row, step_dist, angle);
}

#undef MONSTER_FACING
#include "world.h"
#define mon_grid_step_vector ((void (*)(int, unsigned, int *, int *))mon_grid_step_vector)

extern int mon_type_is_hostile(int); extern short move_can_stand_at(int, int, int); extern void mon_respawn_random_cell(int);
 extern char g_monsters[];
#define MON_FLAGS(mon) (*(int *)(g_monsters + (mon) * OBJECT_RECORD_SIZE + 0xb))
#define MON_TYPE(mon) (*(unsigned short *)(g_monsters + (mon) * OBJECT_RECORD_SIZE + 0xe))
#define MON_ROW(mon) (*(int *)(g_monsters + (mon) * OBJECT_RECORD_SIZE))
#define MON_COL(mon) (*(int *)(g_monsters + (mon) * OBJECT_RECORD_SIZE + 4))
struct monster_dir_bits { unsigned short lo : 3, dir : 3, hi : 10; };
#define MON_DIR(mon) (*(struct monster_dir_bits *)(g_monsters + (mon) * OBJECT_RECORD_SIZE + 0x14))
/* Entering stepping mode: every hostile monster that is in play is centred on its cell (the fraction words of row and
   column become CELL_CENTRE) and its facing is rounded to a multiple of 90 degrees (bit 0 of the 45-degree
   direction is cleared). Then each of them whose cell is blocked tries one step in a random direction (rand picks
   one of 8) and, when that is blocked as well, is respawned on a random cell. */
void mon_snap_to_grid(void)
{
    int mon, row, col;
    for (mon = 0; mon < B00075618_b1.n_monsters; mon++) {
        if (MON_FLAGS(mon) & MONSTER_DEAD) continue;
        if (!mon_type_is_hostile(MON_TYPE(mon))) continue;
        *(short *)(g_monsters + mon * OBJECT_RECORD_SIZE) = CELL_CENTRE;
        *(short *)(g_monsters + mon * OBJECT_RECORD_SIZE + 4) = CELL_CENTRE;
        MON_DIR(mon).dir &= 6;
    }
    for (mon = 0; mon < B00075618_b1.n_monsters; mon++) {
        if (MON_FLAGS(mon) & MONSTER_DEAD) continue;
        if (!mon_type_is_hostile(MON_TYPE(mon))) continue;
        row = MON_ROW(mon);
        col = MON_COL(mon);
        if (move_can_stand_at(row, col, mon) == 0) {
            mon_grid_step_vector(mon, (unsigned)(rand() * 8) >> 15, &row, &col);
            row += MON_ROW(mon);
            col += MON_COL(mon);
            if (move_can_stand_at(row, col, mon) == 0) { mon_respawn_random_cell(mon); continue; }
        }
        MON_ROW(mon) = row;
        MON_COL(mon) = col;
    }
}

#undef mon_grid_step_vector
#undef MON_FLAGS
#undef MON_TYPE
#undef MON_ROW
#undef MON_COL
#undef MON_DIR
extern void hud_msg_post(char *);
#define g_party_x (*(short *)((char *)&g_party_x)) /* STANDIN: the first bytes of the object */
#define g_party_y (*(short *)((char *)&g_party_y)) /* STANDIN: the first bytes of the object */
extern unsigned char g_opt_step_movement; extern int g_party_facing;  extern char *g_msg_stepping_on, *g_msg_stepping_off;
/* Toggles stepping mode (cell-by-cell movement, option g_opt_step_movement) and posts the "Stepping Mode On/Off"
   message. Switching it on rounds the party facing to one of the four directions, centres the party on its cell
   and snaps the monsters to the grid (mon_snap_to_grid). */
void interact_toggle_step_mode(void)
{
    g_opt_step_movement ^= 1;
    if (g_opt_step_movement) {
        g_party_facing = (((g_party_facing / 45 + 1) % 8) / 2) * 90;
        g_party_x = CELL_CENTRE;
        g_party_y = CELL_CENTRE;
        mon_snap_to_grid();
    }
    if (g_opt_step_movement) hud_msg_post(g_msg_stepping_on);
    else hud_msg_post(g_msg_stepping_off);
}

#include <stdlib.h>
#include "world.h"
extern void snd_sfx_queue(int, int, int, int);
#define g_party_col (*(short *)((char *)&g_party_x + 2)) /* STANDIN: view, g_party_x + 0x2 */
#define g_party_row (*(short *)((char *)&g_party_y + 2)) /* STANDIN: view, g_party_y + 0x2 */
extern short g_door_sound_table[]; extern unsigned short g_level_map[]; extern int g_snd_base_world;
/* Plays the sound of door object `door` (10-byte object: +4 row, +5 column, +6 animation phase, +7 animation step).
   The sound depends on the wall texture type of the door's cell (g_door_sound_table, default DOOR_SOUND_DEFAULT) and
   its volume falls off with the distance to the party: 8 of 64 per cell (the larger of the row and column
   distance), nothing is played beyond 8 cells. A door that sits at an end phase with a step pending uses the
   positional queue call, any other one the pan stub. */
void door_play_sound(unsigned char *door)
{
    int dist; int falloff; int delta[2]; int wall_type; int k; int volume; int sound;
    { extern int g_view_param_a, g_ray_column_base; int d; d = g_view_param_a; d = g_ray_column_base; } /* STANDIN: dead reads of two scalars this function does not use; they only reproduce the original code generation of this function (extra zero-savings memory nodes for the register allocator) */
    delta[0] = abs(door[4] - g_party_row);
    delta[1] = abs(door[5] - g_party_col);
    wall_type = door[5] + B00075618_b1.width * door[4];
    wall_type = B00075618_b1.wall_tex0[g_level_map[wall_type] & 0x3f];
    dist = delta[delta[1] > delta[0]];
    falloff = 0x40 - dist * 8;
    volume = ((unsigned short)falloff * 0xff + 0x20) / 0x40;
    if (falloff > 0) {
        sound = DOOR_SOUND_DEFAULT;
        for (k = 0; k < DOOR_SOUND_ENTRIES; k++) if (g_door_sound_table[k * 2] == wall_type) break;
        if (k != DOOR_SOUND_ENTRIES) sound = g_door_sound_table[k * 2 + 1];
        if ((door[6] == DOOR_PHASE_CLOSED || door[6] == DOOR_PHASE_OPEN) && door[7]) {
            sound += g_snd_base_world;
            snd_sfx_queue(sound, volume, 0, dist);
        } else snd_sfx_queue_pan_stub(g_snd_base_world + sound, 0, volume);
    }
}

#include "world.h"
extern unsigned char g_doors_moving;  extern unsigned char *g_level_col_doors[];
/* Per-tick door animation. g_level_col_doors[col] lists the 10-byte door objects of map column col (the list ends
   with a zero kind byte). Every door with a pending step (+7) advances its phase (+6) by it; reaching phase 0 (closed)
   or 8 (open) ends the motion and decrements g_doors_moving. When no door moves any more, every door that is not
   fully open is reset to phase 0. */
/* STANDIN: the two object scans are goto loops; written as while loops the compiler would not keep them top-tested. */
void door_anim_step(void)
{
    int col_settle, col_step, off;
    if (g_doors_moving) {
        for (col_step = 0; col_step < B00075618_b1.width; col_step++) {
            if (g_level_col_doors[col_step]) {
                off = 0;
            next_moving: if (g_level_col_doors[col_step][off] != 0) {
                    unsigned char *door = g_level_col_doors[col_step] + off;
                    if (door[7]) {
                        door[6] += door[7];
                        if (door[6] == DOOR_PHASE_CLOSED || door[6] == DOOR_PHASE_OPEN) { g_doors_moving--; door[7] = 0; }
                    }
                    off += 10;
                    goto next_moving;
                }
            }
        }
        if (g_doors_moving == 0) {
            for (col_settle = 0; col_settle < B00075618_b1.width; col_settle++) {
                if (g_level_col_doors[col_settle]) {
                    off = 0;
                next_settle: if (g_level_col_doors[col_settle][off] != 0) {
                        unsigned char *door = g_level_col_doors[col_settle] + off;
                        if (door[6] != DOOR_PHASE_OPEN) door[6] = DOOR_PHASE_CLOSED;
                        off += 10;
                        goto next_settle;
                    }
                }
            }
        }
    }
}

union fixed_pos { int packed; struct { short frac, cell; } h; };


struct door_mode_bits { unsigned char mode:2, rest:6; };
/* Starts the open / close animation of door object `door` at cell (x, y) when the way is clear. Needs object flag
   bit 2 set and bit 6 clear, no motion pending, and no monster, hostile point or party member standing in the
   doorway. Mode 1 doors swing both ways (closed: start opening; otherwise start closing from the open phase), mode 2
   doors always start closing. Counts the door as moving and plays its sound; returns 1 when a motion was started. */
int door_try_toggle(int x, int y, unsigned char *door)
{
    union fixed_pos pos_x, pos_y;
    if ((*(int *)(door + 1) & 4) && !(*(int *)(door + 1) & 0x40) && door[7] == 0) {
        pos_y.h.cell = y; pos_y.h.frac = CELL_CENTRE;
        pos_x.h.cell = x; pos_x.h.frac = CELL_CENTRE;
        if (move_hits_monster(pos_y.packed, pos_x.packed, -1) == 0) {
            if (move_point_in_hostile(pos_y.packed, pos_x.packed, -1) == 0) {
                if (move_point_near_party(pos_y.packed, pos_x.packed) == 0) {
                    if (((struct door_mode_bits *)(door + 1))->mode == 1) {
                        if (door[6] == DOOR_PHASE_CLOSED) door[7] = DOOR_STEP_OPENING;
                        else { door[7] = DOOR_STEP_CLOSING; door[6] = DOOR_PHASE_OPEN; }
                        g_doors_moving++;
                        door_play_sound(door);
                        return 1;
                    }
                    if (((struct door_mode_bits *)(door + 1))->mode == 2) {
                        g_doors_moving++;
                        door[7] = DOOR_STEP_CLOSING;
                        door_play_sound(door);
                        return 1;
                    }
                }
            }
        }
    }
    return 0;
}

/* 1 when a lock of type lock_type can be picked with thieves' tools: a fixed list of ten lock types. */
int interact_lock_key_pickable(int lock_type)
{
    if (lock_type == 0x6a) return 1;
    if (lock_type == 0x90) return 1;
    if (lock_type == 0x91) return 1;
    if (lock_type == 0x95) return 1;
    if (lock_type == 0x97) return 1;
    if (lock_type == 0x9a) return 1;
    if (lock_type == 0x9c) return 1;
    if (lock_type == 0xa1) return 1;
    if (lock_type == 0xa2) return 1;
    if (lock_type == 0xa3) return 1;
    return 0;
}

extern unsigned char g_party[];
#define g_member0_flags (*(unsigned short *)((char *)&g_party + 16)) /* STANDIN: view, g_party + 0x10 */

#define MEMBER_CLASS(off, slot) (*(signed char *)((char *)&g_member0_flags + (off) + (slot)))
#define MEMBER_LEVEL(off, byte_off) (*(short *)((char *)&g_member0_flags + (off) + (byte_off)))
/* Finds the first party member who can act and has the thief class (CLASS_THIEF in any of the three class slots of a
   multi-class character). Stores the member index in *out_member and that class's level in *out_level; both -1 when
   there is no such member. */
void party_find_thief(int *out_member, int *out_level)
{
    int k; int *who = out_member; int off; int *level = out_level; /* STANDIN: the pointers are copied into locals, as the original did */
    for (k = 0, off = 0; off < PARTY_SIZE * MEMBER_SIZE; off += MEMBER_SIZE, k++) {
        if ((*(unsigned short *)((char *)&g_member0_flags + off) & MEMBER_CANNOT_ACT) == 0) {
            if (MEMBER_CLASS(off, 5) == CLASS_THIEF) { *who = k; *level = MEMBER_LEVEL(off, 0x10); return; }
            if (MEMBER_CLASS(off, 6) == CLASS_THIEF) { *who = k; *level = MEMBER_LEVEL(off, 0x12); return; }
            if (MEMBER_CLASS(off, 7) == CLASS_THIEF) { *who = k; *level = MEMBER_LEVEL(off, 0x14); return; }
        }
    }
    *who = -1;
    *level = -1;
}

#undef MEMBER_CLASS
#undef MEMBER_LEVEL
extern int interact_lock_key_pickable(int lock_type); /* module prototype */
#include "dice.h"
 extern int item_container_holds(short, short); extern void cursor_set_held_item(short, unsigned char), snd_sfx_queue(int, int, int, int), script_run_trigger(int);
extern short g_held_item, g_lock_wall_types[]; extern int g_pending_story_event, g_snd_base_world;
/* Click at (tex_row, tex_col) of the wall texture wall_tex, which carries the lock object `lock` (+1 flag bit 2 =
   still locked, +2 trigger script, +6 lock type). The click must hit the keyhole area of the texture (three textures
   have their own area, the others in g_lock_wall_types share one). With thieves' tools in hand the lock is picked
   (lock types permitting, by the party's thief): a d20 roll that is not 20 and reaches thief level + 3 opens it; a
   failure (and a missing thief) risks breaking the tools on a roll of 2 or less. With any other item in hand it is
   tried as a key (item_container_holds). Opening plays the unlock sound, runs the lock's trigger script and clears
   the locked flag. Failures are reported through g_pending_story_event (0x3e wrong key, 0x3f not pickable, 0x40
   pick failed, 0x41 tools broken). Returns 1 when the click was consumed.
   NOTE (original behaviour): the pick succeeds when the roll is at least level + 3, so a higher level makes it
   harder. */
int interact_click_lock(int tex_row, int tex_col, int wall_tex, unsigned char *lock)
{
    int k, thief, roll, skill;
    if (!(*(int *)lock & 0x400)) goto fail;
    if (wall_tex == 0x15b) {
        if (tex_row < 0x12 || tex_row > 0x33 || tex_col < 0x15) goto fail;
        if (tex_col <= 0x29) goto use;
        goto fail;
    } else if (wall_tex == 0x182) {
        if (tex_row < 0x26 || tex_row > 0x42 || tex_col < 0x17) goto fail;
        if (tex_col <= 0x29) goto use;
        return 0;
    } else if (wall_tex == 0x18b) {
        if (tex_row < 0x1c || tex_row > 0x35 || tex_col < 0x19) goto fail;
        if (tex_col <= 0x29) goto use;
        return 0;
    } else {
        for (k = 0; g_lock_wall_types[k] != -1; k++) {
            if (g_lock_wall_types[k] == wall_tex) {
                if (tex_row < 0x1d || tex_row > 0x35 || tex_col < 0x1d) goto fail;
                if (tex_col > 0x28) return 0;
                break;
            }
        }
        if (g_lock_wall_types[k] == -1) goto fail;
    }
use:
    if (g_held_item == ITEM_THIEVES_TOOLS) {
        if (interact_lock_key_pickable(lock[6])) {
            party_find_thief(&thief, &skill);
            if (thief != -1) {
                roll = FUN_0002c328(1, 0x14, 0, 0);
                skill += 3;
                if (roll != 0x14 && roll >= skill) {
                    snd_sfx_queue(g_snd_base_world + 6, 0xff, 1, 2);
                    script_run_trigger((signed char)lock[2]);
                    lock[1] &= 0xfb;
                } else if (FUN_0002c328(1, 0x14, 0, 0) <= 2) {
                    cursor_set_held_item(-1, 0);
                    g_pending_story_event = 0x41;
                } else g_pending_story_event = 0x40;
            } else if (FUN_0002c328(1, 0x14, 0, 0) <= 2) {
                cursor_set_held_item(-1, 0);
                g_pending_story_event = 0x41;
            } else g_pending_story_event = 0x40;
        } else g_pending_story_event = 0x3f;
        return 1;
    }
    if (g_held_item != -1) {
        if (item_container_holds(g_held_item, lock[6])) {
            snd_sfx_queue(g_snd_base_world + 6, 0xff, 1, 2);
            script_run_trigger((signed char)lock[2]);
            lock[1] &= 0xfb;
        } else {
            g_pending_story_event = 0x3e;
        }
    }
    return 1;
fail:
    return 0;
}

#include "world.h"
extern void snd_sfx_queue(int, int, int, int);
struct map_object { unsigned char kind; unsigned char position : 2, enabled : 1, rest : 5; signed char script; unsigned char b3, row, col; };
extern unsigned short g_switch_hit_table; extern unsigned char g_switch_hit_v0, g_switch_hit_v1, g_switch_hit_u0, g_switch_hit_u1; extern short g_switch_sound_table, g_switch_sound_table_e0; extern unsigned short g_level_map[]; extern int g_snd_base_world;
/* Click at (tex_row, tex_col) of the wall texture wall_tex, which carries the switch object `sw` (enabled flag,
   current position, trigger script). g_switch_hit_table has one 6-byte entry per switch texture (texture id, then the
   hit rectangle); the texture may be the entry's id or id + 1 (the two switch positions). A click inside the
   rectangle flips the switch position, plays the switch sound for the wall type of the object's cell
   (g_switch_sound_table, default SWITCH_SOUND_DEFAULT) and runs the object's trigger script. Returns 1 when the
   click hit the switch. */
int interact_click_switch(int tex_row, int tex_col, unsigned wall_tex, struct map_object *sw)
{
    int k; int table_off; int j; int sound; int wall_type; int entry_off; unsigned entry_tex;
    if (!sw->enabled) goto fail;
    for (k = 0, table_off = 0; (entry_tex = *(unsigned short *)((char *)&g_switch_hit_table + table_off)) != 0xffffffff; table_off += 6, k++) {
        if (wall_tex == entry_tex || wall_tex == entry_tex + 1) {
            entry_off = k * 6;
            if (tex_row < (&g_switch_hit_v0)[entry_off]) goto fail;
            if ((&g_switch_hit_v1)[entry_off] < tex_row) goto fail;
            if (tex_col < (&g_switch_hit_u0)[entry_off]) goto fail;
            if ((&g_switch_hit_u1)[entry_off] >= tex_col) break;
            goto fail;
        }
    }
    if (*(unsigned short *)((char *)&g_switch_hit_table + k * 6) == 0xffffffff) goto fail;
    wall_type = sw->col + B00075618_b1.width * sw->row;
    wall_type = B00075618_b1.wall_tex0[g_level_map[wall_type] & 0x3f];
    sound = SWITCH_SOUND_DEFAULT;
    for (j = 0, table_off = 0; table_off < SWITCH_SOUND_ENTRIES * 4; j++, table_off += 4) {
        if (*(short *)((char *)&g_switch_sound_table + table_off) == wall_type) break;
    }
    if (j != SWITCH_SOUND_ENTRIES) sound = *(short *)((char *)&g_switch_sound_table_e0 + j * 4);
    sw->position ^= 1;
    snd_sfx_queue(sound + g_snd_base_world, 0xff, 1, 2);
    script_run_trigger(sw->script);
    return 1;
fail:
    return 0;
}

#include "world.h"
struct item_table_ref { unsigned char *p; };
#define ITEM_TABLE (((struct item_table_ref *)((char *)&B00075618_b1 - 0x40))->p) /* STANDIN: the item-table pointer g_item_types, read through the level header record (the pointer lies 0x40 bytes before it: same address and bytes); a record access is no memory node for the -oa register allocator, and the module keeps world.h's one declaration of g_item_types */
#include "records.h"
#define MEMBER0_FLAGS ((char *)&g_member0_flags)
#define cursor_set_held_item ((void (*)(int, unsigned char))cursor_set_held_item)
extern struct cursor_state g_cursor; /* STANDIN: the held item g_held_item / g_held_item_flag read as members of the cursor record; only reproduces the original register allocation (removes two -oa memory nodes) */
#pragma pack(1)
struct container_type_view { unsigned char slot_count, b1, b2, b3, kind; short *slots; char pad; };
#pragma pack()
extern void hud_msg_post(char *);
extern unsigned char g_spellpanel_open[];
extern struct container_type_view g_container_types[];
struct member_flag_bits { unsigned short x : 15, busy : 1; };
extern unsigned char g_party[];
#define g_member0_quiver ((char *)((char *)&g_party + 102)) /* STANDIN: view, g_party + 0x66 */
#define g_member0_inv_hand0 ((char *)((char *)&g_party + 92)) /* STANDIN: view, g_party + 0x5c */
#define g_member0_inv_hand1 ((char *)((char *)&g_party + 94)) /* STANDIN: view, g_party + 0x5e */
#define g_member0_inv ((char *)((char *)&g_party + 64)) /* STANDIN: view, g_party + 0x40 */

struct inventory_messages { char *inventory_full; char *you_pick_up; }; extern struct inventory_messages g_msg_inventory_full; /* STANDIN: the message pointer as a record member - only reproduces the original register allocation (removes its -oa memory node) */
#define MEMBER_WORD(field) (*(short *)((field) + member * MEMBER_SIZE))
#define ITEM_BYTE(item, offset) ITEM_TABLE[(item) * ITEM_RECORD_SIZE + (offset)]
/* Click on the panel of party member `member` at (click_x, click_y); flags bit 3 = the click carries the held item,
   bit 0 = plain click. With a spell panel open over this member the click goes to the panel. Holding an item and
   clicking: an arrow is put into the container in the member's quiver slot, a bullet into a kind-3 container (sling
   pouch) held in either hand, in the first free slot; anything else (and anything that did not fit) goes into the
   first free pack slot, or "not enough space in inventory" is posted. A plain click on a member who is still present
   opens the inventory screen. */
void hud_click_member(int member, int click_x, int click_y, int flags)
{
    int hand_item, k, slot_item, held, needs_pack_slot, hand_slot;
    struct container_type_view *bag;
    if (g_spellpanel_open[member / 2]) {
        spellpanel_click(member / 2, click_x, click_y);
        return;
    }
    if (flags & 8) {
        held = g_cursor.held_item;
        if (held == -1) return;
        needs_pack_slot = 1;
        if (ITEM_BYTE(held, ITEM_CLASS_OFFSET) == ITEM_CLASS_ARROW) {
            hand_item = MEMBER_WORD(g_member0_quiver);
            if (hand_item != -1) {
                bag = &g_container_types[(signed char)ITEM_BYTE(hand_item, ITEM_CONTAINER_OFFSET)];
                for (k = 0; k < bag->slot_count; k++) {
                    slot_item = bag->slots[k];
                    if (slot_item == -1) {
                        bag->slots[k] = g_cursor.held_item;
                        container_set_slot_identified((signed char)ITEM_BYTE(MEMBER_WORD(g_member0_quiver), ITEM_CONTAINER_OFFSET), k, g_cursor.held_identified);
                        cursor_set_held_item(slot_item, 0);
                        needs_pack_slot = 0;
                        break;
                    }
                }
            }
        } else if (ITEM_BYTE(held, ITEM_CLASS_OFFSET) == ITEM_CLASS_BULLET) {
            hand_slot = -1;
            hand_item = MEMBER_WORD(g_member0_inv_hand0);
            if (hand_item != -1) {
                if (ITEM_BYTE(hand_item, ITEM_CLASS_OFFSET) == ITEM_CLASS_CONTAINER && g_container_types[(signed char)ITEM_BYTE(hand_item, ITEM_CONTAINER_OFFSET)].kind == 3) hand_slot = 0;
                else hand_item = -1;
            }
            if (hand_item == -1) {
                hand_item = MEMBER_WORD(g_member0_inv_hand1);
                if (hand_item != -1) {
                    if (ITEM_BYTE(hand_item, ITEM_CLASS_OFFSET) == ITEM_CLASS_CONTAINER && g_container_types[(signed char)ITEM_BYTE(hand_item, ITEM_CONTAINER_OFFSET)].kind == 3) hand_slot = 1;
                    else hand_item = -1;
                }
            }
            if (hand_item != -1) {
                bag = &g_container_types[(signed char)ITEM_BYTE(*(short *)(g_member0_inv_hand0 + hand_slot * 2 + member * MEMBER_SIZE), ITEM_CONTAINER_OFFSET)];
                for (k = 0; k < bag->slot_count; k++) {
                    slot_item = bag->slots[k];
                    if (slot_item == -1) {
                        bag->slots[k] = g_cursor.held_item;
                        container_set_slot_identified((signed char)ITEM_BYTE(*(short *)(g_member0_inv_hand0 + hand_slot * 2 + member * MEMBER_SIZE), ITEM_CONTAINER_OFFSET), k, g_cursor.held_identified);
                        cursor_set_held_item(slot_item, 0);
                        needs_pack_slot = 0;
                        break;
                    }
                }
            }
        }
        if (needs_pack_slot) {
            for (k = 0; k < PACK_SLOTS; k++)
                if (*(short *)(g_member0_inv + member * MEMBER_SIZE + k * 2) == -1) {
                    *(short *)(g_member0_inv + member * MEMBER_SIZE + k * 2) = g_cursor.held_item;
                    cursor_set_held_item(-1, 0);
                    break;
                }
            if (k == PACK_SLOTS) hud_msg_post(g_msg_inventory_full.inventory_full);
        }
    } else if (flags & 1) {
        if (!(*(unsigned short *)(MEMBER0_FLAGS + member * MEMBER_SIZE) & MEMBER_GONE)) inventory_loop();
    }
}

#undef MEMBER0_FLAGS
#undef cursor_set_held_item
#undef ITEM_TABLE
#undef MEMBER_WORD
#undef ITEM_BYTE
#pragma pack()
#define g_member0_ready_time ((char *)((char *)&g_party + 414)) /* STANDIN: view, g_party + 0x19e */

#include "records.h"
extern struct cursor_state g_cursor; /* STANDIN: the held item g_held_item / g_held_item_flag read as members of the cursor record; only reproduces the original register allocation (removes two -oa memory nodes) */

#include "world.h"
#define MEMBER0_FLAGS ((char *)&g_member0_flags)
#define cursor_set_held_item ((void (*)(short, int))cursor_set_held_item)
#define ITEM_TABLE (((struct item_table_ref *)((char *)&B00075618_b1 - 0x40))->p) /* STANDIN: the item-table pointer read through the level header record (see hud_click_member) */
extern signed char g_open_container[];

#define MEMBER_FLAG_WORD(member) (*(unsigned short *)(MEMBER0_FLAGS + (member) * MEMBER_SIZE))
#define HAND_ITEM(member, hand) (*(short *)(g_member0_inv_hand0 + (member) * MEMBER_SIZE + (hand) * 2))
#define ITEM_BYTE(item, offset) ITEM_TABLE[(item) * ITEM_RECORD_SIZE + (offset)]
/* Click on hand button `hand` (0 or 1) of party member `member`; flags bit 3 = the click carries the held item,
   bit 0 = plain click. Carrying an item: it is swapped with the item in the hand, unless that item (types 0x7e..0x86)
   is fixed there or the held item is a piece of worn gear (helm, armour, ring, amulet, gloves, cloak); the hand
   button and the other one are redrawn, the hand's ready time is reset and, for the off hand, the record of the
   member's open container is updated when it now holds a container. Plain click: use the item in the hand (only
   for a member who can act and whose hand is usable). */
void hud_click_hand(int member, int hand, int flags)
{
    int panel_x, item_class, container_idx; unsigned old_item; int held, held_identified, slot;
    int tt; /* STANDIN: named temp for panel_x (declared last: lowest local id) */
    if (MEMBER_FLAG_WORD(member) & MEMBER_GONE) return;
    if (flags & 8) {
        tt = member % 2 * 0x35 + 4 + member / 2 * 0xd3; /* STANDIN: panel_x copied through tt: an extra register-allocator node, so that the (signed char)ITEM_BYTE(held, ITEM_CONTAINER_OFFSET) * 10 temp sorts ahead of the idiv EDX temp and takes ECX as in the original */
        panel_x = tt;
        old_item = HAND_ITEM(member, hand);
        if (old_item >= 0x7e && old_item <= 0x86) return;
        held = g_cursor.held_item;
        held_identified = g_cursor.held_identified;
        item_class = ITEM_BYTE(held, ITEM_CLASS_OFFSET);
        if (item_class == ITEM_CLASS_HELM || item_class == ITEM_CLASS_ARMOUR || item_class == ITEM_CLASS_CLOAK || item_class == ITEM_CLASS_AMULET || item_class == ITEM_CLASS_GLOVES || item_class == ITEM_CLASS_RING) return;
        gfx_set_draw_page(g_draw_page);
        slot = hand + SLOT_HAND0;
        cursor_set_held_item(old_item, party_slot_identified(member, slot));
        HAND_ITEM(member, hand) = held;
        party_set_slot_identified(member, slot, held_identified);
        *(int *)(g_member0_ready_time + member * MEMBER_SIZE + hand * 4) = 0;
        hud_draw_hand_button(member, hand, -1);
        hud_draw_hand_button(member, hand ^ 1, -1);
        gfx_page_copy_region(g_draw_page, 0x113, panel_x, 0x7d, 0x35);
        gfx_page_copy_region(g_draw_page, 0x113, panel_x + 0x21, 0x7d, 0x35);
        if (hand == 1) {
            if (g_open_container[member * 4] != -1) {
                g_open_container[member * 4] = -1;
                g_open_container[member * 4 + 1] = -1;
                g_open_container[member * 4 + 2] = -1;
                g_open_container[member * 4 + 3] = -1;
            }
            if (ITEM_BYTE(held, ITEM_CLASS_OFFSET) == ITEM_CLASS_CONTAINER) {
                container_idx = (signed char)ITEM_BYTE(held, ITEM_CONTAINER_OFFSET);
                g_open_container[member * 4] = g_container_type0_kind[container_idx * 10];
                g_open_container[member * 4 + 1] = ITEM_BYTE(held, ITEM_CONTAINER_OFFSET);
                g_open_container[member * 4 + 2] = 3;
                g_open_container[member * 4 + 3] = held;
            }
        }
    } else if (flags & 1) {
        if (!(MEMBER_FLAG_WORD(member) & MEMBER_CANNOT_ACT) && member_hand_usable(member, hand)) item_use_hand(member, hand, -1);
    }
}

#undef MEMBER0_FLAGS
#undef cursor_set_held_item
#undef ITEM_TABLE
#undef MEMBER_FLAG_WORD
#undef HAND_ITEM
#undef ITEM_BYTE
#include "world.h"
struct floor_item_rec { char pad[0xe]; short item_type; char pad2[4]; unsigned short low_bits : 10, identified : 1, rest : 5; };
void *memmove(void *, const void *, unsigned);
extern void cursor_set_held_item(short, unsigned char); extern int party_has_item(short), item_is_elven_chain(int), quest_flag_test(int);
extern struct floor_item_rec g_floor_items[]; extern short g_held_item; extern int g_pending_story_event;
/* Picks up floor item `index`: it becomes the held item (with its identified flag), is cut out of the floor item
   list, and picking up certain items raises a story event (g_pending_story_event): the pieces 0x61..0x64 with item
   0x35 in the party (0xf), 0x49 (0x25), 0x9e (0x36), 0x5f (0x37), 0x8b (0x38), elven chain mail other than 0x5f
   (0x39), 0xa7..0xc9 (0x3a), 0x77 (0x3c), 0x75 (0x29) and 0x74 with quest flag 0x51 (0x2f). The list count is a
   member of the level header (STANDIN: under the module's -oa a plain short count shares a register with the
   held-item tests). */
void floor_item_take(int index)
{
    cursor_set_held_item(g_floor_items[index].item_type, g_floor_items[index].identified);
    memmove(&g_floor_items[index], &g_floor_items[index + 1], (B00075618_b1.n_floor_items - 1 - index) * OBJECT_RECORD_SIZE);
    B00075618_b1.n_floor_items--;
    if (g_held_item >= 0x61 && g_held_item <= 0x64 && party_has_item(0x35)) g_pending_story_event = 0xf;
    if (g_held_item == 0x49) g_pending_story_event = 0x25;
    if (g_held_item == 0x9e) g_pending_story_event = 0x36;
    if (g_held_item == 0x5f) g_pending_story_event = 0x37;
    if (g_held_item == 0x8b) g_pending_story_event = 0x38;
    if (item_is_elven_chain(g_held_item) && g_held_item != 0x5f) g_pending_story_event = 0x39;
    if (g_held_item >= 0xa7 && g_held_item <= 0xc9) g_pending_story_event = 0x3a;
    if (g_held_item == 0x77) g_pending_story_event = 0x3c;
    if (g_held_item == 0x75) g_pending_story_event = 0x29;
    if (g_held_item == 0x74 && quest_flag_test(0x51)) g_pending_story_event = 0x2f;
}

extern void move_step_vector(int, int, int, int);


#include "world.h"
#define FLOOR_ITEMS_VIEW ((struct floor_item_view *)g_floor_items)
void *memset(void *, int, unsigned);

extern void cine_play(int);
extern int g_level;
struct floor_item_view { unsigned short row_frac; short row; unsigned short col_frac; short col; unsigned char p8[6]; unsigned short type; unsigned char p10[6]; };

/* The seed puzzle: on level 16, until quest flag QUEST_SEED_PUZZLE_SOLVED is set, checks whether the four marker
   objects (floor item type ITEM_PUZZLE_MARKER) lie on the four target cells (col, row) = (13,19), (11,21), (13,23),
   (15,21). When all four are covered the flag is set, cinematic 8 plays and the party receives item 0x73. */
void story_check_seed_puzzle(void)
{
    unsigned char goal_cells[8] = { 13, 19, 11, 21, 13, 23, 15, 21 };
    int covered[4];
    int i, k;
    if (g_level != LEVEL_SEED_PUZZLE) return;
    if (quest_flag_test(QUEST_SEED_PUZZLE_SOLVED)) return;
    memset(covered, 0, sizeof(covered));
    for (i = 0; i < B00075618_b1.n_floor_items; i++) {
        if (FLOOR_ITEMS_VIEW[i].type == ITEM_PUZZLE_MARKER) {
            for (k = 0; k < 4; k++) {
                if (FLOOR_ITEMS_VIEW[i].col == goal_cells[k * 2] && FLOOR_ITEMS_VIEW[i].row == goal_cells[k * 2 + 1]) {
                    covered[k] = 1;
                    break;
                }
            }
        }
    }
    if (covered[0] && covered[1] && covered[2] && covered[3]) {
        quest_flag_set(QUEST_SEED_PUZZLE_SOLVED);
        cine_play(8);
        party_give_item(0x73);
    }
}

#undef FLOOR_ITEMS_VIEW
#undef OBJ
#include "world.h"
#define FLOOR_ITEMS_BYTES ((char *)g_floor_items)
#define move_step_vector ((void (*)(int *, int *, int, int))move_step_vector)
void *memmove(void *, const void *, unsigned);
extern void cursor_set_held_item(short, unsigned char); extern short move_can_stand_at(int, int, int);
extern int g_party_facing; extern unsigned char g_opt_step_movement;

struct floor_item_bits { unsigned short lo : 3, z : 6, keep : 1, identified : 1, hi : 5; };
/* Puts a new floor item of type item_type on the floor list. The position (origin_col, origin_row; 16.16) is either
   the origin itself or, for a thrown item, the point 1.5 cells away along the view direction through screen column
   screen_col (the party facing minus one degree per three columns off the centre column 0xa0); in stepping mode it
   is centred on the cell. A thrown item that would land on a blocked spot drops at the origin instead. When the list
   is full the oldest entry is discarded. The item's cell index, identified flag and type are recorded; redraw
   clears the held item of the cursor. Dropping a puzzle marker re-checks the seed puzzle. */
void floor_item_drop(int screen_col, int item_type, int identified, int origin_col, int origin_row, int thrown, int redraw)
{
    int angle, pos[2], cell, count, rec;
    if (thrown) {
        angle = g_party_facing - (screen_col - 0xa0) / 3;
        if (angle < 0) angle += ANGLE_FULL;
        if (angle >= ANGLE_FULL) angle -= ANGLE_FULL;
        move_step_vector(&pos[0], &pos[1], 0x18000, angle);
        pos[1] += origin_row;
        pos[0] += origin_col;
    } else {
        pos[1] = origin_row;
        pos[0] = origin_col;
    }
    if (g_opt_step_movement) {
        *(short *)&pos[1] = CELL_CENTRE;
        *(short *)&pos[0] = CELL_CENTRE;
    }
    cell = ((short *)pos)[3] * B00075618_b1.width + ((short *)pos)[1];
    if (move_can_stand_at(pos[1], pos[0], 0x190) == 0) {
        pos[1] = origin_row;
        pos[0] = origin_col;
        cell = ((short *)pos)[3] * B00075618_b1.width + ((short *)pos)[1];
    }
    count = B00075618_b1.n_floor_items;
    if (count == FLOOR_ITEM_MAX) {
        memmove(FLOOR_ITEMS_BYTES, FLOOR_ITEMS_BYTES + OBJECT_RECORD_SIZE, 0x19b2);
        count = 299;
    }
    rec = count * OBJECT_RECORD_SIZE;
    *(short *)(FLOOR_ITEMS_BYTES + rec + 0xe) = item_type;
    *(int *)(FLOOR_ITEMS_BYTES + rec) = pos[1];
    *(int *)(FLOOR_ITEMS_BYTES + rec + 4) = pos[0];
    *(short *)(FLOOR_ITEMS_BYTES + rec + 0xc) = cell;
    ((struct floor_item_bits *)(FLOOR_ITEMS_BYTES + rec + 0x14))->z = 0;
    ((struct floor_item_bits *)(FLOOR_ITEMS_BYTES + rec + 0x14))->identified = identified;
    B00075618_b1.n_floor_items++;
    if (redraw) cursor_set_held_item(-1, 0);
    if (item_type == ITEM_PUZZLE_MARKER) story_check_seed_puzzle();
}

#undef FLOOR_ITEMS_BYTES
#undef move_step_vector
struct monster_flags_rec { unsigned char flags; char pad[2]; unsigned short type; char pad2[17]; };
#define g_monster_flags (*(struct monster_flags_rec (*)[])((char *)&g_monsters + 11)) /* STANDIN: view, g_monsters + 0xb */

extern int mon_type_is_talk_target(int); extern void dialogue_start_encounter(int);
/* Click on monster `monster` (sprite kind sprite_kind, 0 = monster): when it is a monster type one can talk to,
   starts its dialogue encounter (type 0x52: encounter 0x25, otherwise type - 0x22). Returns 1 when a dialogue
   started. */
int interact_talk_npc(int monster, int sprite_kind)
{
    if (sprite_kind == 0 && mon_type_is_talk_target(g_monster_flags[monster].type)) {
        if (g_monster_flags[monster].type == 0x52) dialogue_start_encounter(0x25);
        else dialogue_start_encounter(g_monster_flags[monster].type - 0x22);
        return 1;
    }
    return 0;
}

extern int mon_type_is_bystander(int); extern void story_party_remark(int, int, int, int, int, int, int, int, int);
#define g_monster0_type (*(unsigned short *)((char *)&g_monsters + 14)) /* STANDIN: view, g_monsters + 0xe */

/* Click on monster `monster` (sprite kind sprite_kind, 0 = monster) that is a bystander type: the party says the
   remark that belongs to the type (types 0x48, 0x49, 0x4a, 0x4d, 0x4f; story_party_remark string 0x34, 0x33, 0x31,
   0x32, 0x35 spoken by any member). Returns 1 when a remark was made. */
int interact_greet_npc(int monster, int sprite_kind)
{
    int spoke = 0;
    if (sprite_kind == 0 && mon_type_is_bystander(*(unsigned short *)((char *)&g_monster0_type + monster * OBJECT_RECORD_SIZE))) {
        switch (*(unsigned short *)((char *)&g_monster0_type + monster * OBJECT_RECORD_SIZE)) {
        case 0x48: spoke = 1; story_party_remark(-1, 0x21, 0x34, -1, -1, -1, -1, -1, -1); break;
        case 0x49: spoke = 1; story_party_remark(-1, 0x21, 0x33, -1, -1, -1, -1, -1, -1); break;
        case 0x4a: spoke = 1; story_party_remark(-1, 0x21, 0x31, -1, -1, -1, -1, -1, -1); break;
        case 0x4d: spoke = 1; story_party_remark(-1, 0x21, 0x32, -1, -1, -1, -1, -1, -1); break;
        case 0x4f: spoke = 1; story_party_remark(-1, 0x21, 0x35, -1, -1, -1, -1, -1, -1); break;
        }
    }
    return spoke;
}

struct sprite_entry { unsigned short col, dist, sprite; short index, kind, order, unk_c, top, bottom, left, right; };
extern short *res_get(int, int);
/* Scales the sprite of draw list entry `entry` and stores its screen box in the entry (top, bottom, left, right).
   The scale level is derived from the stored distance (dist - 0x7d00, in eighths); sprites below min_scale are not
   drawn and the function returns 0, otherwise 1. The sprite resource header gives width, left and right offset, top
   and bottom of the image at scale 128; each is scaled and rounded, the box is centred on the entry's column and
   clipped at 0x104. */
int view_sprite_screen_box(struct sprite_entry *entry, int min_scale)
{
    int top_off, half_w, quarter, tt, sprite, scale, height, level, width, base, result, left_off, col; /* STANDIN: declaration order (tt placed for the register allocator's rough / slot sort) */
    short *header;
    level = (entry->dist - 32000) >> 3;
    sprite = entry->sprite;
    col = entry->col;
    if (level >= min_scale) {
        result = 1;
        header = res_get(sprite, 3) + 1;
        half_w = header[0] / 2;
        tt = header[2] - header[1]; /* STANDIN: width copied through the named temp tt: an in-block node of the header block (EDX for the half_w product) */
        width = tt;
        left_off = header[1];
        top_off = header[3];
        height = header[4] - header[3];
        quarter = level / 4;
        level -= level / 8;
        scale = level * 4;
        if (scale == 0) scale = 4;
        top_off = ((unsigned short)top_off * scale + 0x40) / 0x80;
        left_off = ((unsigned short)left_off * scale + 0x40) / 0x80;
        height = ((unsigned short)height * scale + 0x40) / 0x80;
        width = ((unsigned short)width * scale + 0x40) / 0x80;
        half_w = ((unsigned short)half_w * scale + 0x40) / 0x80;
        left_off = col - (half_w - left_off);
        base = quarter + 4 + (0x100 - level * 4) / 2;
        top_off += level * 4 / 8 + base;
        if (height + top_off > 0x104) height = 0x104 - top_off;
        entry->left = left_off;
        entry->bottom = height + top_off;
        entry->top = top_off;
        entry->right = left_off + width;
    } else result = 0;
    return result;
}

#define res_get ((unsigned char *(*)(int, int))res_get)
 extern void gfx_draw_picture(int, int, unsigned char *), res_string_get(unsigned char *, int);
extern int gfx_draw_text_wrapped(int, int, int, int, int, unsigned char *, int); extern void hud_draw_view_frame(void), gfx_page_show(int), gfx_page_show_with_item(int, int, int);

extern unsigned char g_ui_screen, g_text_buf[], g_held_item_flag, g_mouse_toggle_request; extern int g_draw_page; extern short g_held_item, g_cursor_busy;
/* Shows picture resource `picture_id` centred on the screen (picture 4 also gets its caption, string 0x36f; a 256 x
   256 picture gets the view frame), switches the UI to the picture screen meanwhile and waits for a click or key
   (first for the buttons to be released, last for them to be released again). Afterwards the other page is shown
   with the held item and the click ring is flushed. */
void ui_show_picture(int picture_id)
{
    unsigned char *picture; int old_screen, height, width, x, y;
    old_screen = g_ui_screen;
    g_ui_screen = UI_SCREEN_PICTURE;
    picture = res_get(picture_id, 9);
    height = picture[6] * 8;
    width = *(unsigned short *)(picture + 2) * *(unsigned short *)(picture + 4);
    x = 0x84 - width / 2;
    y = 0xa0 - height / 2;
    if (x < 0) x = 0;
    if (y < 0) y = 0;
    gfx_set_draw_page(g_draw_page);
    gfx_draw_picture(x, y, picture);
    if (picture_id == 4) {
        res_string_get(g_text_buf, 0x36f);
        gfx_draw_text_wrapped(0, 0x20, 0x40, 0x12, 0xc0, g_text_buf, 2);
    }
    if (width == 0x100 && height == 0x100) hud_draw_view_frame();
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    while (mouse_poll_buttons()) ;
    while (!mouse_poll_buttons() && !pf_key_peek()) ;
    while (mouse_poll_buttons() || pf_key_peek()) ;
    gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
    ui_click_flush();
    g_draw_page ^= 1;
    g_ui_screen = old_screen;
}

#undef res_get
/* Examining a fixture of type fixture_type shows its picture: type 0x52 picture 1, 0x71 picture 2, 0x6e picture 8
   (and sets quest flag 0x53), 0x91 picture 9. */
void fixture_show_picture(int fixture_type)
{
    if (fixture_type == 0x52) ui_show_picture(1);
    if (fixture_type == 0x71) ui_show_picture(2);
    if (fixture_type == 0x6e) { ui_show_picture(8); quest_flag_set(0x53); }
    if (fixture_type == 0x91) ui_show_picture(9);
}

#define snd_sfx_queue ((void (*)(char *, int, int, int))snd_sfx_queue)
/* End-game scene after the last relic is picked up: the party turns step by step (10 degrees per frame) to face the
   exit and walks to column 0x17 and row 7, turns to 213 degrees, says a remark, time advances to hour 2, then the
   22-frame closing animation (picture 4 frames) plays; at frame 0x14 the party is moved to level 0x17 (column 9,
   row 0x3a, facing 180). The relic items 0x87, 0x88 and 0x74 are removed. Clock state is saved and restored
   around the scene. */
extern void snd_sfx_is_playing(void), sys_wait_ticks(unsigned, int);




extern unsigned g_time_of_day;


extern char *g_snd_base_ui, *g_res_base_hud;
void story_gather_relics_scene(void)
{
    int i;
    clock_state_push(0);
    view_render_frame();
    gfx_present_page();
    g_view_overlay_mode = 1;
    if (g_party_col > 0x17) {
        for (;;) {
            if (g_party_facing == 0x5a) break;
            if (g_party_facing >= 0x55 && g_party_facing <= 0x5f) g_party_facing = 0x5a;
            else {
                if (g_party_facing > 0x5a && g_party_facing < 0x10e) {
                    if (g_party_facing < 0x5a) g_party_facing = 0x5f;
                    else g_party_facing -= 10;
                } else {
                    if (g_party_facing > 0x50) g_party_facing = 0x5a;
                    else g_party_facing += 10;
                    if (g_party_facing >= 0x168) g_party_facing -= 0x168;
                }
            }
            view_render_frame();
            gfx_present_page();
        }
        g_party_x = 0x8000;
        while (g_party_col != 0x17) {
            g_party_col--;
            view_render_frame();
            gfx_present_page();
        }
    } else {
        for (;;) {
            if (g_party_facing == 0x10e) break;
            if (g_party_facing >= 0x109 && g_party_facing <= 0x113) g_party_facing = 0x10e;
            else {
                if (g_party_facing > 0x10e || g_party_facing < 0x5a) {
                    if (g_party_facing < 0x10e) g_party_facing = 0x113;
                    else g_party_facing -= 10;
                    if (g_party_facing < 0) g_party_facing += 0x168;
                } else {
                    if (g_party_facing > 0x109) g_party_facing = 0x113;
                    else g_party_facing += 10;
                }
            }
            view_render_frame();
            gfx_present_page();
        }
        g_party_x = 0x8000;
        while (g_party_col != 0x17) {
            g_party_col++;
            view_render_frame();
            gfx_present_page();
        }
    }
    if (g_party_row > 7) {
        for (;;) {
            if (g_party_facing == 0xb4) break;
            if (g_party_facing >= 0xaf && g_party_facing <= 0xb9) g_party_facing = 0xb4;
            else if (g_party_facing > 0xb4) {
                if (g_party_facing < 0xb4) g_party_facing = 0xb9;
                else g_party_facing -= 10;
            } else if (g_party_facing > 0xaa) g_party_facing = 0xb4;
            else {
                g_party_facing += 10;
            }
            view_render_frame();
            gfx_present_page();
        }
        g_party_y = 0x8000;
        while (g_party_row != 7) {
            g_party_row--;
            view_render_frame();
            gfx_present_page();
        }
    } else {
        for (;;) {
            if (g_party_facing == 0) break;
            if (g_party_facing >= 5 && g_party_facing <= 0x163) {
                if (g_party_facing > 0) {
                    if (g_party_facing < 10) goto snap0;
                    g_party_facing -= 10;
                } else {
                    if (g_party_facing > 0x159) g_party_facing = 0;
                    else g_party_facing += 10;
                    if (g_party_facing >= 0x168) goto snap0;
                }
            } else {
            snap0:
                g_party_facing = 0;
            }
            view_render_frame();
            gfx_present_page();
        }
        g_party_y = 0x8000;
        while (g_party_row != 7) {
            g_party_row++;
            view_render_frame();
            gfx_present_page();
        }
    }
    for (;;) {
        if (g_party_facing == 0xd5) break;
        if (g_party_facing < 0xd2 || g_party_facing > 0xdc) {
            if (g_party_facing >= 0xb4 && g_party_facing < 0xd5) {
                g_party_facing += 10;
                if (g_party_facing < 0xd2) goto next;
            } else {
                g_party_facing -= 10;
                if (g_party_facing < 0) g_party_facing += 0x168;
                if (g_party_facing > 0xdc) goto next;
            }
        }
        g_party_facing = 0xd5;
    next:
        view_render_frame();
        gfx_present_page();
    }
    story_party_remark(2, 0x21, 7, -1, -1, -1, -1, -1, -1);
    while (g_time_of_day >> 16 != 2) {
        g_time_of_day_hi++;
        sky_hourly_update();
        view_render_frame();
        gfx_present_page();
    }
    for (i = 0; i < 0x16; i++) {
        /* NOTE (original behaviour): snd_sfx_is_playing is used without a call, so the test is on the function's
           address and never true; the sound is never queued. */
        if (!snd_sfx_is_playing) snd_sfx_queue(g_snd_base_ui + 5, 0xff, 0, 1);
        sys_frame_mark();
        gfx_set_draw_page(((unsigned char)g_draw_page));
        gfx_draw_resource_picture(4, 0x20, (int)(g_res_base_hud + 0x67 + i), 0);
        hud_draw_view_frame();
        gfx_present_page();
        snd_sfx_flush_queue();
        sys_wait_ticks(9, 0);
        if (i == 0x14) {
            g_party_col = 9;
            g_party_row = 0x3a;
            g_party_facing = 0xb4;
            g_party_y = 0x8000;
            g_party_x = 0x8000;
            level_enter(0x17);
        }
    }
    party_remove_item(0x87);
    party_remove_item(0x88);
    party_remove_item(0x74);
    clock_state_pop();
    g_view_overlay_mode = 0;
}

#undef snd_sfx_queue
extern int interact_talk_npc(int monster, int sprite_kind); /* module prototype */
extern int interact_greet_npc(int monster, int sprite_kind); /* module prototype */
extern int view_sprite_screen_box(struct sprite_entry *entry, int min_scale); /* module prototype */
#include <string.h>
#include "world.h"
#define g_text_buf ((char *)g_text_buf)
#define DRAW_LIST_BYTES         0x2260  /* bytes of the sorted draw list of one page (400 entries of OBJECT_RECORD_SIZE) */
#define SPRITE_KIND_MONSTER     0       /* kind field of a draw list entry */
#define SPRITE_KIND_FIXTURE     1
#define SPRITE_KIND_FLOOR_ITEM  2
#define SPRITE_KIND_MISSILE     3
#define CLICK_MIN_SCALE         0x1e    /* sprites smaller than this scale level cannot be clicked */
#define ATTACK_MIN_SCALE        0x39    /* monsters farther than this scale level cannot be attacked by a click */
extern unsigned short g_view_draw_list;
#define g_draw_list0_order (*(unsigned short *)((char *)&g_view_draw_list + 10)) /* STANDIN: a name of its own in the original image, 10 bytes into g_view_draw_list */
#define g_floor_item0_type (*(unsigned short *)((char *)&g_floor_items + 14)) /* STANDIN: view, g_floor_items + 0xe */
#define g_fixture0_type (*(unsigned short *)((char *)&g_fixtures + 14)) /* STANDIN: view, g_fixtures + 0xe */
extern int g_draw_page, g_pending_story_event; extern unsigned short g_view_draw_count[], g_view_draw_list;

extern int party_has_item(short);

extern void hud_msg_post(char *);
extern char *str_int_to_dec(int);
#define ENTRY_WORD(entry, offset) (*(unsigned short *)((entry) + (offset)))
/* Mouse click at (x, y) with button flags fl (bit 0 = main button) on the 3D view. The draw list of the page that is
   on screen is scanned from the front (highest draw order) to the back for the first sprite whose box contains the
   click (missiles, non-clickable fixtures and too small sprites are skipped). A floor item is picked up
   (floor_item_take) and "You pick up <name> [+N]" is posted; completing the relic set 0x87 / 0x88 / 0x74 / 0xe9 starts
   the final scene, and pieces 0x61 / 0x62 with item 0x35 raise story event 0xf. A monster is talked to, greeted or,
   if hostile, in range and alive, attacked with the active hand (then the next hand becomes active). A fixture shows
   its picture. Returns 1 when the click was handled, 0 when no sprite took it. */
int interact_click_sprites(int x, int y, int fl)
{
    int rank, k, off, index, kind; unsigned item; char *entry;
    for (rank = g_view_draw_count[g_draw_page ^ 1] - 1; rank >= 0; rank--) {
        for (k = 0, off = 0; k < g_view_draw_count[g_draw_page ^ 1]; off += OBJECT_RECORD_SIZE, k++) {
            if (*(unsigned short *)((char *)&g_draw_list0_order + (g_draw_page ^ 1) * DRAW_LIST_BYTES + off) == rank) break;
        }
        entry = (char *)&g_view_draw_list + (g_draw_page ^ 1) * DRAW_LIST_BYTES + k * OBJECT_RECORD_SIZE;
        if (ENTRY_WORD(entry, 8) == SPRITE_KIND_MISSILE) continue;
        if (ENTRY_WORD(entry, 8) == SPRITE_KIND_FIXTURE && !fixture_type_is_clickable(*(unsigned short *)((char *)&g_fixture0_type + ENTRY_WORD(entry, 6) * OBJECT_RECORD_SIZE))) continue;
        if (!view_sprite_screen_box(entry, CLICK_MIN_SCALE)) continue;
        index = ENTRY_WORD(entry, 6);
        kind = ENTRY_WORD(entry, 8);
        if (ENTRY_WORD(entry, 0xe) > x || ENTRY_WORD(entry, 0x10) < x || ENTRY_WORD(entry, 0x12) > y || ENTRY_WORD(entry, 0x14) < y) continue;
        if (kind == SPRITE_KIND_FLOOR_ITEM && (fl & 1)) {
            item = *(unsigned short *)((char *)&g_floor_item0_type + index * OBJECT_RECORD_SIZE);
            floor_item_take(index);
            strcpy(g_text_buf, g_msg_you_pick_up);
            strcat(g_text_buf, ((char *)g_item_types) + item * ITEM_RECORD_SIZE);
            if (g_held_item_flag && ((char *)g_item_types)[item * ITEM_RECORD_SIZE + ITEM_BONUS_OFFSET]) {
                strcat(g_text_buf, " +");
                strcat(g_text_buf, str_int_to_dec((unsigned char)((char *)g_item_types)[item * ITEM_RECORD_SIZE + ITEM_BONUS_OFFSET]));
            }
            hud_msg_post(g_text_buf);
            if ((item == 0x87 && party_has_item(0x88) && party_has_item(0x74) && party_has_item(0xe9))
             || (item == 0x88 && party_has_item(0x87) && party_has_item(0x74) && party_has_item(0xe9))
             || (item == 0x74 && party_has_item(0x87) && party_has_item(0x88) && party_has_item(0xe9))
             || (item == 0xe9 && party_has_item(0x87) && party_has_item(0x88) && party_has_item(0x74))) story_gather_relics_scene();
            if (!quest_flag_test(0x8f) && item >= 0x61 && item <= 0x62 && party_has_item(0x35)) g_pending_story_event = 0xf;
            return 1;
        }
        if (ENTRY_WORD(entry, 8) == SPRITE_KIND_MONSTER) {
            k = *(unsigned short *)((char *)&g_monster0_type + ENTRY_WORD(entry, 6) * OBJECT_RECORD_SIZE);
            if (mon_type_is_talk_target(k) && (fl & 1)) return interact_talk_npc(index, kind);
            if (mon_type_is_bystander(k) && (fl & 1)) return interact_greet_npc(index, kind);
            if (!mon_type_is_hostile(k)) continue;
            if (*(int *)((char *)&(*(int *)&g_monster_flags) + ENTRY_WORD(entry, 6) * OBJECT_RECORD_SIZE) & MONSTER_DEAD) continue;
            if (((ENTRY_WORD(entry, 2) - 0x7d00) >> 3) < ATTACK_MIN_SCALE) continue;
            if ((fl & 1) && member_hand_usable(g_active_hand / 2, g_active_hand % 2) && member_hand_can_attack(g_active_hand / 2, g_active_hand % 2))
                item_use_hand(g_active_hand / 2, g_active_hand % 2, ENTRY_WORD(entry, 6));
            party_select_next_hand();
            return 1;
        }
        if (ENTRY_WORD(entry, 8) == SPRITE_KIND_FIXTURE) {
            fixture_show_picture(*(unsigned short *)((char *)&g_fixture0_type + ENTRY_WORD(entry, 6) * OBJECT_RECORD_SIZE));
            return 1;
        }
    }
    return 0;
}

#undef g_text_buf
#undef ENTRY_WORD
/* Texture hit test for a wall that is large on screen (scale size >= the tile count of the sine table). The wall
   column `column` of the view column table gives the wall texture (*out_wall_tex), the texture column
   (*out_tex_col, the stored value >> 6) and the map cell (*out_cell_col, *out_cell_row, from the cell index and the
   map width). The click row click_v is projected onto the wall of height 4 * size to find the texture row (0..127,
   *out_tex_row): the first row whose lower edge lies beyond the click. */
#include "world.h"

void interact_wall_hit_far(int size, int click_v, int column, int *out_wall_tex, int *out_tex_col, int *out_tex_row, int *out_cell_col, int *out_cell_row)
{
    struct view_column *rec; int k, span, base;
    rec = (struct view_column *)(column * 0x1c + (int)g_view_columns);
    *out_wall_tex = rec->tex_wall;
    *out_tex_col = rec->tex_col >> 6;
    *out_cell_col = rec->cell % B00075618_b1.width;
    *out_cell_row = rec->cell / B00075618_b1.width;
    span = size * 4;
    base = 0x84 - span / 2;
    base += span / 8;
    for (k = 0; k < 0x80; k++) {
        if (click_v < (span * k + 0x40) / 128 + base) {
            *out_tex_row = k;
            return;
        }
    }
}

extern void interact_toggle_step_mode(void); /* module prototype */
extern int door_try_toggle(int x, int y, unsigned char *door); /* module prototype */
extern int interact_click_lock(int tex_row, int tex_col, int wall_tex, unsigned char *lock); /* module prototype */
extern int interact_click_switch(int tex_row, int tex_col, unsigned wall_tex, struct map_object *sw); /* module prototype */
extern int interact_click_sprites(int x, int y, int fl); /* module prototype */
extern void interact_wall_hit_far(int size, int click_v, int column, int *out_wall_tex, int *out_tex_col, int *out_tex_row, int *out_cell_col, int *out_cell_row); /* module prototype */
struct click_box { short x0, y0, x1, y1; };
extern struct click_box g_click_boxes[];

extern short g_held_item; extern unsigned char g_held_item_flag, g_spellpanel_open[], g_spellpanel_open_1;




extern unsigned char *level_find_cell_object(int, int);



/* Mouse click at (x, y) with button flags fl while playing (the coordinates are in the game's rotated screen: y runs
   along the horizontal axis of the 3D view). The click is classified by the boxes of g_click_boxes: box 0 is the 3D
   view, boxes 1..16 are the HUD buttons of the four members (per member: hand 0 button, spell panel toggle, hand 1
   button, member panel), 17 / 18 the two spell panels, 19 the stepping mode button, 20 the rest of the screen
   (walk). In the 3D view: the other button (fl & 2) selects the next hand; a held item is thrown / dropped when the
   click is beyond x = 0xbc; otherwise sprites under the click take it (interact_click_sprites), then the wall
   object under the click: door (open / close), switch, lock (pick / unlock), or a picture. A click that hits
   nothing throws the held item; a click that was not consumed makes the party walk towards the click. */
void interact_click(int x, int y, int fl)
{
    int i, wall_size, wall_tex, tex_row, tex_col, miss, walk_click, cell_col, cell_row;
    unsigned char *object;
    walk_click = 1;
    miss = 0;
    for (i = 0; g_click_boxes[i].x0 != -1; i++)
        if (x >= g_click_boxes[i].x0 && x <= g_click_boxes[i].x1 && y >= g_click_boxes[i].y0 && y <= g_click_boxes[i].y1) break;
    switch (i) {
    case 0:
        if (fl & 2) party_select_next_hand();
        else if (g_held_item != -1 && x > 0xbc)
            floor_item_drop(y, g_held_item, g_held_item_flag, *(int *)&g_party_x, *(int *)&g_party_y, 1, 1);
        else {
            y -= 0x20;
            if (!interact_click_sprites(x, y, fl)) {
                wall_size = g_view_columns[y].height / 8;
                if (wall_size >= 0x2d) {
                    if (wall_size >= g_sintab_tile_count) interact_wall_hit_far(wall_size, x, y, &wall_tex, &tex_col, &tex_row, &cell_col, &cell_row);
                    else view_pick_wall_point(wall_size, x, y, &wall_tex, &tex_col, &tex_row, &cell_col, &cell_row);
                    object = level_find_cell_object(cell_col, cell_row);
                    if (object != 0 && tex_col >= 0) {
                        switch (*object) {
                        case MAP_OBJECT_DOOR: if (door_try_toggle(cell_col, cell_row, object)) walk_click = 0; break;
                        case MAP_OBJECT_SWITCH: if (interact_click_switch(tex_row, tex_col, wall_tex, object)) walk_click = 0; break;
                        case MAP_OBJECT_LOCK: if (interact_click_lock(tex_row, tex_col, wall_tex, object)) walk_click = 0; break;
                        case MAP_OBJECT_PICTURE: ui_show_picture(object[9]); break;
                        default: miss = 1; break;
                        }
                    } else miss = 1;
                } else miss = 1;
            } else walk_click = 0;
        }
        if (miss && g_held_item != -1) {
            thrown_item_throw(g_held_item, g_held_item_flag, y, -1);
            cursor_set_held_item(-1, 0);
            walk_click = 0;
        }
        if (walk_click) {
            mouse_begin_view_click();
            mouse_click_move(x, y);
        }
        break;
    case 1: case 5: case 9: case 13: hud_click_hand((i - 1) / 4, 0, fl); break;
    case 2: case 6: case 10: case 14: spellpanel_toggle((i - 2) / 4); break;
    case 3: case 7: case 11: case 15: hud_click_hand((i - 3) / 4, 1, fl); break;
    case 4: case 8: case 12: case 16: hud_click_member((i - 4) / 4, x, y, fl); break;
    case 17: if (g_spellpanel_open[0]) spellpanel_click(0, x, y); break;
    case 18: if (g_spellpanel_open_1) spellpanel_click(1, x, y); break;
    case 19: interact_toggle_step_mode(); break;
    case 20: mouse_click_move(x, y); break;
    }
}

extern void interact_click(int x, int y, int fl); /* module prototype */
/* The click event ring: ui_click_push queues (x, y, flags) of a click, ui_click_flush discards the queue and
   ui_click_dispatch hands the queued events to the handler of the current screen. */
#define CLICK_RING_SIZE 20
struct click_event { short x, y, flags; };
struct click_ring { unsigned char tail, head; struct click_event q[CLICK_RING_SIZE]; };
extern unsigned char g_ui_screen; extern struct click_ring g_click_queue;
#define ring_next(index) (((index) + 1) % CLICK_RING_SIZE) /* a macro, not a static function: in this one-file module the compiler would emit a static out of line; 10.0a C has no __inline */
/* Queues a click (x, y, flags) while the 3D view, the inventory or the automap is on screen; dropped when the ring
   is full. */
void ui_click_push(int x, int y, int flags)
{
    if (g_ui_screen == UI_SCREEN_VIEW || g_ui_screen == UI_SCREEN_INVENTORY || g_ui_screen == UI_SCREEN_AUTOMAP) {
        if (ring_next(g_click_queue.head) != g_click_queue.tail) {
            g_click_queue.q[g_click_queue.head].x = x;
            g_click_queue.q[g_click_queue.head].y = y;
            g_click_queue.q[g_click_queue.head].flags = flags;
            g_click_queue.head = ring_next(g_click_queue.head);
        }
    }
}

extern unsigned char g_ui_screen; extern struct click_ring g_click_queue;

/* Discards all queued clicks and clears the mouse toggle request and the cursor-busy flag. */
void ui_click_flush(void) { g_mouse_toggle_request = 0; g_cursor_busy = 0; g_click_queue.tail = g_click_queue.head; }

extern unsigned char g_ui_screen; extern struct click_ring g_click_queue;

extern short g_cursor_save_rects, g_cursor_save_rects_1, g_cursor_save_rects_2, g_cursor_save_rects_3;
/* Handles all queued clicks in order: polls for quit, resets the four saved cursor rectangles to -1 (invalid) and
   gives the click to the handler of the current screen (view: interact_click, inventory: inventory_panel_click,
   automap: automap_click). */
void ui_click_dispatch(void)
{
    int flags, x, y, slot, more; /* STANDIN: declaration order (x before y: the x / y load tie at the ring read, ESI for x as in the original) */
    do {
        sys_poll_quit();
        more = 0;
        if (g_click_queue.tail != g_click_queue.head) {
            slot = g_click_queue.tail;
            x = g_click_queue.q[slot].x;
            y = g_click_queue.q[slot].y;
            flags = g_click_queue.q[slot].flags;
            g_click_queue.tail = ring_next(slot);
            g_cursor_save_rects = -1;
            g_cursor_save_rects_1 = -1;
            g_cursor_save_rects_2 = -1;
            g_cursor_save_rects_3 = -1;
            more = 1;
            switch (g_ui_screen) {
            case UI_SCREEN_VIEW: interact_click(x, y, flags); break;
            case UI_SCREEN_INVENTORY: inventory_panel_click(x, y, flags); break;
            case UI_SCREEN_AUTOMAP: automap_click(x, y, flags); break;
            }
        }
    } while (more);
}

#undef ring_next

/* Initialised data of the module. */
char *g_msg_stepping_on = "Stepping Mode On";
char *g_msg_stepping_off = "Stepping Mode Off";
struct inventory_messages g_msg_inventory_full = { "NOT ENOUGH SPACE IN INVENTORY.", "You pick up " };
unsigned char g_ui_screen = 0;
unsigned char g_spellpanel_open[1] = { 0 };
unsigned char g_spellpanel_open_1 = 0;
unsigned char g_pad_5d683[1] = { 0x6e };   /* STANDIN: alignment filler: bytes between two names of the original image (the compiler's buffer contents) */
/* Click boxes (x0, y0, x1, y1) in game screen coordinates; the index is the case number of interact_click; ends with -1. */
struct click_box g_click_boxes[22] = {
    4, 0x20, 0x103, 0x11f,
    0x114, 4, 0x133, 0x13,
    0x114, 0x15, 0x133, 0x23,
    0x114, 0x25, 0x133, 0x34,
    0x138, 4, 0x187, 0x33,
    0x114, 0x39, 0x133, 0x48,
    0x114, 0x4a, 0x133, 0x58,
    0x114, 0x5a, 0x133, 0x69,
    0x138, 0x39, 0x187, 0x68,
    0x114, 0xd7, 0x133, 0xe6,
    0x114, 0xe8, 0x133, 0xf6,
    0x114, 0xf8, 0x133, 0x107,
    0x138, 0xd7, 0x187, 0x106,
    0x114, 0x10c, 0x133, 0x11b,
    0x114, 0x11d, 0x133, 0x12b,
    0x114, 0x12d, 0x133, 0x13c,
    0x138, 0x10c, 0x187, 0x13b,
    0x138, 0x34, 0x187, 0x38,
    0x138, 0x107, 0x187, 0x10b,
    0x113, 0x8c, 0x121, 0xb3,
    0x124, 0x7e, 0x187, 0xc3,
    -1, -1, -1, -1
};
/* Wall switch hit table: 6-byte entries (texture id, then the hit rectangle), ended by 0xffff. */
unsigned short g_switch_hit_table = 0x64;
unsigned char g_switch_hit_u0 = 0x1c;
unsigned char g_switch_hit_v0 = 0x1a;
unsigned char g_switch_hit_u1 = 0x27;
unsigned char g_switch_hit_v1 = 0x25;
unsigned char g_switch_hit_table_rest[102] = { 0xd1, 0, 0x10, 0x2d, 0x1a, 0x45, 0xd7, 0, 0, 0x54, 8, 0x68, 0x42, 1, 0x1c, 0x1a, 0x27, 0x25, 0x49, 1, 0x1c, 0x1a, 0x27, 0x25, 0x4d, 1, 0x1c, 0x1b, 0x25, 0x26, 0x53, 1, 0x1c, 0x1a, 0x27, 0x25, 0x55, 1, 4, 0x28, 0x10, 0x3c, 0x57, 1, 0x1c, 0x14, 0x26, 0x51, 0x69, 1, 0x1c, 0x4b, 0x26, 0x5f, 0x6b, 1, 0x1c, 0x1a, 0x27, 0x25, 0x7e, 1, 5, 0x40, 0xf, 0x58, 0x80, 1, 0x1c, 0x1a, 0x27, 0x25, 0x89, 1, 0x1c, 0x1a, 0x27, 0x3a, 0x8e, 1, 0, 0x4e, 0xa, 0x67, 0xbd, 1, 0x1d, 0x1d, 0x27, 0x45, 0x40, 2, 0x10, 0x46, 0x1c, 0x55, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };   /* no name in the sources */
/* Door sound table: (wall type, sound) pairs, DOOR_SOUND_ENTRIES of them. */
short g_door_sound_table[68] = {
    0x195, 0xe, 0x20, 0xf, 0x9c, 0xf, 0x119, 0x10, 0x130, 0x10, 0x2e, 0x11, 0x3c, 0x11, 0xb5, 0x11,
    0xb7, 0x11, 0xeb, 0x11, 0xf0, 0x11, 0x1cc, 0x11, 0x122, 0x11, 0x193, 0x11, 0x1c2, 0x11, 0x1c4, 0x11,
    0x1c6, 0x11, 0x1c8, 0x11, 0x1ca, 0x11, 0x134, 0x12, 0x167, 0x12, 0x1a2, 0x12, 0x24, 0x13, 0x83, 0x13,
    0x87, 0x13, 0xcf, 0x13, 0x109, 0x13, 0x10b, 0x13, 0x13f, 0x13, 0x191, 0x13, 0xb9, 0x15, 0xbb, 0x15,
    0xd5, 0x15, 0xfd, 0x15
};
/* Wall texture types that carry a lock, ended by -1. */
short g_lock_wall_types[24] = {
    0x14b, 0x14c, 0x152, 0x160, 0x161, 0x162, 0x163, 0x176, 0x177, 0x17a, 0x17b, 0x17c, 0x17d, 0x18c, 0x1a1, 0x1d6,
    0x1d7, 0x1d8, 0x1d9, 0x1da, 0x1db, 0x1dc, 0x1dd, -1
};
/* Switch sound table: (wall type, sound) pairs, SWITCH_SOUND_ENTRIES of them. */
short g_switch_sound_table = 0x64;
short g_switch_sound_table_e0 = 3;
unsigned char g_switch_sound_table_rest[64] = { 0xd7, 0, 3, 0, 0x42, 1, 3, 0, 0x49, 1, 3, 0, 0x4d, 1, 3, 0, 0x53, 1, 3, 0, 0x55, 1, 3, 0, 0x6b, 1, 3, 0, 0x80, 1, 3, 0, 0x8e, 1, 3, 0, 0xd1, 0, 4, 0, 0x69, 1, 4, 0, 0x40, 2, 4, 0, 0x57, 1, 5, 0, 0x7e, 1, 5, 0, 0x89, 1, 5, 0, 0xbd, 1, 5, 0 };   /* no name in the sources */
