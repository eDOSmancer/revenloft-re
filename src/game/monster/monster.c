/* @modular CODE2 */
#include "c2state.h"
#include "c2lib.h"
#include "bssalign.h"
extern unsigned char g_monster_dir_rank[1216];
/* @fragment CODE2:m2af90:2 */
#include "codes.h"
#include "c2eng.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2snd.h"
#include "c2world.h"
#include "world.h"
/* Monster movement and the per-frame world step.  Entry points: world_step (steps every monster, fixture,
   thrown floor item and missile once per game frame), mon_think (a monster chooses a heading and a mode),
   mon_move and mon_move_ambient (move it), mon_pick_heading (rank the four compass headings towards a target).
   A monster record (22 bytes, struct monster in records.h): position as 16.16 fixed point row and column (the cell
   is the high half), the flag bits copied from the monster type (members of the top byte: ai - bit 0 hunting, bit 1
   waiting -, erratic, ambient, absent; the low byte unk_8 is tested with the low masks MONSTER_FLEES, MONSTER_SLOW, 8),
   the cell index, type, a timer that counts down between actions, the hit points (an erratic monster's step
   counter) and the state bits: unk_bit0 (a move is pending), state (the attack phase: 0 none, 1 attack starts,
   2 attack finished), face (the heading 0..7, 45 degree steps), frame (animation frame), top (a small counter /
   mode).  Headings 0, 2, 4, 6 are the compass directions: 0 = row + 1, 2 = column + 1, 4 = row - 1, 6 = column - 1. */
#define NO_MONSTER 0x190                /* monster index larger than any real one: nothing is ignored */
#define STEP_LENGTH 0x5000              /* a monster step: 5/16 cell in 16.16 */
#define NEAR_DISTANCE 0xa0000           /* 10 cells in 16.16: the monster notices the party */
#define FAR_DISTANCE 0xd0000            /* 13 cells: it loses it again */
#define ATTACK_DISTANCE 0x15000         /* about 1.3 cells: close enough to attack */
/* two fields of the monster type record that struct monster_type (records.h) does not name yet: the step length of
   each animation frame (u16 per frame from +0x29) and the growl sound (u16 at +0x3d, over the top byte of the flag
   word as records.h has it) */
#define MTYPE_OFS_STEP           0x29
#define MTYPE_OFS_SOUND          0x3d
#define MTYPE_STEP(t, frame)     (*(unsigned short *)((char *)(t) + MTYPE_OFS_STEP + (frame) * 2))
#define MTYPE_SOUND(t)           (*(unsigned short *)((char *)(t) + MTYPE_OFS_SOUND))
#include <stdlib.h>
#include <string.h>
#pragma intrinsic(abs)
int rng_next(void);
extern void move_step_vector(int *, int *, int, int);
extern struct monster_type *g_monster_types;
extern int g_party_x, g_party_y;        /* party position x (column), y (row), 16.16; the cells are the high halves */
extern int g_snd_base_monster;
extern void combat_monster_attack(struct monster *, unsigned char *, int);
extern void missile_step(struct placed_object *, int), missile_hit_party(struct placed_object *, int);
extern int thrown_item_step(struct placed_object *, int), missile_hit_monsters(struct placed_object *, int);

/* Rank the four compass headings by how well they lead to a target (col_delta, row_delta) away (16.16 fixed point):
   the heading along the longer axis ranks 4, then 3, 2, 1 (the other axis, then the two away from the target);
   targets on an axis give 3, 2, 1.  Returns the heading with rank 4 - choice (choice 0: the best, 1: the second
   best, ...), or the unchanged `heading` when nothing has that rank; choice 4 returns a random heading 0..7.
   The ranks are left in g_monster_dir_rank. */
int mon_pick_heading(int col_delta, int row_delta, int heading, int choice)
{
    int wanted_rank; int dcol; int drow; int dir; int sign_col; int sign_row;
    memset(g_monster_dir_rank, 0, 8);
    drow = row_delta >> 16;
    dcol = col_delta >> 16;
    sign_row = drow < 0 ? -1 : drow > 0;
    sign_col = dcol < 0 ? -1 : dcol > 0;
    if (dcol == 0) {
        if (sign_row == -1) { g_monster_dir_rank[4] = 3; g_monster_dir_rank[6] = 2; g_monster_dir_rank[2] = 1; }
        else if (sign_row == 1) { g_monster_dir_rank[0] = 3; g_monster_dir_rank[6] = 2; g_monster_dir_rank[2] = 1; }
    } else if (drow == 0) {
        if (sign_col == -1) { g_monster_dir_rank[6] = 3; g_monster_dir_rank[4] = 2; g_monster_dir_rank[0] = 1; }
        else if (sign_col == 1) { g_monster_dir_rank[2] = 3; g_monster_dir_rank[4] = 2; g_monster_dir_rank[0] = 1; }
    } else if (abs(dcol) >= abs(drow)) {
        if (sign_col == -1) {
            g_monster_dir_rank[6] = 4;
            if (sign_row == sign_col) { g_monster_dir_rank[4] = 3; g_monster_dir_rank[0] = 2; g_monster_dir_rank[2] = 1; }
            else { g_monster_dir_rank[0] = 3; g_monster_dir_rank[4] = 2; g_monster_dir_rank[2] = 1; }
        } else {
            g_monster_dir_rank[2] = 4;
            if (sign_row == -1) { g_monster_dir_rank[4] = 3; g_monster_dir_rank[0] = 2; g_monster_dir_rank[6] = 1; }
            else { g_monster_dir_rank[0] = 3; g_monster_dir_rank[4] = 2; g_monster_dir_rank[6] = 1; }
        }
    } else if (abs(drow) > abs(dcol)) {
        if (sign_row == -1) {
            g_monster_dir_rank[4] = 4;
            if (sign_col == sign_row) { g_monster_dir_rank[6] = 3; g_monster_dir_rank[2] = 2; g_monster_dir_rank[0] = 1; }
            else { g_monster_dir_rank[2] = 3; g_monster_dir_rank[6] = 2; g_monster_dir_rank[0] = 1; }
        } else {
            g_monster_dir_rank[0] = 4;
            if (sign_col == -1) { g_monster_dir_rank[6] = 3; g_monster_dir_rank[2] = 2; }
            else { g_monster_dir_rank[2] = 3; g_monster_dir_rank[6] = 2; }
            g_monster_dir_rank[4] = 1;
        }
    }
    wanted_rank = 4 - choice;
    if (wanted_rank) {
        for (dir = 0; dir < 8; dir++) {
            if (g_monster_dir_rank[dir] == wanted_rank) { heading = dir; break; }
        }
    } else {
        heading = (unsigned)(rng_next() * 8) >> 15;
    }
    return heading;
}

/* Advance a wandering monster's frame (6 frames per cycle); when the cycle wraps, put it at a random standable
   spot of a fixed area (rows 0x2d..0x3a, columns 0x42..0x4d, random fractions) and clear its top counter.
   monster_index is passed to move_can_stand_at to ignore the monster itself. */
void mon_wander_next_target(struct monster *monster, int monster_index)
{
    int row, col;
    monster->frame = (monster->frame + 1) % 6;
    if (monster->frame == 0) {
        do {
            col = (((unsigned)(rng_next() * 12) >> 15) + 0x42) << 16;
            col |= (unsigned)(rng_next() * 0xffff) >> 15;
            row = (((unsigned)(rng_next() * 14) >> 15) + 0x2d) << 16;
            row |= (unsigned)(rng_next() * 0xffff) >> 15;
        } while (move_can_stand_at(row, col, monster_index) == 0);
        monster->top = 0;
        monster->row = row;
        monster->col = col;
    }
}

/* Think routine of monster type 8 (the stalker): turn towards the party, then choose the mode: while in mode 3
   it wanders (mon_wander_next_target) and does not move; each frame there is a 5% chance of entering that mode;
   when next to the party (within 1 cell in both axes) it starts an attack (attack phase 1) and 9% of the time
   switches to mode 1; at a distance there is a 25% chance of starting an attack (mode 2). */
void mon_think_type8_stalker(struct monster *monster, int monster_index)
{
    int to_party_col, to_party_row, cells_col, cells_row;
    to_party_col = g_party_x - monster->col;
    to_party_row = g_party_y - monster->row;
    cells_col = abs((monster->col >> 16) - (g_party_x >> 16));
    cells_row = abs((monster->row >> 16) - (g_party_y >> 16));
    monster->face = mon_pick_heading(to_party_col, to_party_row, monster->face, 0);
    monster->unk_bit0 = 1;
    if (monster->top == 3) {
        mon_wander_next_target(monster, monster_index);
        monster->unk_bit0 = 0;
    } else if ((int)((unsigned)(rng_next() * 100) >> 15) > 0x5f) {
        monster->top = 3;
        monster->unk_bit0 = 0;
        monster->frame = 0;
    } else if (cells_col <= 1 && cells_row <= 1) {
        monster->state = 1;
        monster->unk_bit0 = 0;
        monster->top = 0;
        if ((int)((unsigned)(rng_next() * 100) >> 15) > 0x5a) monster->top = 1;
    } else if ((int)((unsigned)(rng_next() * 100) >> 15) < 0x19) {
        monster->state = 1;
        monster->top = 2;
        monster->unk_bit0 = 0;
    }
}

/* Think routine of monster type 15 (a static monster): 2.5% of the frames it starts an attack (attack phase 1),
   otherwise it only advances its animation frame. */
void mon_think_type15_static(struct monster *monster)
{
    if ((int)((unsigned)(rng_next() * 1000) >> 15) >= 0x3cf) {
        monster->state = 1;
        return;
    }
    monster->state = 0;
    monster->frame = (monster->frame + 1) % g_monster_types[monster->type].frames;
}

/* Compute the position one step (STEP_LENGTH on the longer axis, the other scaled) from the monster towards the
   party and store it in *out_col / *out_row (the monster's own position when it stands on the party's cell). */
void mon_step_toward_party(int *out_col, int *out_row, struct monster *monster)
{
    int col_diff, row_diff;
    col_diff = (g_party_x >> 16) - (monster->col >> 16);
    row_diff = (g_party_y >> 16) - (monster->row >> 16);
    if (row_diff == 0) {
        if (col_diff == 0) {
            *out_col = monster->col;
            *out_row = monster->row;
        } else col_diff = 0x5000;
    } else if (col_diff == 0) {
        if (row_diff == 0) {
            *out_col = monster->col;
            *out_row = monster->row;
        } else row_diff = 0x5000;
    } else if (abs(col_diff) > abs(row_diff)) {
        col_diff = 0x5000;
        row_diff = (row_diff * 0x5000 + 0x2800) / 0x5000;
    } else if (abs(row_diff) > abs(col_diff)) {
        row_diff = 0x5000;
        col_diff = (col_diff * 0x5000 + 0x2800) / 0x5000;
    } else {
        col_diff = 0x5000;
        row_diff = col_diff;
    }
    *out_col = monster->col + col_diff;
    *out_row = monster->row + row_diff;
}

/* Move an "ambient" monster one step along its heading.  A sleeping one (move_pending 0) wakes when it is in view
   and the party is within 4 cells (types 0x4c and 0x4b play a sound as they wake).  An awake one steps STEP_LENGTH
   along its heading (type 0x51 stays in place), advancing its animation frame; type 0x51 vanishes after frame 3
   in mode 2, and every other monster counts a mode up at each full animation cycle and vanishes at mode 3.  A
   blocked step makes it vanish (absent). */
void mon_move_ambient(struct monster *monster, struct monster_type *monster_type, int monster_index)
{
    int speed, angle, cells_col, cells_row, new_row, new_col, step_col, step_row;
    if (!monster->unk_bit0) {
        if (g->level_map[monster->cell] & CELL_IN_VIEW) {
            cells_col = abs((monster->col >> 16) - (g_party_x >> 16));
            cells_row = abs((monster->row >> 16) - (g_party_y >> 16));
            if (cells_col <= 4 && cells_row <= 4) {
                monster->unk_bit0 = 1;
                monster->frame = 0;
                if (monster->type == 0x4c) snd_sfx_queue(0x30, 0xff, 0, 1);
                else if (monster->type == 0x4b) snd_sfx_queue(0x2e, 0xff, 0, 1);
            }
        }
        return;
    }
    if (monster->type != 0x51) speed = STEP_LENGTH;
    else speed = 0;
    angle = (8 - monster->face) * DEG_45;
    if (angle >= DEG_360) angle -= DEG_360;
    move_step_vector(&step_col, &step_row, speed, angle);
    new_col = step_col + monster->col;
    new_row = step_row + monster->row;
    if (move_can_stand_at(new_row, new_col, monster_index)) {
        monster->cell = (new_row >> 16) * g_level_header.width + (new_col >> 16);
        monster->col = new_col;
        monster->row = new_row;
        monster->frame = (monster->frame + 1) % monster_type->frames;
        if (monster->type == 0x51 && monster->frame == 3 && monster->top == 2) {
            monster->top = 0;
            monster->absent = 1;
        }
        if (monster->frame == 0) {
            monster->top++;
            if (monster->top == 3) {
                monster->top = 0;
                monster->absent = 1;
            }
        }
    } else monster->absent = 1;
}

/* Does the party look repellent to monster type `type_id`?  True when a living member is invisible
   (EFFECT_INVISIBLE), or when every living member is invisible to undead and the type is an undead of at most
   4 hit dice; such a monster does not hunt the party (see mon_think). */
int mon_cannot_see_party(int type_id)
{
    int invisible, living, undead_blind, i;
    invisible = 0; undead_blind = 0; living = 0;
    for (i = 0; i < PARTY_SIZE; i++) {
        if (g->party[i].status < MEMBER_DEAD) {
            living++;
            if (g->party[i].effects & EFFECT_INVISIBLE) invisible = 1;
            if (g->party[i].effects & EFFECT_INVIS_UNDEAD) {
                if ((g_monster_types[type_id].flags & MTYPE_UNDEAD) && g_monster_types[type_id].hit_dice <= 4) undead_blind++;
            }
        }
    }
    if (invisible || undead_blind == living) return 1;
    return 0;
}

/* The monster's decision for this frame: choose a heading and a mode.  `choice` is the rank of the heading wanted
   (0 = best, higher after a blocked step; 1 for erratic monsters whose step count ran out) and monster_index the
   monster's own index.  Types 8 and 15 have their own routines.  Erratic monsters just pick a random heading and a
   number of steps.  Otherwise the target is the party's position, or a random point of the map when the party is
   repellent (mon_cannot_see_party); mon_pick_heading gives the wanted heading (reversed for fleeing monsters).
   Within 10 cells it hunts and may growl (a sound of the type); within about 1.3 cells and on the right heading it
   starts an attack; beyond 13 cells a hunting monster loses the party and waits.  A monster that is not facing the
   wanted heading turns one step per frame (g_monster_turn_step) and stops moving; one that faces it moves on.  A
   non-zero top counter makes it keep walking and count down.  Type 9 turns at once.  The random generator is
   reseeded from the clock on entry and exit. */
void mon_think(struct monster *monster, int monster_index, int choice)
{
    int drow, dcol, want;
    if (monster->type == 8) {
        mon_think_type8_stalker(monster, monster_index);
        return;
    }
    if (monster->type == 0xf) {
        if (g->level_map[monster->cell] & CELL_IN_VIEW) mon_think_type15_static(monster);
        return;
    }
    if (monster->erratic) {
        monster->face = (unsigned)(rng_next() * 8) >> 15;
        monster->unk_bit0 = 1;
        monster->hp = (unsigned)(rng_next() * 25) >> 15;
        return;
    }
    rng_seed_from_ticks((unsigned short)clock_boot_ticks());
    if (mon_cannot_see_party(monster->type)) {
        dcol = g_level_header.width * rng_next();
        drow = g_level_header.height * rng_next();
        dcol = g_party_x - ((int)((unsigned)dcol >> 15) << 16);
        drow = g_party_y - ((int)((unsigned)drow >> 15) << 16);
    } else {
        dcol = ((g_party_x >> 16) - (monster->col >> 16)) << 16;
        drow = ((g_party_y >> 16) - (monster->row >> 16)) << 16;
    }
    want = mon_pick_heading(dcol, drow, monster->face, choice);
    if (monster->unk_8 & MONSTER_FLEES) want = (want + 4) % 8;
    if (mon_cannot_see_party(monster->type)) want = (want + 4) % 8;
    if (dcol == 0 || drow == 0) monster->top = 0;
    if (abs(dcol) <= NEAR_DISTANCE && abs(drow) <= NEAR_DISTANCE) {
        if (monster->ai & 2) {
            monster->ai = 1;
        }
        monster->unk_bit0 = 1;
        if (!(monster->unk_8 & MONSTER_FLEES)) {
            monster->top = 0;
            if ((int)((unsigned)(rng_next() * 1000) >> 15) > 0x3de)
                snd_sfx_queue(MTYPE_SOUND(&g_monster_types[monster->type]) + g_snd_base_monster, 0xff, 0, 1);
            if (abs(dcol) <= ATTACK_DISTANCE && abs(drow) <= ATTACK_DISTANCE && choice == 0 && monster->face == want) {
                monster->state = 1;
                monster->ai = 1;
                return;
            }
        }
    } else if (abs(dcol) >= FAR_DISTANCE || abs(drow) >= FAR_DISTANCE) {
        if (monster->ai & 1) {
            monster->ai = 2;
            monster->unk_bit0 = 0;
        }
    } else monster->unk_bit0 = 1;
    if (monster->type == 9 && (monster->col >> 16) == 0x18 && (monster->row >> 16) == 7 && monster->face != want) monster->face = want;
    if (monster->top) {
        monster->unk_bit0 = 1;
        monster->top--;
        return;
    }
    if (choice && monster->type != 0x21) {
        monster->face = want;
        monster->top = ((unsigned)(rng_next() * 2) >> 15) + 1;
        monster->unk_bit0 = 1;
    }
    if (monster->type == 0x21) {
        want = monster->face;
        monster->unk_bit0 = 0;
    }
    if (monster->face != want) {
        if (monster->type == 9) monster->face = want;
        else {
            monster->face = (monster->face + g_monster_turn_step[(monster->face + 8 - want) % 8]) % 8;
            monster->unk_bit0 = 0;
        }
    } else if (!mon_cannot_see_party(monster->type)) {
        if (!monster->unk_bit0) {
            if (choice == 0 && monster->ai) {
                monster->state = 1;
                monster->ai = 1;
            }
        } else if (monster->ai & 2) monster->unk_bit0 = 0;
    }
    rng_seed_from_ticks((unsigned short)clock_boot_ticks());
}

/* Move monster `monster` (type record `monster_type`) until its move_pending flag clears: first let it think
   (mon_think), then take a step along the heading at the speed of its current frame (stepping movement mode only
   every other frame); a step into a blocked cell makes a type-8 monster switch to mode 3, other monsters think again
   (up to 3 retries) and then give up fleeing.  An erratic monster counts its steps down (in the hit point field) and
   thinks again when they run out.  Type 9 walks along row 7 to column 0x18, ignoring the map. */
void mon_move(struct monster *monster, struct monster_type *monster_type, int monster_index)
{
    int tries, angle, speed, new_row, new_col, step_col, step_row;
    tries = 0;
    if (monster->erratic) {
        if (monster->hp == 0) mon_think(monster, monster_index, 1);
        else {
            monster->hp--;
            monster->unk_bit0 = 1;
        }
    } else mon_think(monster, monster_index, tries);
    while (monster->unk_bit0) {
        if (monster->type == 9) {
            if ((monster->col >> 16) != 0x18 || (monster->row >> 16) != 7) {
                monster->col += 0x10000;
                monster->cell = (monster->row >> 16) * g_level_header.width + (monster->col >> 16);
            }
        } else {
            if (!g_opt_step_movement || !(monster->frame & 1)) {
                speed = MTYPE_STEP(monster_type, monster->frame);
                angle = (8 - monster->face) * DEG_45;
                if (angle >= DEG_360) angle -= DEG_360;
                move_step_vector(&step_col, &step_row, speed, angle);
                new_col = step_col + monster->col;
                new_row = step_row + monster->row;
            } else {
                new_col = monster->col;
                new_row = monster->row;
            }
            if (move_can_stand_at(new_row, new_col, monster_index)) {
                monster->cell = (new_row >> 16) * g_level_header.width + (new_col >> 16);
                monster->col = new_col;
                monster->row = new_row;
                monster->frame = (monster->frame + 1) % monster_type->frames;
            } else if (monster->type == 8) {
                monster->top = 3;
                monster->frame = 0;
                monster->unk_bit0 = 0;
            } else if (tries < 3) {
                tries++;
                monster->top = 0;
                mon_think(monster, monster_index, tries);
                continue;
            } else {
                monster->unk_8 &= ~MONSTER_FLEES;
            }
        }
        monster->unk_bit0 = 0;
    }
}

/* Advance the world by one game frame.  Monsters (while the world is active): each one that is present counts its
   timer down; when it reaches 0 the monster either attacks (attack phase 1, combat_monster_attack), recovers from an
   attack, or moves (mon_move / mon_move_ambient, or just animates) and then waits for the type's delay (x3 when
   slow).  Fixtures animate through their frames.  Thrown floor items in flight are stepped and removed from the
   list when they land.  Missiles of type < 8 are stepped by missile_step and removed when finished; the others
   hit the party and monsters when their cell is blocked, type 8 lives for `count` frames. */
void world_step(void)
{
    int i; struct monster *monster; struct monster_type *type; struct placed_object *obj; unsigned char *object_type;
    if (g_world_active) {
        for (i = 0; i < g_level_header.n_monsters; i++) {
            monster = &g->monsters[i];
            type = &g_monster_types[monster->type];
            if (monster->absent) continue;
            if (monster->timer == 0) {
                if (monster->unk_8 & 8) monster->unk_8 &= ~8;
                switch (monster->state) {
                case 1:
                    monster->state = 2;
                    combat_monster_attack(monster, (unsigned char *)type, i);
                    monster->timer = type->wait;
                    if (monster->unk_8 & MONSTER_SLOW) monster->timer *= 3;
                    break;
                case 2:
                    monster->timer = 7;
                    monster->state = 0;
                    if (monster->unk_8 & MONSTER_SLOW) monster->timer *= 3;
                    break;
                case 3:
                    monster->state = 0;
                case 0:
                    if (monster->ai || monster->erratic) mon_move(monster, type, i);
                    else if (monster->ambient) mon_move_ambient(monster, type, i);
                    else if (type->frames) monster->frame = (monster->frame + 1) % type->frames;
                    monster->timer = type->wait;
                    if (monster->unk_8 & MONSTER_SLOW) monster->timer *= 3;
                    break;
                }
            } else monster->timer--;
        }
    }
    for (i = 0; i < g_level_header.n_fixtures; i++) {
        obj = &g_fixtures[i];
        if (obj->type != 0x54) {
            object_type = g_fixture_types + obj->type * OBJECT_TYPE_SIZE;
            obj->frame = (obj->frame + 1) % object_type[5];
        }
    }
    for (i = 0; i < g_level_header.n_floor_items; i++) {
        obj = &g->floor_items[i];
        if (obj->unk_bit9 && thrown_item_step(obj, 1)) {      /* unk_bit9: the item is in flight (thrown) */
            memmove(&g->floor_items[i], &g->floor_items[i + 1], (g_level_header.n_floor_items - 1 - i) * sizeof g->floor_items[0]);
            i--;
            g_level_header.n_floor_items--;
        }
    }
    for (i = 0; i < g_missile_count; i++) {
        obj = &g_missiles[i];
        object_type = g_missile_types + obj->type * OBJECT_TYPE_SIZE;
        if (obj->type < 8) {
            if (g_world_active) {
                missile_step(obj, 1);
                if (obj->state) {
                    missile_remove(i);
                    i--;
                }
            }
        } else {
            if (g_world_active) {
                if (!move_can_stand_at(obj->row, obj->col, NO_MONSTER)) {
                    if (obj->type != 8 || obj->frame == 0) {
                        missile_hit_party(obj, 1);
                        missile_hit_monsters(obj, 1);
                    }
                }
                if (obj->type == 8) {
                    if (obj->count == 0) {
                        missile_remove(i);
                        i--;
                        continue;
                    }
                    obj->count--;
                }
            }
            obj->frame = (obj->frame + 1) % object_type[5];
        }
    }
}
