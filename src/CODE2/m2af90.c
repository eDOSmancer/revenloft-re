#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
short g_pause_requested;
short g_move_limit_5;
short g_move_limit_4;
short g_move_limit_3;
short g_move_limit_2;
short g_move_limit_1;
short g_move_limit;
unsigned char g_monster_dir_rank[1216];
/* BSS end */
#include "codes.h"
#include "c2eng.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2pf.h"
#include "c2world.h"
/* Monster movement and the per-frame world step.  Entry points: world_step (steps every monster, fixture,
   thrown floor item and missile once per game frame), mon_think (a monster chooses a heading and a mode),
   mon_move and mon_move_ambient (move it), mon_pick_heading (rank the four compass headings towards a target).
   A monster record (22 bytes, struct monster in records.h) is viewed through a separate local struct in each
   function below: position as 16.16 fixed point row and column (the cell is the high half), the flags word
   copied from the monster type (hunting / waiting / erratic / flees / slow ...), the cell index, type, a timer
   that counts down between actions, a count (hit points) and a bit-field word: move_pending, attack_phase
   (0 none, 1 attack starts, 2 attack finished), heading (0..7, 45 degree steps), frame (animation frame), top
   (a small counter / mode).  Headings 0, 2, 4, 6 are the compass directions: 0 = row + 1, 2 = column + 1,
   4 = row - 1, 6 = column - 1. */
#define MONSTER_RECORD_SIZE 0x16
#define MONSTER_TYPE_SIZE 0x45          /* bytes of a monster type record */
#define MONSTER_TYPE_HIT_DICE 0x1d      /* offset of its hit dice */
#define MONSTER_TYPE_FLAGS 0x3a         /* offset of its flags word (MTYPE_UNDEAD ...) */
#define OBJECT_TYPE_SIZE 7              /* bytes of a fixture / missile type record; byte 5 is its frame count */
#define NO_MONSTER 0x190                /* monster index larger than any real one: nothing is ignored */
#define STEP_LENGTH 0x5000              /* a monster step: 5/16 cell in 16.16 */
#define DEGREES_PER_HEADING 45
#define DEGREES_FULL 0x168
#define MONSTER_ABSENT_FLAG 0x2000000   /* flags word: not present (dead or hidden today) */
#define MONSTER_FLEES 0x10              /* flags word: runs away instead of attacking */
#define MONSTER_SLOW 0x80               /* flags word: waits three times as long between actions */
#define MONSTER_AMBIENT 0x4000000       /* flags word: moves with mon_move_ambient */
#define MONSTER_HUNTING 0x10000000      /* flags word: follows the party */
#define MONSTER_WAITING 0x20000000      /* flags word: has lost the party, stands still */
#define MONSTER_ERRATIC 0x40000000      /* flags word: moves in random directions */
#define MONSTER_ACTIVE_MASK 0x70000000  /* any of the three movement states */
#define NEAR_DISTANCE 0xa0000           /* 10 cells in 16.16: the monster notices the party */
#define FAR_DISTANCE 0xd0000            /* 13 cells: it loses it again */
#define ATTACK_DISTANCE 0x15000         /* about 1.3 cells: close enough to attack */
/* Rank the four compass headings by how well they lead to a target (col_delta, row_delta) away (16.16 fixed point):
   the heading along the longer axis ranks 4, then 3, 2, 1 (the other axis, then the two away from the target);
   targets on an axis give 3, 2, 1.  Returns the heading with rank 4 - choice (choice 0: the best, 1: the second
   best, ...), or the unchanged `heading` when nothing has that rank; choice 4 returns a random heading 0..7.
   The ranks are left in g_monster_dir_rank. */
#include <stdlib.h>
void *memset(void *, int, unsigned);

int mon_pick_heading(int col_delta, int row_delta, int heading, int choice)
{
    int wanted_rank; int dcol; int drow; int dir; int sign_col; int sign_row;
    memset(g_monster_dir_rank, 0, 8);
    drow = row_delta >> 16;
    dcol = col_delta >> 16;
    { int copy; copy = dcol; dcol = copy; } /* STANDIN: copy out and back, dx +4 savings: dx sorts ahead of dy / sx at 58 and takes EBX (original dy ECX, dx EBX, sx ESI) */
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
        heading = (unsigned)(rand() * 8) >> 15;
    }
    return heading;
}

/* Advance a wandering monster's frame (6 frames per cycle); when the cycle wraps, put it at a random standable
   spot of a fixed area (rows 0x2d..0x3a, columns 0x42..0x4d, random fractions) and clear its top counter.
   monster_index is passed to move_can_stand_at to ignore the monster itself. */
union fixed16 { int value; struct { short frac, cell; } part; };
struct wander_monster { int row, col; int pad[3]; unsigned short unused_0 : 6, frame : 3, unused_9 : 5, top : 2; };
int rand(void); extern short move_can_stand_at(int, int, int);
void mon_wander_next_target(struct wander_monster *monster, int monster_index)
{
    union fixed16 pos2, pos;
    monster->frame = (monster->frame + 1) % 6;
    if (monster->frame == 0) {
        do {
            pos2.part.cell = ((unsigned)(rand() * 12) >> 15) + 0x42;
            pos2.part.frac = (unsigned)(rand() * 0xffff) >> 15;
            pos.part.cell = ((unsigned)(rand() * 14) >> 15) + 0x2d;
            pos.part.frac = (unsigned)(rand() * 0xffff) >> 15;
        } while (move_can_stand_at(pos.value, pos2.value, monster_index) == 0);
        monster->top = 0;
        monster->row = pos.value;
        monster->col = pos2.value;
    }
}

extern void mon_wander_next_target(struct wander_monster *m, int b);
/* Think routine of monster type 8 (the stalker): turn towards the party, then choose the mode: while in mode 3
   it wanders (mon_wander_next_target) and does not move; each frame there is a 5% chance of entering that mode;
   when next to the party (within 1 cell in both axes) it starts an attack (attack phase 1) and 9% of the time
   switches to mode 1; at a distance there is a 25% chance of starting an attack (mode 2). */
int rand(void);
int abs(int);
#pragma intrinsic(abs)
struct stalker_monster { int row, col; unsigned char byte_8, byte_9, byte_a, byte_b; short cell, type, timer, count; unsigned short move_pending : 1, attack_lo : 1, attack_hi : 1, heading : 3, frame : 3, unused_9 : 5, top : 2; };
extern int g_party_x, g_party_y;
#define g_party_col (*(short *)((char *)&g_party_x + 2)) /* STANDIN: view, g_party_x + 0x2 */
#define g_party_row (*(short *)((char *)&g_party_y + 2)) /* STANDIN: view, g_party_y + 0x2 */



void mon_think_type8_stalker(struct stalker_monster *monster, int monster_index)
{
    int to_party_col, to_party_row, cells_col, cells_row, diff;
    { extern int g_view_param_a, g_ray_column_base, g_ray_x, g_ray_origin_y; int d; d = g_view_param_a; d = g_ray_column_base; d = g_ray_x; d = g_ray_origin_y; } /* STANDIN: dead reads of scalars this function does not use - zero-savings -oa memory nodes in the pass-1 conflict list, in place of the nodes the party cell words 0x755d2 / 0x755d6 had as globals of their own (they are views of the position ints) */
    to_party_col = g_party_x;
    to_party_col -= monster->col;
    to_party_row = g_party_y - monster->row;
    diff = ((short *)monster)[3] - g_party_col;
    cells_col = abs(diff);
    diff = ((short *)monster)[1] - g_party_row;
    cells_row = abs(diff);
    monster->heading = mon_pick_heading(to_party_col, to_party_row, monster->heading, 0);
    monster->move_pending = 1;
    if (monster->top == 3) {
        mon_wander_next_target(monster, monster_index);
        monster->move_pending = 0;
    } else if ((int)((unsigned)(rand() * 100) >> 15) > 0x5f) {
        monster->top = 3;
        monster->move_pending = 0;
        monster->frame = 0;
    } else if (cells_col <= 1 && cells_row <= 1) {
        monster->attack_lo = 1;
        monster->move_pending = 0;
        monster->attack_hi = 0;
        monster->top = 0;
        if ((int)((unsigned)(rand() * 100) >> 15) > 0x5a) monster->top = 1;
    } else if ((int)((unsigned)(rand() * 100) >> 15) < 0x19) {
        monster->attack_lo = 1;
        monster->top = 2;
        monster->move_pending = 0;
        monster->attack_hi = 0;
    }
}

int rand(void);
int abs(int);
#pragma intrinsic(abs)
/* the monster record as mon_think_type15_static sees it */
struct static_monster { int row, col; int flags; unsigned short cell, type; short timer, count; unsigned short unused_0 : 1, attack_phase : 2, heading : 3, frame : 3, unused_9 : 5, top : 2; }; /* struct stalker_monster under its own tag: mon_think_type15_static is a part of its own in the module merge */
/* the monster type record (NPCS.DAT): frames = animation frames, wait = ticks between actions, snd = sound id */
struct monster_type_view { char unk_0[0x19]; unsigned char frames; char unk_1a[0xb]; short wait; char unk_27[0x16]; unsigned short snd; char unk_end[6]; };
extern struct monster_type_view *g_monster_types; /* the module declaration; mon_think_type15_static reads the scalar (original: mov edx, [0x72230]) */
struct quest_flags_view { int words[12]; struct monster_type_view *monster_types; int after; };
extern struct quest_flags_view g_quest_flags;
/* STANDIN: the monster-type table pointer g_monster_types read as a member (+0x30) of a record view of g_quest_flags: -1 memory node; the module declares g_monster_types as a scalar pointer */
/* Think routine of monster type 15 (a static monster): 2.5% of the frames it starts an attack (attack phase 1),
   otherwise it only advances its animation frame. */
void mon_think_type15_static(struct static_monster *monster)
{
    if ((int)((unsigned)(rand() * 1000) >> 15) >= 0x3cf) {
        monster->attack_phase = 1;
        return;
    }
    monster->attack_phase = 0;
    monster->frame = (monster->frame + 1) % g_monster_types[monster->type].frames;
}

/* Compute the position one step (STEP_LENGTH on the longer axis, the other scaled) from the monster towards the
   party and store it in *out_col / *out_row (the monster's own position when it stands on the party's cell).
   The party cell is read as the high half of the party position. */
int abs(int);
#pragma intrinsic(abs)
struct position_monster { int row, col; };
extern int g_party_x, g_party_y;   /* party position x, y (16.16); the cells are their high words */
void mon_step_toward_party(int *out_col, int *out_row, struct position_monster *monster)
{
    int col_diff, row_diff;
    col_diff = ((short *)&g_party_x)[1] - ((short *)monster)[3];
    row_diff = ((short *)&g_party_y)[1] - ((short *)monster)[1];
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
   blocked step makes it vanish (the `gone` bit = MONSTER_ABSENT).  The STANDIN lines only steer the register
   allocator's conflict list. */
int abs(int);
#pragma intrinsic(abs)
/* struct FIX: defined above */
struct ambient_monster { int row, col; unsigned char byte_8, byte_9, byte_a, flag_b0 : 1, gone : 1, flag_b2 : 6; unsigned short cell, type; short timer, count; unsigned short move_pending : 1, attack_lo : 1, attack_hi : 1, heading : 3, frame : 3, unused_9 : 5, top : 2; };
extern void snd_sfx_queue(int, int, int, int), move_step_vector(int *, int *, int, int);
 /* STANDIN: declared int (the callee returns a short in AX); with the int local below this adds one pass-1 temp in the call block without a cwde */
struct map_cell_bits { unsigned short wall : 6, in_view : 1, door : 1, bits_8_9 : 2, seen : 1, mark : 1, rest : 4; };
extern struct map_cell_bits g_level_map[];
#include "world.h"
#define move_can_stand_at ((int (*)(int, int, char *))move_can_stand_at)   /* STANDIN: prototype cast, reproduces the original call code */
struct party_pos_view { unsigned short frac; short cell; };
/* STANDIN: party x/y cells read as record members through the level record (0x755d0 = B00075618_b1 - 0x48, 0x755d4 = - 0x44) - removes two zero-savings -oa memory nodes; the module declares the cells as scalars */
#define PARTY_X (*(struct party_pos_view *)((char *)&B00075618_b1 - 0x48))
#define PARTY_Y (*(struct party_pos_view *)((char *)&B00075618_b1 - 0x44))
/* the map width g_level_map_width read as the level-record member (world.h): no memory node */
void mon_move_ambient(struct ambient_monster *monster, char *monster_type, char *monster_index)
{
    int speed, angle, cells_col, cells_row, can_move; union fixed16 new_row, new_col, step_col, step_row; short row_offset;
    if (!monster->move_pending) {
        if (g_level_map[monster->cell].in_view) {
            cells_col = abs(((short *)monster)[3] - PARTY_X.cell);
            cells_row = abs(((short *)monster)[1] - PARTY_Y.cell);
            if (cells_col <= 4 && cells_row <= 4) {
                monster->move_pending = 1;
                monster->frame = 0;
                if (monster->type == 0x4c) snd_sfx_queue(0x30, 0xff, 0, 1);
                else if (monster->type == 0x4b) snd_sfx_queue(0x2e, 0xff, 0, 1);
            }
        }
        return;
    }
    if (monster->type != 0x51) speed = STEP_LENGTH;
    else speed = 0;
    angle = (8 - monster->heading) * DEGREES_PER_HEADING;
    if (angle >= DEGREES_FULL) angle -= DEGREES_FULL;
    move_step_vector(&step_col.value, &step_row.value, speed, angle);
    new_col.value = step_col.value + monster->col;
    new_row.value = step_row.value + monster->row;
    can_move = move_can_stand_at(new_row.value, new_col.value, monster_index); /* STANDIN: result through the int local n - adds one single-block temp (savings 4) in the call block of the pass-1 list */
    if ((short)can_move) { /* STANDIN: the cast tests AX as the short return value (test ax, ax) */
        row_offset = new_row.part.cell * B00075618_b1.width;
        monster->cell = new_col.part.cell + row_offset;
        monster->col = new_col.value;
        monster->row = new_row.value;
        monster->frame = (monster->frame + 1) % *(unsigned char *)(monster_type + 0x19);
        if (monster->type == 0x51 && monster->frame == 3 && monster->top == 2) {
            monster->top = 0;
            monster->gone = 1;
        }
        if (monster->frame == 0) {
            monster->top++;
            if (monster->top == 3) {
                monster->top = 0;
                monster->gone = 1;
            }
        }
    } else monster->gone = 1;
}

#undef move_can_stand_at
#undef PARTY_X
#undef PARTY_Y
/* Does the party look repellent to monster type `type_id`?  True when a living member is invisible
   (EFFECT_INVISIBLE), or when every living member is invisible to undead and the type is an undead of at most
   4 hit dice; such a monster does not hunt the party (see mon_think). */
#include "chars.h"
#define g_member0_flags (g_party[0].status)
  
/* struct monster_type_view: defined above */
extern struct monster_type_view *g_monster_types;
#define MEMBER_STATUS_OF(k) (*(unsigned short *)((char *)&g_member0_flags + (k) * MEMBER_SIZE))
#define MEMBER_EFFECTS_OF(k)  (g_party[k].effects)
int mon_cannot_see_party(int type_id)
{
    int invisible, living, undead_blind, i;
    invisible = 0; undead_blind = 0; living = 0;
    for (i = 0; i < PARTY_SIZE; i++) {
        if (MEMBER_STATUS_OF(i) < MEMBER_DEAD) {
            living++;
            if (MEMBER_EFFECTS_OF(i) & EFFECT_INVISIBLE) invisible = 1;
            if (MEMBER_EFFECTS_OF(i) & EFFECT_INVIS_UNDEAD) {
                if ((*(int *)((char *)g_monster_types + type_id * MONSTER_TYPE_SIZE + MONSTER_TYPE_FLAGS) & MTYPE_UNDEAD) && *(unsigned char *)((char *)g_monster_types + type_id * MONSTER_TYPE_SIZE + MONSTER_TYPE_HIT_DICE) <= 4) undead_blind++;
            }
        }
    }
    if (invisible || undead_blind == living) return 1;
    return 0;
}

#undef MEMBER_STATUS_OF
#undef MEMBER_EFFECTS_OF
extern void mon_think_type8_stalker(struct stalker_monster *m, int b);
extern struct monster_type_view *g_monster_types; 
extern struct quest_flags_view g_quest_flags;

struct thinking_monster { int row, col; int flags; unsigned short cell, type; short timer, count; unsigned short move_pending : 1, attack_phase : 2, heading : 3, frame : 3, unused_9 : 5, top : 2; };
/* struct map_cell_bits: defined above */
extern struct map_cell_bits g_level_map[];
struct snd_base_view { int value; };
extern struct snd_base_view g_snd_base_monster; /* STANDIN: record view, -1 memory node */
#include "world.h"
#define mon_think_type8_stalker ((void (*)(struct thinking_monster *, char *))mon_think_type8_stalker)   /* STANDIN: prototype cast, reproduces the original call code */
union party_pos { int value; struct { unsigned short frac; short cell; } part; };
/* STANDIN: the party cells read as records through the level record (0x755d0 = B00075618_b1 - 0x48, 0x755d4 = - 0x44): -4 memory nodes; the module declares the cells as scalars */
#define PARTY_X (*(union party_pos *)((char *)&B00075618_b1 - 0x48))
#define PARTY_Y (*(union party_pos *)((char *)&B00075618_b1 - 0x44))
/* the map size as level-record members (world.h), no memory node */
extern short g_monster_turn_step[];

extern void rng_seed_from_ticks(int), snd_sfx_queue(int, int, int, int);
/* The monster's decision for this frame: choose a heading and a mode.  `choice` is the rank of the heading wanted
   (0 = best, higher after a blocked step; 1 for held monsters) and monster_index the monster's own index.
   Types 8 and 15 have their own routines.  Erratic monsters (MONSTER_ERRATIC) just pick a random heading.  Otherwise
   the target is the party's position, or a random point of the map when the party is repellent
   (mon_cannot_see_party); mon_pick_heading gives the wanted heading (reversed for fleeing monsters).  Within 10 cells it
   hunts and may growl (a sound of the type); within about 1.3 cells and on the right heading it starts an attack;
   beyond 13 cells a hunting monster loses the party and waits.  A monster that is not facing the wanted heading
   turns one step per frame (g_monster_turn_step) and stops moving; one that faces it moves on.  A non-zero top counter
   makes it keep walking and count down.  Type 9 turns at once.  The random generator is reseeded from the clock on entry
   and exit. */
void mon_think(struct thinking_monster *monster, char *monster_index, int choice)
{
    int drow, dcol, want;
    int tt; /* STANDIN: copy-through temp for dy */
    if (monster->type == 8) {
        mon_think_type8_stalker(monster, monster_index);
        return;
    }
    if (monster->type == 0xf) {
        if (g_level_map[monster->cell].in_view) mon_think_type15_static((struct static_monster *)monster);
        return;
    }
    if (monster->flags & MONSTER_ERRATIC) {
        monster->heading = (unsigned)(rand() * 8) >> 15;
        monster->move_pending = 1;
        monster->count = (unsigned)(rand() * 25) >> 15;
        return;
    }
    rng_seed_from_ticks((unsigned short)pf_boot_ticks());
    if (mon_cannot_see_party(monster->type)) {
        dcol = B00075618_b1.width;
        dcol *= rand();
        tt = B00075618_b1.height; drow = tt; /* STANDIN: copy through tt (+1 in-block node) */
        drow *= rand();
        dcol = PARTY_X.value - ((int)((unsigned)dcol >> 15) << 16);
        drow = PARTY_Y.value - ((int)((unsigned)drow >> 15) << 16);
    } else {
        dcol = PARTY_X.part.cell - ((short *)monster)[3];
        drow = PARTY_Y.part.cell - ((short *)monster)[1];
        dcol <<= 16;
        drow <<= 16;
    }
    want = mon_pick_heading(dcol, drow, monster->heading, choice);
    if ((monster->flags & MONSTER_FLEES)) want = (want + 4) % 8;
    if (mon_cannot_see_party(monster->type)) want = (want + 4) % 8;
    if (abs(dcol) == 0 || abs(drow) == 0) monster->top = 0;
    if (abs(dcol) <= NEAR_DISTANCE && abs(drow) <= NEAR_DISTANCE) {
        if (monster->flags & MONSTER_WAITING) {
            monster->flags &= ~0x30000000;
            monster->flags |= 0x10000000;
        }
        monster->move_pending = 1;
        if (!(monster->flags & MONSTER_FLEES)) {
            monster->top = 0;
            if ((int)((unsigned)(rand() * 1000) >> 15) > 0x3de)
                snd_sfx_queue(g_quest_flags.monster_types[monster->type].snd + g_snd_base_monster.value, 0xff, 0, 1);
            if (abs(dcol) <= ATTACK_DISTANCE && abs(drow) <= ATTACK_DISTANCE && choice == 0 && monster->heading == want) {
                monster->attack_phase = 1;
                monster->flags &= ~0x30000000;
                monster->flags |= 0x10000000;
                return;
            }
        }
    } else if (abs(dcol) >= FAR_DISTANCE || abs(drow) >= FAR_DISTANCE) {
        if (monster->flags & MONSTER_HUNTING) {
            monster->flags &= ~0x30000000;
            monster->move_pending = 0;
            monster->flags |= 0x20000000;
        }
    } else monster->move_pending = 1;
    if (monster->type == 9 && ((short *)monster)[3] == 0x18 && ((short *)monster)[1] == 7 && monster->heading != want) monster->heading = want;
    if (monster->top) {
        monster->move_pending = 1;
        monster->top--;
        return;
    }
    if (choice && monster->type != 0x21) {
        monster->heading = want;
        monster->top = ((unsigned)(rand() * 2) >> 15) + 1;
        monster->move_pending = 1;
    }
    if (monster->type == 0x21) {
        want = monster->heading;
        monster->move_pending = 0;
    }
    if (monster->heading != want) {
        if (monster->type == 9) monster->heading = want;
        else {
            monster->heading = ((int)monster->heading + g_monster_turn_step[(int)(monster->heading + 8 - want) % 8]) % 8; /* STANDIN: operand order of the sum (movzx before the table load) */
            monster->move_pending = 0;
        }
    } else if (!mon_cannot_see_party(monster->type)) {
        if (!monster->move_pending) {
            if (choice == 0 && (monster->flags & 0x30000000)) {
                monster->attack_phase = 1;
                monster->flags &= ~0x30000000;
                monster->flags |= 0x10000000;
            }
        } else if (monster->flags & MONSTER_WAITING) monster->move_pending = 0;
    }
    rng_seed_from_ticks((unsigned short)pf_boot_ticks());
}

#undef mon_think_type8_stalker
#undef PARTY_X
#undef PARTY_Y
extern void mon_think(struct thinking_monster *monster, char *monster_index, int choice);
/* Move monster `monster` (type record `monster_type`) until its move_pending flag clears: first let it think
   (mon_think), then take a step along the heading at the speed of its current frame (stepping movement mode only
   every other frame); a step into a blocked cell makes a type-8 monster switch to mode 3, other monsters think again
   (up to 3 retries) and then give up (a bit of byte 8 is cleared).  A held monster counts down its hold timer
   instead.  Type 9 walks along row 7 to column 0x18, ignoring the map. */
#include "world.h"
#define move_can_stand_at ((short (*)(int, int, char *))move_can_stand_at)   /* STANDIN: prototype cast, reproduces the original call code */
/* struct FIX: defined above */
struct moving_monster { int row, col; unsigned char byte_8, byte_9, byte_a, flag_b0 : 6, held : 1, flag_b7 : 1; short cell, type, timer, count; unsigned short move_pending : 1, attack_lo : 1, attack_hi : 1, heading : 3, frame : 3, unused_9 : 5, top : 2; };
extern void move_step_vector(int *, int *, int, int); 
#define g_level_map_width (*(short *)((char *)&B00075618_b1 + 1)) /* STANDIN: view, B00075618_b1 + 0x1 */

void mon_move(struct moving_monster *monster, char *monster_type, char *monster_index)
{
    int tries, angle, speed; union fixed16 new_row, new_col, step_col, step_row; short row_offset;
    { int d; d = g_party_x; } /* STANDIN: dead read of a scalar this function does not use - one zero-savings -oa memory node in the pass-1 conflict list, in place of the node the map width had as a global of its own (it is a view of the level record) */
    tries = 0;
    if (monster->held) {
        if (((short *)monster)[9] == 0) mon_think(monster, monster_index, 1);
        else {
            ((short *)monster)[9]--;
            monster->move_pending = 1;
        }
    } else mon_think(monster, monster_index, tries);
    while (monster->move_pending) {
        if (((unsigned short *)monster)[7] == 9) {
            if (((short *)monster)[3] != 0x18 || ((short *)monster)[1] != 7)
            {
                row_offset = ((short *)monster)[1] * g_level_map_width;
                ((short *)monster)[3]++;
                ((short *)monster)[6] = row_offset + ((short *)monster)[3];
            }
        } else {
            if (!g_opt_step_movement || (g_opt_step_movement && !(monster->frame & 1))) {
                speed = *(unsigned short *)(monster_type + monster->frame * 2 + 0x29);
                angle = (8 - monster->heading) * DEGREES_PER_HEADING;
                if (angle >= DEGREES_FULL) angle -= DEGREES_FULL;
                move_step_vector(&step_col.value, &step_row.value, speed, angle);
                new_col.value = step_col.value + monster->col;
                new_row.value = step_row.value + monster->row;
            } else {
                new_col.value = monster->col;
                new_row.value = monster->row;
            }
            if (move_can_stand_at(new_row.value, new_col.value, monster_index)) {
                row_offset = new_row.part.cell * g_level_map_width;
                ((short *)monster)[6] = new_col.part.cell + row_offset;
                monster->col = new_col.value;
                monster->row = new_row.value;
                monster->frame = (monster->frame + 1) % *(unsigned char *)(monster_type + 0x19);
            } else if (((unsigned short *)monster)[7] == 8) {
                monster->top = 3;
                monster->frame = 0;
                monster->move_pending = 0;
            } else if (tries < 3) {
                tries++;
                monster->top = 0;
                mon_think(monster, monster_index, tries);
                continue;
            } else {
                *((unsigned char *)monster + 8) &= 0xef;
            }
        }
        monster->move_pending = 0;
    }
}

#undef move_can_stand_at
extern void mon_move_ambient(struct ambient_monster *m, char *mon, char *z);
extern void mon_move(struct moving_monster *m, char *mon, char *z);
/* Advance the world by one game frame.  Monsters (while the world is active): each one that is present counts its
   timer down; when it reaches 0 the monster either attacks (attack phase 1, combat_monster_attack), recovers from an
   attack, or moves (mon_move / mon_move_ambient, or just animates) and then waits for the type's delay (x3 when
   slow).  Fixtures animate through their frames.  Thrown floor items in flight are stepped and removed from the
   list when they land.  Missiles of type < 8 are stepped by missile_step and removed when finished; the others
   hit the party and monsters when their cell is blocked, type 8 lives for `count` frames.
   STANDIN: type_ptr (declared first) and tt are copies through named temporaries that only fix the register
   allocation. */
#include "world.h"
#define mon_move_ambient ((void (*)(struct world_monster *, struct monster_type_view *, int))mon_move_ambient)   /* STANDIN: prototype cast, reproduces the original call code */
#define mon_move ((void (*)(struct world_monster *, struct monster_type_view *, int))mon_move)   /* STANDIN: prototype cast, reproduces the original call code */
void *memmove(void *, const void *, unsigned);
struct world_monster { int row, col; int flags; unsigned short cell, type; short timer, count; unsigned short move_pending : 1, attack_phase : 2, heading : 3, frame : 3, thrown : 1, unused_10 : 4, top : 2; };
/* struct monster_type_view: defined above */
extern struct monster_type_view *g_monster_types;
extern unsigned char *g_missile_types;
extern struct world_monster g_monsters[], g_fixtures[], g_floor_items[], g_missiles[];



extern void combat_monster_attack(struct world_monster *, struct monster_type_view *, int);
extern void missile_step(struct world_monster *, int), missile_hit_party(struct world_monster *, int);
extern int thrown_item_step(struct world_monster *, int), missile_hit_monsters(struct world_monster *, int);

void world_step(void)
{
    struct monster_type_view *type_ptr; /* STANDIN: named temp for the copy below, declared first (rough-sort entry position) */
    unsigned char *object_type, *missile_type; int i; struct world_monster *obj; struct monster_type_view *type;
    int tt; /* STANDIN: named temp for the copy below (pass-1 tie order) */
    if (g_world_active) {
        for (i = 0; i < B00075618_b1.n_monsters; i++) {
            obj = &g_monsters[i];
            type_ptr = &g_monster_types[obj->type]; type = type_ptr; /* STANDIN: copy through a named temp - door-loop table pointer in edi */
            if (obj->flags & MONSTER_ABSENT_FLAG) continue;
            if (obj->timer == 0) {
                if (obj->flags & 8) obj->flags &= ~8;
                switch (obj->attack_phase) {
                case 1:
                    obj->attack_phase = 2;
                    combat_monster_attack(obj, type, i);
                    obj->timer = type->wait;
                    if (obj->flags & MONSTER_SLOW) obj->timer *= 3;
                    break;
                case 2:
                    obj->timer = 7;
                    obj->attack_phase = 0;
                    if (obj->flags & MONSTER_SLOW) obj->timer *= 3;
                    break;
                case 3:
                    obj->attack_phase = 0;
                case 0:
                    if (obj->flags & MONSTER_ACTIVE_MASK) mon_move(obj, type, i);
                    else if (obj->flags & MONSTER_AMBIENT) mon_move_ambient(obj, type, i);
                    else if (type->frames) obj->frame = (obj->frame + 1) % type->frames;
                    obj->timer = type->wait;
                    if (obj->flags & MONSTER_SLOW) obj->timer *= 3;
                    break;
                }
            } else obj->timer--;
        }
    }
    for (i = 0; i < B00075618_b1.n_fixtures; i++) {
        obj = &g_fixtures[i];
        if (obj->type != 0x54) {
            object_type = g_fixture_types + obj->type * OBJECT_TYPE_SIZE;
            obj->frame = (obj->frame + 1) % object_type[5];
        }
    }
    for (i = 0; i < B00075618_b1.n_floor_items; i++) {
        obj = &g_floor_items[i];
        if (obj->thrown && thrown_item_step(obj, 1)) {
            memmove(&g_floor_items[i], &g_floor_items[i + 1], (B00075618_b1.n_floor_items - 1 - i) * MONSTER_RECORD_SIZE);
            i--;
            B00075618_b1.n_floor_items--;
        }
    }
    for (i = 0; i < g_missile_count; i++) {
        obj = &g_missiles[i];
        missile_type = g_missile_types + obj->type * OBJECT_TYPE_SIZE;
        if (obj->type < 8) {
            if (g_world_active) {
                missile_step(obj, 1);
                if (obj->attack_phase) {
                    missile_remove(i);
                    i--;
                }
            }
        } else {
            if (g_world_active) {
                if (!move_can_stand_at(obj->row, obj->col, NO_MONSTER)) {
                    if (obj->type != 8 || (obj->type == 8 && obj->frame == 0)) {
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
            tt = (obj->frame + 1) % missile_type[5]; obj->frame = tt; /* STANDIN: copy through a named temp - loop-4 type in edi, o in ebp */
        }
    }
}

#undef mon_move_ambient
#undef mon_move

/* Module data: the heading turn table and the NPC companion templates (5 x 0x490 bytes: name, class, ability scores, hit points ...) */
short g_monster_turn_step[8] = { 0, 7, 7, 7, 1, 1, 1, 1 };
unsigned char g_npc_member_templates[5840] = {
    0x47, 0x4c, 0x4f, 0x52, 0x49, 0x41, 0x4e, 0x4e, 0x41, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0x11, 1, 5, 4, 0xff, 0xff, 0x96, 0, 2, 10, 0x1e, 0, 0x1e, 0,
    5, 0, 0xff, 0xff, 0xff, 0xff, 0xc0, 0x5d, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 10, 10, 0xe, 0xe, 0x10, 0x10, 0x10, 0x10, 0x11, 0x11, 0x10, 0x10, 0, 0,
    0xa6, 0, 2, 1, 0x3c, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x26, 0,
    0x5d, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0xff, 0xff, 0xff, 0,
    0, 0xff, 0xff, 0xff, 0xff, 0, 0xff, 0xff, 0xff, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0, 0xff, 0xff, 0, 0xff, 0xff, 0, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0x56, 0x45, 0x4c, 0x49, 0x4b, 0x41, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x13, 1, 1, 0, 4, 5,
    0x24, 0, 4, 10, 0x1b, 0, 0x1b, 0, 4, 0, 4, 0, 5, 0, 0x10, 0x27,
    0, 0, 0x10, 0x27, 0, 0, 0x10, 0x27, 0, 0, 0xe, 0xe, 0x12, 0x12, 0x10, 0x10,
    0xd, 0xd, 0xc, 0xc, 0x10, 0x10, 0, 0, 0xa6, 0, 0x32, 0, 0x2b, 0, 0x2f, 0,
    0x2f, 0, 0xb0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xfc, 0, 0xff, 0xff, 0xb, 1, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0xff, 0xff, 0xff, 0, 0xff, 0xff, 0xff,
    0xff, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0x4d, 0x49, 0x53, 0x43, 0x48, 0x41, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0x15, 0, 0, 3, 0xff, 0xff, 0x1b, 0, 2, 10, 1, 0, 0x20, 0,
    4, 0, 0xff, 0xff, 0xff, 0xff, 0x40, 0x1f, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xf, 0xf, 0xe, 0xe, 0x12, 0x12, 0xf, 0xf, 0x10, 0x10, 0x11, 0x11, 0, 0,
    0x3c, 0, 0x3c, 0, 0xce, 0, 0xd9, 0, 0xd7, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xf6, 0, 0xff, 0xff,
    0xe, 0, 0x1b, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0x56, 0x55, 0x4b, 0x4f, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x14, 0, 0, 5, 0xff, 0xff,
    0x23, 0, 5, 10, 0x20, 0, 0x20, 0, 7, 0, 0xff, 0xff, 0xff, 0xff, 0x28, 0xa0,
    0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xe, 0xe, 0x11, 0x11, 0x10, 0x10,
    0xd, 0xd, 0xc, 0xc, 0xe, 0xe, 0, 0, 0x32, 0, 0x2b, 0, 0x2f, 0, 0x2f, 0,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xfc, 0, 0xff, 0xff, 0x5d, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0, 0xff, 0xff, 0xff, 0xff, 0, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0x54, 0x41, 0x54, 0x49, 0x41, 0x4e, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0x12, 1, 1, 0, 0xff, 0xff, 0x19, 0, 2, 10, 0x1c, 0, 0x1c, 0,
    4, 0, 0xff, 0xff, 0xff, 0xff, 0xd4, 0x30, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xc, 0xc, 0xd, 0xd, 0x11, 0x11, 0xc, 0xc, 0xc, 0xc, 0x12, 0x12, 0, 0,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x28, 0, 0xff, 0xff,
    8, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0x49, 0x52, 0x4d, 0x47, 0x41, 0x52, 0x44, 0x45,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x14, 1, 1, 3, 0xff, 0xff,
    0x1e, 0, 2, 10, 0x22, 0, 0x22, 0, 6, 0, 0xff, 0xff, 0xff, 0xff, 0x30, 0x75,
    0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xe, 0xe, 0x11, 0x11, 0x10, 0x10,
    0xe, 0xe, 0x11, 0x11, 0x10, 0x10, 0, 0, 0x31, 0, 0x42, 0, 0x42, 0, 0xcb, 0,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0x26, 0, 0xff, 0xff, 0xe, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0x41, 0x4e, 0x53, 0x48, 0x45, 0x4c, 0x4d, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0x13, 0, 0, 0, 0xff, 0xff, 0x24, 0, 4, 10, 0x2b, 0, 0x33, 0,
    6, 0, 0xff, 0xff, 0xff, 0xff, 0xb8, 0x88, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0x12, 0x12, 0xd, 0xd, 0x10, 0x10, 0xb, 0xb, 10, 10, 0xe, 0xe, 0x64, 0x64,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xc, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0x52, 0x59, 0x53, 0x5a, 0x41, 0x52, 0x44, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x12, 0, 0, 4, 0xff, 0xff,
    0x28, 0, 5, 10, 0x12, 0, 0x12, 0, 6, 0, 0xff, 0xff, 0xff, 0xff, 0x80, 0xbb,
    0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 10, 10, 0xc, 0xc, 0xd, 0xd,
    0x11, 0x11, 0x12, 0x12, 0xd, 0xd, 0, 0, 0xa6, 0, 0x41, 0, 0x41, 0, 0x2b, 0,
    0x4c, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 10, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0x51, 0, 0, 0, 0xff, 0, 0xff, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0xff, 0xff,
    0xff, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0xff, 0xff,
    0xff, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0x56, 0x4c, 0x41, 0x44, 0x49, 0x53, 0x4c, 0x41, 0x56, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0x16, 0, 1, 0, 0xff, 0xff, 0x34, 0, 5, 10, 0x41, 0, 0x41, 0,
    7, 0, 0xff, 0xff, 0xff, 0xff, 0xe8, 0xfd, 0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0x11, 0x11, 0xf, 0xf, 0x12, 0x12, 0xf, 0xf, 0xd, 0xd, 0x11, 0x11, 0, 0,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xfe, 0, 0xff, 0xff,
    0x14, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0x46, 0x48, 0x41, 0x4c, 0x4b, 0x45, 0x4e, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0x11, 0, 0, 0, 0xff, 0xff,
    0x2d, 0, 4, 10, 0x19, 0, 0x22, 0, 5, 0, 0xff, 0xff, 0xff, 0xff, 0x6e, 0x41,
    0, 0, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x12, 0x12, 0xd, 0xd, 0xe, 0xe,
    0xc, 0xc, 10, 10, 0xb, 0xb, 0xf, 0xf, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff,
    0xff, 0xff
};

