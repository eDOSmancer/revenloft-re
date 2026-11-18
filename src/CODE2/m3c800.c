#include "farproc.h"
#include "records.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
int g_party_cell_saved;
int g_party_prev_col;
int g_party_prev_row;
/* BSS end */
#include "codes.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2script.h"
#include "c2story.h"
#include "c2world.h"
/* Party and monster movement rules: collision tests (is a point inside a monster, near the party, blocked by a fixture
   or a map marker), the step-by-step party movement with marker effects (teleport, trap, spinner, light plate), the
   per-frame motion update from the turn and move speeds, and the scripted story moments that hang on movement (the
   finale gate, the magic mirror, Vladislav and Irmgarde leaving).  Positions are 16.16 fixed point (the high word is
   the cell); g_party_x is the column, g_party_y the row.  Entry points: party_motion_update, party_move,
   move_can_stand_at, party_teleport.
   STANDIN (whole file): every external has one declaration; where a
   function below sees a symbol with another type, it reads it through a cast view of that one symbol
   (#define X (*(T *)&X), ((T *)X) for arrays, a cast function pointer for calls) instead of a second extern
   name: an extra EXTDEF name would fill the object writer's name buffer and move the record cuts of the object file.
   The #define lines that rename struct tags (O, SO, CELL, MK, FX) have the same purpose. */

/* the mover argument of the collision tests */
#define MOVER_PARTY    (-1)
#define MOVER_PROBE    (-2)             /* a test that must not trigger anything */
#define MOVER_MISSILE  0x190            /* a missile; 0 .. 0x18f are monster indices */
/* facing angles are in degrees */
#define DEG_360  0x168
#define DEG_180  0xb4
#define DEG_90   0x5a
#define DEG_45   0x2d
#define FIX_HALF 0x8000                 /* 16.16 fraction: middle of a cell */
#define MONSTER_TYPE_SIZE   0x45        /* bytes of a monster type record (sizeof(struct monster_type)) */
#define MTYPE_RADIUS_OFFSET 0x16        /* its radius member, 16.16 units */
#define KEY_ESCAPE 0x1b
#include "world.h"
extern struct monster g_monsters[];  extern unsigned char *g_monster_types;
/* True if the point (row, col) lies within reach of a living monster (not monster skip; -1 skips none): inside the
   square of side 2 * (the type's radius + 1000) around the monster, positions in 16.16. */
int move_hits_monster(unsigned row, unsigned col, int skip)
{
    {
        int i; int reach; unsigned col_lo; unsigned col_hi; unsigned row_lo; unsigned row_hi;
        for (i = 0; i < B00075618_b1.n_monsters; i++) {
            if (i == skip) continue;
            if (g_monsters[i].dead) continue;
            col_hi = g_monsters[i].col;
            col_lo = col_hi;
            row_hi = g_monsters[i].row;
            row_lo = row_hi;
            reach = *(unsigned short *)(g_monster_types + g_monsters[i].type * MONSTER_TYPE_SIZE + MTYPE_RADIUS_OFFSET) + 1000;
            col_lo -= reach;
            col_hi += reach;
            row_lo -= reach;
            row_hi += reach;
            if ((col >= col_lo && col <= col_hi) && (row >= row_lo && row <= row_hi)) return 1;
        }
        return 0;
    }
}

#define O T1_O
#define monster_table ((struct monster *)g_monsters)

/* True if the point (row, col) lies inside the square of side 2 * radius around a living hostile monster (not monster
   skip; -1 skips none). */
int move_point_in_hostile(unsigned row, unsigned col, int skip)
{
    {
        int i; int radius; unsigned col_lo; unsigned col_hi; unsigned row_lo; unsigned row_hi;
        for (i = 0; i < B00075618_b1.n_monsters; i++) {
            if (i == skip) continue;
            if (!mon_type_is_hostile(monster_table[i].type)) continue;
            if (monster_table[i].dead) continue;
            col_hi = monster_table[i].col;
            col_lo = col_hi;
            row_hi = monster_table[i].row;
            row_lo = row_hi;
            radius = *(unsigned short *)(g_monster_types + monster_table[i].type * MONSTER_TYPE_SIZE + MTYPE_RADIUS_OFFSET);
            col_lo -= radius;
            col_hi += radius;
            row_lo -= radius;
            row_hi += radius;
            if ((col >= col_lo && col <= col_hi) && (row >= row_lo && row <= row_hi)) return 1;
        }
        return 0;
    }
}

#undef monster_table
#undef O
extern unsigned g_party_x, g_party_y;
/* True if the point (row, col) is within 0x8fa0 (about 0.56 cell) of the party position on both axes. */
int move_point_near_party(unsigned row, unsigned col)
{
    {
        unsigned party_col_lo, party_col_hi, party_row_lo, party_row_hi;
        party_col_hi = g_party_x;
        party_col_lo = party_col_hi;
        party_row_hi = g_party_y;
        party_row_lo = party_row_hi;
        party_col_lo += -0x8fa0;
        party_col_hi += 0x8fa0;
        party_row_lo += -0x8fa0;
        party_row_hi += 0x8fa0;
        if ((col >= party_col_lo && col <= party_col_hi) && (row >= party_row_lo && row <= party_row_hi)) return 1;
        return 0;
    }
}

struct SO { short xf, x, yf, y; unsigned char unk_8, unk_9, unk_a, fb; unsigned short cell, type; short timer, w12; unsigned short unk_14; };
extern struct SO g_fixtures[]; 
/* True if a fixture of type 0xad (the exit gate) stands on the cell with column col and row row. */
int move_cell_has_exit_gate(int col, int row)
{
    {
        int i;
        for (i = 0; i < B00075618_b1.n_fixtures; i++) {
            if (g_fixtures[i].type == 0xad) {
                if (g_fixtures[i].y == col && g_fixtures[i].x == row) return 1;
            }
        }
        return 0;
    }
}

extern int party_find_npc(char *);

extern char g_party[];
#define g_member0_flags ((unsigned short *)((char *)&g_party + 16)) /* STANDIN: view, g_party + 0x10 */
extern int g_party_facing, g_pending_story_event;  extern unsigned char g_portrait_dirty[];
#define party_col_fx (*(int *)&g_party_x)
#define party_row_fx (*(int *)&g_party_y)
#define MEMBER_STATUS(i) (*(unsigned short *)((char *)g_member0_flags + (i) * MEMBER_SIZE))
/* The ending: puts the party at the gate (column 0x26, row 0x37, facing 90), enters level 0x18 and sets story event
   0x12; Vladislav and Irmgarde (if still alive) and Tatiana, if they are in the party, are dropped from it (their
   packs are dropped, quest flags changed, the slot marked gone), then checks whether the party is still standing. */
void story_finale_enter(void)
{
    int vladislav, tatiana, irmgarde, i;
    ((short *)&party_col_fx)[1] = 0x26;
    ((short *)&party_col_fx)[0] = FIX_HALF;
    ((short *)&party_row_fx)[1] = 0x37;
    ((short *)&party_row_fx)[0] = FIX_HALF;
    g_party_facing = DEG_90;
    level_enter(0x18);
    g_pending_story_event = 0x12;
    vladislav = party_find_npc("VLADISLAV");
    irmgarde = party_find_npc("IRMGARDE");
    tatiana = party_find_npc("TATIAN");
    for (i = 0; i < 4; i++) {
        if (i == vladislav) {
            party_drop_pack(i);
            quest_flag_clear(0xc);
            quest_flag_set(0x17);
            MEMBER_STATUS(i) = MEMBER_GONE;
            g_portrait_dirty[i] = 1;
            if (quest_flag_test(0x47)) {
                quest_flag_clear(8);
                quest_flag_set(0x13);
            }
        }
        if (i == irmgarde) {
            if (MEMBER_STATUS(i) < MEMBER_DEAD) {
                party_drop_pack(i);
                quest_flag_clear(9);
                quest_flag_set(0x14);
                MEMBER_STATUS(i) = MEMBER_GONE;
                g_portrait_dirty[i] = 1;
            }
        }
        if (i == tatiana) {
            g_pending_story_event = 0x11;
            party_drop_pack(i);
            quest_flag_clear(8);
            quest_flag_set(0x13);
            MEMBER_STATUS(i) = MEMBER_GONE;
            g_portrait_dirty[i] = 1;
        }
    }
    party_check_all_down();
}

#undef party_col_fx
#undef party_row_fx
#undef MEMBER_STATUS
#define O T5_O
#define SO T5_SO
struct SO { int a, b; unsigned char unk_8, unk_9, unk_a, fb; unsigned short cell, type; short timer, w12; unsigned short lo : 6, st : 3, rest : 7; };
struct MT { unsigned char pad[0x39]; unsigned char lo : 7, ghost : 1; unsigned char rest[0x45 - 0x3a]; };
struct O { int row, col; unsigned char unk_8, unk_9, unk_a, fb; unsigned short cell, type; short timer, hp; unsigned short unk_14; };

extern unsigned char *g_fixture_types; extern int g_level;
#define fixture_table ((struct SO *)g_fixtures)
#define monster_table ((struct O *)g_monsters)
#define g_monster_types (*(struct MT **)&g_monster_types)
#define party_col_fx (*(int *)&g_party_x)
#define party_row_fx (*(int *)&g_party_y)

/* Does a solid fixture (door or wall object whose type has a radius above 1) block the point (row, col) for mover
   who (MOVER_PARTY or a monster index)?  Returns 0 free, 1 blocked, 2 when the party touched a fixture that moved it
   (fixture type 0x54 in state 1 on level 0x17 or 0xa: taken to level 0x13 or 6; type 0x7a: the finale).  For a
   monster mover a ghost-type monster passes (0). */
int move_fixture_blocks(unsigned row, unsigned col, int who)
{
    int i; unsigned col_lo, col_hi, row_lo, row_hi; unsigned char *ftype;
    for (i = 0; i < B00075618_b1.n_fixtures; i++) {
        col_hi = fixture_table[i].b;
        col_lo = col_hi;
        row_hi = fixture_table[i].a;
        row_lo = row_hi;
        if (*(unsigned short *)(g_fixture_types + fixture_table[i].type * 7 + 2) <= 1) continue;
        ftype = g_fixture_types + fixture_table[i].type * 7;
        col_lo -= *(unsigned short *)(ftype + 2);
        col_hi += *(unsigned short *)(ftype + 2);
        row_lo -= *(unsigned short *)(ftype + 2);
        row_hi += *(unsigned short *)(ftype + 2);
        if ((col >= col_lo && col <= col_hi) && (row >= row_lo && row <= row_hi)) {
            if (who == MOVER_PARTY) {
                if (fixture_table[i].type == 0x54) {
                    if (fixture_table[i].st == 1) {
                        if (g_level == 0x17) {
                            ((short *)&party_col_fx)[1] = 3;
                            ((short *)&party_col_fx)[0] = FIX_HALF;
                            ((short *)&party_row_fx)[1] = 0xa;
                            ((short *)&party_row_fx)[0] = FIX_HALF;
                            view_set_facing(DEG_180);
                            level_enter(0x13);
                            return 2;
                        } else if (g_level == 0xa) {
                            ((short *)&party_col_fx)[1] = 6;
                            ((short *)&party_col_fx)[0] = FIX_HALF;
                            ((short *)&party_row_fx)[1] = 0x3e;
                            ((short *)&party_row_fx)[0] = FIX_HALF;
                            view_set_facing(DEG_180);
                            level_enter(6);
                            return 2;
                        }
                    }
                } else if (fixture_table[i].type == 0x7a) {
                    story_finale_enter();
                    return 2;
                } else return 1;
            } else {
                if (who >= 0 && who < 400) {
                    if (g_monster_types[monster_table[who].type].ghost) return 0;
                }
                return 1;
            }
        }
    }
    return 0;
}

#undef monster_table
#undef g_monster_types
#undef fixture_table
#undef party_col_fx
#undef party_row_fx
#undef O
#undef SO

extern void hud_draw_view_frame(void), gfx_present_page(void), sys_wait_ticks(unsigned, int), level_enter(int); extern int pf_key_peek(void);
#define party_col_fx (*(int *)&g_party_x)
#define party_row_fx (*(int *)&g_party_y)
#define COL_FRAC (((short *)&party_col_fx)[0])
#define COL_INT (((short *)&party_col_fx)[1])
#define ROW_FRAC (((short *)&party_row_fx)[0])
#define ROW_INT (((short *)&party_row_fx)[1])
/* The closing mirror flight: plays the 0x47 pictures of the flight (Esc skips the rest), rendering the view for the
   first and last few, moves the party to the castle gate area (column 0xd, row 0x23, level 0x11) at picture 0xe or, if
   that was skipped, afterwards. */
void story_mirror_flight(void)
{
    int i;
    g_view_overlay_mode = 2;
    party_col_fx = g_party_prev_col;
    party_row_fx = g_party_prev_row;
    for (i = 0; i < 0x47; i++) {
        sys_frame_mark();
        gfx_set_draw_page(g_draw_page);
        if (i < 0xb || i > 0x44) view_render_frame();
        gfx_draw_resource_picture(4, 0x20, g_res_base_view_pics + i, 9);
        res_release(g_res_base_view_pics + i, 9);
        hud_draw_view_frame();
        gfx_present_page();
        sys_wait_ticks(6, 0);
        if (pf_key_peek() == KEY_ESCAPE) break;
        if (i == 0xe) {
            COL_INT = 0xd;
            ROW_INT = 0x23;
            g_party_facing = DEG_180;
            COL_FRAC = ROW_FRAC = FIX_HALF;
            level_enter(0x11);
        }
    }
    g_view_overlay_mode = 0;
    if (i <= 0xe) {
        COL_INT = 0xd;
        ROW_INT = 0x23;
        g_party_facing = DEG_180;
        COL_FRAC = ROW_FRAC = FIX_HALF;
        level_enter(0x11);
    }
}

#undef party_col_fx
#undef party_row_fx
#undef COL_FRAC
#undef COL_INT
#undef ROW_FRAC
#undef ROW_INT

#pragma aux FUN_0002c328 modify [eax ebx ecx edx];

 extern int g_level, g_pending_story_event;

#define party_col_fx (*(int *)&g_party_x)
#define party_row_fx (*(int *)&g_party_y)
/* The party touched wall texture slot slot.  If it is one of the mirror textures 0x242..0x247: with quest flag 0x3e
   set, the mirror in levels 8, 0x12, 0x17-0x1a and 0x1f starts the flight (story_mirror_flight), the ones in levels
   0x10 / 0x11 take the party to level 0x1f; without the flag the mirror hurts every living member (1d2) and turns
   the party round (story event 0x2e).  Returns 1 if handled, else 0. */
int story_mirror_touch(int slot)
{
    int saved_row, saved_col, i;
    if (quest_flag_test(0x3e)) {
        if (B00075618_b1.wall_tex0[slot] >= 0x242 && B00075618_b1.wall_tex0[slot] <= 0x247) {
            if (g_level == 8 || g_level == 0x12 || g_level == 0x17 || g_level == 0x18 || g_level == 0x19 || g_level == 0x1a || g_level == 0x1f) {
                story_mirror_flight();
                return 1;
            }
            if (g_level == 0x10 || g_level == 0x11) {
                ((short *)&party_col_fx)[1] = 0x21;
                ((short *)&party_col_fx)[0] = FIX_HALF;
                ((short *)&party_row_fx)[1] = 2;
                ((short *)&party_row_fx)[0] = FIX_HALF;
                g_party_facing = 0;
                level_enter(0x1f);
                return 1;
            }
        }
    } else {
        if (B00075618_b1.wall_tex0[slot] >= 0x242 && B00075618_b1.wall_tex0[slot] <= 0x247) {
            saved_row = party_col_fx;
            saved_col = party_row_fx;
            party_col_fx = g_party_prev_col;
            party_row_fx = g_party_prev_row;
            view_render_frame();
            gfx_present_page();
            for (i = 0; i < 4; i++) {
                if (*(unsigned short *)((char *)g_member0_flags + i * MEMBER_SIZE) >= MEMBER_DEAD) continue;
                combat_damage_member(i, FUN_0002c328(1, 2, 0, 0));
            }
            view_render_frame();
            gfx_draw_resource_picture(4, 0x20, g_res_base_view_pics, 9);
            hud_draw_view_frame();
            gfx_present_page();
            g_party_facing += DEG_180;
            g_party_facing %= DEG_360;
            view_render_frame();
            gfx_draw_resource_picture(4, 0x20, g_res_base_view_pics, 9);
            hud_draw_view_frame();
            gfx_present_page();
            g_pending_story_event = 0x2e;
            return 1;
        }
    }
    return 0;
}

#undef party_col_fx
#undef party_row_fx
void *memset(void *, int, unsigned);
extern int party_find_npc(char *); extern void hud_party_say(int, int), party_drop_pack(int), npc_store_template(int), quest_flag_clear(int), party_check_all_down(void);
extern char g_party[]; extern unsigned char g_portrait_dirty[];
/* Vladislav leaves the party for good (when he is in it): he says his farewell line (string 0x2fb), drops his pack,
   his record is cleared and marked gone, quest flag 0xc cleared; then checks whether anyone is left standing. */
void story_vladislav_leaves(void)
{
    int slot;
    slot = party_find_npc("VLADISLAV");
    if (slot != -1) {
        hud_party_say(slot, 0x2fb);
        party_drop_pack(slot);
        memset(g_party + slot * MEMBER_SIZE + 0x40, 0, 0x2a);
        npc_store_template(slot);
        quest_flag_clear(0xc);
        memset(g_party + slot * MEMBER_SIZE, 0xff, MEMBER_SIZE);
        *(unsigned short *)(g_party + slot * MEMBER_SIZE + 0x10) = MEMBER_GONE;
        g_portrait_dirty[slot] = 1;
    }
    party_check_all_down();
}

void *memset(void *, int, unsigned);
extern int party_find_npc(char *); extern void party_drop_pack(int), npc_store_template(int), quest_flag_clear(int), party_check_all_down(void);
extern char g_party[]; extern unsigned char g_portrait_dirty[]; extern int g_pending_story_event;
/* Irmgarde leaves the party (story event 0x49) unless she is dead or gone already: drops her pack, clears her record
   and quest flag 9; then checks whether anyone is left standing. */
void story_irmgarde_leaves(void)
{
    int slot;
    slot = party_find_npc("IRMGARDE");
    if (slot != -1) {
        if (*(unsigned short *)(g_party + slot * MEMBER_SIZE + 0x10) < MEMBER_DEAD) {
            g_pending_story_event = 0x49;
            party_drop_pack(slot);
            memset(g_party + slot * MEMBER_SIZE + 0x40, 0, 0x2a);
            npc_store_template(slot);
            quest_flag_clear(9);
            memset(g_party + slot * MEMBER_SIZE, 0xff, MEMBER_SIZE);
            *(unsigned short *)(g_party + slot * MEMBER_SIZE + 0x10) = MEMBER_GONE;
            g_portrait_dirty[slot] = 1;
        }
    }
    party_check_all_down();
}

/* Empty function, never called. */
void move_stub_empty(void)
{
}

#define O T11_O
#define monster_table ((struct monster *)g_monsters)

extern unsigned g_party_x, g_party_y; extern int g_party_facing, g_level;
extern int mon_respawn_random_cell(int);
extern void snd_sfx_queue(int, int, int, int);
/* Teleports the party: from the cell (column from_col, row from_row) of the current level to column to_col, row
   to_row of level new_level, turning by turns * 45 degrees; monsters of the arrival area standing within twice
   their radius of the party are moved away (random cell) when their type is one of the three listed in the level
   header.  Entering level 5 -> other starts Vladislav's departure, entering level 0xb from another starts Irmgarde's.
   Plays the teleport sound (effect 7) when the teleporter was an exit gate or the level did not change. */
void party_teleport(int from_col, int from_row, int to_col, int to_row, int turns, int new_level)
{
    int play_sound, old_level, i, radius; unsigned col_lo, col_hi, row_lo, row_hi;
    play_sound = move_cell_has_exit_gate(from_col, from_row);
    ((short *)&g_party_x)[1] = to_col;
    ((short *)&g_party_x)[0] = FIX_HALF;
    ((short *)&g_party_y)[1] = to_row;
    ((short *)&g_party_y)[0] = FIX_HALF;
    g_party_facing += turns * DEG_45;
    while (g_party_facing >= DEG_360) g_party_facing -= DEG_360;
    view_set_facing(g_party_facing);
    old_level = g_level;
    level_enter(new_level);
    for (i = 0; i < B00075618_b1.n_monsters; i++) {
        if (monster_table[i].dead) continue;
        col_hi = monster_table[i].col;
        col_lo = col_hi;
        row_hi = monster_table[i].row;
        row_lo = row_hi;
        radius = *(unsigned short *)(g_monster_types + monster_table[i].type * MONSTER_TYPE_SIZE + MTYPE_RADIUS_OFFSET);
        col_lo -= radius * 2;
        col_hi += radius * 2;
        row_lo -= radius * 2;
        row_hi += radius * 2;
        if ((g_party_x >= col_lo && g_party_x <= col_hi) && (g_party_y >= row_lo && g_party_y <= row_hi)) {
            for (from_col = 0; from_col < 3; from_col++) {
                if (monster_table[i].type == B00075618_b1.unk_292[from_col]) {
                    if (mon_respawn_random_cell(i)) break;
                }
            }
        }
    }
    if (old_level == g_level) play_sound = 1;
    if (old_level == 5 && g_level != 5) story_vladislav_leaves();
    if (g_level == 0xb && old_level != 0xb) story_irmgarde_leaves();
    if (g_level == 0xa && old_level == 0xa) ;
    if (play_sound) snd_sfx_queue(7, 0xff, 1, 1);
}

#undef monster_table
#undef O
#define O T12_O
struct CELL { unsigned short lo : 6, seen : 1, door : 1, m8 : 3, mark : 1, pass : 1, rest : 3; };
struct MK { unsigned char kind; unsigned char b0 : 2, on : 1, b3 : 3, lock : 1, b7 : 1; signed char a2, a3; unsigned char a4, a5, a6, a7, a8, a9; };
struct O { int row, col; unsigned char unk_8, unk_9, unk_a, fb; unsigned short cell, type; short timer, hp; unsigned short unk_14; };
struct TY { unsigned char pad[0x39]; unsigned char b0 : 6, open : 1, ghost : 1; unsigned char rest[0xb]; };
extern struct CELL g_level_map[];
#define monster_table ((struct O *)g_monsters)
#define g_monster_types (*(struct TY **)&g_monster_types)

extern struct MK *level_find_cell_object(int, int);
extern unsigned short level_door_open_state(int);
extern void door_try_toggle(int, int, struct MK *);

/* Can the mover who stand at (row, col) (16.16)?  MOVER_PARTY, MOVER_PROBE (no side effects), a monster index or
   MOVER_MISSILE.  Scans the cells under a box of half-size 0x5800 around the point for walls, doors (monsters that can
   open doors open them), markers (teleporters, kind 8, send the party away), and then tests monsters, fixtures and
   the party.  Returns 1 free, 0 blocked, -1 when a fixture moved the party (see move_fixture_blocks).
   A wall texture in the mirror range touched by the party goes to story_mirror_touch. */
short move_can_stand_at(int row, int col, int who)
{
    int row_lo, col_lo, row_hi, col_hi, blocked, unused_zero, last, cell, i, j, fixture_result, door, saved_on, edge; struct MK *marker;
    edge = row; edge += -0x5800; row_lo = ((short *)&edge)[1];
    edge = col; edge += -0x5800; col_lo = ((short *)&edge)[1];
    edge = row; edge += 0x5800; row_hi = ((short *)&edge)[1];
    edge = col; edge += 0x5800; col_hi = ((short *)&edge)[1];
    last = -1;
    blocked = 0;
    unused_zero = 0;
    for (i = col_lo; i <= col_hi; i++) {
        for (j = row_lo; j <= row_hi; j++) {
            if (g_party_teleported) continue;
            cell = B00075618_b1.width * j + i;
            if (j < 0 || j >= B00075618_b1.height) continue;
            if (i < 0 || i >= B00075618_b1.width) continue;
            if (last != cell) {
                last = cell;
                marker = level_find_cell_object(i, j);
            }
            if (g_level_map[cell].door) {
                door = level_door_open_state(cell);
                if (door) {
                    if (marker && marker->kind != 8) {
                        if (door == 0x8000) {
                            if (marker->on && !marker->lock && (who >= 0 && who < MOVER_MISSILE) && g_monster_types[monster_table[who].type].open) {
                                if (!marker->a7) {
                                    saved_on = marker->on;
                                    marker->on = 1;
                                    door_try_toggle(i, j, marker);
                                    marker->on = saved_on;
                                } else blocked = 1;
                            } else {
                                if (who != MOVER_PROBE) blocked = 1;
                            }
                        } else {
                            if (who >= 0 && who < MOVER_MISSILE) {
                                if (!g_monster_types[monster_table[who].type].ghost) blocked = 1;
                            } else blocked = 1;
                        }
                    }
                }
            }
            if (g_level_map[cell].lo) {
                if (!g_level_map[cell].mark) {
                    if (!g_level_map[cell].pass) {
                        if (who == MOVER_PARTY && story_mirror_touch(g_level_map[cell].lo)) return 1;
                        blocked = 1;
                    } else {
                        if (marker) {
                            if (who == MOVER_PROBE) blocked = 1;
                            else switch (marker->kind) {
                            case 8:
                                if (who == MOVER_MISSILE) blocked = 1;
                                else if (who == MOVER_PARTY) {
                                    party_teleport(i, j, marker->a7, marker->a8, marker->a9, marker->a6);
                                    g_party_teleported = 1;
                                    return 1;
                                }
                                break;
                            case 1:
                                break;
                            default:
                                blocked = 1;
                            }
                        }
                    }
                } else {
                    if (who != -1) blocked = 1;
                }
            }
        }
    }
    if (who != MOVER_PROBE) {
        if (move_hits_monster(row, col, who)) return 0;
        if (who != MOVER_MISSILE) {
            fixture_result = move_fixture_blocks(row, col, who);
            if (fixture_result == 2) return -1;
            if (fixture_result == 1) return 0;
        }
        if (who >= 0 && move_point_near_party(row, col)) return 0;
    }
    return !blocked;
}

#undef monster_table
#undef g_monster_types
#undef O
#define g_member0_race ((unsigned char *)((char *)&g_party + 20)) /* STANDIN: view, g_party + 0x14 */
 
extern int FUN_0002c328(int, int, int, int); extern void hud_party_say(int, int);
/* The first member able to act who is an elf has a 1 in 2 chance of a vision (the member says string 0x2cd). */
void party_elf_vision(void)
{
    {
        int i;
        for (i = 0; i < 4; i++) {
            if (*(unsigned short *)((char *)g_member0_flags + i * MEMBER_SIZE) & MEMBER_CANNOT_ACT) continue;
            if (g_member0_race[i * MEMBER_SIZE] == RACE_ELF) {
                if (FUN_0002c328(1, 2, 0, 0) == 1) {
                    hud_party_say(i, 0x2cd);
                    break;
                }
            }
        }
    }
}

#define CELL T14_CELL
struct CELL { unsigned short lo : 10, b10 : 1, b11 : 1, rest : 4; };
#define cell_view ((struct CELL *)g_level_map)
extern short g_cell_ring1[];
 
extern int FUN_0002c328(int, int, int, int); extern void hud_party_say(int, int);
/* Called when the party enters cell cell: if a neighbouring cell holds a hidden door, the first member able to act
   who is an elf (1 in 6) or a dwarf (4 in 6) spots it and says string 0x2cc. */
void party_spot_secret_door(int cell)
{
    int i; int j;
    for (i = 0; i < 8; i++) {
        if (cell_view[g_cell_ring1[i] + cell].b11) {
            if (!cell_view[g_cell_ring1[i] + (cell + g_cell_ring1[i])].b10) {
                for (j = 0; j < 4; j++) {
                    if (*(unsigned short *)((char *)g_member0_flags + j * MEMBER_SIZE) & MEMBER_CANNOT_ACT) continue;
                    if (g_member0_race[j * MEMBER_SIZE] == RACE_ELF) {
                        if (FUN_0002c328(1, 6, 0, 0) == 1) {
                            hud_party_say(j, 0x2cc);
                            break;
                        }
                    } else if (g_member0_race[j * MEMBER_SIZE] == RACE_DWARF) {
                        if (FUN_0002c328(1, 6, 0, 0) <= 4) {
                            hud_party_say(j, 0x2cc);
                            break;
                        }
                    }
                }
                break;
            }
        }
    }
}

#undef CELL
#undef cell_view
#define CELL T15_CELL
#define MK T15_MK
struct CELL { unsigned short lo : 6, mid : 5, mark : 1, rest : 4; };
#define cell_view ((struct CELL *)g_level_map)
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)

struct MK { unsigned char kind; unsigned char b0 : 2, on : 1, b3 : 5; signed char a2, a3; unsigned char a4, a5, a6, a7, a8, a9; };
#define level_find_cell_object ((struct MK *(*)(int, int))level_find_cell_object)
#define party_col_fx (*(int *)&g_party_x)
#define party_row_fx (*(int *)&g_party_y)

 extern char *g_snd_base_world;
/* Moves the party by (d_row, d_col) in 16.16 units.  Tries the full move, then each axis alone (sliding along walls),
   using move_can_stand_at; a teleport marker stops the process.  When the party enters a new cell: looks for secret
   doors, restores/clears the marked cell's word (plays the world sound), and runs the marker object of the cell it
   left (kind 3: trigger script with a3; kind 6: stops the spin) and the one it enters (kind 3: trigger script a2; kind 8:
   party_teleport; kind 6: turns the party round, or starts the spin when a6 is set). */
void party_move(int d_row, int d_col)
{
    int old_row, old_col, cell; struct MK *marker;
    g_party_prev_row = party_row_fx;
    g_party_prev_col = party_col_fx;
    old_row = party_row_fx;
    old_col = party_col_fx;
    party_row_fx = old_row + d_row;
    party_col_fx = old_col + d_col;
    g_party_teleported = 0;
    if (!move_can_stand_at(party_row_fx, party_col_fx, -1)) if (!g_party_teleported) {
        party_row_fx = old_row + d_row;
        party_col_fx = old_col;
        if (!move_can_stand_at(party_row_fx, party_col_fx, -1)) if (!g_party_teleported) {
            party_row_fx = old_row;
            party_col_fx = old_col + d_col;
            if (!move_can_stand_at(party_row_fx, party_col_fx, -1)) if (!g_party_teleported) {
                party_row_fx = old_row;
                party_col_fx = old_col;
            }
        }
    }
    if (((short *)&party_row_fx)[1] != g_party_last_row || ((short *)&party_col_fx)[1] != g_party_last_col) {
        cell = B00075618_b1.width * g_party_last_row + g_party_last_col;
        party_spot_secret_door(cell);
        if (cell_view[cell].mark) {
            cell_view[cell].lo = g_party_cell_saved;
            snd_sfx_queue(g_snd_base_world + 10, 0xff, 1, 4);
        }
        if (g_party_last_row != -1 && !g_party_teleported) {
            marker = level_find_cell_object(g_party_last_col, g_party_last_row);
            if (marker) {
                switch (marker->kind) {
                case 3:
                    if (marker->on) script_run_trigger(marker->a3);
                    break;
                case 6:
                    if (marker->on) {
                        if (marker->a6) g_view_spin = 0;
                    }
                    break;
                }
            }
        }
        g_party_last_col = ((short *)&party_col_fx)[1];
        g_party_last_row = ((short *)&party_row_fx)[1];
        cell = B00075618_b1.width * g_party_last_row + g_party_last_col;
        if (cell_view[cell].mark) {
            snd_sfx_queue(g_snd_base_world + 10, 0xff, 1, 4);
            g_party_cell_saved = cell_view[cell].lo;
            cell_view[cell].lo = 0;
        }
        marker = level_find_cell_object(((short *)&party_col_fx)[1], ((short *)&party_row_fx)[1]);
        if (marker) {
            switch (marker->kind) {
            case 3:
                if (marker->on) script_run_trigger(marker->a2);
                break;
            case 8:
                party_teleport(((short *)&party_col_fx)[1], ((short *)&party_row_fx)[1], marker->a7, marker->a8, marker->a9, marker->a6);
                break;
            case 6:
                if (marker->on) {
                    if (!marker->a6) g_party_facing = (g_party_facing + DEG_180) % DEG_360;
                    else g_view_spin = 1;
                }
                break;
            }
        }
    }
    g_party_teleported = 0;
}

#undef CELL
#undef cell_view
#undef party_col_fx
#undef party_row_fx
#undef level_find_cell_object
#undef snd_sfx_queue
#undef MK
union FX { int v; struct { unsigned short f; short i; } s; };
extern unsigned char g_opt_step_movement; extern int *g_sintab_block_a_part, *g_sintab_block_a;

/* Computes the movement for distance dist (16.16) in direction ang (degrees): *row_step and *col_step.  Normally the
   sine / cosine of the angle times dist (with a cap just below 1 cell for very short fractions); with
   g_opt_step_movement the direction is rounded to one of eight unit steps (45-degree sectors). */
void move_step_vector(int *col_step, int *row_step, union FX dist, int ang)
{
    int trig;
    if (ang >= DEG_360) ang -= DEG_360;
    if (ang < 0) ang += DEG_360;
    if (!g_opt_step_movement) {
        if (dist.s.i >= 0) {
            if (dist.s.i == 0 && dist.s.f >= (unsigned short)0xb000) {
                dist.s.i = 0;
                dist.s.f = 0xafff;
            }
        }
        trig = g_sintab_block_a_part[ang];
        *row_step = fixed_mul_trig(dist.v, trig);
        trig = g_sintab_block_a[ang];
        *col_step = -fixed_mul_trig(dist.v, trig);
    } else {
        switch (ang / 45) {
        case 0: *row_step = 0x10000; *col_step = 0; break;
        case 1: *row_step = 0x10000; *col_step = -0x10000; break;
        case 2: *row_step = 0; *col_step = -0x10000; break;
        case 3: *row_step = -0x10000; *col_step = -0x10000; break;
        case 4: *row_step = -0x10000; *col_step = 0; break;
        case 5: *row_step = -0x10000; *col_step = 0x10000; break;
        case 6: *row_step = 0; *col_step = 0x10000; break;
        case 7: *row_step = 0x10000; *col_step = 0x10000; break;
        }
    }
}

#define FX T17_FX
union FX { int v; struct { short f, i; } s; };
extern int g_turn_accum, g_move_turn, g_party_facing, g_move_strafe, g_move_forward; extern unsigned char g_opt_step_movement;
/* Moves the party by dist in direction ang (degrees) with the step vector of move_step_vector. */
void party_move_dir(int ang, int dist)
{
    int row_step, col_step;
    ((void (*)(int *, int *, int, int))move_step_vector)(&col_step, &row_step, dist, ang);
    party_move(row_step, col_step);
}

extern int g_turn_accum, g_move_turn, g_party_facing, g_move_strafe, g_move_forward; extern unsigned char g_opt_step_movement;

/* Per-frame movement from the player's controls: adds the turn speed (g_move_turn) to an accumulator and turns the
   party (in whole 90-degree steps with step movement), then walks forward / back (g_move_forward, scaled by 0x64 / 0x96,
   backward being faster) or sidesteps (g_move_strafe: facing +- 90 degrees at the strafe speed). */
void party_motion_update(void)
{
    int dist; union FX speed, amount; int ang, turn, back_ang;
    g_turn_accum += g_move_turn;
    turn = g_turn_accum / 20;
    g_turn_accum -= turn * 20;
    if (!g_opt_step_movement) {
        g_party_facing -= turn;
        if (g_party_facing >= DEG_360) g_party_facing -= DEG_360;
        if (g_party_facing < 0) g_party_facing += DEG_360;
    } else {
        if (turn < 0) turn = -DEG_90;
        else if (turn > 0) turn = DEG_90;
        g_party_facing -= turn;
        if (g_party_facing >= DEG_360) g_party_facing -= DEG_360;
        if (g_party_facing < 0) g_party_facing += DEG_360;
    }
    ang = g_party_facing;
    if (g_move_strafe) {
        g_move_forward = math_abs(g_move_strafe);
        if (g_move_strafe < 0) ang += -DEG_90;
        else ang += DEG_90;
        if (ang >= DEG_360) ang += -DEG_360;
        if (ang < 0) ang += DEG_360;
    }
    if (g_move_forward < 0) {
        speed.s.i = 0; speed.s.f = 0x96;
        amount.s.i = 0; amount.s.f = g_move_forward; amount.s.f = -amount.s.f; amount.v = amount.s.f;
        dist = speed.v * amount.v;
        party_move_dir(ang, dist);
    } else if (g_move_forward > 0) {
        back_ang = ang;
        back_ang += DEG_180;
        if (back_ang >= DEG_360) back_ang += -DEG_360;
        speed.s.i = 0; speed.s.f = 0x64;
        amount.v = g_move_forward;
        dist = speed.v * amount.v;
        party_move_dir(back_ang, dist);
    }
}

#undef move_step_vector
#undef FX

int g_party_last_col = -1;
int g_party_last_row = -1;
int g_party_teleported = 0;
