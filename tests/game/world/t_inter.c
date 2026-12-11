/* Class 3 unit test, CODE.2: the small world-interaction functions of m307e8 (monster grid snapping, step mode, door sounds
   and animation, door toggling, the thief lookup, picking up floor items, the seed puzzle), from the unmodified object
   build/CODE2/cc/M307E8.OBJ (docs/REFACTOR.md 5.5, class 3 technique).  The module's own data (level header, party position,
   fixtures, door sound table) is real; everything it calls is a driver-side fake that logs its arguments (tests/include/lg.h)
   and returns scripted values.  Per case: the changed state, the ordered call log and "nothing else changed" (CRC of the
   objects the fixture knows, except the write set).  rand() is the C library's, seeded in the driver.
   Not covered (class 3, bigger): interact_click_lock interact_click_switch hud_click_member hud_click_hand floor_item_drop
   view_sprite_screen_box ui_show_picture fixture_show_picture story_gather_relics_scene interact_click_sprites
   interact_wall_hit_far interact_click ui_click_push ui_click_flush ui_click_dispatch interact_talk_npc interact_greet_npc.
   covers: mon_grid_step_vector mon_snap_to_grid interact_toggle_step_mode door_play_sound door_anim_step door_try_toggle interact_lock_key_pickable party_find_thief floor_item_take story_check_seed_puzzle */
/* branch-review: mon_grid_step_vector CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter.txt
 *   if#1    angle >= DEG_360: not taken grid_step_vector (all 27: every direction x turn -1..7); unreached: taken - the
 *           angle is (x & 7) * 45 <= 315, the bound cannot be reached (the mutant that subtracts 360 is killed)
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 */
/* branch-review: interact_toggle_step_mode CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter.txt
 *   if#1    g_opt_step_movement (after the toggle): taken toggle_step_mode (k even: off -> on, snapped); not taken toggle_step_mode (k odd)
 *   if#2    g_opt_step_movement (message): on toggle_step_mode (k even, "Stepping Mode On"); off toggle_step_mode (k odd)
 *   mutate-branches: 2 of 2 killed (CONFIG=reference)
 */
/* branch-review: door_play_sound CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter.txt
 *   if#1    falloff > 0: taken door_play_sound (all 120, distance <= 5) door_play_sound.far (k=0, 1: distance 7); not taken door_play_sound.far (k=2..7: 8, 9, 12 cells)
 *   loop#1  k < DOOR_SOUND_ENTRIES: early exit door_play_sound (walls 0x195, 0x20, 0x1c4, 0xfd); exit at the bound door_play_sound (walls 0x1fe, 0x15)
 *   if#2    table wall type == wall_type (the break): taken door_play_sound (wall in the table); not taken door_play_sound (every entry before the match, walls 0x1fe / 0x15)
 *   if#3    k != DOOR_SOUND_ENTRIES: taken door_play_sound (wall in the table); not taken door_play_sound (wall 0x1fe / 0x15: default 0xe)
 *   if#4    (phase 0 || phase 8) && step: phase 8 + step door_play_sound (k=1); phase 0 + step door_play_sound (k=2); phase 3 door_play_sound (k=0, 4: pan stub); end phase without step door_play_sound (k=3, 6: pan stub)
 *   delta[delta[1] > delta[0]]: row distance larger door_play_sound (k=0) / column distance larger door_play_sound (k=5) door_play_sound.far (k=1)
 *   mutate-branches: 7 of 7 killed (CONFIG=reference)
 *   cases added: door_play_sound.far (4.S7)
 *   4.G3: g_level_header and g_snd_base_world are members of g_world_data (gd->level_header, gd->snd_base_world;
 *         include/c2state.h): no -oa memory nodes, other registers and addressing; the text is otherwise as lane
 *         4.S7 left it, the branches are those above (rule 2a)
 *   mutate-branches: 7 of 7 killed (CONFIG=modular)
 *   4.G3: (the second change) g_party_x and g_party_y are members of g_world (gw->party_x, gw->party_y;
 *         include/c2state.h): no -oa memory nodes, other registers and addressing; the text is otherwise as the
 *         g_world_data change left it, the branches are those above (rule 2a)
 *   mutate-branches: 7 of 7 killed (CONFIG=modular; the code after the g_world_data change)
 */
/* branch-review: door_anim_step CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter.txt
 *   if#1    g_doors_moving: taken door_anim_step (k % 4 != 3); not taken door_anim_step (k=3, 7, 11)
 *   loop#1  col_step < width: exit at the bound door_anim_step door_anim_step.settle (width 4); no early exit
 *   if#2    g_level_col_doors[col_step]: set door_anim_step (columns 0, 2); null door_anim_step (columns 1, 3)
 *   if#3    list[off] != 0 (the goto loop): next door door_anim_step (two doors in column 0); end of list door_anim_step (after one door in column 2)
 *   if#4    door[7] (step pending): taken door_anim_step (k=0: 0xff steps); not taken door_anim_step (k=2: door 2 of column 0 still)
 *   if#5    phase 0 || phase 8: phase 0 door_anim_step.settle (k=0, 2: 1 - 1); phase 8 door_anim_step (k=1, 4: 7 + 1) door_anim_step.settle (k=1, 3); neither door_anim_step (k=0: 255)
 *   if#6    g_doors_moving == 0 after the step: taken door_anim_step.settle (all four); not taken door_anim_step (k=0, 1, 2, ...: still moving)
 *   loop#2  col_settle < width: exit at the bound door_anim_step.settle
 *   if#7    g_level_col_doors[col_settle]: set door_anim_step.settle (columns 0 and 2 / 1); null door_anim_step.settle (the others)
 *   if#8    list[off] != 0 (settle goto loop): next door door_anim_step.settle (two doors per list); end door_anim_step.settle
 *   if#9    door[6] != OPEN: reset to 0 door_anim_step.settle (phases 3..6 and k of the second list -> 0); open kept door_anim_step.settle (phase 8: d2=8)
 *   mutate-branches: 12 of 12 killed (CONFIG=reference)
 *   cases added: door_anim_step.settle (4.S7)
 */
/* branch-review: party_find_thief CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter.txt
 *   loop#1  off < 4 members: early return find_thief (k=0: member 0); exit at the bound find_thief (k=9, 27: who=-1)
 *   if#1    (status & MEMBER_CANNOT_ACT) == 0: taken find_thief (k=0); not taken find_thief (k=3: member 0 status 0200 skipped)
 *   if#2    class slot 0 == THIEF: taken find_thief (k=0: level 10); not taken find_thief (k=6)
 *   if#3    class slot 1 == THIEF: taken find_thief (k=6: level 20); not taken find_thief (k=12)
 *   if#4    class slot 2 == THIEF: taken find_thief (k=12: level 30); not taken find_thief (k=9: no thief)
 *   mutate-branches: 5 of 5 killed (CONFIG=reference)
 */
/* branch-review: floor_item_take CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter.txt
 *   if#1    0x61 <= held <= 0x64 && party_has_item(0x35): below floor_item_take (item=10); above floor_item_take (item=65); in range, has floor_item_take (item=61 flag=1: 15); in range, has not floor_item_take (item=64 flag=0)
 *   if#2    held == 0x49: taken floor_item_take (item=49: 37); not taken floor_item_take (item=10)
 *   if#3    held == 0x9e: taken floor_item_take (item=9e: 54); not taken floor_item_take (item=10)
 *   if#4    held == 0x5f: taken floor_item_take (item=5f: 55); not taken floor_item_take (item=10)
 *   if#5    held == 0x8b: taken floor_item_take (item=8b: 56); not taken floor_item_take (item=10)
 *   if#6    item_is_elven_chain(held) && held != 0x5f: chain floor_item_take (item=fa: 57); chain but 0x5f floor_item_take (item=5f: stays 55); no chain floor_item_take (item=10)
 *   if#7    0xa7 <= held <= 0xc9: below floor_item_take (item=a6); low end floor_item_take (item=a7: 58); high end floor_item_take (item=c9); above floor_item_take (item=ca)
 *   if#8    held == 0x77: taken floor_item_take (item=77: 60); not taken floor_item_take (item=10)
 *   if#9    held == 0x75: taken floor_item_take (item=75: 41); not taken floor_item_take (item=10)
 *   if#10   held == 0x74 && quest flag 0x51: both floor_item_take (item=74 q51=1: 47); flag clear floor_item_take (item=74 q51=0); other item floor_item_take (item=10)
 *   mutate-branches: 15 of 15 killed (CONFIG=reference)
 *   cases added: the item_is_elven_chain fake answers 1 for 0x5f too (elven chain mail; no line changes) (4.S7)
 */
/* branch-review: story_check_seed_puzzle CODE2 (4.S7)
 *   source: src/game/world/interact.c at phase3; case ids of tests/expected/code2/inter.txt
 *   if#1    g_level != 16: taken seed_puzzle (k=80..95: level 3); not taken seed_puzzle (k=0..79)
 *   if#2    quest flag solved: taken seed_puzzle (k=64..79); not taken seed_puzzle (k=0..63)
 *   loop#1  i < n_floor_items (6): exit at the bound seed_puzzle (k=0)
 *   if#3    type == ITEM_PUZZLE_MARKER: taken seed_puzzle (k=15); not taken seed_puzzle (k=0: no markers; k=32..47: item 1 is 0x88)
 *   loop#2  k < 4 cells: early exit (covered) seed_puzzle (k=15); exit at the bound seed_puzzle (k=16..31: item 2 at column 14)
 *   if#4    column == goal && row == goal: both seed_puzzle (k=15); column only seed_puzzle (k=15: item 2 at (13,23) against cell 0 (13,19)); column differs seed_puzzle (k=15: item 1 against cell 0)
 *   if#5    covered[0] && [1] && [2] && [3]: all seed_puzzle (k=15, 63: flag set, cine 8, item 0x73); [0] missing seed_puzzle (k=14); [1] missing seed_puzzle (k=13, 45: 0x88); [2] missing seed_puzzle (k=31: column 14); [3] missing seed_puzzle (k=7)
 *   mutate-branches: 11 of 11 killed (CONFIG=reference)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
#include "lg.h"
#include "records.h"
#include "world.h"
#include "codes.h"

extern void mon_grid_step_vector(int i, int turn, int c, int d), mon_snap_to_grid(void), interact_toggle_step_mode(void), door_play_sound(unsigned char *e), door_anim_step(void);
extern int door_try_toggle(int x, int y, unsigned char *obj), interact_lock_key_pickable(int k);
extern void party_find_thief(int *w, int *lvl), floor_item_take(int i), story_check_seed_puzzle(void);

extern struct party_member g_party[4];
extern unsigned char g_monsters[2200], g_opt_step_movement, g_doors_moving;
extern P32T(uchar) g_level_col_doors[128];
extern unsigned short g_level_map[128 * 128];
extern int g_party_facing, g_snd_base_world, g_level, g_pending_story_event;
extern unsigned char g_party_x[4], g_party_y[4];
extern short g_held_item;
extern unsigned char g_held_item_flag;
extern struct placed_object g_floor_items[300];

/* ---- fakes */
static int hostile_mask, stand_script[16], stand_n, stand_i, quest[0x100], near_r, hits_r, hostile_r;
void move_step_vector(int a, int b, int c, int d)
{
    if ((unsigned)a > 0x1000u && (unsigned)b > 0x1000u) { lg("move_step_vector", 3, -1, c, d); *(int *)a = 0x2000 + d * 16; *(int *)b = 0x1000 - d * 8; }   /* pointers: logged as -1, results written through */
    else lg("move_step_vector", 4, a, b, c, d);
}
int mon_type_is_hostile(int id) { int r = (hostile_mask >> (id & 15)) & 1; lg("mon_type_is_hostile", 2, id, r); return r; }
short move_can_stand_at(int x, int y, int k) { int r = stand_i < stand_n ? stand_script[stand_i] : 1; stand_i++; lg("move_can_stand_at", 4, x, y, k, r); return (short)r; }
void mon_respawn_random_cell(int k) { lg("mon_respawn_random_cell", 1, k); }
void hud_msg_post(char *s) { lg_s("hud_msg_post", s); }
void snd_sfx_queue(int a, int b, int c, int d) { lg("snd_sfx_queue", 4, a, b, c, d); }
void snd_sfx_queue_pan_stub(int a, int b, int c) { lg("snd_sfx_queue_pan", 3, a, b, c); }
int move_hits_monster(int a, int b, int c) { lg("move_hits_monster", 3, a, b, c); return hits_r; }
int move_point_in_hostile(int a, int b, int c) { lg("move_point_in_hostile", 3, a, b, c); return hostile_r; }
int move_point_near_party(unsigned a, unsigned b) { lg("move_point_near_party", 2, (int)a, (int)b); return near_r; }
void cursor_set_held_item(short a, unsigned char b) { lg("cursor_set_held_item", 2, a, b); g_held_item = a; g_held_item_flag = b; }
int party_has_item(short a) { lg("party_has_item", 1, a); return a == 0x35 ? quest[0xfe] : 0; }
int item_is_elven_chain(int a) { lg("item_is_elven_chain", 1, a); return a == 0xfa || a == 0x5f; }   /* 0x5f is elven chain mail too (4.S7: floor_item_take's "!= 0x5f") */
int quest_flag_test(int q) { return quest[q & 0xff]; }
void quest_flag_set(int q) { lg("quest_flag_set", 1, q); quest[q & 0xff] = 1; }
void cine_play(int a) { lg("cine_play", 1, a); }
void party_give_item(int a) { lg("party_give_item", 1, a); }

/* ---- state */
static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned char doorbuf[3][40];
static unsigned long parts[16], oldparts[16];
static unsigned long world_crc(const t_span *ex, int n)
{
    unsigned long c = 0; int q = 0;
    parts[q] = t_crc_except(g_party, g_party + 4, ex, n); c ^= parts[q++];
    parts[q] = t_crc_except(g_monsters, g_monsters + sizeof g_monsters, ex, n); c ^= parts[q++] * 3;
    parts[q] = t_crc_except(g_level_map, g_level_map + 128 * 128, ex, n); c ^= parts[q++] * 5;
    parts[q] = t_crc_except(g_floor_items, g_floor_items + 300, ex, n); c ^= parts[q++] * 7;
    parts[q] = t_crc_except(doorbuf, doorbuf + 3, ex, n); c ^= parts[q++] * 9;
    parts[q] = t_crc_except(dlo, dhi, ex, n); c ^= parts[q++] * 11;
    parts[q] = t_crc_except(blo, bhi, ex, n); c ^= parts[q++] * 13;
    parts[q] = t_crc_except(&g_opt_step_movement, &g_opt_step_movement + 1, ex, n); c ^= parts[q++] * 15;
    parts[q] = t_crc_except(&g_party_facing, &g_party_facing + 1, ex, n); c ^= parts[q++] * 17;
    parts[q] = t_crc_except(&g_held_item, &g_held_item + 1, ex, n); c ^= parts[q++] * 19;
    parts[q] = t_crc_except(&g_pending_story_event, &g_pending_story_event + 1, ex, n); c ^= parts[q++] * 21;
    parts[q] = t_crc_except(&g_doors_moving, &g_doors_moving + 1, ex, n); c ^= parts[q++] * 23;
    return c;
}
static unsigned long wc0(const t_span *ex, int n) { unsigned long c = world_crc(ex, n); memcpy(oldparts, parts, sizeof parts); return c; }
static void same(const char *id, unsigned long before, const t_span *ex, int n)
{
    int q; unsigned long after = world_crc(ex, n);
    if (before != after) { t_line("%s: STATE CHANGED OUTSIDE THE WRITE SET", id); for (q = 0; q < 12; q++) if (parts[q] != oldparts[q]) t_line("   part %d", q); t_fails++; }
}
static unsigned long logcrc(void)
{
    unsigned long c = 0; int k;
    for (k = 0; k < lg_n && k < LG_MAX; k++) c = t_crc(c, lg_text[k], strlen(lg_text[k]));
    return t_crc_long(c, lg_n);
}
static void dumpc(const char *id) { if (lg_n > 14) { t_line("%s calls=%d crc=%08lx first=%.34s last=%.34s", id, lg_n, logcrc(), lg_text[0], lg_text[(lg_n < LG_MAX ? lg_n : LG_MAX) - 1]); lg_reset(); } else lg_dump(id); }
static void reset(void)
{
    int k;
    memset(g_party, 0, sizeof g_party); memset(&g_level_header, 0, sizeof g_level_header); memset(g_monsters, 0, sizeof g_monsters); memset(g_level_map, 0, sizeof g_level_map);
    memset(g_floor_items, 0, sizeof g_floor_items); memset(doorbuf, 0, sizeof doorbuf); memset(quest, 0, sizeof quest); memset(g_level_col_doors, 0, sizeof g_level_col_doors);
    for (k = 0; k < 4; k++) memset(g_party[k].inv, 0xff, sizeof g_party[k].inv);
    memset(g_party_x, 0, 4); memset(g_party_y, 0, 4); g_level_header.width = 40; g_snd_base_world = 300; g_doors_moving = 0; g_opt_step_movement = 0; g_party_facing = 90; g_level = 0; g_pending_story_event = 0;
    g_held_item = -1; g_held_item_flag = 0; hostile_mask = 0xffff; stand_n = stand_i = 0; near_r = hits_r = hostile_r = 0; lg_reset();
}
#define EF(k) (*(int *)(g_monsters + (k) * 0x16 + 0xb))
#define EID(k) (*(unsigned short *)(g_monsters + (k) * 0x16 + 0xe))
#define EX(k) (*(int *)(g_monsters + (k) * 0x16))
#define EY(k) (*(int *)(g_monsters + (k) * 0x16 + 4))
#define EDIR(k) (*(unsigned short *)(g_monsters + (k) * 0x16 + 0x14))
#define SET_PARTY_POS(c, r) do { *(short *)(g_party_x + 2) = (short)(c); *(short *)(g_party_y + 2) = (short)(r); } while (0)

int main(void)
{
    int i, j, k, m, a, b, n, r, w, l; char id[160]; unsigned long before, crc; t_span ex[8];
    t_check("region m307e8.data", t_region("m307e8.data", &dlo, &dhi), 1);
    if (!t_region("m307e8.bss", &blo, &bhi)) blo = bhi = 0;
    t_stub_counting = 1;

    /* ---- interact_lock_key_pickable: exhaustive over -2 .. 0x1ff */
    crc = 0; n = 0; for (k = -2; k < 0x200; k++) { r = interact_lock_key_pickable(k); crc = t_crc_long(crc, r); n += r; }
    t_line("lock_key_pickable crc=%08lx hits=%d", crc, n);

    /* ---- mon_grid_step_vector: direction of monster i x turn */
    for (i = 0; i < 3; i++) for (k = 0; k < 9; k++) {
        reset(); EDIR(i) = (unsigned short)(((i * 3 + k) & 7) << 3 | 5); ex[0].p = g_monsters; ex[0].n = 0; before = wc0(0, 0);
        mon_grid_step_vector(i, k - 1, 100 + k, 200 + i); sprintf(id, "grid_step_vector i=%d dirbits=%d turn=%d", i, ((i * 3 + k) & 7), k - 1); lg_dump(id); same(id, before, 0, 0);
    }

    /* ---- mon_snap_to_grid: flags (2 = skipped), hostility, the stand tests of both positions, rand() pinned */
    for (k = 0; k < 160; k++) {
        int nm = 1 + k % 4;
        reset(); srand(1000 + k); g_level_header.n_monsters = (short)nm; hostile_mask = 0x5555 >> (k % 3);
        for (j = 0; j < nm; j++) { EF(j) = ((k >> j) & 1) ? 2 : 0; EID(j) = (unsigned short)(j + (k >> 2) % 3); EX(j) = 0x00030000 + j * 0x1111 + 0x3000; EY(j) = 0x00050000 + j * 0x777; EDIR(j) = (unsigned short)(0x1ff - j); }
        stand_n = 2 * nm; for (j = 0; j < stand_n; j++) stand_script[j] = ((k * 7 + j) % 5) < 3 ? 0 : 1;
        ex[0].p = g_monsters; ex[0].n = sizeof g_monsters; before = wc0(ex, 1);
        mon_snap_to_grid(); sprintf(id, "snap_to_grid k=%d n=%d", k, nm);
        if (k % 8 == 0) { t_line("%s: monsters_crc=%08lx", id, t_crc(0, g_monsters, 22 * nm)); dumpc("   log"); } else { crc = t_crc(0, g_monsters, 22 * nm); t_line("%s: monsters_crc=%08lx calls=%d logcrc=%08lx", id, crc, lg_n, logcrc()); lg_reset(); }
        same(id, before, ex, 1);
    }

    /* ---- interact_toggle_step_mode: both start states, the facing rounding, snapping when turning on */
    for (k = 0; k < 20; k++) {
        reset(); g_opt_step_movement = (unsigned char)(k & 1); g_party_facing = (k / 2) * 37; g_level_header.n_monsters = (short)((k % 3 == 0) ? 0 : 2); EID(0) = 3; EID(1) = 4; EX(0) = 0x30000 + 0x1234; EY(0) = 0x50000 + 0x2222; EX(1) = EX(0); EY(1) = EY(0); stand_n = 1; stand_script[0] = 1;
        *(short *)g_party_x = 0x1234; *(short *)g_party_y = 0x4321;
        ex[0].p = &g_opt_step_movement; ex[0].n = 1; ex[1].p = &g_party_facing; ex[1].n = 4; ex[2].p = g_party_x; ex[2].n = 4; ex[3].p = g_party_y; ex[3].n = 4; ex[4].p = g_monsters; ex[4].n = sizeof g_monsters; before = wc0(ex, 5);
        interact_toggle_step_mode(); sprintf(id, "toggle_step_mode k=%d", k);
        t_line("%s: step=%d facing=%d pos=%04x,%04x mon_crc=%08lx", id, g_opt_step_movement, g_party_facing, *(unsigned short *)g_party_x, *(unsigned short *)g_party_y, t_crc(0, g_monsters, 44)); dumpc("   log"); same(id, before, ex, 5);
    }

    /* ---- door_play_sound: distance, volume, wall type in the sound table or not, moving / still door */
    for (k = 0; k < 120; k++) {
        static const int walls[] = { 0x195, 0x20, 0x1c4, 0x1fe, 0xfd, 0x15 }; unsigned char *e = doorbuf[0];
        reset(); SET_PARTY_POS(10, 20); e[4] = (unsigned char)(20 + (k % 11) - 5); e[5] = (unsigned char)(10 + (k / 11 % 5) - 2); e[6] = (unsigned char)((k & 1) ? 8 : (k & 2) ? 0 : 3); e[7] = (unsigned char)(k % 3 == 0 ? 0 : 1);
        g_level_header.wall_tex0[5 + (k % 4)] = (short)walls[k % 6]; g_level_map[e[5] + 40 * e[4]] = (unsigned short)(5 + (k % 4));
        before = wc0(0, 0); door_play_sound(e); sprintf(id, "door_play_sound k=%d dist=%d,%d state=%d moving=%d wall=%x", k, e[4] - 20, e[5] - 10, e[6], e[7], walls[k % 6]); dumpc(id); same(id, before, 0, 0);
    }

    /* ---- door_anim_step: counters, still / moving doors in several columns */
    for (k = 0; k < 12; k++) {
        reset(); g_level_header.width = 4; g_doors_moving = (unsigned char)(k % 4 == 3 ? 0 : 1 + k % 3);
        for (i = 0; i < 3; i++) { memset(doorbuf[i], 0, sizeof doorbuf[i]); }
        doorbuf[0][0] = 1; doorbuf[0][6] = (unsigned char)(k % 9); doorbuf[0][7] = (unsigned char)((k & 1) ? 1 : 0xff); doorbuf[0][10] = 2; doorbuf[0][16] = (unsigned char)(8 - k % 3); doorbuf[0][17] = (unsigned char)(k & 2 ? 0 : 1);
        doorbuf[1][0] = 3; doorbuf[1][6] = (unsigned char)(k % 7 + 1); doorbuf[1][7] = (unsigned char)(k % 5 == 0 ? 0 : 0xff);
        P32_SET(g_level_col_doors[0], doorbuf[0]); P32_SET(g_level_col_doors[2], doorbuf[1]); P32_SET(g_level_col_doors[3], 0);
        ex[0].p = doorbuf; ex[0].n = sizeof doorbuf; ex[1].p = &g_doors_moving; ex[1].n = 1; before = wc0(ex, 2);
        door_anim_step(); sprintf(id, "door_anim_step k=%d", k);
        t_line("%s: moving=%d d0=%d/%d d1=%d/%d d2=%d/%d", id, g_doors_moving, doorbuf[0][6], doorbuf[0][7], doorbuf[0][16], doorbuf[0][17], doorbuf[1][6], doorbuf[1][7]); dumpc("   log"); same(id, before, ex, 2);
    }

    /* ---- door_try_toggle: flags (4 set, 0x40 clear, motion 0), the three obstruction tests, the mode and the state */
    for (k = 0; k < 96; k++) {
        unsigned char *o = doorbuf[0]; int fl = (k & 1) ? 4 : 0, mode = (k >> 1) & 3;
        reset(); SET_PARTY_POS(10, 20); memset(o, 0, 12); *(int *)(o + 1) = fl | (mode << 0 & 3) | ((k & 64) ? 0x40 : 0);
        *(int *)(o + 1) = (fl | ((k >> 5) & 1 ? 0x40 : 0)) & ~3; ((unsigned char *)(o + 1))[0] |= 0; o[1] = (unsigned char)((o[1] & ~3) | mode); o[4] = 20; o[5] = 10; o[6] = (unsigned char)((k & 8) ? 0 : 8); o[7] = (unsigned char)(((k >> 4) & 1) ? 1 : 0);
        hits_r = (k >> 2) & 1; hostile_r = (k >> 3) & 1; near_r = (k >> 4) & 1;
        if (k >= 48) { hits_r = hostile_r = near_r = 0; }
        ex[0].p = doorbuf; ex[0].n = sizeof doorbuf; ex[1].p = &g_doors_moving; ex[1].n = 1; before = wc0(ex, 2);
        r = door_try_toggle(7, 9, o); sprintf(id, "door_try_toggle k=%d flags=%02x mode=%d state=%d motion=%d hit=%d hostile=%d near=%d", k, o[1], mode, o[6], o[7], hits_r, hostile_r, near_r);
        t_line("%s: -> %d obj=%d,%d moving=%d", id, r, o[6], o[7], g_doors_moving); dumpc("   log"); same(id, before, ex, 2);
    }

    /* ---- party_find_thief: class slot 0 / 1 / 2 holds the thief class (5), status bits that exclude, several members */
    for (k = 0; k < 120; k++) {
        reset(); w = l = -9;
        for (i = 0; i < 4; i++) { int sel = (k / (1 + i)) % 5; g_party[i].cls[0] = (signed char)(sel == 0 ? 5 : 1); g_party[i].cls[1] = (signed char)(sel == 1 ? 5 : -1); g_party[i].cls[2] = (signed char)(sel == 2 ? 5 : -1);
            g_party[i].level[0] = (short)(10 + i); g_party[i].level[1] = (short)(20 + i); g_party[i].level[2] = (short)(30 + i);
            g_party[i].status = (unsigned short)(((k >> i) & 1) ? 0x0040 << ((k + i) % 6) : 0); if (sel > 2) g_party[i].cls[0] = 1; }
        before = wc0(0, 0); party_find_thief(&w, &l); same("party_find_thief", before, 0, 0);
        if (k % 3 == 0) t_line("find_thief k=%d -> who=%d level=%d (status %04x %04x %04x %04x)", k, w, l, g_party[0].status, g_party[1].status, g_party[2].status, g_party[3].status);
        crc = t_crc_long(t_crc_long(0, w), l); if (k == 119) t_line("find_thief last crc=%08lx", crc);
    }

    /* ---- floor_item_take: the held item that raises the story events, remaining items shifted down */
    {
        static const int items[] = { 0x10, 0x61, 0x64, 0x65, 0x49, 0x9e, 0x5f, 0x8b, 0xfa, 0xa6, 0xa7, 0xc9, 0xca, 0x77, 0x75, 0x74, -1 };
        for (k = 0; k < 17 * 3; k++) {
            int it = items[k % 17], pos = k / 17;
            reset(); g_level_header.n_floor_items = 4; for (i = 0; i < 5; i++) { g_floor_items[i].type = (unsigned short)(0x500 + i); g_floor_items[i].row = i * 100; }
            *(short *)((char *)&g_floor_items[pos] + 0x0e) = (short)it; *(unsigned short *)((char *)&g_floor_items[pos] + 0x14) = (unsigned short)(((k & 1) << 9)); quest[0xfe] = k & 1; quest[0x51] = (k >> 1) & 1;
            ex[0].p = g_floor_items; ex[0].n = sizeof g_floor_items; ex[1].p = &g_level_header; ex[1].n = sizeof g_level_header; ex[2].p = &g_held_item; ex[2].n = 2; ex[3].p = &g_pending_story_event; ex[3].n = 4; before = wc0(ex, 4);
            floor_item_take(pos); sprintf(id, "floor_item_take item=%x idx=%d flag=%d q51=%d", it, pos, k & 1, (k >> 1) & 1);
            t_line("%s: n=%d held=%d,%d pending=%d floor_crc=%08lx", id, g_level_header.n_floor_items, g_held_item, g_held_item_flag, g_pending_story_event, t_crc(0, g_floor_items, 5 * 22)); dumpc("   log"); same(id, before, ex, 4);
        }
    }

    /* ---- story_check_seed_puzzle: the level, the flag, which of the four cells hold a type 0x89 object */
    for (k = 0; k < 96; k++) {
        static const int cells[8] = { 13, 19, 11, 21, 13, 23, 15, 21 }; int mask = k % 16;
        reset(); g_level = (k >= 80) ? 3 : 16; quest[0x44] = (k >= 64 && k < 80) ? 1 : 0; g_level_header.n_floor_items = 6;
        for (i = 0; i < 4; i++) if ((mask >> i) & 1) { g_floor_items[i].type = (unsigned short)((k / 16) == 2 && i == 1 ? 0x88 : 0x89); *(short *)((char *)&g_floor_items[i] + 6) = (short)cells[i * 2 + ((k / 16) == 1 && i == 2 ? 1 : 0)]; *(short *)((char *)&g_floor_items[i] + 2) = (short)cells[i * 2 + 1]; }
        /* the module reads x at +6 and y at +2: set them explicitly (the record is yf, y, xf, x ...) */
        for (i = 0; i < 4; i++) if ((mask >> i) & 1) { *(short *)((char *)&g_floor_items[i] + 6) = (short)((k / 16) == 1 && i == 2 ? 14 : cells[i * 2]); *(short *)((char *)&g_floor_items[i] + 2) = (short)cells[i * 2 + 1]; }
        ex[0].p = g_floor_items; ex[0].n = 0; before = wc0(0, 0);
        story_check_seed_puzzle(); sprintf(id, "seed_puzzle k=%d level=%d mask=%x q44=%d", k, g_level, mask, quest[0x44]); same(id, before, 0, 0); dumpc(id);
    }
    /* ---- door_play_sound far away (4.S7): the falloff at 7, 8 and more cells, along a row and along a column */
    for (k = 0; k < 8; k++) {
        static const int far_d[4] = { 7, 8, 9, 12 }; unsigned char *e = doorbuf[0];
        reset(); SET_PARTY_POS(10, 20); e[4] = (unsigned char)(20 + ((k & 1) ? 0 : far_d[k / 2])); e[5] = (unsigned char)(10 + ((k & 1) ? far_d[k / 2] : 0)); e[6] = 0; e[7] = 1;
        g_level_header.wall_tex0[5] = 0x195; g_level_map[e[5] + 40 * e[4]] = 5;
        before = wc0(0, 0); door_play_sound(e); sprintf(id, "door_play_sound.far k=%d dist=%d,%d", k, e[4] - 20, e[5] - 10); dumpc(id); same(id, before, 0, 0);
    }
    /* ---- door_anim_step settling (4.S7): the last moving door stops, the doors that are not open are reset to 0 */
    for (k = 0; k < 4; k++) {
        reset(); g_level_header.width = 4; g_doors_moving = 1;
        for (i = 0; i < 3; i++) { memset(doorbuf[i], 0, sizeof doorbuf[i]); }
        doorbuf[0][0] = 1; doorbuf[0][6] = (unsigned char)((k & 1) ? 7 : 1); doorbuf[0][7] = (unsigned char)((k & 1) ? 1 : 0xff); doorbuf[0][10] = 2; doorbuf[0][16] = (unsigned char)(3 + k); doorbuf[0][17] = 0;
        doorbuf[1][0] = 3; doorbuf[1][6] = 8; doorbuf[1][7] = 0; doorbuf[1][10] = 1; doorbuf[1][16] = (unsigned char)k; doorbuf[1][17] = 0;
        P32_SET(g_level_col_doors[0], doorbuf[0]); P32_SET(g_level_col_doors[k >= 2 ? 1 : 2], doorbuf[1]);
        ex[0].p = doorbuf; ex[0].n = sizeof doorbuf; ex[1].p = &g_doors_moving; ex[1].n = 1; before = wc0(ex, 2);
        door_anim_step(); sprintf(id, "door_anim_step.settle k=%d", k);
        t_line("%s: moving=%d d0=%d/%d d1=%d/%d d2=%d/%d d3=%d/%d", id, g_doors_moving, doorbuf[0][6], doorbuf[0][7], doorbuf[0][16], doorbuf[0][17], doorbuf[1][6], doorbuf[1][7], doorbuf[1][16], doorbuf[1][17]); dumpc("   log"); same(id, before, ex, 2);
    }
    t_line("stubs reached:"); t_stub_report();
    return t_done();
}
