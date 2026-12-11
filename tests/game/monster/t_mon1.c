/* Class 3 unit test with fakes, CODE.2: monster movement and AI (m2af90, unmodified object).  Every callee outside the
   module is a driver-side fake that LOGS its arguments (move_can_stand_at with scripted results, move_step_vector with a
   deterministic arithmetic stand-in, snd_sfx_queue, rng_seed_from_ticks, pf_boot_ticks, the combat / missile / thrown
   item callees of world_step); the library rand() is the real one, pinned with srand.  The game state (party position
   and members, level header, level map, monster / fixture / item / missile tables and their type tables) is set in the
   data stubs.  Per group "nothing else changed" is a CRC of the module's data and bss and of all data stubs without the
   objects the group may write (pointers into the driver's own tables are excluded).
   mon_pick_heading        rank of the headings toward (dx, dy): 8 x 8 inputs, n = 0..5, the rank bytes
   mon_step_toward_party   the next position one step toward the party on the major axis
   mon_is_repelled         all 4096 member states x 4 monster types
   mon_wander_next_target  wander counter and new target (scripted stand tests)
   mon_think_type15_static, mon_think_type8_stalker, mon_think, mon_move_ambient, mon_move: seeded random states with
   the log of calls
   world_step              steps of a world with monsters, fixtures, floor items and missiles
   mon_think and mon_move call mon_pick_heading / mon_is_repelled / mon_think_type8_stalker of the same module (real). */
/* branch-review: mon_pick_heading CODE2 (4.S10)
 *   source: src/game/monster/monster.c at phase3; case ids of tests/expected/code2/mon1.txt (`pick` lines: 8 x 8 deltas
 *   of both signs, on and off the axes, choice 0 .. 5, the rank bytes; `pick grid`: every delta -4 .. 4 x -4 .. 4, choice
 *   0 .. 4, CRC of the result and the ranks)
 *   cond#1  drow < 0 ? -1 : drow > 0: negative / zero / positive pick
 *   cond#2  dcol < 0 ? -1 : dcol > 0: negative / zero / positive pick
 *   if#1    dcol == 0: column 0 pick (px=00000000); not taken pick (px=00010000)
 *   if#2    sign_row == -1: pick (py=ffff0000, px=00000000); not taken pick
 *   if#3    sign_row == 1: pick (py=00010000); not taken (dcol == drow == 0: no rank) pick
 *   if#4    drow == 0: pick (px=00010000 py=00000000); not taken pick
 *   if#5    sign_col == -1: pick (px=ffff0000 py=0); not taken pick
 *   if#6    sign_col == 1: pick; the not-taken arm needs dcol 0, which if#1 took first - unreached: dcol != 0 here
 *   if#7    abs(dcol) >= abs(drow): pick (equal and longer column deltas); not taken pick
 *   if#8    sign_col == -1: pick; not taken pick
 *   if#9    sign_row == sign_col: pick; not taken pick
 *   if#10   sign_row == -1: pick; not taken pick
 *   if#11   abs(drow) > abs(dcol): pick (always true when reached: if#7 failed) - its false arm unreached: the complement of if#7
 *   if#12   sign_row == -1: pick; not taken pick
 *   if#13   sign_col == sign_row: pick; not taken pick
 *   if#14   sign_col == -1: pick; not taken pick
 *   if#15   wanted_rank (choice != 4): pick (n0..3, 5); choice 4: random heading pick (n4)
 *   loop#1  dir 0 .. 7: found (break) pick; bound reached (no heading of that rank, heading 77 returned) pick (n5, axes n0)
 *   if#16   rank[dir] == wanted_rank: pick; not pick
 *   mutate-branches: 19 of 19 killed (CONFIG=reference)
 */
/* branch-review: mon_wander_next_target CODE2 (4.S10)
 *   source: src/game/monster/monster.c at phase3; case ids of tests/expected/code2/mon1.txt (`wander` lines: frames 0 .. 5
 *   x four stand scripts)
 *   if#1    frame wrapped to 0: wander (step=5 -> 0); not wander (step 0 .. 4)
 *   loop#1  do .. while stand test fails: first try wander (script=0); after 2, 1, 5 refusals wander (script=1, 2, 3)
 *   mutate-branches: 2 of 2 killed (CONFIG=reference)
 */
/* branch-review: mon_think_type8_stalker CODE2 (4.S10)
 *   source: src/game/monster/monster.c at phase3; case ids of tests/expected/code2/mon1.txt (`stalker` lines i < 24 and
 *   `stalker 600 calls crc`: random positions within 3 cells, headings, modes, frames)
 *   if#1    top == 3: wander stalker (top=3); not stalker
 *   if#2    random > 0x5f: mode 3 stalker; not stalker
 *   if#3    within 1 cell on both axes (two operands): attack stalker; col far / row far stalker (crc over 600)
 *   if#4    random > 0x5a: mode 1 stalker; not stalker
 *   if#5    random < 0x19: distant attack stalker; not stalker
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 *   4.G3: g_party_x and g_party_y are members of g_world (gw->party_x, gw->party_y; include/c2state.h): no -oa
 *         memory nodes, other registers and addressing; the text is otherwise as the earlier lanes left it, the
 *         branches are those above (rule 2a)
 *   mutate-branches: 6 of 6 killed (CONFIG=modular)
 */
/* branch-review: mon_think_type15_static CODE2 (4.S10)
 *   source: src/game/monster/monster.c at phase3; case ids of tests/expected/code2/mon1.txt (`type15` lines: 400 calls)
 *   if#1    random >= 0x3cf: attack type15 (state=1); not: next frame type15 (state=0)
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 */
/* branch-review: mon_step_toward_party CODE2 (4.S10)
 *   source: src/game/monster/monster.c at phase3; case ids of tests/expected/code2/mon1.txt (`step` lines: every delta
 *   -3 .. 3 x -3 .. 3; `step grid` CRC)
 *   if#1    row_diff == 0: step (drow=0); not step
 *   if#2    col_diff == 0 (inside if#1): own position step (dcol=0 drow=0); not step (dcol=1 drow=0)
 *   if#3    col_diff == 0: step (dcol=0 drow=1); not step
 *   if#4    row_diff == 0 (inside if#3): unreached: row_diff != 0 here (if#1 failed) - the arm is dead code; not taken step (dcol=0)
 *   if#5    abs(col) > abs(row): step (dcol=3 drow=1); not step
 *   if#6    abs(row) > abs(col): step (dcol=1 drow=3); not: the diagonal step (dcol=2 drow=2)
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 *   4.G3: g_party_x and g_party_y are members of g_world (gw->party_x, gw->party_y; include/c2state.h): no -oa
 *         memory nodes, other registers and addressing; the text is otherwise as the earlier lanes left it, the
 *         branches are those above (rule 2a)
 *   mutate-branches: 6 of 6 killed (CONFIG=modular)
 */
/* branch-review: mon_move_ambient CODE2 (4.S10)
 *   source: src/game/monster/monster.c at phase3; case ids of tests/expected/code2/mon1.txt (`ambient` lines: types 1,
 *   0x4b, 0x4c, 0x51, 0x30, 400 seeded calls each, CRC of the record and the log)
 *   if#1    !move_pending: asleep ambient; awake ambient
 *   if#2    cell in view: ambient (cells 1, 3, 5, 7 have the bit); not ambient
 *   if#3    within 4 cells (two operands): wakes ambient; col / row too far ambient (party within 6 cells: both ways)
 *   if#4    type 0x4c: sfx 0x30 ambient (type=4c); not ambient
 *   if#5    type 0x4b: sfx 0x2e ambient (type=4b); not ambient (type=1)
 *   if#6    type != 0x51: STEP_LENGTH ambient; 0 ambient (type=51)
 *   if#7    angle >= 360: wrapped (heading 0) ambient; not ambient
 *   if#8    can stand: moves ambient; blocked: absent ambient (can_def random)
 *   if#9    type 0x51 && frame 3 && top 2 (three operands): gone ambient (type=51, scripted frame 3 mode 2); each operand
 *           false ambient
 *   if#10   frame wrapped: ambient; not ambient
 *   if#11   top == 3: gone ambient; not ambient
 *   mutate-branches: 14 of 14 killed (CONFIG=reference)
 *   4.G3: g_party_x and g_party_y are members of g_world (gw->party_x, gw->party_y; include/c2state.h): no -oa
 *         memory nodes, other registers and addressing; the text is otherwise as the earlier lanes left it, the
 *         branches are those above (rule 2a)
 *   mutate-branches: 14 of 14 killed (CONFIG=modular)
 */
/* branch-review: mon_think CODE2 (4.S10)
 *   source: src/game/monster/monster.c at phase3; case ids of tests/expected/code2/mon1.txt (`think` lines: types 1, 2, 8,
 *   9, 0xf, 0x21, 9 at the walk end, 700 seeded calls each with every flag word, deltas 0 .. 14 cells, both choices,
 *   repelling parties; CRC of the record, the log and the generator)
 *   if#1    type 8: stalker think (k=2); not think
 *   if#2    type 0xf: think (k=4); not think
 *   if#3    cell in view: think (k=4, odd cells); not think (k=4, even cells)
 *   if#4    erratic: think (fl=40000000); not think
 *   if#5    party repellent: random target think (rep 1, 2); not think
 *   if#6    flees: reversed think (fl=00000010); not think
 *   if#7    repellent: reversed think; not think
 *   if#8    dcol == 0 || drow == 0 (two operands): top cleared think (d=(0,x), d=(x,0)); not think
 *   if#9    within 10 cells (two operands): think (d up to 10); col / row beyond think (d 11 .. 14)
 *   if#10   waiting: hunting think (fl=20000000); not think
 *   if#11   !flees: think; flees think (fl=00000010)
 *   if#12   random > 0x3de: growl think (sfx in the log); not think
 *   if#13   within attack distance, choice 0, heading == want (four operands): attack think (d=(0,1)); each operand false think
 *   if#14   beyond 13 cells (two operands): think (d=13, 14); not (11, 12) think
 *   if#15   hunting: waits think (fl=10000000); not think
 *   if#16   type 9 at column 0x18 row 7 with another heading (four operands): think (k=6); each false think (k=3)
 *   if#17   top: walks on think; not think
 *   if#18   choice && type != 0x21 (two operands): think (n=1); n=0 / type 0x21 think (k=5)
 *   if#19   type 0x21: think (k=5); not think
 *   if#20   heading != want: turns think; facing think
 *   if#21   type 9: turns at once think (k=3); not think
 *   if#22   !repellent: think; repellent think
 *   if#23   !move_pending: think; pending think
 *   if#24   choice 0 && hunting or waiting (two operands): attack think; not think
 *   if#25   waiting: stops think; not think
 *   mutate-branches: 37 of 37 killed (CONFIG=reference)
 *   4.G3: g_level_header and g_snd_base_monster are members of g_world_data (gd->level_header, gd->snd_base_monster;
 *         include/c2state.h): no -oa memory nodes, other registers and addressing; the text is otherwise as lane
 *         4.S10 left it, the branches are those above (rule 2a)
 *   mutate-branches: 37 of 37 killed (CONFIG=modular)
 *   4.G3: (the second change) g_monster_types, g_party_x and g_party_y are members of g_world (gw->monster_types,
 *         gw->party_x, gw->party_y; include/c2state.h): no -oa memory nodes, other registers and addressing; the
 *         text is otherwise as the g_world_data change left it, the branches are those above (rule 2a)
 *   mutate-branches: 37 of 37 killed (CONFIG=modular; the code after the g_world_data change)
 */
/* branch-review: mon_move CODE2 (4.S10)
 *   source: src/game/monster/monster.c at phase3; case ids of tests/expected/code2/mon1.txt (`move` lines: types 1, 8, 9,
 *   0x21, step option off / on, 400 seeded calls each, scripted stand results, erratic monsters with a counter; `walk9`
 *   lines: type 9 at the end of its walk, cases added)
 *   if#1    erratic: move (fl=4.......); not move
 *   if#2    counter 0: thinks with choice 1 move (s12=0); counts down move (s12 1 .. 3)
 *   loop#1  while move_pending: no step (not pending after think) move; one step move; retries move (k=0 type 1)
 *   if#3    type 9: walks move (k=2, k=6); not move
 *   if#4    not at column 0x18 row 7 (two operands): column off walk9 (0x17) move; row off at column 0x18 walk9 (rows 6, 8);
 *           at the end walk9 (0x18, 7) move (k=2, scripted end position)
 *   if#5    step option off || even frame (two operands, the second written twice): steps move (k=0..3); odd frame stands
 *           move (k=4..7)
 *   if#6    angle >= 360: move; not move
 *   if#7    can stand: move; blocked move
 *   if#8    type 8: mode 3 move (k=1, k=5); not move
 *   if#9    tries < 3: thinks again move; gives up fleeing move (fl=........ 4 refusals)
 *   mutate-branches: 13 of 13 killed (CONFIG=reference)
 *   cases added: walk9* (4.S10)
 */
/* branch-review: world_step CODE2 (4.S10)
 *   source: src/game/monster/monster.c at phase3; case ids of tests/expected/code2/mon1.txt (`world` lines: six phases of
 *   four steps over 8 monsters, 9 fixtures, 8 floor items, 7 missiles; phase 2 world inactive, phase 5 no monsters or
 *   missiles; `monster` lines: the records after phase 0; `rest` lines: resting monsters of 0 .. 3 frames, cases added)
 *   if#1    world active: world (phase=0); not world (phase=2)
 *   loop#1  monsters 0 .. n - 1: world (phase=0, 8 monsters); none world (phase=5)
 *   if#2    absent: skipped world (a quarter of the flag words); present world
 *   if#3    timer 0: acts world; counts down world (timers 1 .. 3)
 *   if#4    flag 8: cleared world; not world
 *   case#1  1: attack world (attack(...) in the log)
 *   case#2  2: recovers world
 *   case#3  3: world (state 3 in the seeded bits)
 *   case#4  0: world; no label: unreached - attack_phase is two bits, 0 .. 3 all labelled
 *   if#5    slow (case 1): world; not world
 *   if#6    slow (case 2): world; not world
 *   if#7    moving flags (0x70000000): mon_move world; not world
 *   if#8    ambient: world; not world
 *   if#9    frames != 0: animates world rest (types with 1 .. 3 frames); no frames rest (types 4, 8: frame kept)
 *   if#10   slow (case 0): world; not world
 *   loop#2  fixtures 0 .. n - 1: world (5 fixtures)
 *   if#11   type != 0x54: animates world; 0x54 skipped world (fixture 2)
 *   loop#3  floor items 0 .. n - 1 (n drops as items land): world
 *   if#12   thrown && landed (two operands): removed world; not thrown / still flying world
 *   loop#4  missiles 0 .. count - 1: world; none world (phase=5)
 *   if#13   type < 8: world; not world
 *   if#14   world active (type < 8): mstep world; inactive world (phase=2)
 *   if#15   finished: removed world (odd s10); not world
 *   if#16   world active (type >= 8): world; inactive world (phase=2)
 *   if#17   cell blocked: hits world (phase 0: can_def 0); free world (phase=1)
 *   if#18   type != 8 || frame 0 (three operands): hits world (type 9, 12; type 8 frame 0 missile 2); type 8 frame 1 no hit world
 *   if#19   type 8: world; not world
 *   if#20   count 0: removed world (missile 1); counts down world (missiles 2, 6)
 *   mutate-branches: 30 of 30 killed (CONFIG=reference)
 *   cases added: rest* (4.S10)
 *   4.G3: g_fixture_types, g_fixtures, g_missile_types, g_missiles and g_monster_types are members of g_world
 *         (gw->fixture_types, gw->fixtures, gw->missile_types, gw->missiles, gw->monster_types; include/c2state.h):
 *         no -oa memory nodes, other registers and addressing; the text is otherwise as the earlier lanes left it,
 *         the branches are those above (rule 2a)
 *   mutate-branches: 30 of 30 killed (CONFIG=modular)
 *   4.A1d: g_missile_count is a member of g_vars (gvr->missile_count, include/c2state.h): no -oa memory node, the bound
 *          of the loop over the missiles in flight is read through other registers; the text is otherwise as lane 4.G3
 *          left it, the branches are those above (rule 2a)
 *   mutate-branches: 30 of 30 killed (CONFIG=modular, rule 2a: the code as lane 4.G3 left it, before the 4.A1d change)
 */
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
#include "p32.h"
/* covers: mon_pick_heading mon_wander_next_target mon_think_type8_stalker mon_think_type15_static mon_step_toward_party mon_move_ambient mon_cannot_see_party mon_think mon_move world_step */
#pragma pack(1)
struct MOB { int row, col; unsigned fl; unsigned short cell, type; short s10, s12; unsigned short bits; };
struct PM { unsigned char p0[0x10]; unsigned short status; unsigned char p1[0x248 - 0x12]; };
#pragma pack()
extern int mon_pick_heading(int, int, int, int), mon_cannot_see_party(int);
extern void mon_step_toward_party(int *, int *, struct MOB *), mon_wander_next_target(struct MOB *, int), mon_think_type8_stalker(struct MOB *, int),
            mon_think_type15_static(struct MOB *), mon_move_ambient(struct MOB *, char *, char *), mon_think(struct MOB *, char *, int),
            mon_move(struct MOB *, char *, char *), world_step(void);
extern unsigned char g_monster_dir_rank[8];
extern unsigned char g_world_active, g_opt_step_movement;
extern int g_missile_count, g_party_x, g_party_y, g_snd_base_monster;
extern struct MOB g_monsters[100], g_floor_items[300], g_fixtures[450], g_missiles[150];
extern unsigned short g_level_map[128 * 128];
extern unsigned char g_level_header[676];
extern unsigned char g_party[4 * 0x248];
extern P32T(char) g_monster_types; extern P32T(uchar) g_missile_types; extern P32T(uchar) g_fixture_types;
extern int g_quest_flags[8];

#define HDR_W (*(short *)(g_level_header + 1))
#define HDR_H (*(short *)(g_level_header + 3))
#define HDR_NMON (*(short *)(g_level_header + 0x28a))
#define HDR_NITEM (*(short *)(g_level_header + 0x28c))
#define HDR_NFIX (*(short *)(g_level_header + 0x28e))
#define MEMBER_STATUS(k) (*(unsigned short *)(g_party + (k) * 0x248 + 0x10))
#define MEMBER_EFFECTS(k) (*(int *)(g_party + (k) * 0x248 + 0x132))
#define QF_TYPES (*(P32T(char) *)((char *)g_quest_flags + 0x30))   /* the game reads the type table pointer here; in the stub layout it aliases g_fixtures[0].fl */
#define DIR(m) (((m)->bits >> 3) & 7)
#define STEP(m) (((m)->bits >> 6) & 7)
#define TOP(m) ((m)->bits >> 14)

/* fakes ---------------------------------------------------------------- */
static char lg[2400];
static void LOGF(const char *fmt, ...)
{
    va_list ap; va_start(ap, fmt); if (strlen(lg) < 2000) vsprintf(lg + strlen(lg), fmt, ap); va_end(ap);
}
static int can_q[16], can_n, can_i, can_def;
static int thrown_q[8], thrown_n, thrown_i;
static int tick_ctr;
short move_can_stand_at(int x, int y, int who)
{
    int r = can_i < can_n ? can_q[can_i++] : can_def;
    LOGF(" can(%x,%x,%d)=%d", x, y, who, r); return (short)r;
}
void move_step_vector(int *py, int *px, int dist, int ang)
{
    LOGF(" vec(%x,%d)", dist, ang);
    *py = (dist >> 8) * (ang / 45 - 3); *px = (dist >> 8) * (2 - ang / 90);
}
void snd_sfx_queue(int a, int b, int c, int d) { LOGF(" sfx(%d,%d,%d,%d)", a, b, c, d); }
unsigned short rng_seed_from_ticks(unsigned short p) { LOGF(" seed(%u)", p); return 0; }
int pf_boot_ticks(void) { tick_ctr += 0x1111; return tick_ctr; }
void combat_monster_attack(struct MOB *m, unsigned char *def, int ctx)
{
    LOGF(" attack(%d,t%d)", ctx, (int)(((char *)def - P32_GET(g_monster_types)) / 0x45)); m->s12 = (short)(m->s12 + 100);
}
int thrown_item_step(struct MOB *p, int flag)
{
    int r = thrown_i < thrown_n ? thrown_q[thrown_i++] : 0;
    LOGF(" thrown(%d,%d)=%d", (int)(p - g_floor_items), flag, r); return r;
}
void missile_step(struct MOB *p, int flag)
{
    LOGF(" mstep(%d,%d)", (int)(p - g_missiles), flag);
    if (p->s10 & 1) p->bits |= 0x2;       /* scripted: odd s10 marks the missile for removal (the member world_step tests) */
}
void missile_remove(int i)
{
    LOGF(" mremove(%d)", i);
    memmove(&g_missiles[i], &g_missiles[i + 1], (g_missile_count - 1 - i) * sizeof(struct MOB)); g_missile_count--;
}
void missile_hit_party(struct MOB *p, int f) { LOGF(" hitparty(%d,%d)", (int)(p - g_missiles), f); }
int missile_hit_monsters(struct MOB *p, int f) { LOGF(" hitmon(%d,%d)", (int)(p - g_missiles), f); return 0; }

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long snap(const t_span *ex, int n)
{
    return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(blo, bhi, ex, n) ^ t_crc_except(&g_world_active, (char *)&g_snd_base_monster + 4, ex, n);
}

static char types[48 * 0x45], ftypes[64 * 7], mtypes[16 * 7];
#define SPAN(o) { (const void *)&(o), sizeof(o) }

static void party_at(int col, int row, unsigned fx, unsigned fy) { g_party_x = (col << 16) | (int)fx; g_party_y = (row << 16) | (int)fy; }
static void pm(const char *tag, struct MOB *m) { t_line("%s row=%08x col=%08x fl=%08x cell=%u type=%u s10=%d s12=%d bits=%04x", tag, m->row, m->col, m->fl, m->cell, m->type, m->s10, m->s12, m->bits); }
static unsigned long crc_mob(unsigned long c, const struct MOB *m) { return t_crc(c, m, sizeof *m); }

int main(void)
{
    int bad = 0, i, j, k, a, n, r, pa, pb, dx, dy; unsigned long crc, c2, before, after; t_span ex[12]; struct MOB m, m2;
    static const int sv[8] = { 0, 0x8000, -0x8000, 0x10000, -0x10000, 0x20000, -0x30000, 0x7fff0000 };
    t_check("m2af90.data", t_region("m2af90.data", &dlo, &dhi), 1);
    t_check("m2af90.bss", t_region("m2af90.bss", &blo, &bhi), 1);
    ex[0].p = &g_monster_types; ex[0].n = 4; ex[1].p = &g_missile_types; ex[1].n = 4; ex[2].p = &g_fixture_types; ex[2].n = 4;
    ex[3].p = g_monster_dir_rank; ex[3].n = 8;
    P32_SET(g_monster_types, types); P32_SET(g_missile_types, (unsigned char *)mtypes); P32_SET(g_fixture_types, (unsigned char *)ftypes);

    /* mon_pick_heading ------------------------------------------------- */
    srand(11);
    for (i = 0; i < 8; i++) for (j = 0; j < 8; j++) {
        char w[80]; w[0] = 0; before = snap(ex, 4);
        for (n = 0; n <= 5; n++) { r = mon_pick_heading(sv[i], sv[j], 77, n); sprintf(w + strlen(w), " %d", r); }
        after = snap(ex, 4); if (before != after) bad++;
        t_line("pick px=%08x py=%08x rank=%02x%02x%02x%02x%02x%02x%02x%02x n0..5:%s", sv[i], sv[j], g_monster_dir_rank[0], g_monster_dir_rank[1],
               g_monster_dir_rank[2], g_monster_dir_rank[3], g_monster_dir_rank[4], g_monster_dir_rank[5], g_monster_dir_rank[6], g_monster_dir_rank[7], w);
    }
    /* the major axis comparison: |dx| vs |dy| for unequal / equal pairs of both signs */
    crc = 0;
    for (dx = -4; dx <= 4; dx++) for (dy = -4; dy <= 4; dy++) for (n = 0; n <= 4; n++) { crc = t_crc_long(crc, mon_pick_heading(dx << 16, dy << 16, 9, n)); crc = t_crc(crc, g_monster_dir_rank, 8); }
    t_line("pick grid -4..4 crc=%08lx", crc);

    /* mon_step_toward_party ---------------------------------------------- */
    party_at(40, 30, 0x1234, 0x4321);
    crc = 0;
    for (i = -3; i <= 3; i++) for (j = -3; j <= 3; j++) {
        memset(&m, 0, sizeof m); m.col = ((40 + i) << 16) | 0x2222; m.row = ((30 + j) << 16) | 0x0f0f; pa = pb = 0x5a5a5a5a;
        before = snap(ex, 4); mon_step_toward_party(&pb, &pa, &m); after = snap(ex, 4); if (before != after) bad++;
        crc = t_crc_long(crc, pb); crc = t_crc_long(crc, pa);
        if (i * j == 0 || abs(i) == abs(j) || (abs(i) + abs(j) == 5)) t_line("step dcol=%d drow=%d -> pb=%x pa=%x", i, j, pb, pa);
    }
    t_line("step grid crc=%08lx", crc);

    /* mon_is_repelled: 8 states per member (status < 0x4000 or not; effects 0, 0x20, 0x200, 0x220), 4 monster types ---- */
    memset(types, 0, sizeof types);
    { static const unsigned f[4] = { 0x20, 0x20, 0, 0x2f }, lv[4] = { 4, 5, 0, 1 };
      for (i = 0; i < 4; i++) { *(unsigned *)(types + i * 0x45 + 0x3a) = f[i]; types[i * 0x45 + 0x1d] = (char)lv[i]; } }
    { static const int eff[4] = { 0, 0x20, 0x200, 0x220 }; int s[4], cnt1 = 0;
      for (k = 0; k < 4; k++) {
        crc = 0; cnt1 = 0;
        for (n = 0; n < 4096; n++) {
            for (i = 0; i < 4; i++) { s[i] = (n >> (3 * i)) & 7; MEMBER_STATUS(i) = (unsigned short)((s[i] & 1) ? 0x4000 : 0); MEMBER_EFFECTS(i) = eff[s[i] >> 1]; }
            r = mon_cannot_see_party(k); crc = t_crc_long(crc, r); cnt1 += r;
        }
        t_line("repelled type=%d crc=%08lx yes=%d of 4096", k, crc, cnt1);
      } }
    for (i = 0; i < 4; i++) { MEMBER_STATUS(i) = 0x4000; MEMBER_EFFECTS(i) = 0x20; }
    t_line("repelled all dead -> %d (effects ignored: n == cnt == 0)", mon_cannot_see_party(0));
    for (i = 0; i < 4; i++) { MEMBER_STATUS(i) = 0; MEMBER_EFFECTS(i) = 0; }
    t_line("repelled none -> %d", mon_cannot_see_party(0));
    MEMBER_EFFECTS(3) = 0x20; t_line("repelled member 3 effect 0x20 -> %d", mon_cannot_see_party(2));
    for (i = 0; i < 4; i++) { MEMBER_STATUS(i) = 0; MEMBER_EFFECTS(i) = 0x200; }
    t_line("repelled all 0x200 type 0 / 1 / 2 / 3 -> %d %d %d %d", mon_cannot_see_party(0), mon_cannot_see_party(1), mon_cannot_see_party(2), mon_cannot_see_party(3));

    /* mon_wander_next_target ----------------------------------------------- */
    for (i = 0; i < 6; i++) for (k = 0; k < 4; k++) {
        static const int q[4][6] = { { 1 }, { 0, 0, 1 }, { 0, 1 }, { 0, 0, 0, 0, 0, 1 } };
        srand(100 + i * 4 + k); memset(&m, 0, sizeof m); m.row = 0x11111111; m.col = 0x22222222; m.bits = (unsigned short)((i << 6) | 0xc000 | 1);
        { static const int len[4] = { 1, 3, 2, 6 }; can_n = len[k]; for (a = 0; a < can_n; a++) can_q[a] = q[k][a]; }
        can_i = 0; can_def = 1; lg[0] = 0; before = snap(ex, 4); mon_wander_next_target(&m, 5 + k); after = snap(ex, 4); if (before != after) bad++;
        t_line("wander step=%d script=%d -> step=%d top=%d row=%08x col=%08x bits=%04x log:%s", i, k, STEP(&m), TOP(&m), m.row, m.col, m.bits, lg);
    }

    /* mon_think_type15_static ------------------------------------------------ */
    srand(15); memset(types, 0, sizeof types);
    for (i = 0; i < 48; i++) types[i * 0x45 + 0x19] = (char)(1 + i % 7);
    crc = 0;
    for (i = 0; i < 400; i++) {
        memset(&m, 0, sizeof m); m.type = (unsigned short)(i % 48); m.bits = (unsigned short)((i % 8) << 6 | (i & 1 ? 0x2 : 0) | 0x3800);
        m2 = m; before = snap(ex, 4); mon_think_type15_static(&m); after = snap(ex, 4); if (before != after) bad++;
        crc = crc_mob(crc, &m);
        if (i < 16) t_line("type15 i=%d type=%d step %d -> state=%d step=%d", i, m.type, STEP(&m2), (m.bits >> 1) & 3, STEP(&m));
    }
    t_line("type15 400 calls crc=%08lx next rand=%d", crc, rand());

    /* mon_think_type8_stalker ---------------------------------------------- */
    party_at(40, 30, 0x1000, 0x2000); srand(8); crc = 0; c2 = 0;
    for (i = 0; i < 600; i++) {
        memset(&m, 0, sizeof m); m.col = ((40 + (int)t_rand_n(7) - 3) << 16) | 0x7777; m.row = ((30 + (int)t_rand_n(7) - 3) << 16) | 0x0101;
        m.bits = (unsigned short)(t_rand_n(8) << 3 | t_rand_n(4) << 14 | t_rand_n(8) << 6); m.cell = (unsigned short)t_rand_n(4);
        can_n = 0; for (j = 0; j < 3; j++) can_q[can_n++] = (int)t_rand_n(2); can_def = 1; can_i = 0; lg[0] = 0; m2 = m;   /* the target search loops until the stand test passes */
        before = snap(ex, 4); mon_think_type8_stalker(&m, 3); after = snap(ex, 4); if (before != after) bad++;
        crc = crc_mob(crc, &m); crc = t_crc(crc, lg, strlen(lg)); crc = t_crc_long(crc, rand());
        if (i < 24) t_line("stalker i=%d d=(%d,%d) top=%d dir %d -> bits %04x -> %04x row=%08x col=%08x log:%s", i, (m2.col >> 16) - 40, (m2.row >> 16) - 30, TOP(&m2), DIR(&m2), m2.bits, m.bits, m.row, m.col, lg);
    }
    t_line("stalker 600 calls crc=%08lx", crc);

    /* mon_think: types 1, 2, 8, 9, 0xf, 0x21; flag words; both n; every direction; party members that repel -------- */
    memset(types, 0, sizeof types);
    for (i = 0; i < 48; i++) { types[i * 0x45 + 0x19] = (char)(2 + i % 5); *(short *)(types + i * 0x45 + 0x25) = (short)(3 + i % 4); *(unsigned short *)(types + i * 0x45 + 0x3d) = (unsigned short)(i * 3); *(unsigned *)(types + i * 0x45 + 0x3a) = 0x20 * (unsigned)(i & 1); types[i * 0x45 + 0x1d] = (char)(i % 6); }
    HDR_W = 64; HDR_H = 48; g_snd_base_monster = 1000;
    memset(g_level_map, 0, 16 * 2); for (i = 0; i < 8; i++) g_level_map[i] = (unsigned short)(i & 1 ? 0x40 : 0x3f);
    P32_SET(QF_TYPES, types);      /* aliases g_fixtures[0].fl in the stubs: restored below */
    { static const int typ[7] = { 1, 2, 8, 9, 0xf, 0x21, 9 };
      static const unsigned flw[8] = { 0, 0x10, 0x20000000, 0x10000000, 0x40000000, 0x30000000, 0x10000010, 0x20000010 };
      static const int cx[2] = { 40, 0x18 }, cy[2] = { 30, 7 }, dd[14] = { 0, 1, -1, 2, 9, 10, 11, 12, 13, 14, -9, -10, -13, -14 };
      unsigned long grp[7]; int cnt[7], tot = 0;
      for (k = 0; k < 7; k++) {
        srand(500 + k); t_seed(77 + k); grp[k] = 0; cnt[k] = 0;
        for (i = 0; i < 700; i++) {
            int pcol, prow, ddx, ddy, rep;
            memset(&m, 0, sizeof m); pcol = cx[k == 6 ? 1 : t_rand_n(2) ? 0 : (int)(k & 1)]; prow = cy[pcol == 0x18];
            { int fy = 0x80 * t_rand_n(4), fx = 0x100 * t_rand_n(4); party_at(pcol, prow, fx, fy); }   /* lane 5.E: arguments right to left, as the original compiler */
            ddx = dd[t_rand_n(14)]; ddy = dd[t_rand_n(14)]; if (typ[k] == 9 && t_rand_n(3) == 0) { ddx = 0; ddy = 0; }
            m.col = ((pcol - ddx) << 16) | (int)t_rand_n(0x10000); m.row = ((prow - ddy) << 16) | (int)t_rand_n(0x10000);
            { int r5 = t_rand_n(5); m.fl = flw[t_rand_n(8)] | (r5 ? 0 : 0x4000000); } m.type = (unsigned short)typ[k]; m.cell = (unsigned short)t_rand_n(8);
            m.bits = (unsigned short)(t_rand_n(8) << 3 | t_rand_n(3) << 14 | t_rand_n(8) << 6 | t_rand_n(2) | t_rand_n(4) << 1);
            m.s12 = (short)t_rand_n(30); n = (int)t_rand_n(2);
            rep = (int)t_rand_n(4); for (j = 0; j < 4; j++) { MEMBER_STATUS(j) = (unsigned short)(t_rand_n(5) ? 0 : 0x4000); MEMBER_EFFECTS(j) = (int)(rep == 1 && j == 0 ? 0x20 : rep == 2 ? 0x200 : 0); }
            if (typ[k] == 9 && ddx == 0 && ddy == 0) { m.col = (0x18 << 16) | 5; m.row = (7 << 16) | 9; }
            can_n = 0; can_def = 1; can_i = 0; lg[0] = 0; tick_ctr = 0; m2 = m;
            before = snap(ex, 4); mon_think(&m, (char *)3, n); after = snap(ex, 4); if (before != after) bad++;
            grp[k] = crc_mob(grp[k], &m); grp[k] = t_crc(grp[k], lg, strlen(lg)); grp[k] = t_crc_long(grp[k], rand());
            if (m.bits != m2.bits || m.fl != m2.fl) cnt[k]++;
            if (i < 14 || (i % 90) == 0) t_line("think k=%d i=%d type=%d n=%d d=(%d,%d) fl=%08x bits=%04x -> fl=%08x bits=%04x s12=%d log:%s", k, i, typ[k], n, ddx, ddy, m2.fl, m2.bits, m.fl, m.bits, m.s12, lg);
        }
        t_line("think k=%d type=%d 700 calls crc=%08lx changed=%d", k, typ[k], grp[k], cnt[k]); tot += cnt[k];
      }
      t_prop("some state changes", tot > 0);
    }
    P32_SET(QF_TYPES, 0);

    /* mon_move_ambient ---------------------------------------------------------------- */
    HDR_W = 64; HDR_H = 48;
    { static const int typ[5] = { 1, 0x4b, 0x4c, 0x51, 0x30 }; unsigned long grp[5];
      for (k = 0; k < 5; k++) {
        srand(900 + k); t_seed(300 + k); grp[k] = 0;
        for (i = 0; i < 400; i++) {
            memset(&m, 0, sizeof m); party_at(40, 30, 0x555, 0x666);
            m.col = ((40 + (int)t_rand_n(13) - 6) << 16) | (int)t_rand_n(0x10000); m.row = ((30 + (int)t_rand_n(13) - 6) << 16) | (int)t_rand_n(0x10000);
            m.fl = 0x4000000 | (t_rand_n(8) == 0 ? 0x2000000 : 0); m.type = (unsigned short)typ[k]; m.cell = (unsigned short)t_rand_n(8);
            { int b3 = t_rand_n(8), b0 = t_rand_n(2), b6 = t_rand_n(8), b14 = t_rand_n(4); m.bits = (unsigned short)(b0 | b3 << 3 | b6 << 6 | b14 << 14); }
            if (typ[k] == 0x51 && t_rand_n(2)) { m.bits = (unsigned short)((m.bits & ~0x1c0) | 3 << 6 | 1); m.bits = (unsigned short)((m.bits & 0x3fff) | 2 << 14); }
            can_n = 0; can_def = (int)t_rand_n(2); can_i = 0; lg[0] = 0; m2 = m;
            memset(types, 0, 0x45); types[0x19] = (char)(2 + t_rand_n(6));
            before = snap(ex, 4); mon_move_ambient(&m, types, (char *)5); after = snap(ex, 4); if (before != after) bad++;
            grp[k] = crc_mob(grp[k], &m); grp[k] = t_crc(grp[k], lg, strlen(lg));
            if (i < 8) t_line("ambient type=%x i=%d bits=%04x frames=%d -> bits=%04x fl=%08x cell=%u row=%08x col=%08x log:%s", typ[k], i, m2.bits, types[0x19], m.bits, m.fl, m.cell, m.row, m.col, lg);
        }
        t_line("ambient type=%x 400 calls crc=%08lx", typ[k], grp[k]);
      } }

    /* mon_move: types 1, 8, 9; step movement option; held monsters with a counter ----------------------------------- */
    memset(types, 0, sizeof types);
    for (i = 0; i < 48; i++) { types[i * 0x45 + 0x19] = (char)(2 + i % 5); *(short *)(types + i * 0x45 + 0x25) = 4; for (j = 0; j < 8; j++) *(unsigned short *)(types + i * 0x45 + 0x29 + j * 2) = (unsigned short)(0x1000 * (1 + (j + i) % 5)); }
    P32_SET(QF_TYPES, types);
    { static const int typ[4] = { 1, 8, 9, 0x21 }; unsigned long grp[8];
      for (k = 0; k < 8; k++) {
        g_opt_step_movement = (unsigned char)(k >> 2); srand(1200 + k); t_seed(600 + k); grp[k] = 0;
        for (i = 0; i < 400; i++) {
            int rep;
            memset(&m, 0, sizeof m); party_at(40, 30, 0x300, 0x400); rep = (int)t_rand_n(4);
            for (j = 0; j < 4; j++) { MEMBER_STATUS(j) = 0; MEMBER_EFFECTS(j) = (int)(rep == 1 ? 0x20 : 0); }
            m.col = ((40 + (int)t_rand_n(13) - 6) << 16) | (int)t_rand_n(0x10000); m.row = ((30 + (int)t_rand_n(13) - 6) << 16) | (int)t_rand_n(0x10000);
            if (typ[k & 3] == 9 && t_rand_n(2)) { m.col = (0x17 << 16) | 3; m.row = (7 << 16) | 4; }
            { int f28 = t_rand_n(3) == 0 ? 0x10000000 : t_rand_n(3) == 0 ? 0x20000000 : 0, f4 = t_rand_n(2) ? 0x10 : 0; m.fl = f4 | f28 | (t_rand_n(5) == 0 ? 0x40000000 : 0); }
            m.type = (unsigned short)typ[k & 3]; m.cell = (unsigned short)t_rand_n(8);
            { int b1 = t_rand_n(4), b0 = t_rand_n(2), b3 = t_rand_n(8), b6 = t_rand_n(8); m.bits = (unsigned short)(b0 | b1 << 1 | b3 << 3 | b6 << 6 | t_rand_n(3) << 14); }
            if (t_rand_n(3) == 0) m.fl |= 0x800000; m.s12 = (short)t_rand_n(4);
            can_n = 0; for (j = 0; j < 4; j++) can_q[can_n++] = (int)t_rand_n(2); can_def = typ[k & 3] == 8 ? 1 : (int)t_rand_n(2); can_i = 0; lg[0] = 0; m2 = m; tick_ctr = 0;
            before = snap(ex, 4); mon_move(&m, types + m.type * 0x45, (char *)7); after = snap(ex, 4); if (before != after) bad++;
            grp[k] = crc_mob(grp[k], &m); grp[k] = t_crc(grp[k], lg, strlen(lg)); grp[k] = t_crc_long(grp[k], rand());
            if (i < 6) t_line("move k=%d i=%d type=%d held=%d bits=%04x s12=%d -> bits=%04x s12=%d fl=%08x cell=%u row=%08x col=%08x log:%s", k, i, m.type, (m2.fl >> 30) & 1, m2.bits, m2.s12, m.bits, m.s12, m.fl, m.cell, m.row, m.col, lg);
        }
        t_line("move k=%d type=%d step_option=%d 400 calls crc=%08lx", k, typ[k & 3], k >> 2, grp[k]);
      } }
    g_opt_step_movement = 0; P32_SET(QF_TYPES, 0);

    /* world_step ------------------------------------------------------------------------------------------------- */
    for (i = 0; i < 64; i++) { ftypes[i * 7 + 5] = (char)(2 + i % 4); }
    for (i = 0; i < 16; i++) { mtypes[i * 7 + 5] = (char)(3 + i % 3); }
    for (i = 0; i < 48; i++) { types[i * 0x45 + 0x19] = (char)(i % 5); *(short *)(types + i * 0x45 + 0x25) = (short)(i % 4); }
    memset(g_monsters, 0, sizeof g_monsters); memset(g_fixtures, 0, 9 * 22); memset(g_floor_items, 0, 8 * 22); memset(g_missiles, 0, sizeof g_missiles);
    { unsigned long grp; int phase;
      for (phase = 0; phase < 6; phase++) {
        static const struct { int active; } ph[6] = { { 1 }, { 1 }, { 0 }, { 1 }, { 1 }, { 1 } };
        srand(2000 + phase); t_seed(900 + phase); grp = 0; g_opt_step_movement = (unsigned char)(phase & 1); thrown_n = 0; tick_ctr = 0;
        HDR_NMON = (short)(phase == 5 ? 0 : 8); HDR_NFIX = 5; HDR_NITEM = 6; g_missile_count = phase == 5 ? 0 : 7; g_world_active = (unsigned char)ph[phase].active;
        for (i = 0; i < 8; i++) {
            struct MOB *q = &g_monsters[i]; memset(q, 0, sizeof *q);
            q->col = ((40 + i) << 16) | 0x100; q->row = (30 << 16) | 0x200; q->cell = (unsigned short)(i & 7); q->type = (unsigned short)(1 + i * 5);
            { int f1 = t_rand_n(2) ? 0x70000000 & (0x10000000 << t_rand_n(3)) : t_rand_n(2) ? 0x4000000 : 0, f0 = t_rand_n(4) == 0 ? 0x2000000 : 0, f3 = t_rand_n(3) == 0 ? 8 : 0;
                q->fl = f0 | f1 | f3 | (t_rand_n(3) == 0 ? 0x80 : 0); }
            q->s10 = (short)(t_rand_n(3) == 0 ? 0 : t_rand_n(4)); { int b1 = t_rand_n(4), b3 = t_rand_n(8), b6 = t_rand_n(8); q->bits = (unsigned short)(b1 << 1 | b3 << 3 | b6 << 6 | t_rand_n(3) << 14); }
            if (i == 7) q->type = 9;
        }
        for (i = 0; i < 9; i++) { struct MOB *q = &g_fixtures[i]; memset(q, 0, sizeof *q); q->type = (unsigned short)(i == 2 ? 0x54 : 5 + i); q->bits = (unsigned short)(t_rand_n(8) << 6); }
        for (i = 0; i < 8; i++) { struct MOB *q = &g_floor_items[i]; memset(q, 0, sizeof *q); q->row = i; q->bits = (unsigned short)(i & 1 ? 0x200 : t_rand_n(2) << 9); }
        thrown_q[0] = 1; thrown_q[1] = 0; thrown_q[2] = 1; thrown_q[3] = 1; thrown_n = 4;
        for (i = 0; i < 7; i++) {
            struct MOB *q = &g_missiles[i]; memset(q, 0, sizeof *q); q->type = (unsigned short)(i == 0 ? 3 : i == 1 ? 8 : i == 2 ? 8 : i == 3 ? 9 : i == 4 ? 4 : i == 5 ? 12 : 8);
            q->s10 = (short)(i & 1 ? 1 : 0); q->s12 = (short)(i == 1 ? 0 : i == 2 ? 3 : 2); q->bits = (unsigned short)((i == 2 ? 0 : 1) << 6);
        }
        can_n = 0; can_def = phase == 1 ? 1 : 0;
        for (k = 0; k < 4; k++) {
            lg[0] = 0; can_i = 0; if (phase == 3) { can_n = 3; can_q[0] = 1; can_q[1] = 0; can_q[2] = 1; }
            if (phase == 4) { can_n = 0; can_def = 1; }
            ex[4].p = g_monsters; ex[4].n = sizeof g_monsters; ex[5].p = g_fixtures; ex[5].n = sizeof g_fixtures; ex[6].p = g_floor_items; ex[6].n = sizeof g_floor_items; ex[7].p = g_missiles; ex[7].n = sizeof g_missiles;
            ex[8].p = &g_missile_count; ex[8].n = 4; ex[9].p = g_level_header; ex[9].n = sizeof g_level_header; ex[10].p = &g_monsters; ex[10].n = 0;
            before = snap(ex, 10); world_step(); after = snap(ex, 10); if (before != after) bad++;
            grp = t_crc(grp, g_monsters, 8 * 22); grp = t_crc(grp, g_fixtures, 9 * 22); grp = t_crc(grp, g_floor_items, 8 * 22); grp = t_crc(grp, g_missiles, 7 * 22);
            grp = t_crc_long(grp, g_missile_count); grp = t_crc_long(grp, HDR_NITEM); grp = t_crc(grp, lg, strlen(lg)); grp = t_crc_long(grp, rand());
            if (phase < 2 || k == 0) t_line("world phase=%d step=%d items=%d missiles=%d log:%s", phase, k, HDR_NITEM, g_missile_count, lg);
        }
        t_line("world phase=%d crc=%08lx", phase, grp);
        if (phase == 0) for (i = 0; i < 8; i++) pm("  monster", &g_monsters[i]);
      } }
    g_world_active = 0; HDR_NMON = HDR_NFIX = HDR_NITEM = 0; g_missile_count = 0;

    /* 4.S10: world_step on resting monsters (no movement flag, timer 0, frames 1 .. 7 of types with 0 / 1 / 2 / 3
       animation frames); mon_move of type 9 next to the end of its walk (column 0x18, rows 6 / 7 / 8; column 0x17 row 7),
       an erratic monster with steps left so that it does not think first */
    for (i = 0; i < 48; i++) types[i * 0x45 + 0x19] = (char)(i % 4);
    g_world_active = 1; HDR_NMON = 8; HDR_NFIX = 0; HDR_NITEM = 0; g_missile_count = 0; lg[0] = 0;
    for (i = 0; i < 8; i++) { struct MOB *q = &g_monsters[i]; memset(q, 0, sizeof *q); q->type = (unsigned short)(4 + i); q->bits = (unsigned short)((1 + i % 7) << 6); }
    world_step();
    for (i = 0; i < 8; i++) pm("rest", &g_monsters[i]);
    t_line("restlog log:%s", lg);
    g_world_active = 0; HDR_NMON = 0;
    { static const int at[4][2] = { { 0x18, 6 }, { 0x18, 7 }, { 0x18, 8 }, { 0x17, 7 } };
      HDR_W = 64; g_opt_step_movement = 0;
      for (k = 0; k < 4; k++) {
        memset(&m, 0, sizeof m); m.col = (at[k][0] << 16) | 0x1234; m.row = (at[k][1] << 16) | 0x4321; m.type = 9; m.fl = 0x40000000; m.s12 = 2; m.bits = 1 << 6;
        can_n = 0; can_def = 1; can_i = 0; lg[0] = 0; tick_ctr = 0;
        mon_move(&m, types + 9 * 0x45, (char *)7);
        pm("walk9", &m); t_line("walk9log log:%s", lg);
      } }
    t_check("property failures", bad, 0);
    return t_done();
}
