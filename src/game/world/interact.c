/* @modular CODE2 */
#include "c2state.h"
#include "fixes.h"
#include "c2cine.h"
#include "c2lib.h"
#include "records.h"
/* @fragment CODE2:m307e8:2 */
#include "codes.h"
#include "c2amap.h"
#include "c2clock.h"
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
#include "c2svc.h"
#include "c2res.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
/* Interaction with the first-person view. Main entry points: interact_click (the click handler of the 3D view and the
   HUD, fed through the click ring by ui_click_push and drained by ui_click_dispatch), door_anim_step (door animation),
   door_try_toggle, interact_click_lock and interact_click_switch (doors, locks and wall switches), floor_item_take and
   floor_item_drop, interact_click_sprites (monsters, fixtures, floor items under the mouse), ui_show_picture and the
   end-game scene story_gather_relics_scene. The initialised data of the module closes the file. */
#include "story.h"
#define DOOR_PHASE_CLOSED       0       /* door animation phase: 0 closed ... 8 fully open */
#define DOOR_PHASE_OPEN         8
#define DOOR_STEP_OPENING       1       /* door animation step per tick: +1 opening, 0xff (-1) closing */
#define DOOR_STEP_CLOSING       0xff
#define DOOR_SOUND_ENTRIES      0x22    /* (wall type, sound) pairs of swt->door_sound */
#define DOOR_SOUND_DEFAULT      0xe     /* sound of a wall type that is not in the table */
#define SWITCH_SOUND_ENTRIES    0x11    /* (wall type, sound) pairs of swt->sound */
#define SWITCH_SOUND_DEFAULT    3
#define MAP_OBJECT_DOOR         1       /* kind byte of the objects level_find_cell_object returns */
#define MAP_OBJECT_SWITCH       2
#define MAP_OBJECT_LOCK         4
#define MAP_OBJECT_PICTURE      10
#define ITEM_THIEVES_TOOLS      0x32U   /* the unsigned constant keeps the original's reload of the held item */
#define LEVEL_SEED_PUZZLE       16
extern void move_step_vector(int *, int *, int, int);
/* Step vector for monster `monster`: one step in the direction given by its facing (3-bit field, 45 degree units)
   turned by `turn` eighths of a circle. The two results are stored through out_col / out_row; step_dist 0 asks
   move_step_vector for the unit step. */
void mon_grid_step_vector(int monster, int turn, int *out_row, int *out_col)
{
    int step_dist = 0;
    int angle = ((8 - gh->monsters[monster].face + 4 + turn) & 7) * 45;
    if (angle >= DEG_360) angle -= DEG_360;
    move_step_vector(out_col, out_row, step_dist, angle);
}

#include "world.h"

extern int mon_type_is_hostile(int); extern short move_can_stand_at(int, int, int); 
#define MON_FLAGS(mon) (*(int *)((*(char (*)[])&gh->monsters) + (mon) * OBJECT_RECORD_SIZE + 0xb))
#define MON_TYPE(mon) (*(unsigned short *)((*(char (*)[])&gh->monsters) + (mon) * OBJECT_RECORD_SIZE + 0xe))
#define MON_ROW(mon) (*(int *)((*(char (*)[])&gh->monsters) + (mon) * OBJECT_RECORD_SIZE))
#define MON_COL(mon) (*(int *)((*(char (*)[])&gh->monsters) + (mon) * OBJECT_RECORD_SIZE + 4))
struct monster_dir_bits { unsigned short lo : 3, dir : 3, hi : 10; };
#define MON_DIR(mon) (*(struct monster_dir_bits *)((*(char (*)[])&gh->monsters) + (mon) * OBJECT_RECORD_SIZE + 0x14))
/* Entering stepping mode: every hostile monster that is in play is centred on its cell (the fraction words of row and
   column become CELL_CENTRE) and its facing is rounded to a multiple of 90 degrees (bit 0 of the 45-degree
   direction is cleared). Then each of them whose cell is blocked tries one step in a random direction (rand picks
   one of 8) and, when that is blocked as well, is respawned on a random cell. */
void mon_snap_to_grid(void)
{
    int mon, row, col;
    for (mon = 0; mon < gd->level_header.n_monsters; mon++) {
        if (MON_FLAGS(mon) & MONSTER_ABSENT_0B) continue;
        if (!mon_type_is_hostile(MON_TYPE(mon))) continue;
        *(short *)((*(char (*)[])&gh->monsters) + mon * OBJECT_RECORD_SIZE) = (short)CELL_CENTRE;
        *(short *)((*(char (*)[])&gh->monsters) + mon * OBJECT_RECORD_SIZE + 4) = (short)CELL_CENTRE;
        MON_DIR(mon).dir &= 6;
    }
    for (mon = 0; mon < gd->level_header.n_monsters; mon++) {
        if (MON_FLAGS(mon) & MONSTER_ABSENT_0B) continue;
        if (!mon_type_is_hostile(MON_TYPE(mon))) continue;
        row = MON_ROW(mon);
        col = MON_COL(mon);
        if (move_can_stand_at(row, col, mon) == 0) {
            mon_grid_step_vector(mon, (unsigned)(rng_next() * 8) >> 15, &row, &col);
            row += MON_ROW(mon);
            col += MON_COL(mon);
            if (move_can_stand_at(row, col, mon) == 0) { mon_respawn_random_cell(mon); continue; }
        }
        MON_ROW(mon) = row;
        MON_COL(mon) = col;
    }
}

#undef MON_FLAGS
#undef MON_TYPE
#undef MON_ROW
#undef MON_COL
#undef MON_DIR
#define POS_CELL(pos) ((pos) >> 16)                            /* the cell of a 16.16 position */
#define POS_CENTRED(pos) (((pos) & ~0xffff) | CELL_CENTRE)      /* the same cell, at its centre */
#define POS_CELL_STEP 0x10000                                   /* one cell */
extern unsigned char g_opt_step_movement;   extern P32T(char) g_msg_stepping_on; extern P32T(char) g_msg_stepping_off;
/* Toggles stepping mode (cell-by-cell movement, option g_opt_step_movement) and posts the "Stepping Mode On/Off"
   message. Switching it on rounds the party facing to one of the four directions, centres the party on its cell
   and snaps the monsters to the grid (mon_snap_to_grid). */
void interact_toggle_step_mode(void)
{
    g_opt_step_movement ^= 1;
    if (g_opt_step_movement) {
        gvr->party_facing = (((gvr->party_facing / 45 + 1) % 8) / 2) * 90;
        gw->party_x = POS_CENTRED(gw->party_x);
        gw->party_y = POS_CENTRED(gw->party_y);
        mon_snap_to_grid();
    }
    if (g_opt_step_movement) hud_msg_post(P32_GET(g_msg_stepping_on));
    else hud_msg_post(P32_GET(g_msg_stepping_off));
}

#include <stdlib.h>
#include "world.h"
/* Plays the sound of door object `door` (10-byte object: +4 row, +5 column, +6 animation phase, +7 animation step).
   The sound depends on the wall texture type of the door's cell (swt->door_sound, default DOOR_SOUND_DEFAULT) and
   its volume falls off with the distance to the party: 8 of 64 per cell (the larger of the row and column
   distance), nothing is played beyond 8 cells. A door that sits at an end phase with a step pending uses the
   positional queue call, any other one the pan stub. */
void door_play_sound(unsigned char *door)
{
    int dist; int falloff; int delta[2]; int wall_type; int k; int volume; int sound;
    delta[0] = abs(door[4] - POS_CELL(gw->party_y));
    delta[1] = abs(door[5] - POS_CELL(gw->party_x));
    wall_type = door[5] + gd->level_header.width * door[4];
    wall_type = gd->level_header.wall_tex0[g->level_map[wall_type] & 0x3f];
    dist = delta[delta[1] > delta[0]];
    falloff = 0x40 - dist * 8;
    volume = ((unsigned short)falloff * 0xff + 0x20) / 0x40;
    if (falloff > 0) {
        sound = DOOR_SOUND_DEFAULT;
        for (k = 0; k < DOOR_SOUND_ENTRIES; k++) if (swt->door_sound[k].wall_type == wall_type) break;
        if (k != DOOR_SOUND_ENTRIES) sound = swt->door_sound[k].sound;
        if ((door[6] == DOOR_PHASE_CLOSED || door[6] == DOOR_PHASE_OPEN) && door[7]) {
            sound += gd->snd_base_world;
            snd_sfx_queue(sound, volume, 0, dist);
        } else snd_sfx_queue_pan_stub(gd->snd_base_world + sound, 0, volume);
    }
}

#include "world.h"
/* Per-tick door animation. g_level_col_doors[col] lists the 10-byte door objects of map column col (the list ends
   with a zero kind byte). Every door with a pending step (+7) advances its phase (+6) by it; reaching phase 0 (closed)
   or 8 (open) ends the motion and decrements g_doors_moving. When no door moves any more, every door that is not
   fully open is reset to phase 0. */
void door_anim_step(void)
{
    int col, off;
    unsigned char *door;
    if (!g_doors_moving) return;
    for (col = 0; col < gd->level_header.width; col++) {
        if (!P32_GET(g_level_col_doors[col])) continue;
        for (off = 0; P32_GET(g_level_col_doors[col])[off] != 0; off += 10) {
            door = P32_GET(g_level_col_doors[col]) + off;
            if (door[7]) {
                door[6] += door[7];
                if (door[6] == DOOR_PHASE_CLOSED || door[6] == DOOR_PHASE_OPEN) { g_doors_moving--; door[7] = 0; }
            }
        }
    }
    if (g_doors_moving == 0) {
        for (col = 0; col < gd->level_header.width; col++) {
            if (!P32_GET(g_level_col_doors[col])) continue;
            for (off = 0; P32_GET(g_level_col_doors[col])[off] != 0; off += 10) {
                door = P32_GET(g_level_col_doors[col]) + off;
                if (door[6] != DOOR_PHASE_OPEN) door[6] = DOOR_PHASE_CLOSED;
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
        pos_y.h.cell = y; pos_y.h.frac = (short)CELL_CENTRE;
        pos_x.h.cell = x; pos_x.h.frac = (short)CELL_CENTRE;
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

/* Finds the first party member who can act and has the thief class (CLASS_THIEF in any of the three class slots of a
   multi-class character). Stores the member index in *out_member and that class's level in *out_level; both -1 when
   there is no such member. */
void party_find_thief(int *out_member, int *out_level)
{
    int k, slot;
    struct party_member *member;
    for (k = 0; k < PARTY_SIZE; k++) {
        member = &g->party[k];
        if (member->status & MEMBER_CANNOT_ACT) continue;
        for (slot = 0; slot < 3; slot++) {
            if (member->cls[slot] == CLASS_THIEF) { *out_member = k; *out_level = member->level[slot]; return; }
        }
    }
    *out_member = -1;
    *out_level = -1;
}
extern int interact_lock_key_pickable(int lock_type); /* module prototype */
#include "dice.h"
 extern int item_container_holds(short, short); extern void cursor_set_held_item(short, unsigned char), script_run_trigger(int);
/* Click at (tex_row, tex_col) of the wall texture wall_tex, which carries the lock object `lock` (+1 flag bit 2 =
   still locked, +2 trigger script, +6 lock type). The click must hit the keyhole area of the texture (three textures
   have their own area, the others in swt->lock_wall_types share one). With thieves' tools in hand the lock is picked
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
        for (k = 0; swt->lock_wall_types[k] != -1; k++) {
            if (swt->lock_wall_types[k] == wall_tex) {
                if (tex_row < 0x1d || tex_row > 0x35 || tex_col < 0x1d) goto fail;
                if (tex_col > 0x28) return 0;
                break;
            }
        }
        if (swt->lock_wall_types[k] == -1) goto fail;
    }
use:
    if (pnt->cursor.held_item == ITEM_THIEVES_TOOLS) {
        if (interact_lock_key_pickable(lock[6])) {
            party_find_thief(&thief, &skill);
            if (thief != -1) {
                roll = dice_roll(1, 0x14, 0, 0);
                skill += 3;
                if (roll != 0x14 && roll >= skill) {
                    snd_sfx_queue(gd->snd_base_world + 6, 0xff, 1, 2);
                    script_run_trigger((signed char)lock[2]);
                    lock[1] &= 0xfb;
                } else if (dice_roll(1, 0x14, 0, 0) <= 2) {
                    cursor_set_held_item(-1, 0);
                    g_pending_story_event = 0x41;
                } else g_pending_story_event = 0x40;
            } else if (dice_roll(1, 0x14, 0, 0) <= 2) {
                cursor_set_held_item(-1, 0);
                g_pending_story_event = 0x41;
            } else g_pending_story_event = 0x40;
        } else g_pending_story_event = 0x3f;
        return 1;
    }
    if (pnt->cursor.held_item != -1) {
        if (item_container_holds(pnt->cursor.held_item, lock[6])) {
            snd_sfx_queue(gd->snd_base_world + 6, 0xff, 1, 2);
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
/* Click at (tex_row, tex_col) of the wall texture wall_tex, which carries the switch object `sw` (enabled flag,
   current position, trigger script). swt->hit has one 6-byte entry per switch texture (texture id, then the
   hit rectangle); the texture may be the entry's id or id + 1 (the two switch positions). A click inside the
   rectangle flips the switch position, plays the switch sound for the wall type of the object's cell
   (swt->sound, default SWITCH_SOUND_DEFAULT) and runs the object's trigger script. Returns 1 when the
   click hit the switch. */
int interact_click_switch(int tex_row, int tex_col, unsigned wall_tex, struct cell_object *sw)
{
    int k; int table_off; int j; int sound; int wall_type; int entry_off; unsigned entry_tex;
    if (!sw->enabled) goto fail;
#if FIX_B139
    for (k = 0, table_off = 0; (entry_tex = *(unsigned short *)((char *)swt->hit + table_off)) != 0xffff; table_off += 6, k++) {   /* FIX_B139 (docs/fixes.md) */
#else
    for (k = 0, table_off = 0; (entry_tex = *(unsigned short *)((char *)swt->hit + table_off)) != 0xffffffff; table_off += 6, k++) {
#endif
        if (wall_tex == entry_tex || wall_tex == entry_tex + 1) {
            entry_off = k * 6;
            if (tex_row < (&swt->hit[0].v0)[entry_off]) goto fail;
            if ((&swt->hit[0].v1)[entry_off] < tex_row) goto fail;
            if (tex_col < (&swt->hit[0].u0)[entry_off]) goto fail;
            if ((&swt->hit[0].u1)[entry_off] >= tex_col) break;
            goto fail;
        }
    }
#if FIX_B139
    if (swt->hit[k].tex == 0xffff) goto fail;           /* FIX_B139 */
#else
    if (swt->hit[k].tex == 0xffffffff) goto fail;       /* B139 (kept): a zero-extended word is never 0xffffffff (Open Watcom 2 -wx: "Comparison result always 0", the one warning of this file) */
#endif
    wall_type = sw->col + gd->level_header.width * sw->row;
    wall_type = gd->level_header.wall_tex0[g->level_map[wall_type] & 0x3f];
    sound = SWITCH_SOUND_DEFAULT;
    for (j = 0, table_off = 0; table_off < SWITCH_SOUND_ENTRIES * 4; j++, table_off += 4) {
        if (*(short *)((char *)swt->sound + table_off) == wall_type) break;
    }
    if (j != SWITCH_SOUND_ENTRIES) sound = swt->sound[j].sound;
    sw->position ^= 1;
    snd_sfx_queue(sound + gd->snd_base_world, 0xff, 1, 2);
    script_run_trigger(sw->script);
    return 1;
fail:
    return 0;
}

#include "world.h"
#include "records.h"
#define ITEM_TYPE(item) (&P32_GET(gw->item_types)[item])
/* Click on the panel of party member `member` at (click_x, click_y); flags bit 3 = the click carries the held item,
   bit 0 = plain click. With a spell panel open over this member the click goes to the panel. Holding an item and
   clicking: an arrow is put into the container in the member's quiver slot, a bullet into a kind-3 container (sling
   pouch) held in either hand, in the first free slot; anything else (and anything that did not fit) goes into the
   first free pack slot, or "not enough space in inventory" is posted. A plain click on a member who is still present
   opens the inventory screen. */
void hud_click_member(int member, int click_x, int click_y, int flags)
{
    int hand_item, k, slot_item, held, needs_pack_slot, hand_slot, panel;
    struct party_member *who = &g->party[member];
    struct container_type *bag;
    panel = member / 2;
    if (panel == 0 ? pnl->spellpanel_open[0] : pnl->spellpanel_open[1]) {    /* the panel over members 0 / 1 and over 2 / 3 */
        spellpanel_click(panel, click_x, click_y);
        return;
    }
    if (flags & 8) {
        held = pnt->cursor.held_item;
        if (held == -1) return;
        needs_pack_slot = 1;
        if (ITEM_TYPE(held)->cls == ITEM_CLASS_ARROW) {
            hand_item = who->inv[SLOT_KEY];
            if (hand_item != -1) {
                bag = &g_container_types[ITEM_TYPE(hand_item)->sub];
                for (k = 0; k < bag->capacity; k++) {
                    slot_item = P32_GET(bag->slots)[k];
                    if (slot_item == -1) {
                        P32_GET(bag->slots)[k] = pnt->cursor.held_item;
                        container_set_slot_identified(ITEM_TYPE(who->inv[SLOT_KEY])->sub, k, pnt->cursor.held_identified);
                        cursor_set_held_item(slot_item, 0);
                        needs_pack_slot = 0;
                        break;
                    }
                }
            }
        } else if (ITEM_TYPE(held)->cls == ITEM_CLASS_BULLET) {
            hand_slot = -1;
            hand_item = who->inv[SLOT_HAND0];
            if (hand_item != -1) {
                if (ITEM_TYPE(hand_item)->cls == ITEM_CLASS_CONTAINER && g_container_types[ITEM_TYPE(hand_item)->sub].kind == CONTAINER_KIND_BULLETS) hand_slot = 0;
                else hand_item = -1;
            }
            if (hand_item == -1) {
                hand_item = who->inv[SLOT_HAND1];
                if (hand_item != -1) {
                    if (ITEM_TYPE(hand_item)->cls == ITEM_CLASS_CONTAINER && g_container_types[ITEM_TYPE(hand_item)->sub].kind == CONTAINER_KIND_BULLETS) hand_slot = 1;
                    else hand_item = -1;
                }
            }
            if (hand_item != -1) {
                bag = &g_container_types[ITEM_TYPE(who->inv[SLOT_HAND0 + hand_slot])->sub];
                for (k = 0; k < bag->capacity; k++) {
                    slot_item = P32_GET(bag->slots)[k];
                    if (slot_item == -1) {
                        P32_GET(bag->slots)[k] = pnt->cursor.held_item;
                        container_set_slot_identified(ITEM_TYPE(who->inv[SLOT_HAND0 + hand_slot])->sub, k, pnt->cursor.held_identified);
                        cursor_set_held_item(slot_item, 0);
                        needs_pack_slot = 0;
                        break;
                    }
                }
            }
        }
        if (needs_pack_slot) {
            for (k = 0; k < PACK_SLOTS; k++)
                if (who->inv[k] == -1) {
                    who->inv[k] = pnt->cursor.held_item;
                    cursor_set_held_item(-1, 0);
                    break;
                }
            if (k == PACK_SLOTS) hud_msg_post(P32_GET(g_msg_inventory_full.inventory_full));
        }
    } else if (flags & 1) {
        if (!(who->status & MEMBER_GONE)) inventory_loop();
    }
}

#include "world.h"
/* Click on hand button `hand` (0 or 1) of party member `member`; flags bit 3 = the click carries the held item,
   bit 0 = plain click. Carrying an item: it is swapped with the item in the hand, unless that item (types 0x7e..0x86)
   is fixed there or the held item is a piece of worn gear (helm, armour, ring, amulet, gloves, cloak); the hand
   button and the other one are redrawn, the hand's ready time is reset and, for the off hand, the record of the
   member's open container is updated when it now holds a container. Plain click: use the item in the hand (only
   for a member who can act and whose hand is usable).
   NOTE (original behaviour): with nothing held (-1) the class of item record -1 is read (B140). */
void hud_click_hand(int member, int hand, int flags)
{
    int panel_x, item_class, old_item, held, held_identified, slot;
    struct party_member *who = &g->party[member];
    struct open_container *open;
    if (who->status & MEMBER_GONE) return;
    if (flags & 8) {
        panel_x = member % 2 * 0x35 + 4 + member / 2 * 0xd3;
        old_item = who->inv[SLOT_HAND0 + hand];
        if (old_item >= 0x7e && old_item <= 0x86) return;
        held = pnt->cursor.held_item;
        held_identified = pnt->cursor.held_identified;
        item_class = ITEM_TYPE(held)->cls;
        if (item_class == ITEM_CLASS_HELM || item_class == ITEM_CLASS_ARMOUR || item_class == ITEM_CLASS_CLOAK || item_class == ITEM_CLASS_AMULET || item_class == ITEM_CLASS_GLOVES || item_class == ITEM_CLASS_RING) return;
        gfx_set_draw_page(g_draw_page);
        slot = SLOT_HAND0 + hand;
        cursor_set_held_item(old_item, party_slot_identified(member, slot));
        who->inv[SLOT_HAND0 + hand] = held;
        party_set_slot_identified(member, slot, held_identified);
        who->hand_ready[hand] = 0;
        hud_draw_hand_button(member, hand, -1);
        hud_draw_hand_button(member, hand ^ 1, -1);
        gfx_page_copy_region(g_draw_page, 0x113, panel_x, 0x7d, 0x35);
        gfx_page_copy_region(g_draw_page, 0x113, panel_x + 0x21, 0x7d, 0x35);
        if (hand == 1) {
            open = &g_open_container[member];
            if (open->kind != -1) {
                open->kind = -1;
                open->type = -1;
                open->state = -1;
                open->item = -1;
            }
            if (ITEM_TYPE(held)->cls == ITEM_CLASS_CONTAINER) {
                open->kind = g_container_types[ITEM_TYPE(held)->sub].kind;
                open->type = ITEM_TYPE(held)->sub;
                open->state = 3;
                open->item = held;
            }
        }
    } else if (flags & 1) {
        if (!(who->status & MEMBER_CANNOT_ACT) && member_hand_usable(member, hand)) item_use_hand(member, hand, -1);
    }
}

#undef ITEM_TYPE
#include "world.h"
#include <string.h>
extern int item_is_elven_chain(int), quest_flag_test(int);
/* Picks up floor item `index`: it becomes the held item (with its identified flag), is cut out of the floor item
   list, and picking up certain items raises a story event (g_pending_story_event): the pieces 0x61..0x64 with item
   0x35 in the party (0xf), 0x49 (0x25), 0x9e (0x36), 0x5f (0x37), 0x8b (0x38), elven chain mail other than 0x5f
   (0x39), 0xa7..0xc9 (0x3a), 0x77 (0x3c), 0x75 (0x29) and 0x74 with quest flag 0x51 (0x2f). The list count is a
   member of the level header. */
void floor_item_take(int index)
{
    struct placed_object *item = &g->floor_items[index];
    cursor_set_held_item(item->type, item->identified);
    memmove(item, item + 1, (gd->level_header.n_floor_items - 1 - index) * sizeof *item);
    gd->level_header.n_floor_items--;
    if (pnt->cursor.held_item >= 0x61 && pnt->cursor.held_item <= 0x64 && party_has_item(0x35)) g_pending_story_event = 0xf;
    if (pnt->cursor.held_item == 0x49) g_pending_story_event = 0x25;
    if (pnt->cursor.held_item == 0x9e) g_pending_story_event = 0x36;
    if (pnt->cursor.held_item == 0x5f) g_pending_story_event = 0x37;
    if (pnt->cursor.held_item == 0x8b) g_pending_story_event = 0x38;
    if (item_is_elven_chain(pnt->cursor.held_item) && pnt->cursor.held_item != 0x5f) g_pending_story_event = 0x39;
    if (pnt->cursor.held_item >= 0xa7 && pnt->cursor.held_item <= 0xc9) g_pending_story_event = 0x3a;
    if (pnt->cursor.held_item == 0x77) g_pending_story_event = 0x3c;
    if (pnt->cursor.held_item == 0x75) g_pending_story_event = 0x29;
    if (pnt->cursor.held_item == 0x74 && quest_flag_test(0x51)) g_pending_story_event = 0x2f;
}



#include "world.h"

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
    for (i = 0; i < gd->level_header.n_floor_items; i++) {
        if (g->floor_items[i].type == ITEM_PUZZLE_MARKER) {
            for (k = 0; k < 4; k++) {
                if (POS_CELL(g->floor_items[i].col) == goal_cells[k * 2] && POS_CELL(g->floor_items[i].row) == goal_cells[k * 2 + 1]) {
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

#undef OBJ
#include "world.h"
extern short move_can_stand_at(int, int, int);
extern unsigned char g_opt_step_movement;
/* Puts a new floor item of type item_type on the floor list. The position (origin_col, origin_row; 16.16) is either
   the origin itself or, for a thrown item, the point 1.5 cells away along the view direction through screen column
   screen_col (the party facing minus one degree per three columns off the centre column 0xa0); in stepping mode it
   is centred on the cell. A thrown item that would land on a blocked spot drops at the origin instead. When the list
   is full the oldest entry is discarded. The item's cell index, identified flag and type are recorded; redraw
   clears the held item of the cursor. Dropping a puzzle marker re-checks the seed puzzle. */
void floor_item_drop(int screen_col, int item_type, int identified, int origin_col, int origin_row, int thrown, int redraw)
{
    int angle, pos[2], cell, count;   /* pos[0] column, pos[1] row (16.16) */
    struct placed_object *item;
    if (thrown) {
        angle = gvr->party_facing - (screen_col - 0xa0) / 3;
        if (angle < 0) angle += DEG_360;
        if (angle >= DEG_360) angle -= DEG_360;
        move_step_vector(&pos[0], &pos[1], 0x18000, angle);
        pos[1] += origin_row;
        pos[0] += origin_col;
    } else {
        pos[1] = origin_row;
        pos[0] = origin_col;
    }
    if (g_opt_step_movement) {
        pos[1] = POS_CENTRED(pos[1]);
        pos[0] = POS_CENTRED(pos[0]);
    }
    cell = POS_CELL(pos[1]) * gd->level_header.width + POS_CELL(pos[0]);
    if (move_can_stand_at(pos[1], pos[0], 0x190) == 0) {
        pos[1] = origin_row;
        pos[0] = origin_col;
        cell = POS_CELL(pos[1]) * gd->level_header.width + POS_CELL(pos[0]);
    }
    count = gd->level_header.n_floor_items;
    if (count == FLOOR_ITEM_MAX) {
        memmove(&g->floor_items[0], &g->floor_items[1], (FLOOR_ITEM_MAX - 1) * sizeof g->floor_items[0]);
        count = FLOOR_ITEM_MAX - 1;
    }
    /* NOTE (original behaviour): with the list full the new item is written at 299 but the count still goes up,
       to 301 (B144) */
    item = &g->floor_items[count];
    item->type = item_type;
    item->row = pos[1];
    item->col = pos[0];
    item->cell = cell;
    item->face = 0;                     /* bits 3-8 of the word +0x14 (face, frame) cleared */
    item->frame = 0;
    item->identified = identified;
#if FIX_B144
    gd->level_header.n_floor_items = count + 1;         /* FIX_B144 (docs/fixes.md): 300 at most */
#else
    gd->level_header.n_floor_items++;
#endif
    if (redraw) cursor_set_held_item(-1, 0);
    if (item_type == ITEM_PUZZLE_MARKER) story_check_seed_puzzle();
}

extern int mon_type_is_talk_target(int); extern void dialogue_start_encounter(int);
/* Click on monster `monster` (sprite kind sprite_kind, 0 = monster): when it is a monster type one can talk to,
   starts its dialogue encounter (type 0x52: encounter 0x25, otherwise type - 0x22). Returns 1 when a dialogue
   started. */
int interact_talk_npc(int monster, int sprite_kind)
{
    if (sprite_kind == 0 && mon_type_is_talk_target(gh->monsters[monster].type)) {
        if (gh->monsters[monster].type == 0x52) dialogue_start_encounter(0x25);
        else dialogue_start_encounter(gh->monsters[monster].type - 0x22);
        return 1;
    }
    return 0;
}

extern int mon_type_is_bystander(int); extern void story_party_remark(int, int, int, int, int, int, int, int, int);
/* Click on monster `monster` (sprite kind sprite_kind, 0 = monster) that is a bystander type: the party says the
   remark that belongs to the type (types 0x48, 0x49, 0x4a, 0x4d, 0x4f; story_party_remark string 0x34, 0x33, 0x31,
   0x32, 0x35 spoken by any member). Returns 1 when a remark was made. */
int interact_greet_npc(int monster, int sprite_kind)
{
    int spoke = 0;
    if (sprite_kind == 0 && mon_type_is_bystander(gh->monsters[monster].type)) {
        switch (gh->monsters[monster].type) {
        case 0x48: spoke = 1; story_party_remark(-1, 0x21, 0x34, -1, -1, -1, -1, -1, -1); break;
        case 0x49: spoke = 1; story_party_remark(-1, 0x21, 0x33, -1, -1, -1, -1, -1, -1); break;
        case 0x4a: spoke = 1; story_party_remark(-1, 0x21, 0x31, -1, -1, -1, -1, -1, -1); break;
        case 0x4d: spoke = 1; story_party_remark(-1, 0x21, 0x32, -1, -1, -1, -1, -1, -1); break;
        case 0x4f: spoke = 1; story_party_remark(-1, 0x21, 0x35, -1, -1, -1, -1, -1, -1); break;
        }
    }
    return spoke;
}

/* view_sprite_screen_box: src/engine/view/sprbox.c (lane 4.M1) */

extern void hud_draw_view_frame(void), gfx_page_show(int);

extern unsigned char g_mouse_toggle_request; extern int g_draw_page; extern short g_cursor_busy;
/* Shows picture resource `picture_id` centred on the screen (picture 4 also gets its caption, string 0x36f; a 256 x
   256 picture gets the view frame), switches the UI to the picture screen meanwhile and waits for a click or key
   (first for the buttons to be released, last for them to be released again). Afterwards the other page is shown
   with the held item and the click ring is flushed. */
void ui_show_picture(int picture_id)
{
    struct eng_event ev;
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
    while (!mouse_poll_buttons() && !eng_next_event(&ev, ENG_EVENT_PEEK)) ;
    while (mouse_poll_buttons() || eng_next_event(&ev, ENG_EVENT_PEEK)) ;
    gfx_page_show_with_item(g_draw_page, pnt->cursor.held_item, pnt->cursor.held_identified);
    ui_click_flush();
    g_draw_page ^= 1;
    g_ui_screen = old_screen;
}

/* Examining a fixture of type fixture_type shows its picture: type 0x52 picture 1, 0x71 picture 2, 0x6e picture 8
   (and sets quest flag 0x53), 0x91 picture 9. */
void fixture_show_picture(int fixture_type)
{
    if (fixture_type == 0x52) ui_show_picture(1);
    if (fixture_type == 0x71) ui_show_picture(2);
    if (fixture_type == 0x6e) { ui_show_picture(8); quest_flag_set(0x53); }
    if (fixture_type == 0x91) ui_show_picture(9);
}

/* End-game scene after the last relic is picked up: the party turns step by step (10 degrees per frame) to face the
   exit and walks to column 0x17 and row 7, turns to 213 degrees, says a remark, time advances to hour 2, then the
   22-frame closing animation (picture 4 frames) plays; at frame 0x14 the party is moved to level 0x17 (column 9,
   row 0x3a, facing 180). The relic items 0x87, 0x88 and 0x74 are removed. Clock state is saved and restored
   around the scene. */
void story_gather_relics_scene(void)
{
    int i;
    clock_state_push(0);
    world_step_and_render();
    gfx_present_page();
    g_view_overlay_mode = 1;
    if (POS_CELL(gw->party_x) > 0x17) {
        for (;;) {
            if (gvr->party_facing == 0x5a) break;
            if (gvr->party_facing >= 0x55 && gvr->party_facing <= 0x5f) gvr->party_facing = 0x5a;
            else {
                if (gvr->party_facing > 0x5a && gvr->party_facing < 0x10e) {
                    if (gvr->party_facing < 0x5a) gvr->party_facing = 0x5f;
                    else gvr->party_facing -= 10;
                } else {
                    if (gvr->party_facing > 0x50) gvr->party_facing = 0x5a;
                    else gvr->party_facing += 10;
                    if (gvr->party_facing >= 0x168) gvr->party_facing -= 0x168;
                }
            }
            world_step_and_render();
            gfx_present_page();
        }
        gw->party_x = POS_CENTRED(gw->party_x);
        while (POS_CELL(gw->party_x) != 0x17) {
            gw->party_x -= POS_CELL_STEP;
            world_step_and_render();
            gfx_present_page();
        }
    } else {
        for (;;) {
            if (gvr->party_facing == 0x10e) break;
            if (gvr->party_facing >= 0x109 && gvr->party_facing <= 0x113) gvr->party_facing = 0x10e;
            else {
                if (gvr->party_facing > 0x10e || gvr->party_facing < 0x5a) {
                    if (gvr->party_facing < 0x10e) gvr->party_facing = 0x113;
                    else gvr->party_facing -= 10;
                    if (gvr->party_facing < 0) gvr->party_facing += 0x168;
                } else {
                    if (gvr->party_facing > 0x109) gvr->party_facing = 0x113;
                    else gvr->party_facing += 10;
                }
            }
            world_step_and_render();
            gfx_present_page();
        }
        gw->party_x = POS_CENTRED(gw->party_x);
        while (POS_CELL(gw->party_x) != 0x17) {
            gw->party_x += POS_CELL_STEP;
            world_step_and_render();
            gfx_present_page();
        }
    }
    if (POS_CELL(gw->party_y) > 7) {
        for (;;) {
            if (gvr->party_facing == 0xb4) break;
            if (gvr->party_facing >= 0xaf && gvr->party_facing <= 0xb9) gvr->party_facing = 0xb4;
            else if (gvr->party_facing > 0xb4) {
                if (gvr->party_facing < 0xb4) gvr->party_facing = 0xb9;
                else gvr->party_facing -= 10;
            } else if (gvr->party_facing > 0xaa) gvr->party_facing = 0xb4;
            else {
                gvr->party_facing += 10;
            }
            world_step_and_render();
            gfx_present_page();
        }
        gw->party_y = POS_CENTRED(gw->party_y);
        while (POS_CELL(gw->party_y) != 7) {
            gw->party_y -= POS_CELL_STEP;
            world_step_and_render();
            gfx_present_page();
        }
    } else {
        for (;;) {
            if (gvr->party_facing == 0) break;
            if (gvr->party_facing >= 5 && gvr->party_facing <= 0x163) {
                if (gvr->party_facing > 0) {
                    if (gvr->party_facing < 10) goto snap0;
                    gvr->party_facing -= 10;
                } else {
                    if (gvr->party_facing > 0x159) gvr->party_facing = 0;
                    else gvr->party_facing += 10;
                    if (gvr->party_facing >= 0x168) goto snap0;
                }
            } else {
            snap0:
                gvr->party_facing = 0;
            }
            world_step_and_render();
            gfx_present_page();
        }
        gw->party_y = POS_CENTRED(gw->party_y);
        while (POS_CELL(gw->party_y) != 7) {
            gw->party_y += POS_CELL_STEP;
            world_step_and_render();
            gfx_present_page();
        }
    }
    for (;;) {
        if (gvr->party_facing == 0xd5) break;
        if (gvr->party_facing < 0xd2 || gvr->party_facing > 0xdc) {
            if (gvr->party_facing >= 0xb4 && gvr->party_facing < 0xd5) {
                gvr->party_facing += 10;
                if (gvr->party_facing < 0xd2) goto next;
            } else {
                gvr->party_facing -= 10;
                if (gvr->party_facing < 0) gvr->party_facing += 0x168;
                if (gvr->party_facing > 0xdc) goto next;
            }
        }
        gvr->party_facing = 0xd5;
    next:
        world_step_and_render();
        gfx_present_page();
    }
    story_party_remark(2, 0x21, 7, -1, -1, -1, -1, -1, -1);
    while (gvr->time_of_day >> 16 != 2) {
        gvr->time_of_day += 0x10000;   /* the next hour (the hour is the high word) */
        sky_hourly_update();
        world_step_and_render();
        gfx_present_page();
    }
    for (i = 0; i < 0x16; i++) {
        /* NOTE (original behaviour): snd_sfx_is_playing is used without a call, so the test is on the function's
           address and never true; the sound is never queued. */
        if (!snd_sfx_is_playing) snd_sfx_queue(gd->snd_base_ui + 5, 0xff, 0, 1);
        clock_frame_mark();
        gfx_set_draw_page(((unsigned char)g_draw_page));
        gfx_draw_resource_picture(4, 0x20, gd->res_base_hud + 0x67 + i, 0);
        hud_draw_view_frame();
        gfx_present_page();
        snd_sfx_flush_queue();
        clock_wait_ticks(9, 0);
        if (i == 0x14) {
            gvr->party_facing = 0xb4;
            gw->party_y = (0x3a << 16) | CELL_CENTRE;
            gw->party_x = (9 << 16) | CELL_CENTRE;
            level_enter(0x17);
        }
    }
    party_remove_item(0x87);
    party_remove_item(0x88);
    party_remove_item(0x74);
    clock_state_pop();
    g_view_overlay_mode = 0;
}

extern int interact_talk_npc(int monster, int sprite_kind); /* module prototype */
extern int interact_greet_npc(int monster, int sprite_kind); /* module prototype */
#include <string.h>
#include "world.h"
#define CLICK_MIN_SCALE         0x1e    /* sprites smaller than this scale level cannot be clicked */
#define ATTACK_MIN_SCALE        0x39    /* monsters farther than this scale level cannot be attacked by a click */
extern int g_draw_page;
/* Mouse click at (x, y) with button flags fl (bit 0 = main button) on the 3D view. The draw list of the page that is
   on screen is scanned from the front (highest draw order) to the back for the first sprite whose box contains the
   click (missiles, non-clickable fixtures and too small sprites are skipped). A floor item is picked up
   (floor_item_take) and "You pick up <name> [+N]" is posted; completing the relic set 0x87 / 0x88 / 0x74 / 0xe9 starts
   the final scene, and pieces 0x61 / 0x62 with item 0x35 raise story event 0xf. A monster is talked to, greeted or,
   if hostile, in range and alive, attacked with the active hand (then the next hand becomes active). A fixture shows
   its picture. Returns 1 when the click was handled, 0 when no sprite took it.
   NOTE (original behaviour): a draw order with no entry selects entry `count`, one past the list; the box is
   compared unsigned, so a box that starts left of column 0 cannot be clicked (B141). */
int interact_click_sprites(int x, int y, int fl)
{
    int rank, k, index, kind, type, page, count; unsigned item;
    struct draw_entry *entry;
    page = SHOWN_PAGE;             /* the page on screen */
    count = g_view_draw_count[page];
    for (rank = count - 1; rank >= 0; rank--) {
        for (k = 0; k < count; k++) {
            if (g_view_draw_list[page][k].order == rank) break;
        }
        entry = &g_view_draw_list[page][k];
        if (entry->kind == SPRITE_KIND_MISSILE) continue;
        if (entry->kind == SPRITE_KIND_FIXTURE && !fixture_type_is_clickable(gw->fixtures[entry->index].type)) continue;
        if (!view_sprite_screen_box(entry, CLICK_MIN_SCALE)) continue;
        index = entry->index;
        kind = entry->kind;
        if (entry->top > x || entry->bottom < x || entry->left > y || entry->right < y) continue;
        if (kind == SPRITE_KIND_FLOOR_ITEM && (fl & 1)) {
            item = g->floor_items[index].type;
            floor_item_take(index);
            strcpy(g_text_buf, P32_GET(g_msg_inventory_full.you_pick_up));
            strcat(g_text_buf, P32_GET(gw->item_types)[item].name);
            if (pnt->cursor.held_identified && P32_GET(gw->item_types)[item].enchantment) {
                strcat(g_text_buf, " +");
                strcat(g_text_buf, str_int_to_dec(P32_GET(gw->item_types)[item].enchantment));
            }
            hud_msg_post(g_text_buf);
            if ((item == 0x87 && party_has_item(0x88) && party_has_item(0x74) && party_has_item(0xe9))
             || (item == 0x88 && party_has_item(0x87) && party_has_item(0x74) && party_has_item(0xe9))
             || (item == 0x74 && party_has_item(0x87) && party_has_item(0x88) && party_has_item(0xe9))
             || (item == 0xe9 && party_has_item(0x87) && party_has_item(0x88) && party_has_item(0x74))) story_gather_relics_scene();
            if (!quest_flag_test(0x8f) && item >= 0x61 && item <= 0x62 && party_has_item(0x35)) g_pending_story_event = 0xf;
            return 1;
        }
        if (entry->kind == SPRITE_KIND_MONSTER) {
            type = gh->monsters[entry->index].type;
            if (mon_type_is_talk_target(type) && (fl & 1)) return interact_talk_npc(index, kind);
            if (mon_type_is_bystander(type) && (fl & 1)) return interact_greet_npc(index, kind);
            if (!mon_type_is_hostile(type)) continue;
            if (gh->monsters[entry->index].absent) continue;
            if (((entry->distance - 0x7d00) >> 3) < ATTACK_MIN_SCALE) continue;
            if ((fl & 1) && member_hand_usable(g_active_hand / 2, g_active_hand % 2) && member_hand_can_attack(g_active_hand / 2, g_active_hand % 2))
                item_use_hand(g_active_hand / 2, g_active_hand % 2, entry->index);
            party_select_next_hand();
            return 1;
        }
        if (entry->kind == SPRITE_KIND_FIXTURE) {
            fixture_show_picture(gw->fixtures[entry->index].type);
            return 1;
        }
    }
    return 0;
}

/* Texture hit test for a wall that is large on screen (scale size >= the tile count of the sine table). The wall
   column `column` of the view column table gives the wall texture (*out_wall_tex), the texture column
   (*out_tex_col, the stored value >> 6) and the map cell (*out_cell_col, *out_cell_row, from the cell index and the
   map width). The click row click_v is projected onto the wall of height 4 * size to find the texture row (0..127,
   *out_tex_row): the first row whose lower edge lies beyond the click. */
#include "world.h"

void interact_wall_hit_far(int size, int click_v, int column, int *out_wall_tex, int *out_tex_col, int *out_tex_row, int *out_cell_col, int *out_cell_row)
{
    struct view_column *rec; int k, span, base;
    rec = &CAST_COLUMN(column);
    *out_wall_tex = rec->tex_wall;
    *out_tex_col = rec->tex_col >> 6;
    *out_cell_col = rec->cell % gd->level_header.width;
    *out_cell_row = rec->cell / gd->level_header.width;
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
extern int interact_click_lock(int tex_row, int tex_col, int wall_tex, unsigned char *lock); /* module prototype */
extern int interact_click_sprites(int x, int y, int fl); /* module prototype */
extern void interact_wall_hit_far(int size, int click_v, int column, int *out_wall_tex, int *out_tex_col, int *out_tex_row, int *out_cell_col, int *out_cell_row); /* module prototype */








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
        else if (pnt->cursor.held_item != -1 && x > 0xbc)
            floor_item_drop(y, pnt->cursor.held_item, pnt->cursor.held_identified, gw->party_x, gw->party_y, 1, 1);
        else {
            y -= 0x20;
            if (!interact_click_sprites(x, y, fl)) {
                wall_size = CAST_COLUMN(y).height / 8;
                if (wall_size >= 0x2d) {
                    if (wall_size >= g_sintab_tile_count) interact_wall_hit_far(wall_size, x, y, &wall_tex, &tex_col, &tex_row, &cell_col, &cell_row);
                    else view_pick_wall_point(wall_size, x, y, &wall_tex, &tex_col, &tex_row, &cell_col, &cell_row);
                    object = level_find_cell_object(cell_col, cell_row);
                    if (object != 0 && tex_col >= 0) {
                        switch (*object) {
                        case MAP_OBJECT_DOOR: if (door_try_toggle(cell_col, cell_row, object)) walk_click = 0; break;
                        case MAP_OBJECT_SWITCH: if (interact_click_switch(tex_row, tex_col, wall_tex, (struct cell_object *)object)) walk_click = 0; break;
                        case MAP_OBJECT_LOCK: if (interact_click_lock(tex_row, tex_col, wall_tex, object)) walk_click = 0; break;
                        case MAP_OBJECT_PICTURE: ui_show_picture(object[9]); break;
                        default: miss = 1; break;
                        }
                    } else miss = 1;
                } else miss = 1;
            } else walk_click = 0;
        }
        if (miss && pnt->cursor.held_item != -1) {
            thrown_item_throw(pnt->cursor.held_item, pnt->cursor.held_identified, y, -1);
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
    case 17: if (pnl->spellpanel_open[0]) spellpanel_click(0, x, y); break;
    case 18: if (pnl->spellpanel_open[1]) spellpanel_click(1, x, y); break;
    case 19: interact_toggle_step_mode(); break;
    case 20: mouse_click_move(x, y); break;
    }
}

extern void interact_click(int x, int y, int fl); /* module prototype */
/* The click event ring: ui_click_push queues (x, y, flags) of a click, ui_click_flush discards the queue and
   ui_click_dispatch hands the queued events to the handler of the current screen. */
#define ring_next(index) (((index) + 1) % CLICK_RING_SIZE) /* a macro, not a static function: in this one-file module the compiler would emit a static out of line; 10.0a C has no __inline */
/* ui_click_push: src/engine/input/clickq.c (lane 4.M1) */


/* Discards all queued clicks and clears the mouse toggle request and the cursor-busy flag. */
#if FIX_B1123
void ui_click_flush(void) { input_drain(); g_mouse_toggle_request = 0; g_cursor_busy = 0; g_click_queue.tail = g_click_queue.head; }   /* FIX_B1123: the recorded clicks are queued (and discarded) first */
#else
void ui_click_flush(void) { g_mouse_toggle_request = 0; g_cursor_busy = 0; g_click_queue.tail = g_click_queue.head; }
#endif


/* Handles all queued clicks in order: polls for quit, resets the first saved cursor rectangle to -1 (invalid) and
   gives the click to the handler of the current screen (view: interact_click, inventory: inventory_panel_click,
   automap: automap_click). */
void ui_click_dispatch(void)
{
    int slot, x, y, flags, more;
    do {
        sys_poll_quit();
        more = 0;
        if (g_click_queue.tail != g_click_queue.head) {
            slot = g_click_queue.tail;
            x = g_click_queue.q[slot].x;
            y = g_click_queue.q[slot].y;
            flags = g_click_queue.q[slot].flags;
            g_click_queue.tail = ring_next(slot);
            pnt->save_rects[0].x = -1;
            pnt->save_rects[0].y = -1;
            pnt->save_rects[0].w = -1;
            pnt->save_rects[0].h = -1;
            more = 1;
            switch (g_ui_screen) {
            case UI_SCREEN_VIEW: interact_click(x, y, flags); break;
            case UI_SCREEN_INVENTORY: inventory_panel_click(x, y, flags); break;
            case UI_SCREEN_AUTOMAP: automap_click(x, y, flags); break;
            }
        }
    } while (more);
}

#if FIX_B1131 && !defined(__WATCOMC__)
/* ------------------------------------------------------------------------------------------------------------------
   FIX_B1131 (docs/fixes.md "B1131"; lane 6.J, docs/gamepad.md 6): interact and pick up from the game pad.

   The focus.  A focus candidate is a thing the game's own click in the 3D view acts on from where the party stands:
   the real click (interact_click) at the candidate's point would take it.  Sprites (interact_click_sprites' scan of the
   draw list on screen, from the front): a floor item, a monster one talks to or that greets (the cursor test's shape 1,
   view_target_at_cursor's 2), a clickable fixture (shape 1 too) - each big enough to be clicked (CLICK_MIN_SCALE), at a
   point where no sprite in front of it takes the click first (a hostile monster in front would be attacked: hostile
   monsters are never candidates and block the points behind them); walls (interact_click's wall branch: a wall column
   at least 0x2d high, the cell's object): a door that reacts (door_try_toggle's flags), an enabled switch at a point of
   its hit rectangle, a locked lock at a point of its keyhole, a picture - at a point no sprite takes and above row 0xbc
   (below it a click with a carried item drops the item).  The candidate list is made from the frame just drawn, before
   it is shown (pad_focus_mark: its draw list is the one on screen when A is pressed); the focus is the candidate
   nearest the view's centre (the distance with a column counted twice: the picture's columns are twice as wide as its
   rows are high), unless LB / RB chose one (stepping through the candidates ordered by column, then row, with wrap):
   then that one while it stays a candidate - LB / RB step only with the marker on (lane 6.R: unseen stepping told what
   the picture does not).  Lane 6.R (the owner: "only when aimed"): a switch or a door is a candidate only when it is
   aimed at - a point of its hit area (a switch's hit rectangle, a door's leaf) in a view column within the user's
   setting pad-aim (default 28) of the view's two middle columns; its point is then searched from the middle column
   outwards inside that band.  Nothing in a switch's or a door's data tells one that the wall's picture hides from one
   it shows (switches on stone-like textures, doors drawn with the textures of plain walls), so the rule holds for all
   of them; it makes A find them as the mouse does, by pointing at them.  The other kinds keep the rule above.  While the cursor is hidden for the pad and the user's setting pad-marker
   is 1 (lane 6.Q: by default 0 - the marker gave secret buttons away, docs/gamepad.md 6), the focus is marked with the
   game's "something to click" cursor shape (shape 1) drawn centred on its point in the 3D view; the focus itself, A,
   LB / RB and the chooser are the same with the marker or without it.

   A.  Tap (released before `hold` steps): the game's left click at the focus point (pad_click: what ui_click_dispatch
   does for a click of the view - interact_click -, without the original's walk towards a click that nothing took).  A
   floor item: first the member who takes it - the one chosen last (member 0 at the start) and then the next ones (who
   is there and alive) with room by the game's put-away rule (pad_room: hud_click_member with a carried item - arrows to
   the quiver, sling stones to a pouch in hand, anything else and what did not fit to the first free pack slot); nobody:
   the game's "NOT ENOUGH SPACE IN INVENTORY." and the item stays on the floor.  Then the click picks it up (the
   original's message, story events) and the item goes from the cursor to that member by hud_click_member (flag 8);
   the message line says who took it.  Hold A on a floor item: the portraits are highlighted (pad_overlay_describe) and
   a member's direction chooses who takes it (the next tap's first choice too); A or B released without a direction
   cancels.  A lock: the party's fitting key (item_container_holds on every inventory slot: a key or a key ring that
   holds it), else the thief's tools, else any key or key ring (the game's "wrong key"), each carried as the mouse
   would carry it - taken from its slot onto the cursor, the keyhole clicked, put back into the same slot with its
   identified flag (the tools may break: then they are gone, as in the original); no key and no tools: a message.
   With an item carried on the cursor (the mouse left it there), A first puts it away by the same rule and does
   nothing else.  Everything the click does - the rules, sounds, story events, messages - is the original's. */
#include "padui.h"
#include "c2spell.h"                       /* lane 6.L: g_cast_no_monsters */
#include "c2rules.h"                       /* lane 6.L: spell_monster_at_click */
#include "pfcodes.h"                        /* CURSOR_WIDTH, CURSOR_HEIGHT */
#define PADK_ITEM       1
#define PADK_TALK       2
#define PADK_FIXTURE    3
#define PADK_DOOR       4
#define PADK_SWITCH     5
#define PADK_LOCK       6
#define PADK_PICTURE    7
#define PAD_CANDS       32
#define PAD_VIEW_ROW0   4                   /* the 3D view's click box (g_click_boxes[0]) */
#define PAD_VIEW_ROW1   0x103
#define PAD_VIEW_COL0   0x20
#define PAD_CARRY_ROW   0xbc                /* interact_click drops a carried item clicked below this row */
#define PAD_CENTRE_ROW  0x84                /* the view's centre */
#define PAD_CENTRE_COL  0xa0
#define PAD_AIM_COL0    0x7f                /* lane 6.R: the view's two middle columns (view columns 0 .. 0xff) */
#define PAD_AIM_COL1    0x80
struct pad_cand { int kind, id, row, col; unsigned char *object; };
static struct pad_cand pad_cands[PAD_CANDS];
static int pad_ncand = -1;                  /* -1: no list yet */
static int pad_focus_kind, pad_focus_id = -1, pad_focus_manual;
int g_pad_focus = -1;                       /* the index of the focus in the list, -1 none (the tests read it) */
int g_pad_last_member;                      /* the member who takes a tapped item first */
int g_pad_marker;                           /* lane 6.Q: the user's setting pad-marker - 1: the focus is marked (default 0) */
unsigned g_pad_marks_drawn;                 /* lane 6.Q: the markers drawn since the start (the tests read it) */
int g_pad_aim = 28;                         /* lane 6.R: the user's setting pad-aim - the aim's tolerance in view columns (the
                                               default of include/pf_pad.h PF_PAD_AIM: the game includes no platform header) */
extern int g_pad_cursor_hidden;

/* the draw-list entry that interact_click_sprites would act on for a left click at (x, y) - row, view column - on the
   list of `page` (-1: no sprite takes it); a copy of its scan without its side effects (it writes the boxes into the
   list: here a copy of the entry is measured) */
static int pad_sprite_at(int page, int x, int y)
{
    int rank, k, count, type; struct draw_entry e;
    count = g_view_draw_count[page];
    for (rank = count - 1; rank >= 0; rank--) {
        for (k = 0; k < count; k++) if (g_view_draw_list[page][k].order == rank) break;
        if (k >= 400) continue;             /* a full list without the rank: the original reads behind the list (B141) */
        e = g_view_draw_list[page][k];      /* k == count when no entry has the rank: the original reads that one too (B141) */
        if (e.kind == SPRITE_KIND_MISSILE) continue;
        if (e.kind == SPRITE_KIND_FIXTURE && !fixture_type_is_clickable(gw->fixtures[e.index].type)) continue;
        if (!view_sprite_screen_box(&e, CLICK_MIN_SCALE)) continue;
        if (e.top > x || e.bottom < x || e.left > y || e.right < y) continue;
        if (e.kind == SPRITE_KIND_FLOOR_ITEM) return k;
        if (e.kind == SPRITE_KIND_MONSTER) {
            type = gh->monsters[e.index].type;
            if (mon_type_is_talk_target(type) || mon_type_is_bystander(type)) return k;
            if (!mon_type_is_hostile(type)) continue;
            if (gh->monsters[e.index].absent) continue;
            if (((e.distance - 0x7d00) >> 3) < ATTACK_MIN_SCALE) continue;
            return k;                       /* a hostile monster in reach: the click attacks it */
        }
        if (e.kind == SPRITE_KIND_FIXTURE) return k;
    }
    return -1;
}

/* the texture point of a click at (x, y) - row, view column - on a wall column of height class size, as
   interact_click finds it; 0 when the click hits no texture row */
static int pad_wall_point(int size, int x, int y, int *tex, int *tex_col, int *tex_row, int *cell_col, int *cell_row)
{
    *tex_row = -1;
    if (size >= g_sintab_tile_count) interact_wall_hit_far(size, x, y, tex, tex_col, tex_row, cell_col, cell_row);
    else view_pick_wall_point(size, x, y, tex, tex_col, tex_row, cell_col, cell_row);
    return *tex_row >= 0 && *tex_row < 0x80;
}
/* interact_click_switch's hit test without its effects (the table's end is its 0xffff: see B139) */
static int pad_switch_hit(int tex_row, int tex_col, unsigned wall_tex)
{
    int k;
    for (k = 0; swt->hit[k].tex != 0xffff; k++)
        if (wall_tex == swt->hit[k].tex || wall_tex == swt->hit[k].tex + 1u)
            return tex_row >= swt->hit[k].v0 && tex_row <= swt->hit[k].v1 && tex_col >= swt->hit[k].u0 && tex_col <= swt->hit[k].u1;
    return 0;
}
/* interact_click_lock's keyhole test without its effects */
static int pad_lock_hit(int tex_row, int tex_col, int wall_tex)
{
    int k;
    if (wall_tex == 0x15b) return tex_row >= 0x12 && tex_row <= 0x33 && tex_col >= 0x15 && tex_col <= 0x29;
    if (wall_tex == 0x182) return tex_row >= 0x26 && tex_row <= 0x42 && tex_col >= 0x17 && tex_col <= 0x29;
    if (wall_tex == 0x18b) return tex_row >= 0x1c && tex_row <= 0x35 && tex_col >= 0x19 && tex_col <= 0x29;
    for (k = 0; swt->lock_wall_types[k] != -1; k++)
        if (swt->lock_wall_types[k] == wall_tex) return tex_row >= 0x1d && tex_row <= 0x35 && tex_col >= 0x1d && tex_col <= 0x28;
    return 0;
}
/* the kind of focus candidate a wall object is (0: none - a door that does not react, a disabled switch, an open lock) */
static int pad_object_kind(unsigned char *object)
{
    switch (*object) {
    case MAP_OBJECT_DOOR: return (*(int *)(object + 1) & 4) && !(*(int *)(object + 1) & 0x40) ? PADK_DOOR : 0;
    case MAP_OBJECT_SWITCH: return ((struct cell_object *)object)->enabled ? PADK_SWITCH : 0;
    case MAP_OBJECT_LOCK: return *(int *)object & 0x400 ? PADK_LOCK : 0;
    case MAP_OBJECT_PICTURE: return PADK_PICTURE;
    }
    return 0;
}
static int pad_add(int kind, int id, int row, int col, unsigned char *object)
{
    if (pad_ncand >= PAD_CANDS) return 0;
    pad_cands[pad_ncand].kind = kind; pad_cands[pad_ncand].id = id; pad_cands[pad_ncand].object = object;
    pad_cands[pad_ncand].row = row; pad_cands[pad_ncand].col = col;   /* screen coordinates */
    pad_ncand++;
    return 1;
}
/* lane 6.R, the aim (pure): the view columns *c0 .. *c1 where a wall object is seen, cut to the aimed band - the columns
   within tol (< 0 as 0) of the view's two middle columns 0x7f, 0x80; returns -1 (the columns left as they were) when
   none of them is aimed, else the column of the cut range nearest the view's middle (0x7f when both middle columns are
   in it) */
int pad_aim_cut(int *c0, int *c1, int tol)
{
    int a = *c0, b = *c1;
    if (tol < 0) tol = 0;
    if (a < PAD_AIM_COL0 - tol) a = PAD_AIM_COL0 - tol;
    if (b > PAD_AIM_COL1 + tol) b = PAD_AIM_COL1 + tol;
    if (a > b) return -1;
    *c0 = a; *c1 = b;
    if (b < PAD_AIM_COL0) return b;
    if (a > PAD_AIM_COL0) return a;
    return PAD_AIM_COL0;
}
/* a wall object seen in view columns c0 .. c1: its point, searched from the middle column and the centre row outwards
   (lane 6.R: a switch or a door only in the aimed band, from the view's middle column outwards) */
static void pad_wall_cand(int page, unsigned char *object, int kind, int c0, int c1)
{
    int mid = (c0 + c1) / 2, dc, dr, c, x, size, tex, tc, tr, cc, cr, sides;
    if (kind == PADK_SWITCH || kind == PADK_DOOR) {
        if ((mid = pad_aim_cut(&c0, &c1, g_pad_aim)) < 0) return;
    }
    for (dc = 0; dc <= c1 - c0; dc++) {
        for (sides = 0; sides < 2; sides++) {
            c = sides ? mid - dc : mid + dc;
            if ((sides && !dc) || c < c0 || c > c1) continue;
            size = CAST_COLUMN(c).height / 8;
            if (size < 0x2d) continue;
            for (dr = 0; dr <= PAD_CENTRE_ROW; dr++) {
                for (x = PAD_CENTRE_ROW - dr; x <= PAD_CENTRE_ROW + dr; x += dr ? 2 * dr : 1) {
                    if (x < PAD_VIEW_ROW0 || x > PAD_CARRY_ROW) continue;
                    if (!pad_wall_point(size, x, c, &tex, &tc, &tr, &cc, &cr) || tc < 0) continue;
                    if (level_find_cell_object(cc, cr) != object) continue;
                    if (kind == PADK_SWITCH && !pad_switch_hit(tr, tc, tex)) continue;
                    if (kind == PADK_LOCK && !pad_lock_hit(tr, tc, tex)) continue;
                    if (pad_sprite_at(page, x, c) >= 0) continue;
                    pad_add(kind, cr * gd->level_header.width + cc, x, c + PAD_VIEW_COL0, object);
                    return;
                }
            }
        }
    }
}

/* the candidates of the frame whose draw list is `page`'s and whose cast is the current one */
static void pad_collect(int page)
{
    int k, kind, type, x, y, gx, gy, ny, nx, sx, sy; struct draw_entry e; unsigned char *seen[PAD_CANDS], *object; int c0[PAD_CANDS], c1[PAD_CANDS], ko[PAD_CANDS], nseen = 0, c, j, size, tex, tc, tr, cc, cr;
    pad_ncand = 0;
    if (g_ui_screen != UI_SCREEN_VIEW) return;
    for (k = 0; k < g_view_draw_count[page]; k++) {
        e = g_view_draw_list[page][k];
        kind = 0;
        if (e.kind == SPRITE_KIND_FLOOR_ITEM) kind = PADK_ITEM;
        else if (e.kind == SPRITE_KIND_MONSTER) {
            type = gh->monsters[e.index].type;
            if (mon_type_is_talk_target(type) || mon_type_is_bystander(type)) kind = PADK_TALK;
        } else if (e.kind == SPRITE_KIND_FIXTURE && fixture_type_is_clickable(gw->fixtures[e.index].type)) kind = PADK_FIXTURE;
        if (!kind || !view_sprite_screen_box(&e, CLICK_MIN_SCALE)) continue;
        /* the box's centre first, then a grid over the box (6 x 6) */
        for (j = -1; j < 36; j++) {
            if (j < 0) { x = (e.top + e.bottom) / 2; y = (e.left + e.right) / 2; }
            else {
                gx = j / 6; gy = j % 6; ny = e.right - e.left; nx = e.bottom - e.top;
                x = e.top + (2 * gx + 1) * nx / 12; y = e.left + (2 * gy + 1) * ny / 12;
            }
            sx = x; sy = y;
            if (sx < PAD_VIEW_ROW0 || sx > PAD_VIEW_ROW1 || sy < 0 || sy > 0xff) continue;
            if (pad_sprite_at(page, sx, sy) == k) { pad_add(kind, e.kind * 1000 + e.index, sx, sy + PAD_VIEW_COL0, 0); break; }
        }
    }
    for (c = 0; c < 0x100; c++) {           /* the wall objects, with the columns they are seen in */
        size = CAST_COLUMN(c).height / 8;
        if (size < 0x2d) continue;
        pad_wall_point(size, PAD_CENTRE_ROW, c, &tex, &tc, &tr, &cc, &cr);    /* the column's cell (whatever the row) */
        object = level_find_cell_object(cc, cr);
        if (!object || !(kind = pad_object_kind(object))) continue;
        for (j = 0; j < nseen && seen[j] != object; j++) ;
        if (j == nseen) { if (nseen == PAD_CANDS) continue; seen[nseen] = object; c0[nseen] = c1[nseen] = c; ko[nseen] = kind; nseen++; }
        else c1[j] = c;
    }
    for (j = 0; j < nseen; j++) pad_wall_cand(page, seen[j], ko[j], c0[j], c1[j]);
}

/* The focus rule (pure): n candidates at (cols[k], rows[k]) in screen coordinates; cur the current focus or -1;
   step 0 keep (or, cur -1, the one nearest the view's centre: the distance with a column counted twice, the first of
   equals), -1 the next one to the left, 1 the next one to the right in the order by column, then row, then index -
   with wrap.  Returns the new focus, -1 when n is 0. */
int pad_focus_pick(const int *cols, const int *rows, int n, int cur, int step)
{
    int k, best = -1, bd = 0, d, dc, dr, before;
    if (n <= 0) return -1;
    if (cur < 0 || cur >= n) {
        for (k = 0; k < n; k++) {
            dc = 2 * (cols[k] - PAD_CENTRE_COL); dr = rows[k] - PAD_CENTRE_ROW; d = dc * dc + dr * dr;
            if (best < 0 || d < bd) { best = k; bd = d; }
        }
        if (!step) return best;
        cur = best;
    }
    if (!step) return cur;
#define PAD_BEFORE(a, b) (cols[a] < cols[b] || (cols[a] == cols[b] && (rows[a] < rows[b] || (rows[a] == rows[b] && (a) < (b)))))
    best = -1;
    for (k = 0; k < n; k++) {               /* the nearest in the order on that side */
        if (k == cur) continue;
        before = PAD_BEFORE(k, cur);
        if (step < 0 ? !before : before) continue;
        if (best < 0 || (step < 0 ? PAD_BEFORE(best, k) : PAD_BEFORE(k, best))) best = k;
    }
    if (best >= 0) return best;
    for (k = 0; k < n; k++)                 /* none: wrap to the far end */
        if (best < 0 || (step < 0 ? PAD_BEFORE(best, k) : PAD_BEFORE(k, best))) best = k;
#undef PAD_BEFORE
    return best;
}

/* the focus on the current list: the one chosen before while it is a candidate, else the nearest the centre */
static void pad_focus_refresh(int step)
{
    int k, cur = -1, cols[PAD_CANDS], rows[PAD_CANDS];
    for (k = 0; k < pad_ncand; k++) {
        cols[k] = pad_cands[k].col; rows[k] = pad_cands[k].row;
        if (pad_focus_manual && pad_cands[k].kind == pad_focus_kind && pad_cands[k].id == pad_focus_id) cur = k;
    }
    if (!g_pad_marker) cur = -1;            /* lane 6.R: no stepped focus without the marker */
    if (cur < 0) pad_focus_manual = 0;
    g_pad_focus = pad_focus_pick(cols, rows, pad_ncand, cur, step);
    if (step && g_pad_focus >= 0) pad_focus_manual = 1;
    if (g_pad_focus >= 0) { pad_focus_kind = pad_cands[g_pad_focus].kind; pad_focus_id = pad_cands[g_pad_focus].id; }
    else { pad_focus_kind = 0; pad_focus_id = -1; }
}

/* candidate k of the list as out[0..3] = kind (PADK_*), id, screen row, screen column; returns the number of candidates
   (for the tests) */
int pad_cand_get(int k, int *out)
{
    if (k >= 0 && k < pad_ncand) { out[0] = pad_cands[k].kind; out[1] = pad_cands[k].id; out[2] = pad_cands[k].row; out[3] = pad_cands[k].col; }
    return pad_ncand < 0 ? 0 : pad_ncand;
}

/* the focus marker: the cursor's shape 1 centred on the focus point, clipped to the 3D view, on `page` - only with the
   setting pad-marker 1 (lane 6.Q) */
void pad_focus_draw(int page)
{
    int clip[4], lx, ly, lw, lh;
    if (!g_pad_marker || !g_pad_cursor_hidden || g_pad_focus < 0 || g_pad_focus >= pad_ncand || !pnt->cursor.enabled) return;
    g_pad_marks_drawn++;
    lx = vid->last_clip.x; ly = vid->last_clip.y; lw = vid->last_clip.w; lh = vid->last_clip.h;
    gfx_get_clip(clip);
    gfx_set_clip(PAD_VIEW_ROW0, PAD_VIEW_COL0, PAD_VIEW_ROW1, 0x11f);
    pagestack_push(page);
    gfx_draw_image_clipped(1, pad_cands[g_pad_focus].row - CURSOR_WIDTH / 2, pad_cands[g_pad_focus].col - CURSOR_HEIGHT / 2, pnt->shapes);
    pagestack_pop();
    gfx_set_clip(clip[0], clip[2], clip[1], clip[3]);
    vid->last_clip.x = lx; vid->last_clip.y = ly; vid->last_clip.w = lw; vid->last_clip.h = lh;
}
/* The main loop, after the step's frame is drawn and before it is shown (its draw list will be the one on screen):
   the candidates, the focus, the marker.  Returns the number of candidates. */
int pad_focus_mark(int page)
{
    pad_collect(page);
    pad_focus_refresh(0);
    pad_focus_draw(page);
    return pad_ncand;
}

/* The buttons' state machine (pure but for st: four ints the caller keeps, 0 at the start - the steps the interact
   button is held (-1: held, its press used up), the chooser open, the bits of the last step).  bits: this step's
   PADUI_* bits; hold: the steps that make a hold (< 1: 1); item: the focus is a floor item.  Returns PAD_ACT_*, the
   member chosen in *member. */
#define PAD_ACT_NONE    0
#define PAD_ACT_TAP     1                   /* interact with the focus (released before a hold, or held on no item) */
#define PAD_ACT_PREV    2
#define PAD_ACT_NEXT    3
#define PAD_ACT_CHOOSE  4                   /* the chooser opens (the portraits lit) */
#define PAD_ACT_MEMBER  5                   /* the chooser's member chosen: *member */
#define PAD_ACT_CANCEL  6                   /* the chooser closed without a choice */
int pad_ui_map(int *st, unsigned bits, int hold, int item, int *member)
{
    unsigned pressed = bits & ~(unsigned)st[2]; int k, act = PAD_ACT_NONE;
    if (hold < 1) hold = 1;
    st[2] = (int)bits;
    if (st[1]) {                            /* the chooser is open */
        for (k = 0; k < 4; k++)
            if (pressed & PADUI_MEMBER(k)) { *member = k; st[1] = 0; st[0] = (bits & PADUI_INTERACT) ? -1 : 0; return PAD_ACT_MEMBER; }
        if (!(bits & PADUI_INTERACT) || (pressed & PADUI_CANCEL)) { st[1] = 0; st[0] = (bits & PADUI_INTERACT) ? -1 : 0; return PAD_ACT_CANCEL; }
        return PAD_ACT_NONE;
    }
    if (bits & PADUI_INTERACT) {
        if (st[0] >= 0 && ++st[0] >= hold && item) { st[1] = 1; st[0] = -1; return PAD_ACT_CHOOSE; }
    } else {
        if (st[0] > 0) act = PAD_ACT_TAP;
        st[0] = 0;
        if (act) return act;
    }
    if (pressed & PADUI_PREV) return PAD_ACT_PREV;
    if (pressed & PADUI_NEXT) return PAD_ACT_NEXT;
    return PAD_ACT_NONE;
}

/* 1 when member m can take item `item` by the game's put-away rule (hud_click_member with a carried item: an arrow
   into the container of the quiver slot, a stone into a pouch held in either hand, else - and when that is full - the
   first free pack slot) */
int pad_room(int m, int item)
{
    struct party_member *who = &g->party[m]; struct container_type *bag; int hand, k, slot;
    if (who->status & MEMBER_GONE) return 0;
    if (P32_GET(gw->item_types)[item].cls == ITEM_CLASS_ARROW && who->inv[SLOT_KEY] != -1) {
        bag = &g_container_types[P32_GET(gw->item_types)[who->inv[SLOT_KEY]].sub];   /* as the original: the slot's item's sub */
        for (k = 0; k < bag->capacity; k++) if (P32_GET(bag->slots)[k] == -1) return 1;
    } else if (P32_GET(gw->item_types)[item].cls == ITEM_CLASS_BULLET) {
        for (slot = SLOT_HAND0; slot <= SLOT_HAND1; slot++) {
            hand = who->inv[slot];
            if (hand != -1 && P32_GET(gw->item_types)[hand].cls == ITEM_CLASS_CONTAINER && g_container_types[P32_GET(gw->item_types)[hand].sub].kind == CONTAINER_KIND_BULLETS) {
                bag = &g_container_types[P32_GET(gw->item_types)[hand].sub];
                for (k = 0; k < bag->capacity; k++) if (P32_GET(bag->slots)[k] == -1) return 1;
                break;                      /* the first pouch in hand is the one the rule fills */
            }
        }
    }
    for (k = 0; k < PACK_SLOTS; k++) if (who->inv[k] == -1) return 1;
    return 0;
}
/* who takes item `item`: member `want` (>= 0, the chooser's) if there and with room, else (want -1) the last one and the
   next ones who are there, alive and have room; -1 nobody */
static int pad_taker(int item, int want)
{
    int k, m;
    if (want >= 0) return pad_room(want, item) ? want : -1;
    for (k = 0; k < PARTY_SIZE; k++) {
        m = (g_pad_last_member + k) % PARTY_SIZE;
        if (g->party[m].status >= MEMBER_DEAD) continue;
        if (pad_room(m, item)) return m;
    }
    return -1;
}
/* the carried item to member m by the put-away rule (hud_click_member, flag 8: a portrait clicked with a carried item;
   a spell panel open over the member would take that click, so it is closed for the call and opened again); returns 1
   when the cursor is empty afterwards */
static int pad_stow(int m)
{
    unsigned char open = pnl->spellpanel_open[m / 2];
    pnl->spellpanel_open[m / 2] = 0;
    hud_click_member(m, 0, 0, 8);
    pnl->spellpanel_open[m / 2] = open;
    return pnt->cursor.held_item == -1;
}
/* "NAME takes ITEM [+N]" on the message line (the original's "You pick up ITEM [+N]" with the member's name) */
static void pad_took_message(int m, int item, int identified)
{
    strcpy(g_text_buf, g->party[m].name);
    strcat(g_text_buf, " takes ");
    strcat(g_text_buf, P32_GET(gw->item_types)[item].name);
    if (identified && P32_GET(gw->item_types)[item].enchantment) {
        strcat(g_text_buf, " +");
        strcat(g_text_buf, str_int_to_dec(P32_GET(gw->item_types)[item].enchantment));
    }
    hud_msg_post(g_text_buf);
}

/* the game's left click at screen (row, col), as ui_click_dispatch hands one to the view (interact_click), but without
   the walk that the original starts when nothing took the click (the movement intent, the held view zone and the speed
   limits as they were) */
static void pad_click(int row, int col)
{
    int a = gd->move_intent_a, b = gd->move_intent_b, k; short zone = g_view_zone_active, lim[6];
    for (k = 0; k < 6; k++) lim[k] = (&g_move_limit)[k];
    pnt->save_rects[0].x = -1; pnt->save_rects[0].y = -1; pnt->save_rects[0].w = -1; pnt->save_rects[0].h = -1;
    interact_click(row, col, 1);
    if (g_view_zone_active != zone) {
        g_view_zone_active = zone; gd->move_intent_a = a; gd->move_intent_b = b;
        for (k = 0; k < 6; k++) (&g_move_limit)[k] = lim[k];
    }
}

/* the carried item (the mouse's) put away: to the first member with room; 1 done */
static int pad_put_away_carried(void)
{
    int item = pnt->cursor.held_item, ident = pnt->cursor.held_identified, m = pad_taker(item, -1);
    if (m < 0) { hud_msg_post(P32_GET(g_msg_inventory_full.inventory_full)); return 0; }
    if (!pad_stow(m)) return 0;
    pad_took_message(m, item, ident);
    return 1;
}

/* pick up the focused floor item for member `want` (-1: the tap's choice); returns 1 when a member took it */
static int pad_take(const struct pad_cand *c, int want)
{
    int index = c->id % 1000, item, ident, m, row, col;
    if (index >= gd->level_header.n_floor_items) return 0;
    item = g->floor_items[index].type;
    m = pad_taker(item, want);
    if (m < 0) { hud_msg_post(P32_GET(g_msg_inventory_full.inventory_full)); return 0; }
    row = g->floor_items[index].row; col = g->floor_items[index].col;
    pad_click(c->row, c->col);
    if (pnt->cursor.held_item == -1) return 0;
    item = pnt->cursor.held_item; ident = pnt->cursor.held_identified;
    if (want >= 0) g_pad_last_member = want;
    if (pad_stow(m)) { pad_took_message(m, item, ident); return 1; }
    /* not taken after all (the put-away rule disagreed with pad_room): back where it lay, the cursor empty */
    floor_item_drop(0xa0, item, ident, col, row, 0, 1);
    return 0;
}

/* the lock sequence: the item at (m, slot) carried to the keyhole and put back; 1 when an item was tried */
static int pad_try_on_lock(const struct pad_cand *c, int m, int slot)
{
    int item = g->party[m].inv[slot], ident = party_slot_identified(m, slot);
    g->party[m].inv[slot] = -1;
    cursor_set_held_item(item, ident);
    pad_click(c->row, c->col);
    if (pnt->cursor.held_item == item) {    /* still carried (the tools may have broken: then they are gone) */
        g->party[m].inv[slot] = item;
        party_set_slot_identified(m, slot, pnt->cursor.held_identified);
        cursor_set_held_item(-1, 0);
    }
    return 1;
}
static int pad_find(int (*fits)(int item, int lock_type), int lock_type, int *m, int *slot)
{
    int k, s, it;
    for (k = 0; k < PARTY_SIZE; k++) {
        if (g->party[k].status & MEMBER_GONE) continue;
        for (s = 0; s < 21; s++) {
            it = g->party[k].inv[s];
            if (it != -1 && fits(it, lock_type)) { *m = k; *slot = s; return 1; }
        }
    }
    return 0;
}
static int pad_fits_key(int item, int lock_type) { return item_container_holds((short)item, (short)lock_type); }
static int pad_is_tools(int item, int lock_type) { (void)lock_type; return item == (int)ITEM_THIEVES_TOOLS; }
static int pad_is_key(int item, int lock_type)
{
    (void)lock_type;
    return P32_GET(gw->item_types)[item].cls == ITEM_CLASS_KEY || (P32_GET(gw->item_types)[item].cls == ITEM_CLASS_CONTAINER
           && g_container_types[P32_GET(gw->item_types)[item].sub].kind == CONTAINER_KIND_KEYS);
}
static int pad_lock(const struct pad_cand *c)
{
    int m, slot, type = c->object[6];
    if (pad_find(pad_fits_key, type, &m, &slot) || pad_find(pad_is_tools, type, &m, &slot) || pad_find(pad_is_key, type, &m, &slot))
        return pad_try_on_lock(c, m, slot);
    hud_msg_post("You have no key.");
    return 0;
}

static int pad_ui_state[3 + 1], pad_ui_bits, pad_ui_hold;
static int pad_choosing_index = -1;         /* the floor item the chooser is open for (its candidate id) */
/* The main loop, once per world step where the pad is read: this step's buttons (PADUI_* bits) and the user's hold */
void pad_ui_input(unsigned bits, int hold) { pad_ui_bits = (int)bits; pad_ui_hold = hold; }
/* lane 6.N: this step's buttons and the user's hold, for the inventory screen's machine (src/game/ui/inventory.c) */
void pad_ui_get(unsigned *bits, int *hold) { *bits = (unsigned)pad_ui_bits; *hold = pad_ui_hold; }

/* ------------------------------------------------------------------------------------------------------------------
   FIX_B1131, lane 6.K (docs/gamepad.md 5; docs/fixes.md "B1131", third slice): the wheels.
   A D-pad direction opens that member's wheels on Weapons (another direction switches member, the same one closes); B
   closes.  LB / RB step through the pages of a wheel (eight segments a page) and on to the next wheel (Weapons, Items;
   the Spells wheel is slice 4's).  The right stick points at a segment and the segment stays pointed when the stick is
   let go (A is pressed with the same thumb).  Weapons: LT / RT put the pointed weapon into the left / right hand
   (pad_wheel_equip; the wheel stays open).  Items: A uses the pointed item (pad_wheel_use; the wheel closes).  Use (Y):
   a tap uses the one usable item held in the whole party (none or several: nothing); held `hold` steps it opens the
   Items wheel of the member who used an item last (a D-pad direction switches member), and its release uses the pointed
   item if the stick still points at it - centred, the release cancels.  The ending item asks first: A again uses it,
   anything else cancels.  While a wheel is open A, LB, RB and the D-pad are the wheel's (and stay so until let go), the
   left stick still walks while the world runs, the right stick does not turn.  The option g_pad_pause: the world stops
   while a wheel or the pick-up chooser is open (the main loop holds it as game_pause does).  The wheel is drawn by the
   platform (pad_overlay_describe: a ring of the items' pictures over the member's portrait, the pointed one framed, a
   line above it naming the pointed item, dots for the pages).

   Lane 6.L (docs/gamepad.md 5.3, 5.4; docs/fixes.md "B1131", fourth slice): the Spells wheel and Cast, targets.  The
   third wheel of a member who is a caster holds his spells with copies left (src/game/ui/spellpanel.c pad_spell_build;
   each segment the spell's short name, the line its name and copies); A casts the pointed spell (pad_spell_cast: the
   mouse's clicks on the spell panel), dimmed while he cannot cast (dead, or his pair's panel busy after a cast).  Cast
   (B): a tap casts the last cast again (the same member and spell - g_pad_last_caster / g_pad_last_spell, which
   spellpanel_click sets for the mouse's casts too) when he can; held `hold` steps it opens the Spells wheel of the last
   caster (else the first caster), and its release casts the pointed spell if the stick still points at it - as Use's.
   B pressed in another wheel or in a pick is that one's.  Targets: a spell or an item that asks for nothing or a
   direction acts at once (a direction straight ahead); one that asks for a member opens the member pick (the portraits
   of the members the spell may reach framed with their D-pad marks; a direction picks, A or B cancels); one that asks for
   a monster opens the monster pick (the visible hostile monsters the mouse's click could pick, the one Attack's "ahead"
   finds marked first, else the one nearest the view's centre; D-pad left / right or LB / RB step, B confirms, A cancels;
   lane 6.M: no monster in view - cast or used as with the mouse, the game's own path decides).  The picked target is
   handed to the game's own picker (g_pad_pick_member / g_pad_pick_monster: spell_cast_on_member, spell_pick_monster
   answer it instead of waiting for the mouse); a cancelled pick spends nothing.  The option g_pad_pause holds the world
   during a pick too.  The Items wheel now also holds the items that ask for a member or a monster (the scrolls of such
   spells, the staff). */
#define PADW_WEAPONS    0
#define PADW_ITEMS      1
#define PADW_SPELLS     2                   /* lane 6.L */
#define PADW_KINDS      3
#define PADW_SEGS       8                   /* segments per ring page */
#define PADW_MAX        64                  /* segments of a wheel: 12 pack slots and two hands, the empty hand; a member's spells */
#define PADW_CLOSE      (-1)
#define PADW_POINT_MIN  640                 /* the right stick points when out this far (of 1024) */
#define PADY_NONE       0                   /* pad_use_map */
#define PADY_TAP        1
#define PADY_OPEN       2
#define PADY_RELEASE    3
#define PADU_SELF       1                   /* src/game/items/use.c pad_item_use */
#define PADU_AHEAD      2
#define PADU_CONFIRM    3
#define PADW_ROW        0x14c               /* the ring's centre row (the portraits: rows 0x112 .. 0x18a) */
#define PADW_RCOL       22                  /* its radius: 22 columns, 44 rows (the picture's columns are twice as wide) */
#define PADW_RROW       44
/* lane 6.S: what a member's frame (the chooser, the member pick) frames - his hand buttons and portrait as the 3D view's
   panel draws them, rows 0x113 .. 0x188, columns col0 - 1 .. col0 + 0x30 (col0: the member's first column); o: the frame */
#define PADW_MEMBER_FRAME(col0, o) PADOVL_ROUND(0x113, (col0) - 1, 0x76, 0x32, o)
#define PADW_ICON_W     16                  /* an item's picture: 16 columns, 32 rows (the hand buttons') */
#define PADW_ICON_H     32
#define PADT_NONE       0                   /* lane 6.L: what a spell or an item asks for (src/game/items/use.c pad_spell_target) */
#define PADT_AHEAD      1
#define PADT_MONSTER    2
#define PADT_MEMBER     3
#define PADU_TARGET     4                   /* pad_item_use: a member or a monster */
#define PADA_SPELL      1                   /* the action a pick waits for: a spell cast, an item used */
#define PADA_ITEM       2
#define PADT_MONS       16                  /* the monsters a monster pick offers at most */
#define PADW_BUTTONS    (PADUI_INTERACT | PADUI_CANCEL | PADUI_PREV | PADUI_NEXT | PADUI_MEMBERS | PADUI_USE | PADUI_LEFT_HAND | PADUI_RIGHT_HAND | PADUI_CAST)
extern int pad_spell_ready(int m, int spell), pad_caster_ready(int m), pad_spell_cast(int m, int spell), pad_spell_member_ok(int spell, int target);
extern int pad_spell_target(int spell), pad_item_target(int item), pad_item_spell(int item), party_target_ahead(void);
extern void pad_spell_name(int spell, char *out);
extern int g_pad_pick_monster, g_pad_pick_member, g_pad_aim_ahead, g_pad_last_caster, g_pad_last_spell;
extern int pad_wheel_build(int m, int kind, int *items, int *slots, int max), pad_item_use(int item), pad_use_hand(int m, int item, int slot);
extern int pad_inv_describe(int *out, int max), pad_inv_label(char *out, int max);   /* lane 6.N: src/game/ui/inventory.c */
extern int pad_wheel_equip(int m, int h, int item, int slot), pad_wheel_use(int m, int item, int slot), pad_item_count(int m, int item);
static int padw_open, padw_member, padw_kind, padw_page, padw_point = -1, padw_confirm, padw_rx, padw_ry;
static int padw_items[PADW_MAX], padw_slots[PADW_MAX], padw_n;
static int padw_list_st[2];                 /* the Spells list's stick (pad_list_step) */
static int pad_use_st[2];                   /* Use: the steps it is held (-1: its press used), the wheel it holds open */
static int pad_cast_st[2];                  /* lane 6.L: Cast's, the same */
static int padw_holder;                     /* lane 6.L: the button that holds a wheel open (open 2): PADUI_USE, PADUI_CAST */
static int padt_open, padt_what, padt_m, padt_thing, padt_slot, padt_arg, padt_mon = -1;   /* lane 6.L: the target pick (PADT_MEMBER,
                                               PADT_MONSTER), its action (PADA_*: member, spell or item and slot; the spell for
                                               the member test, -1 none), the monster marked */
static int padt_mons[PADT_MONS], padt_rows[PADT_MONS], padt_cols[PADT_MONS], padt_box[PADT_MONS][4], padt_n;
static unsigned padw_mask, padw_prev;       /* buttons a wheel took (kept from the interact machine until let go); last step's */
int g_pad_last_user;                        /* the member who used an item last (hold Use opens his Items wheel) */
int g_pad_pause = 1;                        /* the option: the world stops while a wheel or the chooser is open */
int g_pad_present;                          /* a pad is connected (the main loop): the options screen shows the option */
static int pad_pause_last = -1;

/* the direction of segment k of n (n 1 .. 8), clockwise from the top: sine and minus cosine in thousandths */
static const short padw_dir[8][8][2] = {
    { { 0, -1000 } },
    { { 0, -1000 }, { 0, 1000 } },
    { { 0, -1000 }, { 866, 500 }, { -866, 500 } },
    { { 0, -1000 }, { 1000, 0 }, { 0, 1000 }, { -1000, 0 } },
    { { 0, -1000 }, { 951, -309 }, { 588, 809 }, { -588, 809 }, { -951, -309 } },
    { { 0, -1000 }, { 866, -500 }, { 866, 500 }, { 0, 1000 }, { -866, 500 }, { -866, -500 } },
    { { 0, -1000 }, { 782, -623 }, { 975, 223 }, { 434, 901 }, { -434, 901 }, { -975, 223 }, { -782, -623 } },
    { { 0, -1000 }, { 707, -707 }, { 1000, 0 }, { 707, 707 }, { 0, 1000 }, { -707, 707 }, { -1000, 0 }, { -707, -707 } } };

/* The Spells wheel is a list of full names (the owner, 2026-12-23: the ring's initials were not readable): the stick
   pushed down / up steps the highlighted line (pure).  (rx, ry) the stick (-1024 .. 1024, y down), n lines, cur the
   line now (-1 none; beyond the list: its last line), st[0] the direction held (0 none, 1 down, -1 up; PADL_WAIT: the
   stick must first come back to the middle - a wheel opened while the party walked, another member's, page or wheel
   shown), st[1] the steps it is held.  A push is the stick out PADW_POINT_MIN and more up or down than sideways.  A
   push moves one line - down from none to the first, up from the first to none (letting Cast go there casts nothing) -,
   held it moves again after PADL_DELAY steps, then every PADL_REPEAT steps.  Returns the line. */
#define PADL_WAIT       2
#define PADL_ROW0       0x111               /* the list starts under the wheel's line (row 0x105), a line every PADL_PITCH rows:
                                               the overlay stays in the bottom band (include/pf_overlay.h), over the portraits */
#define PADL_PITCH      11
#define PADL_DELAY      4
#define PADL_REPEAT     2
int pad_list_step(int rx, int ry, int n, int cur, int *st)
{
    int dir = 0, move = 0;
    if (cur >= n) cur = n - 1;
    if (cur < -1) cur = -1;
    if (ry * ry >= PADW_POINT_MIN * PADW_POINT_MIN && ry * ry >= rx * rx) dir = ry > 0 ? 1 : -1;
    if (!dir) { st[0] = st[1] = 0; return cur; }
    if (st[0] == PADL_WAIT) return cur;
    if (dir != st[0]) { st[0] = dir; st[1] = 0; move = 1; }
    else {                                  /* held: the count cycles in PADL_DELAY .. PADL_DELAY + PADL_REPEAT - 1 */
        if (++st[1] >= PADL_DELAY + PADL_REPEAT) st[1] = PADL_DELAY;
        move = st[1] == PADL_DELAY;
    }
    if (!move || n <= 0) return cur;
    if (dir > 0) return cur < n - 1 ? cur + 1 : cur;
    return cur >= 0 ? cur - 1 : -1;
}
/* The segment the right stick points at (pure): (rx, ry) the stick (-1024 .. 1024, y down), n segments clockwise from
   the top; out at least PADW_POINT_MIN: the segment whose direction is nearest the stick's (the largest dot product, the
   first of equals); nearer the centre: cur (the segment stays pointed); n < 1: -1, cur beyond n: -1. */
int pad_wheel_point(int rx, int ry, int n, int cur)
{
    int k, best = -1, d, bd = 0;
    if (n < 1) return -1;
    if (n > PADW_SEGS) n = PADW_SEGS;
    if (rx * rx + ry * ry < PADW_POINT_MIN * PADW_POINT_MIN) return cur >= 0 && cur < n ? cur : -1;
    for (k = 0; k < n; k++) {
        d = rx * padw_dir[n - 1][k][0] + ry * padw_dir[n - 1][k][1];
        if (best < 0 || d > bd) { best = k; bd = d; }
    }
    return best;
}
/* The pages of a wheel of `count` segments (pure): eight a page, 0 for an empty wheel. */
int pad_wheel_pages(int count) { return count <= 0 ? 0 : (count + PADW_SEGS - 1) / PADW_SEGS; }
/* LB / RB (pure): from page *page of wheel *kind one page on (dir 1) or back (dir -1); past a wheel's last page the next
   wheel's first that has a page (back: the previous one's last), round the nkinds wheels (counts[k]: wheel k's segments).
   Returns 1 when the position changed. */
int pad_wheel_step(const int *counts, int nkinds, int *kind, int *page, int dir)
{
    int k = *kind, p = *page + dir, i, np;
    if (nkinds < 1 || k < 0 || k >= nkinds) return 0;
    np = pad_wheel_pages(counts[k]);
    if (p >= 0 && p < np) { *page = p; return 1; }
    for (i = 1; i <= nkinds; i++) {
        k = ((*kind + dir * i) % nkinds + nkinds) % nkinds;
        np = pad_wheel_pages(counts[k]);
        if (!np) continue;
        p = dir > 0 ? 0 : np - 1;
        if (k == *kind && p == *page) return 0;
        *kind = k; *page = p;
        return 1;
    }
    return 0;
}
/* Use's button (pure but for st: two ints the caller keeps, 0 at the start).  bits: this step's PADUI_* bits; hold: the
   steps that make a hold (< 1: 1).  Released before `hold` steps: PADY_TAP; held `hold` steps: PADY_OPEN (once); let go
   after that: PADY_RELEASE.  Lane 6.L: pad_button_map is any such button (down: held this step) - Use's and Cast's; a
   press used by something else is st[0] -1 (no tap, no hold until it is let go). */
int pad_button_map(int *st, int down, int hold)
{
    if (hold < 1) hold = 1;
    if (down) {
        if (st[0] >= 0 && ++st[0] >= hold) { st[0] = -1; st[1] = 1; return PADY_OPEN; }
        return PADY_NONE;
    }
    if (st[1]) { st[0] = st[1] = 0; return PADY_RELEASE; }
    if (st[0] > 0) { st[0] = 0; return PADY_TAP; }
    st[0] = 0;
    return PADY_NONE;
}
int pad_use_map(int *st, unsigned bits, int hold) { return pad_button_map(st, (bits & PADUI_USE) != 0, hold); }   /* lane 6.L: Cast's too */
/* The D-pad on the wheels (pure): open 0 (no wheel), 1 (opened from the D-pad) or 2 (held open by Use); member the
   wheel's; pressed the member bits pressed this step (the first in member order counts).  Returns the member whose
   wheels open / are switched to, PADW_CLOSE (the same direction of a D-pad wheel), or -2 (nothing). */
int pad_wheel_dpad(int open, int member, unsigned pressed)
{
    int k;
    for (k = 0; k < PARTY_SIZE && !(pressed & PADUI_MEMBER(k)); k++) ;
    if (k == PARTY_SIZE) return -2;
    if (open && k == member) return open == 1 ? PADW_CLOSE : -2;
    return k;
}
/* The ring of member m (pure): its centre, the column of the member's portrait and hand buttons, kept so that the ring
   fits the picture */
void pad_wheel_centre(int m, int *col, int *row)
{
    static const short col0[4] = { 4, 0x39, 0xd7, 0x10c };
    int c = col0[m & 3] + 0x18, lo = PADW_RCOL + PADW_ICON_W / 2 + 2, hi = 320 - lo;
    *col = c < lo ? lo : c > hi ? hi : c;
    *row = PADW_ROW;
}
/* The top left corner of segment k's picture of n on member m's ring (pure) */
void pad_wheel_seg_pos(int m, int n, int k, int *col, int *row)
{
    int cc, cr;
    pad_wheel_centre(m, &cc, &cr);
    if (n < 1) n = 1;
    if (n > PADW_SEGS) n = PADW_SEGS;
    if (k < 0 || k >= n) k = 0;
    *col = cc + padw_dir[n - 1][k][0] * PADW_RCOL / 1000 - PADW_ICON_W / 2;
    *row = cr + padw_dir[n - 1][k][1] * PADW_RROW / 1000 - PADW_ICON_H / 2;
}

/* the wheel of padw_member / padw_kind built again (the inventory may have changed), the page and the pointed segment
   kept inside it; returns the segments on the page shown */
static int padw_refresh(void)
{
    int np, on;
    padw_n = pad_wheel_build(padw_member, padw_kind, padw_items, padw_slots, PADW_MAX);
    np = pad_wheel_pages(padw_n);
    if (padw_page >= np) padw_page = np ? np - 1 : 0;
    on = padw_n - padw_page * PADW_SEGS;
    if (on > PADW_SEGS) on = PADW_SEGS;
    if (on < 0) on = 0;
    if (padw_point >= on) padw_point = -1;
    return on;
}
static void padw_show(int open, int m, int kind)
{
    padw_open = open; padw_member = m; padw_kind = kind; padw_page = 0; padw_point = -1; padw_confirm = 0;
    padw_list_st[0] = PADL_WAIT; padw_list_st[1] = 0;
    padw_refresh();
}
static void padw_close(void) { padw_open = 0; padw_point = -1; padw_confirm = 0; pad_use_st[1] = 0; pad_cast_st[1] = 0; }
/* a member whose wheels can open: there (the slot not empty) */
static int padw_member_ok(int m) { return m >= 0 && m < PARTY_SIZE && !(g->party[m].status & MEMBER_GONE); }
/* the pointed segment's item / slot (index in padw_items), -1 none */
static int padw_pointed(void) { int i = padw_page * PADW_SEGS + padw_point; return padw_point >= 0 && i < padw_n ? i : -1; }
/* lane 6.L: may member k receive what the pick waits for (the spell's member test - spell_member_targetable's; an item
   without a spell: a living member) */
static int padt_member_ok(int k)
{
    if (k < 0 || k >= PARTY_SIZE || (g->party[k].status & MEMBER_GONE)) return 0;
    return padt_arg >= 0 ? pad_spell_member_ok(padt_arg, k) : g->party[k].status < MEMBER_DEAD;
}
/* lane 6.L: the hostile monsters a spell's monster pick offers - those the mouse's click could pick (spell_pick_monster:
   spell_monster_at_click, the draw list on screen): a monster entry of it, present and hostile, with a point of its
   screen box (the box's centre, else a point of a 6 x 6 grid over it) at which the click answers that monster (no
   hostile in front of it takes the click); each once.  Returns their number (padt_*: index, point, box in screen rows /
   columns). */
static int padt_collect(void)
{
    int k, j, i, x, y, gx, gy, n = 0; struct draw_entry e;
    for (k = 0; k < SHOWN_DRAW_COUNT && n < PADT_MONS; k++) {
        e = SHOWN_DRAW_LIST[k];
        if (e.kind != 0 || gh->monsters[e.index].absent || !mon_type_is_hostile(gh->monsters[e.index].type)) continue;
        for (i = 0; i < n && padt_mons[i] != e.index; i++) ;
        if (i < n || !view_sprite_screen_box(&e, 0)) continue;
        for (j = -1; j < 36; j++) {
            if (j < 0) { x = (e.top + e.bottom) / 2; y = (e.left + e.right) / 2; }
            else { gx = j / 6; gy = j % 6; x = e.top + (2 * gx + 1) * (e.bottom - e.top) / 12; y = e.left + (2 * gy + 1) * (e.right - e.left) / 12; }
            if (y < 0 || y > 0xff || spell_monster_at_click(x, y + PAD_VIEW_COL0) != e.index) continue;
            padt_mons[n] = e.index; padt_rows[n] = x; padt_cols[n] = y + PAD_VIEW_COL0;
            padt_box[n][0] = e.top; padt_box[n][1] = e.bottom; padt_box[n][2] = e.left + PAD_VIEW_COL0; padt_box[n][3] = e.right + PAD_VIEW_COL0;
            n++;
            break;
        }
    }
    return padt_n = n;
}
/* lane 6.L: the monster pick's list again; the marked monster kept while it is in it, else the one ahead (Attack's
   party_target_ahead) if it is, else the one nearest the view's centre (pad_focus_pick); returns the list's length */
static int padt_refresh(void)
{
    int k, cur = -1, ahead;
    padt_collect();
    for (k = 0; k < padt_n; k++) if (padt_mons[k] == padt_mon) cur = k;
    if (cur < 0 && padt_n) {
        ahead = party_target_ahead();
        for (k = 0; k < padt_n; k++) if (padt_mons[k] == ahead) cur = k;
        if (cur < 0) cur = pad_focus_pick(padt_cols, padt_rows, padt_n, -1, 0);
    }
    padt_mon = cur >= 0 ? padt_mons[cur] : -1;
    return padt_n;
}
/* lane 6.L: an action done with its target (member, mon: -1 none) handed to the game's pickers; 1 when it was done */
static int pad_action_do(int what, int m, int thing, int slot, int member, int mon)
{
    int r;
    g_pad_pick_member = member >= 0 ? member + 1 : 0; g_pad_pick_monster = mon >= 0 ? mon + 1 : 0;
    if (what == PADA_SPELL) { g_pad_aim_ahead = 1; r = pad_spell_cast(m, thing); g_pad_aim_ahead = 0; }
    else if ((r = pad_wheel_use(m, thing, slot)) != 0) { g_pad_last_user = m; g_pad_last_member = m; }
    g_pad_pick_member = g_pad_pick_monster = 0;
    return r;
}
/* lane 6.L: spell `thing` cast by member m (PADA_SPELL) or item `thing` of slot `slot` used by him (PADA_ITEM) with the
   target it asks for (docs/gamepad.md 5.4): nothing or a direction - at once; a member - the member pick opens; a monster
   - the monster pick opens.  Lane 6.M: no monster in view (spell_view_has_monster: the draw list on screen has none) -
   done as the mouse does it, the game's own path (spell_pick_monster: "no visible creatures", none picked; then what the
   spell or the item does with none: aborted, failed - the copy or the scroll spent -, the staff's cooldown); monsters
   drawn but none the pad can offer (the mouse's picker would wait for a click): the game's message, nothing done.  Not
   now (he cannot cast it, no hand to use it with): nothing.  Returns 0 nothing done, 1 done, 3 a pick opened. */
static int pad_action_begin(int what, int m, int thing, int slot)
{
    int t;
    if (what == PADA_SPELL) { if (!pad_spell_ready(m, thing)) return 0; t = pad_spell_target(thing); padt_arg = thing; }
    else { if (pad_use_hand(m, thing, slot) < 0) return 0; t = pad_item_target(thing); padt_arg = pad_item_spell(thing); }
    if (t != PADT_MEMBER && t != PADT_MONSTER) return pad_action_do(what, m, thing, slot, -1, -1) ? 1 : 0;
    padt_what = what; padt_m = m; padt_thing = thing; padt_slot = slot; padt_mon = -1;
    if (t == PADT_MONSTER && !padt_refresh()) {
        if (!spell_view_has_monster()) return pad_action_do(what, m, thing, slot, -1, -1) ? 1 : 0;   /* lane 6.M: the mouse's way */
        hud_msg_post(P32_GET(g_cast_no_monsters));
        return 0;
    }
    padt_open = t;
    return 3;
}
/* lane 6.L: the pick's part of a step (it takes every button): the member pick - a member's direction picks him if the
   spell may reach him, A or B cancels; the monster pick - D-pad left / right (members 1 / 4) or LB / RB step through the
   monsters, B confirms, A cancels.  The action is done when the target is picked; a cancel spends nothing. */
static void pad_target_act(unsigned pressed)
{
    int k, cur, mon;
    if (!padw_member_ok(padt_m)) { padt_open = 0; return; }
    if (padt_open == PADT_MEMBER) {
        if (pressed & (PADUI_INTERACT | PADUI_CANCEL | PADUI_CAST)) { padt_open = 0; return; }
        for (k = 0; k < PARTY_SIZE; k++)
            if ((pressed & PADUI_MEMBER(k)) && padt_member_ok(k)) { padt_open = 0; pad_action_do(padt_what, padt_m, padt_thing, padt_slot, k, -1); return; }
        return;
    }
    if (pressed & PADUI_INTERACT) { padt_open = 0; return; }
    if (!padt_refresh()) { hud_msg_post(P32_GET(g_cast_no_monsters)); padt_open = 0; return; }   /* gone from the view (the world runs) */
    if (pressed & (PADUI_MEMBER(0) | PADUI_MEMBER(3) | PADUI_PREV | PADUI_NEXT)) {
        for (cur = 0; cur < padt_n && padt_mons[cur] != padt_mon; cur++) ;
        cur = pad_focus_pick(padt_cols, padt_rows, padt_n, cur, pressed & (PADUI_MEMBER(0) | PADUI_PREV) ? -1 : 1);
        if (cur >= 0) padt_mon = padt_mons[cur];
    }
    if (pressed & (PADUI_CAST | PADUI_CANCEL)) { mon = padt_mon; padt_open = 0; pad_action_do(padt_what, padt_m, padt_thing, padt_slot, -1, mon); }
}
/* the pointed segment acted on (the Items wheel: used, the ending item asks first; lane 6.L: with its target; the Spells
   wheel: cast); returns 1 when it was done, 2 when it asks, 3 when a pick opened, 0 when nothing was done (none pointed,
   no hand to use it with, he cannot cast it) */
static int padw_act_pointed(int confirmed)
{
    int i = padw_pointed();
    if (i < 0) return 0;
    if (padw_kind == PADW_SPELLS) return pad_action_begin(PADA_SPELL, padw_member, padw_items[i], -1);
    if (!confirmed && pad_item_use(padw_items[i]) == PADU_CONFIRM) { padw_confirm = 1; return 2; }
    if (pad_item_use(padw_items[i]) == PADU_TARGET) return pad_action_begin(PADA_ITEM, padw_member, padw_items[i], padw_slots[i]);
    if (!pad_wheel_use(padw_member, padw_items[i], padw_slots[i])) return 0;
    g_pad_last_user = padw_member; g_pad_last_member = padw_member;
    return 1;
}
/* Use tapped: the one usable item held in the whole party (in the hand of a member who can act; the ending item only
   from the wheel, which asks), used; none or several: nothing.  Lane 6.L: an item that asks for a member or a monster
   counts too (its pick opens).  Returns 1 when one was used (or its pick opened). */
static int pad_use_tap(void)
{
    int m, h, it, u, n = 0, fm = -1, fh = -1;
    for (m = 0; m < PARTY_SIZE; m++) {
        if (g->party[m].status & (MEMBER_GONE | MEMBER_CANNOT_ACT)) continue;
        for (h = 0; h < 2; h++) {
            it = g->party[m].inv[SLOT_HAND0 + h];
            u = pad_item_use(it);
            if (u != PADU_SELF && u != PADU_AHEAD && u != PADU_TARGET) continue;
            n++; fm = m; fh = h;
        }
    }
    if (n != 1) return 0;
    it = g->party[fm].inv[SLOT_HAND0 + fh];
    if (pad_item_use(it) == PADU_TARGET) return pad_action_begin(PADA_ITEM, fm, it, SLOT_HAND0 + fh) != 0;
    if (!pad_wheel_use(fm, it, SLOT_HAND0 + fh)) return 0;
    g_pad_last_user = fm;
    return 1;
}
/* lane 6.L: Cast tapped - the last cast again (the same member and spell) when he can cast it now; 1 when cast or its
   pick opened */
static int pad_cast_repeat(void)
{
    if (!g_pad_last_spell) return 0;
    return pad_action_begin(PADA_SPELL, g_pad_last_caster, g_pad_last_spell - 1, -1) != 0;
}
/* lane 6.L: whose Spells wheel Cast held opens - the last caster, else the first member who is a caster; -1 none */
static int pad_cast_member(void)
{
    int m;
    if (g_pad_last_spell && padw_member_ok(g_pad_last_caster) && g->party[g_pad_last_caster].caster) return g_pad_last_caster;
    for (m = 0; m < PARTY_SIZE; m++) if (padw_member_ok(m) && g->party[m].caster) return m;
    return -1;
}
/* The wheels' part of a step (pad_ui_act, the view only, the chooser closed): bits this step's PADUI_* bits, pressed
   those pressed in it.  Returns the bits the wheels take from the interact machine this step. */
static unsigned pad_wheel_act(unsigned bits, unsigned pressed)
{
    int y, c, m, on, counts[PADW_KINDS], items[PADW_MAX], slots[PADW_MAX], k, r;
    unsigned took = bits & (PADUI_USE | PADUI_CAST);
    if (padt_open) {                        /* lane 6.L: a pick takes every button; Use's and Cast's presses are used up */
        if (bits & PADUI_USE) { pad_use_st[0] = -1; pad_use_st[1] = 0; }
        if (bits & PADUI_CAST) { pad_cast_st[0] = -1; pad_cast_st[1] = 0; }
        pad_target_act(pressed);
        return took | (bits & PADW_BUTTONS);
    }
    if (padw_open && !(padw_open == 2 && padw_holder == PADUI_CAST) && (bits & PADUI_CAST)) { pad_cast_st[0] = -1; pad_cast_st[1] = 0; }   /* B in
                                               another wheel is that wheel's (it closes it) */
    y = pad_use_map(pad_use_st, bits, pad_ui_hold);
    c = pad_button_map(pad_cast_st, (bits & PADUI_CAST) != 0, pad_ui_hold);
    if (y == PADY_TAP && !padw_open) pad_use_tap();
    if (c == PADY_TAP && !padw_open) pad_cast_repeat();
    if (padt_open) return took | (bits & PADW_BUTTONS);     /* a tap opened a pick */
    if (y == PADY_OPEN && !padw_open) {
        m = padw_member_ok(g_pad_last_user) ? g_pad_last_user : 0;
        while (m < PARTY_SIZE && !padw_member_ok(m)) m++;
        if (m < PARTY_SIZE) { padw_show(2, m, PADW_ITEMS); padw_holder = PADUI_USE; }
        else pad_use_st[1] = 0;
    }
    if (c == PADY_OPEN && !padw_open) {     /* lane 6.L: the Spells wheel of the last caster */
        if ((m = pad_cast_member()) >= 0) { padw_show(2, m, PADW_SPELLS); padw_holder = PADUI_CAST; }
        else pad_cast_st[1] = 0;
    }
    if (padw_open == 2 && ((y == PADY_RELEASE && padw_holder == PADUI_USE) || (c == PADY_RELEASE && padw_holder == PADUI_CAST))) {
        /* released: the pointed item / spell if the stick still points at it, else nothing */
        padw_refresh();
        /* (the Spells list: the highlighted line, wherever the stick is now) */
        if ((padw_kind == PADW_SPELLS ? padw_pointed() >= 0 : padw_rx * padw_rx + padw_ry * padw_ry >= PADW_POINT_MIN * PADW_POINT_MIN) ? padw_act_pointed(0) != 2 : 1) padw_close();
        return took;
    }
    if (!padw_open) {
        m = pad_wheel_dpad(0, -1, pressed & PADUI_MEMBERS);
        if (m >= 0 && padw_member_ok(m)) padw_show(1, m, PADW_WEAPONS);
        return took | (bits & PADUI_MEMBERS);
    }
    took |= bits & (PADUI_INTERACT | PADUI_PREV | PADUI_NEXT | PADUI_MEMBERS | PADUI_CANCEL | PADUI_LEFT_HAND | PADUI_RIGHT_HAND);
    if (!padw_member_ok(padw_member)) { padw_close(); return took; }
    if (padw_confirm) {                     /* the ending item asked: A uses it, any other button cancels */
        if (pressed & PADUI_INTERACT) { padw_act_pointed(1); padw_close(); }
        else if (pressed) { padw_confirm = 0; if (padw_open == 2) padw_close(); }
        return took;
    }
    if (pressed & PADUI_CANCEL) { padw_close(); return took; }
    m = pad_wheel_dpad(padw_open, padw_member, pressed & PADUI_MEMBERS);
    if (m == PADW_CLOSE) { padw_close(); return took; }
    if (m >= 0 && padw_member_ok(m)) { padw_member = m; padw_page = 0; padw_point = -1; padw_list_st[0] = PADL_WAIT; }
    if (pressed & (PADUI_PREV | PADUI_NEXT)) {
        for (k = 0; k < PADW_KINDS; k++) counts[k] = pad_wheel_build(padw_member, k, items, slots, PADW_MAX);
        if (pad_wheel_step(counts, PADW_KINDS, &padw_kind, &padw_page, pressed & PADUI_NEXT ? 1 : -1)) { padw_point = -1; padw_list_st[0] = PADL_WAIT; }
    }
    on = padw_refresh();
    if (padw_kind == PADW_SPELLS) padw_point = pad_list_step(padw_rx, padw_ry, on, padw_point, padw_list_st);
    else padw_point = pad_wheel_point(padw_rx, padw_ry, on, padw_point);
    if ((padw_kind == PADW_ITEMS || padw_kind == PADW_SPELLS) && padw_open == 1 && (pressed & PADUI_INTERACT) && padw_pointed() >= 0) {
        r = padw_act_pointed(0);            /* done or a pick opened: closed; asked: open; nothing (dimmed): open */
        if (r == 1 || r == 3) padw_close();
    } else if (padw_kind == PADW_WEAPONS && (pressed & (PADUI_LEFT_HAND | PADUI_RIGHT_HAND)) && padw_pointed() >= 0) {
        k = padw_pointed();
        if (pad_wheel_equip(padw_member, pressed & PADUI_LEFT_HAND ? 0 : 1, padw_items[k], padw_slots[k])) g_pad_last_member = padw_member;
        padw_refresh();
    }
    return took;
}
/* The main loop, once per world step where the pad is read: the right stick (the wheel's pointer) */
void pad_wheel_input(int rx, int ry) { padw_rx = rx; padw_ry = ry; }
/* The main loop: a wheel is open (the right stick does not turn) */
int pad_wheel_open(void) { return padw_open; }
/* The main loop: the world is held (the option on, and a wheel or the chooser open) */
int pad_world_held(void) { return g_pad_pause && (padw_open || pad_ui_state[1] || padt_open); }   /* lane 6.L: a pick too */
/* The main loop: the user's setting of the option (RAVENLOFT.INI, the command line) - taken when it changes, so that the
   options screen's choice holds for the session */
void pad_pause_setting(int on) { if (on != pad_pause_last) { g_pad_pause = on != 0; pad_pause_last = on; } }
/* The main loop, once per world step where the pad is read: the user's setting pad-marker (lane 6.Q) */
void pad_marker_setting(int on) { g_pad_marker = on != 0; }
/* The main loop, once per world step where the pad is read: the user's setting pad-aim (lane 6.R) */
void pad_aim_setting(int tol) { g_pad_aim = tol < 0 ? 0 : tol; }
/* The main loop, without a pad: every wheel and the chooser closed */
void pad_ui_reset(void) { padw_close(); pad_use_st[0] = 0; pad_cast_st[0] = 0; padt_open = 0; pad_ui_state[0] = pad_ui_state[1] = pad_ui_state[2] = 0; padw_mask = padw_prev = 0; pad_choosing_index = -1; }
/* for the tests: out[0..5] = open, member, kind, page, pointed segment, segments of the wheel; returns open */
int pad_wheel_get(int *out)
{
    out[0] = padw_open; out[1] = padw_member; out[2] = padw_kind; out[3] = padw_page; out[4] = padw_point; out[5] = padw_n;
    return padw_open;
}
/* lane 6.L, for the tests: out[0..4] = the pick open (PADT_MEMBER, PADT_MONSTER, 0), the monster marked, the monsters
   offered, its member, its spell or item; returns the pick */
int pad_target_get(int *out)
{
    out[0] = padt_open; out[1] = padt_mon; out[2] = padt_n; out[3] = padt_m; out[4] = padt_thing;
    return padt_open;
}
/* The line above the ring (the overlay's text, pad_overlay_describe's PADOVL_TEXT): the pointed item - its name, "+N"
   when identified and enchanted, "xN" for several, the charges of a charged item, the bow's arrows, "NOT READY" for a
   use no hand can make, "CANNOT USE" for a weapon the member may not wield -, the ending item's question, or the wheel's
   name and page.  Returns the length (at most max - 1). */
int pad_overlay_label(char *out, int max)
{
    char b[96]; int i, it, slot, n, ident, kind, np, k, quiver;
    if (max <= 0) return 0;
    if (g_ui_screen == UI_SCREEN_INVENTORY) return pad_inv_label(out, max);     /* lane 6.N: the inventory screen's line */
    b[0] = 0;
    if (padt_open) {                        /* lane 6.L: the pick - what waits for its target, how to pick */
        char name[0x20];
        if (padt_what == PADA_SPELL) pad_spell_name(padt_thing, name);
        else sprintf(name, "%.30s", P32_GET(gw->item_types)[padt_thing].name);
        if (padt_open == PADT_MEMBER) sprintf(b, "%.20s: WHO? A: NO", name);
        else sprintf(b, "%.20s: B: %s A: NO", name, padt_what == PADA_SPELL ? "CAST" : "USE");
    } else if (padw_open && padw_kind == PADW_SPELLS) {    /* lane 6.L: the Spells wheel - the pointed spell, its copies */
        i = padw_pointed();
        np = pad_wheel_pages(padw_n);
        if (i >= 0) {
            char name[0x20];
            pad_spell_name(padw_items[i], name);
            sprintf(b, "%.24s x%d", name, padw_slots[i]);
            if (g->party[padw_member].status >= MEMBER_DEAD) strcat(b, " CANNOT CAST");
            else if (!pad_caster_ready(padw_member)) strcat(b, " BUSY");
        } else if (!padw_n) sprintf(b, "%.15s: NO SPELLS", g->party[padw_member].name);
        else if (np > 1) sprintf(b, "%.15s: SPELLS %d/%d", g->party[padw_member].name, padw_page + 1, np);
        else sprintf(b, "%.15s: SPELLS", g->party[padw_member].name);
    } else if (padw_open) {
        i = padw_pointed();
        if (padw_confirm) strcpy(b, "END THE GAME? A: YES");
        else if (i < 0) {
            np = pad_wheel_pages(padw_n);
            if (!padw_n) sprintf(b, "%.15s: NO ITEMS", g->party[padw_member].name);
            else if (np > 1) sprintf(b, "%.15s: %s %d/%d", g->party[padw_member].name, padw_kind == PADW_WEAPONS ? "WEAPONS" : "ITEMS", padw_page + 1, np);
            else sprintf(b, "%.15s: %s", g->party[padw_member].name, padw_kind == PADW_WEAPONS ? "WEAPONS" : "ITEMS");
        } else if ((it = padw_items[i]) == PADW_EMPTY_HAND) strcpy(b, "EMPTY HAND");
        else {
            slot = padw_slots[i];
            ident = party_slot_identified(padw_member, slot);
            sprintf(b, "%.30s", P32_GET(gw->item_types)[it].name);
            if (ident && P32_GET(gw->item_types)[it].enchantment) sprintf(b + strlen(b), " +%d", P32_GET(gw->item_types)[it].enchantment);
            if ((n = pad_item_count(padw_member, it)) > 1) sprintf(b + strlen(b), " x%d", n);
            if (it == 0x4b || it == 0x4c || it == 0x4d || it == 0x4e || it == 0x4f || (it >= 0x14a && it <= 0x14f))
                sprintf(b + strlen(b), " (%d)", cmbt->item_charges[(int)P32_GET(gw->item_types)[it].sub]);
            if (it == 0x30 && (quiver = g->party[padw_member].inv[SLOT_KEY]) != -1) {   /* ITEM_BOW: the quiver's arrows */
                struct container_type *ct = &g_container_types[P32_GET(gw->item_types)[quiver].sub];
                for (k = n = 0; k < ct->capacity; k++) if (P32_GET(ct->slots)[k] != -1) n++;
                sprintf(b + strlen(b), " ARROWS %d", n);
            }
            if (padw_kind == PADW_ITEMS && pad_use_hand(padw_member, it, slot) < 0) strcat(b, " NOT READY");
            if (padw_kind == PADW_WEAPONS && !member_can_use_item(padw_member, it, &kind)) strcat(b, " CANNOT USE");
        }
    }
    n = (int)strlen(b);
    if (n > max - 1) n = max - 1;
    memcpy(out, b, (size_t)n); out[n] = 0;
    return n;
}
/* lane 6.L: the text of an overlay text item (the main loop): mark 0 the line (pad_overlay_label), mark n > 0 line n - 1
   of the Spells list (2026-12-23: the spell's full name, " xN" for N > 1 copies; empty when no such line is shown);
   returns the length (at most max - 1) */
int pad_overlay_text(int mark, char *out, int max)
{
    char name[0x20], line[0x30]; int n, i = mark - 1;
    if (max <= 0) return 0;
    if (!mark) return pad_overlay_label(out, max);
    out[0] = 0;
    if (i < 0 || i >= padw_n || !padw_open || padw_kind != PADW_SPELLS) return 0;
    pad_spell_name(padw_items[i], name);
    if (padw_slots[i] > 1) sprintf(line, "%.28s x%d", name, padw_slots[i]); else sprintf(line, "%.28s", name);
    n = (int)strlen(line); if (n > max - 1) n = max - 1;
    memcpy(out, line, (size_t)n); out[n] = 0;
    return n;
}
/* The dark backdrop behind a line of overlay text (pure; 2026-12-23, the owner: the overlay was hard to read): the text
   of len letters centred in the rectangle col, row, w, h - o[0 .. 3] = the backdrop's col, row, w, h: as wide as the
   letters can be drawn (include/pf_overlay.h pf_overlay_text_fit: a letter at most 0.45 h columns at any window, the
   4:3 picture's) and two columns more on each side, at most the rectangle; a row more above and below.  Returns 0 (no
   backdrop: no letters) or 1. */
int pad_text_backdrop(int col, int row, int w, int h, int len, int *o)
{
    int bw;
    if (len <= 0 || w <= 0 || h <= 0) return 0;
    bw = (len * h * 9 + 19) / 20 + 4;
    if (bw > w) bw = w;
    o[0] = col + (w - bw) / 2; o[1] = row - 1; o[2] = bw; o[3] = h + 2;
    return 1;
}
/* The pixels of an overlay picture (the main loop hands them to the platform): item `mark`'s inventory icon (the hand
   buttons' picture: item type `icon`, frame 0), PADW_EMPTY_HAND the empty hand's.  Pure on the sprite: the planar
   picture of the game's sprite set (8-byte header: frame size, rows at +4, columns / 8 at +6, +7 bit 7 a key byte before
   each frame; per frame four planes of rows, plane q holding the columns 4 j + q) as rows of palette indices.  Returns 1
   with *w, *h, *key (-1 none), 0 when it does not fit max bytes. */
int pad_sprite_pixels(const unsigned char *pic, int frame, unsigned char *out, int max, int *w, int *h, int *key)
{
    int rows, cols, size, plane, r, c; const unsigned char *s;
    if (!pic || frame < 0) return 0;
    size = pic[0] | pic[1] << 8; rows = pic[4] | pic[5] << 8; cols = pic[6] * 8;
    if (rows <= 0 || cols <= 0 || rows * cols > max) return 0;
    s = pic + 8 + size * frame;
    *key = -1;
    if (pic[7] & 0x80) *key = *s++;
    plane = rows * cols / 4;
    for (r = 0; r < rows; r++)
        for (c = 0; c < cols; c++) out[r * cols + c] = s[(c & 3) * plane + r * (cols / 4) + (c >> 2)];
    *w = cols; *h = rows;
    return 1;
}
/* lane 6.T: a key for a picture stored without one (the empty hand: the game draws it on the hand button's black, on
   the wheel it stood as a black box).  Pure on the rows of palette indices: the colour of the top left corner is the
   backdrop; its pixels joined to the border through backdrop pixels (4 neighbours) take a colour the picture does not
   use, which is returned as the key - backdrop-coloured pixels enclosed by the picture (its outlines) stay.  Returns -1
   and leaves the pixels when the picture uses all 256 colours. */
int pad_sprite_backdrop(unsigned char *pix, int w, int h)
{
    unsigned char used[256]; int i, r, c, bg, key, more;
    if (!pix || w <= 0 || h <= 0) return -1;
    memset(used, 0, sizeof used);
    for (i = 0; i < w * h; i++) used[pix[i]] = 1;
    for (key = 0; key < 256 && used[key]; key++) ;
    if (key == 256) return -1;
    bg = pix[0];
    for (c = 0; c < w; c++) { if (pix[c] == bg) pix[c] = (unsigned char)key; if (pix[(h - 1) * w + c] == bg) pix[(h - 1) * w + c] = (unsigned char)key; }
    for (r = 0; r < h; r++) { if (pix[r * w] == bg) pix[r * w] = (unsigned char)key; if (pix[r * w + w - 1] == bg) pix[r * w + w - 1] = (unsigned char)key; }
    do {                                        /* sweeps down and up until nothing more joins */
        more = 0;
        for (i = 0; i < w * h; i++) {
            r = i / w; c = i % w;
            if (pix[i] == bg && ((c && pix[i - 1] == key) || (r && pix[i - w] == key))) { pix[i] = (unsigned char)key; more = 1; }
        }
        for (i = w * h - 1; i >= 0; i--) {
            r = i / w; c = i % w;
            if (pix[i] == bg && ((c < w - 1 && pix[i + 1] == key) || (r < h - 1 && pix[i + w] == key))) { pix[i] = (unsigned char)key; more = 1; }
        }
    } while (more);
    return key;
}
int pad_icon_get(int mark, unsigned char *out, int max, int *w, int *h, int *key)
{
    const unsigned char *pic;
    if (mark == PADW_EMPTY_HAND) pic = (const unsigned char *)res_get(gd->res_base_hud + 0x2d, 0);
    else if (mark >= 0 && mark < gd->item_type_count) pic = (const unsigned char *)res_get(P32_GET(gw->item_types)[mark].icon, 1);
    else return 0;
    if (!pad_sprite_pixels(pic, 0, out, max, w, h, key)) return 0;
    if (mark == PADW_EMPTY_HAND && *key < 0) *key = pad_sprite_backdrop(out, *w, *h);   /* lane 6.T */
    return 1;
}
/* lane 6.S (include/padui.h): what a highlight frames - the visible part of a sprite's frame (pure on the sprite: as
   pad_sprite_pixels reads it), of a resource's (res_get) */
int pad_sprite_extent(const unsigned char *pic, int frame, int *row, int *col, int *h, int *w)
{
    int rows, cols, size, plane, r, c, key = -1, r0 = -1, r1 = -1, c0 = -1, c1 = -1; const unsigned char *s;
    if (!pic || frame < 0) return 0;
    size = pic[0] | pic[1] << 8; rows = pic[4] | pic[5] << 8; cols = pic[6] * 8;
    if (rows <= 0 || cols <= 0) return 0;
    s = pic + 8 + size * frame;
    if (pic[7] & 0x80) key = *s++;
    plane = rows * cols / 4;
    for (r = 0; r < rows; r++)
        for (c = 0; c < cols; c++) {
            if (s[(c & 3) * plane + r * (cols / 4) + (c >> 2)] == key) continue;
            if (r0 < 0) r0 = r;
            r1 = r;
            if (c0 < 0 || c < c0) c0 = c;
            if (c > c1) c1 = c;
        }
    if (r0 < 0) return 0;
    *row = r0; *col = c0; *h = r1 - r0 + 1; *w = c1 - c0 + 1;
    return 1;
}
int pad_res_extent(int res, int group, int frame, int *row, int *col, int *h, int *w)
{
    return pad_sprite_extent((const unsigned char *)res_get(res, group), frame, row, col, h, w);
}

/* The wheel's overlay (pad_overlay_describe): a dim field behind the ring, the pictures of the page's segments (dimmed:
   no ready hand for the use, a weapon the member may not wield), the pointed one framed, the line above, a dot per page
   of the member's wheels (the one shown lit) */
static int padw_describe(int *out, int max)
{
    int n = 0, on, k, cc, cr, col, row, kind, np[PADW_KINDS], total = 0, items[PADW_MAX], slots[PADW_MAX], d, it, dim, x0;
#define PADW_PUT(a, b, c, d1, e, f, g1) do { if (n < max) { out[0] = a; out[1] = b; out[2] = c; out[3] = d1; out[4] = e; out[5] = f; out[6] = g1; out += PADOVL_INTS; n++; } } while (0)
    on = padw_refresh();
    pad_wheel_centre(padw_member, &cc, &cr);
    x0 = cc - 100; if (x0 < 0) x0 = 0; if (x0 > 120) x0 = 120;
    if (padw_kind == PADW_SPELLS) {         /* the list: the page's spells by their full names with the copies, one line each
                                               under the wheel's line, over the portraits; dimmed while it cannot be cast, the
                                               highlighted one framed (its letters in their colour: the ring's rule) */
        if (on) PADW_PUT(PADOVL_FILL, 0, PADOVL_DIM, x0, PADL_ROW0 - 2, 200, PADL_PITCH * on + 2);
        for (k = 0; k < on; k++) {
            it = padw_items[padw_page * PADW_SEGS + k];
            PADW_PUT(k == padw_point ? PADOVL_TEXT_FRAMED : PADOVL_TEXT, 1 + padw_page * PADW_SEGS + k, pad_spell_ready(padw_member, it) ? PADOVL_WHITE : PADOVL_DIM,
                     x0 + 2, PADL_ROW0 + PADL_PITCH * k, 196, 9);
        }
        on = 0;                             /* no ring */
    } else PADW_PUT(PADOVL_FILL, 0, PADOVL_DIM, cc - 32, cr - 62, 64, 124);
    for (k = 0; k < on; k++) {
        it = padw_items[padw_page * PADW_SEGS + k];
        pad_wheel_seg_pos(padw_member, on, k, &col, &row);
        dim = padw_kind == PADW_ITEMS ? pad_use_hand(padw_member, it, padw_slots[padw_page * PADW_SEGS + k]) < 0
            : it != PADW_EMPTY_HAND && !member_can_use_item(padw_member, it, &kind);
        PADW_PUT(PADOVL_ICON, it, dim ? PADOVL_DIM : PADOVL_WHITE, col, row, PADW_ICON_W, PADW_ICON_H);
    }
    if (padw_point >= 0 && padw_point < on && padw_kind != PADW_SPELLS) {   /* lane 6.S: just outside the picture's cell */
        int f[4];
        pad_wheel_seg_pos(padw_member, on, padw_point, &col, &row);
        PADOVL_ROUND(row, col, PADW_ICON_H, PADW_ICON_W, f);
        PADW_PUT(PADOVL_FRAME, 0, PADOVL_HIGHLIGHT, f[0], f[1], f[2], f[3]);
    }
    { char b[PADOVL_TEXT_MAX]; int f[4];      /* the line on its backdrop (pad_text_backdrop) */
      if (pad_text_backdrop(x0, 0x105, 200, 9, pad_overlay_label(b, sizeof b), f)) PADW_PUT(PADOVL_FILL, 0, PADOVL_DIM, f[0], f[1], f[2], f[3]); }
    PADW_PUT(PADOVL_TEXT, 0, padw_confirm ? PADOVL_HIGHLIGHT : PADOVL_WHITE, x0, 0x105, 200, 9);
    for (k = 0; k < PADW_KINDS; k++) { np[k] = pad_wheel_pages(pad_wheel_build(padw_member, k, items, slots, PADW_MAX)); total += np[k]; }
    for (k = d = 0; k < PADW_KINDS; k++) {
        int p;
        for (p = 0; p < np[k]; p++, d++)
            PADW_PUT(PADOVL_FILL, 0, k == padw_kind && p == padw_page ? PADOVL_HIGHLIGHT : PADOVL_WHITE, cc - (4 * total - 2) / 2 + 4 * d, 0x18b, 2, 3);
    }
#undef PADW_PUT
    return n;
}
/* lane 6.L: the pick's overlay - the member pick: a frame round each member's portrait and hand buttons (lit for those
   the spell may reach, with the mark of the direction that picks him; dim for the others); the monster pick: a frame
   round each monster offered, in the 3D view (PADOVL_MARK), the marked one lit; the line above the portraits */
static int padt_describe(int *out, int max)
{
    static const short col0[4] = { 4, 0x39, 0xd7, 0x10c };
    int n = 0, m, k, ok;
#define PADT_PUT(a, b, c, d1, e, f, g1) do { if (n < max) { out[0] = a; out[1] = b; out[2] = c; out[3] = d1; out[4] = e; out[5] = f; out[6] = g1; out += PADOVL_INTS; n++; } } while (0)
    if (padt_open == PADT_MEMBER) {
        for (m = 0; m < PARTY_SIZE; m++) {
            if (g->party[m].status & MEMBER_GONE) continue;
            ok = padt_member_ok(m);
            { int f[4]; PADW_MEMBER_FRAME(col0[m], f); PADT_PUT(PADOVL_FRAME, 0, ok ? PADOVL_HIGHLIGHT : PADOVL_DIM, f[0], f[1], f[2], f[3]); }   /* lane 6.S */
            if (ok) {                       /* the D-pad's mark on a dark backdrop (it lies on the portrait) */
                PADT_PUT(PADOVL_FILL, 0, PADOVL_DIM, col0[m] + 0x11 - PADOVL_MARGIN_COLS, 0x151 - PADOVL_MARGIN_ROWS, 0x0e + 2 * PADOVL_MARGIN_COLS, 0x1c + 2 * PADOVL_MARGIN_ROWS);
                PADT_PUT(PADOVL_MEMBER, m, PADOVL_HIGHLIGHT, col0[m] + 0x11, 0x151, 0x0e, 0x1c);
            }
        }
    } else {
        padt_refresh();
        for (k = 0; k < padt_n; k++)
            PADT_PUT(PADOVL_MARK, 0, padt_mons[k] == padt_mon ? PADOVL_HIGHLIGHT : PADOVL_DIM, padt_box[k][2], padt_box[k][0],
                     padt_box[k][3] - padt_box[k][2], padt_box[k][1] - padt_box[k][0]);
    }
    { char b[PADOVL_TEXT_MAX]; int f[4];      /* the line on its backdrop (pad_text_backdrop) */
      if (pad_text_backdrop(60, 0x105, 200, 9, pad_overlay_label(b, sizeof b), f)) PADT_PUT(PADOVL_FILL, 0, PADOVL_DIM, f[0], f[1], f[2], f[3]); }
    PADT_PUT(PADOVL_TEXT, 0, PADOVL_HIGHLIGHT, 60, 0x105, 200, 9);
#undef PADT_PUT
    return n;
}
/* The main loop, after the click dispatch (the frame of the candidates is on screen): this step's action.  Returns
   PAD_ACT_* (for the tests). */
#include "engpad.h"                     /* lane 6.O: the engine's pad on the game's screens (mouse_pad_place, epad_key) */
extern void mouse_pad_place(int row, int col), pad_cursor_seen(void); extern short g_menu_request;
#define MENU_ENTRY_COL  0x14            /* the menu bar's first entry (src/game/ui/menu.c: entries 0x28 columns wide) */
#define SCAN_T_KEY      0x14            /* the T key (code 0x54 'T': the main loop's time of day) */
static int pad_time_key;
int pad_ui_act(void)
{
    int member = -1, act, item, k; unsigned raw = (unsigned)pad_ui_bits, bits = raw & PADUI_VIEW_BUTTONS, raw_pressed = raw & ~padw_prev,
        pressed = raw_pressed & PADUI_VIEW_BUTTONS, took = 0;   /* lane 6.N: the inventory's buttons are none of the view's machinery */
    padw_prev = raw;
    if (pad_ncand < 0) pad_ncand = 0;
    /* lane 6.K: the wheels first (not while the chooser is open); the buttons they take stay away from the interact
       machine until they are let go */
    if (g_ui_screen != UI_SCREEN_VIEW) { padw_close(); padt_open = 0; }
    else if (!pad_ui_state[1]) took = pad_wheel_act(bits, pressed);
    else {                                  /* lane 6.L: the chooser's B (its cancel) is no Cast, its Y no Use */
        if (bits & PADUI_USE) pad_use_st[0] = -1;
        if (bits & PADUI_CAST) pad_cast_st[0] = -1;
    }
    padw_mask = (padw_mask | took) & bits;
    item = g_pad_focus >= 0 && g_pad_focus < pad_ncand && pad_cands[g_pad_focus].kind == PADK_ITEM;
    act = pad_ui_map(pad_ui_state, bits & ~padw_mask, pad_ui_hold, item, &member);
    if (g_ui_screen != UI_SCREEN_VIEW) return PAD_ACT_NONE;
    switch (act) {
    case PAD_ACT_PREV: case PAD_ACT_NEXT:   /* lane 6.R: stepping the focus only with the marker on */
        if (g_pad_marker) pad_focus_refresh(act == PAD_ACT_PREV ? -1 : 1);
        break;
    case PAD_ACT_CHOOSE: pad_choosing_index = pad_focus_id; break;
    case PAD_ACT_MEMBER:
        for (k = 0; k < pad_ncand && !(pad_cands[k].kind == PADK_ITEM && pad_cands[k].id == pad_choosing_index); k++) ;
        pad_choosing_index = -1;
        if (k < pad_ncand && !(g->party[member].status & MEMBER_GONE)) {
            if (pnt->cursor.held_item != -1 && !pad_put_away_carried()) break;
            pad_take(&pad_cands[k], member);
        }
        break;
    case PAD_ACT_CANCEL: pad_choosing_index = -1; break;
    case PAD_ACT_TAP:
        if (pnt->cursor.held_item != -1) { pad_put_away_carried(); break; }
        if (g_pad_focus < 0 || g_pad_focus >= pad_ncand) break;     /* nothing in focus: nothing (no walk) */
        switch (pad_cands[g_pad_focus].kind) {
        case PADK_ITEM: pad_take(&pad_cands[g_pad_focus], -1); break;
        case PADK_LOCK: pad_lock(&pad_cands[g_pad_focus]); break;
        default: pad_click(pad_cands[g_pad_focus].row, pad_cands[g_pad_focus].col); break;
        }
        pad_ncand = 0; g_pad_focus = -1;    /* the world changed: the next frame's list */
        break;
    }
    /* lane 6.N (docs/gamepad.md 7): Back opens the inventory screen - what a plain click on a portrait does (hud_click_member:
       inventory_loop for a member who is there) - when no wheel, pick or chooser is open and A is not held; the screen's
       own loop runs the pad (src/game/ui/inventory.c) until it is left */
    if ((raw_pressed & PADUI_INVENTORY) && g_ui_screen == UI_SCREEN_VIEW && !padw_open && !padt_open && !pad_ui_state[1] && pad_ui_state[0] == 0) {
        for (k = 0; k < PARTY_SIZE && (g->party[k].status & MEMBER_GONE); k++) ;
        if (k < PARTY_SIZE) inventory_loop();
    }
    /* lane 6.O (docs/gamepad.md 2, 9): with no wheel, pick or chooser open and A not held - Start opens the menu bar (what the
       mouse at the top edge does: the pointer put into the strip, the menu requested; the main loop's next step runs it),
       LT the automap (the menu's entry: automap_screen), RT shows the time of day while held (the T key of the 3D view,
       pressed as the keyboard presses it) */
    if (g_ui_screen == UI_SCREEN_VIEW && !padw_open && !padt_open && !pad_ui_state[1] && pad_ui_state[0] == 0) {
        if (raw_pressed & PADUI_MENU) { mouse_pad_place(0x20, MENU_ENTRY_COL); pad_cursor_seen(); g_menu_request = 1; }
        else if (raw_pressed & PADUI_LEFT_HAND) automap_screen(0);
        /* lane 6.P: not while the RT a screen's end used up is held (pad_ui_after_screen: padw_mask) - the time shows at a
           press made in the view */
        if ((raw & PADUI_RIGHT_HAND) && !(padw_mask & PADUI_RIGHT_HAND) && !pad_time_key) pad_time_key = epad_key(SCAN_T_KEY, 1);
    }
    if (pad_time_key && !(raw & PADUI_RIGHT_HAND)) pad_time_key = !epad_key(SCAN_T_KEY, 0);
    return act;
}
/* lane 6.N: a screen of the game's own loop left (inventory_loop's end, whoever opened it): the buttons held now are used
   up for the 3D view - B that left is no Cast, A no tap, Y no Use, Back does not open it again; the focus list is old */
void pad_ui_after_screen(void)
{
    unsigned b = (unsigned)pad_ui_bits;
    padw_prev = b; padw_mask |= b & PADUI_VIEW_BUTTONS;
    pad_ui_state[2] = (int)(b & PADUI_VIEW_BUTTONS);
    if (b & PADUI_INTERACT) pad_ui_state[0] = -1;
    if (b & PADUI_USE) pad_use_st[0] = -1;
    if (b & PADUI_CAST) pad_cast_st[0] = -1;
    pad_ncand = 0; g_pad_focus = -1;
}
/* lane 6.N: the overlay is that of a screen without a 3D view (the inventory): the platform draws it anywhere */
int pad_overlay_screen(void) { return g_ui_screen == UI_SCREEN_INVENTORY; }

/* The overlay the game wants shown (docs/gamepad.md 1.5): while the chooser is open, each member who is there gets a
   frame around his portrait and hand buttons and the mark of the button that chooses him above it.  PADOVL_INTS ints
   per item into out (at most max items); returns the number of items. */
int pad_overlay_describe(int *out, int max)
{
    static const short col0[4] = { 4, 0x39, 0xd7, 0x10c };
    int m, n = 0;
    if (g_ui_screen == UI_SCREEN_INVENTORY) return pad_inv_describe(out, max);   /* lane 6.N: the inventory screen's */
    if (padt_open) return padt_describe(out, max);     /* lane 6.L: the pick */
    if (padw_open) return padw_describe(out, max);     /* lane 6.K: the wheel */
    if (!pad_ui_state[1]) return 0;
    for (m = 0; m < PARTY_SIZE && n + 3 <= max; m++) {
        if (g->party[m].status & MEMBER_GONE) continue;
        out[0] = PADOVL_FRAME; out[1] = 0; out[2] = PADOVL_HIGHLIGHT;   /* lane 6.S: round the member's box */
        PADW_MEMBER_FRAME(col0[m], out + 3); out += PADOVL_INTS; n++;
        out[0] = PADOVL_FILL; out[1] = 0; out[2] = PADOVL_DIM;          /* the mark's dark backdrop (it lies on the portrait) */
        out[3] = col0[m] + 0x11 - PADOVL_MARGIN_COLS; out[4] = 0x151 - PADOVL_MARGIN_ROWS; out[5] = 0x0e + 2 * PADOVL_MARGIN_COLS; out[6] = 0x1c + 2 * PADOVL_MARGIN_ROWS; out += PADOVL_INTS; n++;
        out[0] = PADOVL_MEMBER; out[1] = m; out[2] = PADOVL_HIGHLIGHT; out[3] = col0[m] + 0x11; out[4] = 0x151; out[5] = 0x0e; out[6] = 0x1c; out += PADOVL_INTS; n++;
    }
    return n;
}
#endif
