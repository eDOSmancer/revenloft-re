/* Class 3 unit test, CODE.2: the party's collision and motion code of m3c800 (unmodified object): move_can_stand_at,
   party_move, party_move_dir, party_motion_update.  Real callees: the module's own move_hits_monster,
   move_fixture_blocks, move_point_near_party, story_mirror_touch, story_finale_enter, party_teleport,
   move_cell_has_exit_gate, party_spot_secret_door, move_step_vector, and fixed_mul_trig / math_abs of a45680
   (src/thirdparty/ail/ail.asm), with a sine table fixture (as t_view2.c).  Fakes (logged with lg(), in call order):
   level_find_cell_object (the marker object of a cell, from a per-cell table: F(col,row)), level_door_open_state
   (scripted per cell: D(cell)), door_try_toggle (T(col,row,marker,on bit at the call)), script_run_trigger (S(n)),
   snd_sfx_queue (Q(a,b,c,d); a is the sound base offset), view_set_facing, level_enter (sets g_level), the quest
   flags, dice_roll (always 1), the story / HUD / drawing calls the mirror and finale paths reach.
   State is the driver's: map 12 columns x 10 rows (g_level_map words: bits 0-5 wall type, 0x80 door, 0x800 marked
   cell, 0x1000 passable wall), monster records (22 bytes) and 4 monster types (radius 0x2000; type 1 opens doors,
   0x40 at +0x39; type 2 ghost, 0x80; type 3 both), fixtures and fixture types, the party position (16.16; g_party_x is
   the column, g_party_y the row), facing, level, the motion inputs.  Per call "nothing else changed": CRC of every
   driver object, the module's bss and all data stubs, without the objects the function may write (those are printed).

   move_can_stand_at(row, col, who) - arms and the cases (cs.* lines; probes p0..p4 around cell C = row 5, col 6):
     g_party_teleported set -> every cell skipped            : cs.tp*
     j < 0 / j >= height / i < 0 / i >= width (skipped)      : cs.edge (probes at the 4 borders and fully outside)
     marker looked up once per in-map cell (last != cell)    : every F() in the logs
     door bit: state 0 -> nothing                            : cs.door_s0
       state != 0, no marker / marker kind 8 -> nothing      : cs.door_nomk, cs.door_k8
       state 0x8000: on, unlocked, who 0..399 of an opening type: a7 == 0 -> door_try_toggle with on forced 1 and
         restored; a7 != 0 -> blocked                         : cs.door_open (who 1, 3, 399), cs.door_a7
       state 0x8000 otherwise: blocked unless who == -2      : cs.door_off, cs.door_lock, who 0 / 2 in cs.door_open
       other state: monster 0..399 blocked unless ghost type; others blocked : cs.door_4000, cs.door_1
     wall bits (lo != 0): not marked, not passable: party and story_mirror_touch true -> return 1 (mirror slots
       0x242..0x247: cs.mirror*), else blocked                : cs.wall, cs.mirror_241 / _248, cs.mirror_flag_l3
       passable, no marker -> nothing                         : cs.pass_nomk
       passable with marker: who -2 blocked                   : cs.pass_k* who=-2
         kind 8: missile blocked, party -> party_teleport, g_party_teleported = 1, return 1, monster nothing : cs.pass_k8
         kind 1: nothing; other kinds: blocked                : cs.pass_k1, cs.pass_k3, cs.pass_k0
       marked: blocked unless who == -1                       : cs.mark, cs.markpass
     tail (who != -2): monster hit -> 0                       : cs.mon*
       who != 400: fixture result 2 -> -1, 1 -> 0            : cs.fix2, cs.fix54, cs.fix7a
       who >= 0 and the point near the party -> 0            : cs.near
     return !blocked
   party_move(d_row, d_col) (pm.* lines):
     full move / row only / column only / stay               : pm.free, pm.slide_row, pm.slide_col, pm.stuck
     teleported during an attempt stops the attempts         : pm.tele_full (kind 8 on a passable wall)
     can_stand 0 with g_party_teleported set (the inner if's false arm: only reachable here through the lookup
       fake setting the flag; no real callee of move_can_stand_at sets it without returning 1) : pm.synth_tp
     -1 from a fixture accepted as a move                    : pm.fix54
     cell unchanged -> nothing else                          : pm.same
     cell changed: party_spot_secret_door(old cell)          : pm.elf (an elf with a hidden door next to the OLD cell)
       old cell marked -> its wall type restored + sound     : pm.mark_leave
       last row -1 or teleported -> old marker skipped       : pm.first, pm.tele_full
       old marker kind 3 on / off, 6 on with a6 / without, 6 off, other kind, none : pm.leave_*
       new cell marked -> sound, type saved, cleared         : pm.mark_enter
       new marker kind 3 on / off, 8 (teleport), 6 on a6 = 0 (turn round) / a6 (spin) / off, other, none : pm.enter_*
   party_move_dir(ang, dist): one path (step vector + party_move)  : pmd.* (table and step mode, angles out of range)
   party_motion_update (mot.* lines):
     turn accumulator / 20 with the remainder kept           : mot.turn*, two calls in mot.acc
     no step mode: facing -= turn, >= 360 / < 0 wraps (once) : mot.turn*, mot.big
     step mode: turn < 0 -> -90, > 0 -> 90, 0 -> 0           : mot.step*
     strafe != 0: forward = |strafe|, angle -90 / +90 with wraps : mot.strafe*
     forward < 0 -> speed 0x96, angle; > 0 -> speed 0x64, angle + 180 (wrap); 0 -> no move : mot.fwd*
   Arms not reached: none of the listed (the inner `if (!g_party_teleported)` false arm of party_move only through
   the synthetic lookup fake, see above).

   Recorded as found (candidate original bugs):
   - party_move calls party_spot_secret_door with the cell the party LEFT (computed from g_party_last_* before they are
     updated), not the cell it enters; the source comment says "when the party enters cell".
   - party_move with g_party_last_row == -1 (no previous cell) still computes cell = -width + last_col and reads (and,
     when that word has the marked bit, writes) g_level_map at that index - before the map for a column below the
     width.  The test sets last_col = 5 * width + 5 + width, so the index is the party's own cell (row 5, col 5) (pm.first).
   - party_motion_update: a strafe overwrites the global g_move_forward with |strafe| (it stays so after the call), and
     then takes the forward > 0 branch, which walks at angle + 180: a positive strafe walks at facing + 90 + 180 =
     facing - 90, a negative one at facing + 90 (mot.strafe*); forward < 0 walks at the facing itself, 1.5 times as far.
   - party_motion_update: forward < 0 takes only the low 16 bits of g_move_forward (-0x10000 gives no move, -0x10001
     moves by 0x96); facing wraps only once, so a turn of more than 360 degrees in one frame leaves it out of 0..359.
   - move_can_stand_at: a mirror wall touched with the quest flag clear moves the party back to g_party_prev_* and does
     not restore the position (its saved copies are unused); the function then returns 1 (free).
   - move_can_stand_at: missiles (400) and other movers >= 0 are blocked by the party box (move_point_near_party).
   - move_can_stand_at: a door cell (0x80) whose cell has no marker object, or a kind 8 marker, never blocks, whatever
     the door state (cs.door_nomk, cs.door_k8); a monster that opens a door (door_try_toggle) passes it in the same call
     (returns 1, cs.door_open who=1); a mirror slot with the quest flag set on a level that is not listed blocks
     (cs.flight level=13, cs.mirror_flag_l3). */
/* branch-review: party_motion_update CODE2 (4.S11)
 *   source: src/game/party/move.c at phase3; case ids of tests/expected/code2/move2.txt (mot.* lines)
 *   if#1    no step mode: mot.turn20; step mode mot.step25
 *   if#2    facing >= 360 (no step mode): wraps mot.turn_wrap_hi; not mot.turn20
 *   if#3    facing < 0 (no step mode): wraps mot.turn_wrap_lo; not mot.turn20; once only mot.big (face=-5)
 *   if#4    turn < 0 (step mode): -90 mot.step-25; not mot.step25
 *   if#5    turn > 0 (step mode): +90 mot.step25; zero mot.step0
 *   if#6    facing >= 360 (step mode): wraps mot.step_wrap_hi; not mot.step25
 *   if#7    facing < 0 (step mode): wraps mot.step_wrap; not mot.step25
 *   if#8    strafing: mot.strafe80; not mot.fwd1
 *   if#9    strafe < 0: -90 mot.strafe-80; +90 mot.strafe80
 *   if#10   angle >= 360 after the strafe: wraps mot.strafe80_300; not mot.strafe80 (mutation survives: equivalent, below)
 *   if#11   angle < 0 after the strafe: wraps mot.strafe-80 (0 - 90); not mot.strafe80 (equivalent, below)
 *   if#12   forward < 0: speed 0x96 at the facing mot.fwd-80; not mot.fwd80
 *   if#13   forward > 0: speed 0x64 at facing + 180 mot.fwd80; zero mot.idle
 *   if#14   facing + 180 >= 360: wraps mot.fwd80_200; not mot.fwd80 (equivalent, below)
 *   mutate-branches: 11 of 14 killed (CONFIG=reference); survivors: +0x103 jl, +0x110 jge, +0x1b1 jl: the angle wraps of if#10,
 *           the 11th and the 14th if are equivalent mutants - the angle only goes to party_move_dir -> move_step_vector, which wraps
 *           once by 360 itself: with the angle in -360 .. 719 (the facing after its own single wrap, plus or minus 90 / 180,
 *           for turns of up to 360 degrees per frame) one wrap here or there gives the same step vector
 */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "world.h"
#include "t.h"
#include "lg.h"
/* covers: move_can_stand_at party_move party_move_dir party_motion_update */
extern short move_can_stand_at(int row, int col, int who);
extern void party_move(int d_row, int d_col), party_move_dir(int ang, int dist), party_motion_update(void);
extern int g_party_cell_saved, g_party_prev_col, g_party_prev_row, g_party_last_col, g_party_last_row, g_party_teleported;

#define MW 12
#define MH 10
#include "state.h"
T_STATEDEF4 struct level_header g_level_header;
T_STATEDEF unsigned short g_level_map[128 * 128];
T_STATEDEF unsigned char g_monsters[400 * 22];
T_STATEDEF4 unsigned char g_fixtures[8 * 22];   /* members of g_world in the modular configuration (lane 4.G3) */
unsigned char g_mtypes[4 * 0x45], g_ftypes[0xb0 * 7];
T_STATEDEF4 P32T(uchar) g_monster_types; T_STATEDEF4 P32T(uchar) g_fixture_types;
T_STATEDEF4 unsigned g_party_x, g_party_y; T_STATEDEF4 int g_party_facing; int g_level, g_pending_story_event, g_view_spin, g_view_overlay_mode, g_draw_page;
T_STATEDEF4 int g_res_base_view_pics;   /* a member of g_world_data in the modular configuration (lane 4.G3) */
int g_turn_accum, g_move_turn, g_move_strafe, g_move_forward; unsigned char g_opt_step_movement;
T_STATEDEF unsigned char g_party[0x920];
T_STATEDEF4 unsigned char g_portrait_dirty[4];
short g_cell_ring1[16];
T_STATEDEF4 int g_snd_base_world;
P32T(int) g_sintab_block_a_part; P32T(int) g_sintab_block_a;

/* fakes ---------------------------------------------------------------- */
static unsigned char mk[16][10]; static signed char mk_at[MW * MH]; static unsigned short ds[MW * MH];
static unsigned char qf[256]; static int tp_on_lookup;
#define MKIDX(m) ((int)((unsigned char *)(m) - &mk[0][0]) / 10)
void *level_find_cell_object(int col, int row)
{
    int c = row * MW + col; lg("F", 2, col, row);
    if (tp_on_lookup) g_party_teleported = 1;
    if (col < 0 || row < 0 || col >= MW || row >= MH || mk_at[c] < 0) return 0;
    return mk[mk_at[c]];
}
unsigned short level_door_open_state(int cell) { lg("D", 1, cell); return (cell >= 0 && cell < MW * MH) ? ds[cell] : 0x7777; }
void door_try_toggle(int col, int row, unsigned char *m) { lg("T", 4, col, row, MKIDX(m), (m[1] >> 2) & 1); }
void script_run_trigger(int n) { lg("S", 1, n); }
void snd_sfx_queue(int a, int b, int c, int d) { lg("Q", 4, a, b, c, d); }   /* the world sound base is set to 1000 */
void view_set_facing(int a) { lg("FACE", 1, a); }
void level_enter(int l) { lg("LVL", 1, l); g_level = l; }
int mon_respawn_random_cell(int i) { lg("RESP", 1, i); return 0; }
void quest_flag_set(int f) { lg("QS", 1, f); qf[f & 255] = 1; }
void quest_flag_clear(int f) { lg("QC", 1, f); qf[f & 255] = 0; }
int quest_flag_test(int f) { return qf[f & 255]; }
int party_find_npc(char *n) { lg_s("NPC", n); return -1; }
void hud_party_say(int i, int m) { lg("SAY", 2, i, m); }
void party_drop_pack(int i) { lg("DROP", 1, i); }
void npc_store_template(int i) { lg("TPL", 1, i); }
void party_check_all_down(void) { lg("ALLDOWN", 0); }
int dice_roll(int a, int b, int c, int d) { lg("DICE", 4, a, b, c, d); return 1; }
void combat_damage_member(int i, int d) { lg("DMG", 2, i, d); }
void world_step_and_render(void) { lg("RF", 0); }
void gfx_present_page(void) { lg("PP", 0); }
void hud_draw_view_frame(void) { lg("HF", 0); }
void gfx_draw_resource_picture(int a, int b, int c, int d) { lg("PIC", 4, a, b, c, d); }
void clock_frame_mark(void) { lg("FM", 0); }
void gfx_set_draw_page(int p) { lg("DPG", 1, p); }
void res_release(int a, int b) { lg("REL", 2, a, b); }
void clock_wait_ticks(unsigned t, int f) { lg("WT", 2, (int)t, f); }
static int key_i, esc_at = -1;
int pf_key_peek(void) { int k = key_i == esc_at ? 0x1b : 0; key_i++; return k; }

/* sine table fixture (as t_view2.c) */
static int costab[360], sintab[360];
static int sn(int a)
{
    int neg = 0; unsigned long v; a %= 360; if (a < 0) a += 360; if (a >= 180) { a -= 180; neg = 1; }
    v = 262144UL * (unsigned long)(a * (180 - a)) / (unsigned long)(40500 - a * (180 - a)); if (v > 0xffff) v = 0xffff;
    return neg ? (int)(0x80000000UL | v) : (int)v;
}

/* state snapshot ------------------------------------------------------- */
#define G_POS 1     /* party position, facing, level, teleported flag, story event, overlay mode */
#define G_MOVE 2    /* map, previous / last cell, saved cell word, spin */
#define G_MOT 4     /* turn accumulator, forward input */
static unsigned char *dlo, *dhi, *blo, *bhi;
struct OB { const void *p; unsigned n; int g; };
static struct OB obs[] = {
    { &g_level_header, sizeof g_level_header, 0 }, { g_level_map, sizeof g_level_map, G_MOVE }, { g_monsters, sizeof g_monsters, 0 },
    { g_fixtures, sizeof g_fixtures, 0 }, { g_mtypes, sizeof g_mtypes, 0 }, { g_ftypes, sizeof g_ftypes, 0 },
    { &g_party_x, 4, G_POS }, { &g_party_y, 4, G_POS }, { &g_party_facing, 4, G_POS }, { &g_level, 4, G_POS },
    { &g_pending_story_event, 4, G_POS }, { &g_view_overlay_mode, 4, G_POS }, { &g_view_spin, 4, G_MOVE },
    { &g_draw_page, 4, 0 }, { &g_res_base_view_pics, 4, 0 }, { &g_turn_accum, 4, G_MOT }, { &g_move_turn, 4, 0 },
    { &g_move_strafe, 4, 0 }, { &g_move_forward, 4, G_MOT }, { &g_opt_step_movement, 1, 0 }, { g_party, sizeof g_party, 0 },
    { g_portrait_dirty, 4, 0 }, { g_cell_ring1, sizeof g_cell_ring1, 0 }, { mk, sizeof mk, 0 }, { ds, sizeof ds, 0 },
    { qf, sizeof qf, 0 }, { costab, sizeof costab, 0 }, { sintab, sizeof sintab, 0 }
};
static unsigned long snap(int allow)
{
    t_span ex[6]; int n = 0, k; unsigned long c = t_crc_stubdata();
    if (allow & G_POS) { ex[n].p = &g_party_teleported; ex[n++].n = 4; }
    if (allow & G_MOVE) { ex[n].p = &g_party_cell_saved; ex[n++].n = 4; ex[n].p = &g_party_prev_col; ex[n++].n = 4; ex[n].p = &g_party_prev_row; ex[n++].n = 4;
                          ex[n].p = &g_party_last_col; ex[n++].n = 4; ex[n].p = &g_party_last_row; ex[n++].n = 4; }
    c = t_crc_long(c, (long)t_crc_except(dlo, dhi, ex, n)); c = t_crc_long(c, (long)t_crc_except(blo, bhi, ex, n));
    for (k = 0; k < (int)(sizeof obs / sizeof obs[0]); k++) if (!(obs[k].g & allow)) c = t_crc(c, obs[k].p, obs[k].n);
    return c;
}
static int bad;

/* fixtures -------------------------------------------------------------- */
#define FX(cell, frac) ((int)(((unsigned)(cell) << 16) | (unsigned)(frac)))
static void put(unsigned char *b, int off, int v, int n) { int i; for (i = 0; i < n; i++) b[off + i] = (unsigned char)(v >> (8 * i)); }
static void monster_rec(int i, int row, int col, int dead, int type) { unsigned char *r = g_monsters + i * 22; memset(r, 0, 22); put(r, 0, row, 4); put(r, 4, col, 4); r[11] = (unsigned char)(dead ? 2 : 0); put(r, 14, type, 2); }
static void fixture_rec(int i, int row, int col, int type, int st) { unsigned char *r = g_fixtures + i * 22; memset(r, 0, 22); put(r, 0, row, 4); put(r, 4, col, 4); put(r, 14, type, 2); put(r, 20, st << 6, 2); }
static int nmk;
static void setmk(int row, int col, int kind, int b1, int a2, int a3, int a6, int a7, int a8, int a9)
{
    unsigned char *m = mk[nmk]; memset(m, 0, 10); m[0] = (unsigned char)kind; m[1] = (unsigned char)b1; m[2] = (unsigned char)a2; m[3] = (unsigned char)a3;
    m[6] = (unsigned char)a6; m[7] = (unsigned char)a7; m[8] = (unsigned char)a8; m[9] = (unsigned char)a9; mk_at[row * MW + col] = (signed char)nmk++;
}
static void world(void)
{
    int i;
    memset(g_level_map, 0, sizeof g_level_map); memset(mk, 0, sizeof mk); memset(mk_at, -1, sizeof mk_at); memset(ds, 0, sizeof ds); nmk = 0;
    memset(&g_level_header, 0, sizeof g_level_header); g_level_header.width = MW; g_level_header.height = MH;
    for (i = 0; i < 64; i++) g_level_header.wall_tex0[i] = (short)(0x100 + i);
    g_level_header.wall_tex0[6] = 0x242; g_level_header.wall_tex0[7] = 0x247; g_level_header.wall_tex0[8] = 0x248; g_level_header.wall_tex0[9] = 0x241;
    g_level_header.respawn_types[0] = g_level_header.respawn_types[1] = g_level_header.respawn_types[2] = 0x7f;
    memset(g_monsters, 0, sizeof g_monsters); for (i = 0; i < 4; i++) monster_rec(i, FX(30, 0), FX(30, 0), 0, i); monster_rec(399, FX(30, 0), FX(30, 0), 0, 1);
    memset(g_fixtures, 0, sizeof g_fixtures);
    g_party_x = FX(1, 0x8000); g_party_y = FX(9, 0x8000); g_party_facing = 10; g_level = 3; g_pending_story_event = 0; g_view_overlay_mode = 0; g_view_spin = 0;
    g_party_teleported = 0; g_party_prev_col = FX(2, 0x1111); g_party_prev_row = FX(8, 0x2222); g_party_last_col = 1; g_party_last_row = 9; g_party_cell_saved = 0x2a;
    memset(qf, 0, sizeof qf); tp_on_lookup = 0;
    memset(g_party, 0, sizeof g_party); for (i = 0; i < 4; i++) g_party[i * 0x248 + 0x14] = 1;   /* alive humans */
    { static const short r[8] = { -MW - 1, -MW, -MW + 1, -1, 1, MW - 1, MW, MW + 1 }; memset(g_cell_ring1, 0, sizeof g_cell_ring1); for (i = 0; i < 8; i++) g_cell_ring1[i] = r[i]; }
    lg_reset();
}

/* one move_can_stand_at call: result, log, side effects -------------------------------------------------------- */
static char out[1600];
static void cs1(int row, int col, int who)
{
    unsigned long before, after; int r; unsigned px = g_party_x, py = g_party_y; int f = g_party_facing, l = g_level;
    lg_reset(); before = snap(G_POS); r = move_can_stand_at(row, col, who); after = snap(G_POS);
    if (before != after) { bad++; t_line("CHANGED cs who=%d", who); }
    sprintf(out + strlen(out), " %d", r);
    if (lg_n) { int k; strcat(out, "["); for (k = 0; k < lg_n && k < LG_MAX && strlen(out) < 1400; k++) { if (k) strcat(out, " "); strcat(out, lg_text[k]); } strcat(out, "]"); }
    if (g_party_x != px || g_party_y != py || g_party_facing != f || g_level != l || g_party_teleported || g_pending_story_event)
        sprintf(out + strlen(out), "{col,row=%08x,%08x face=%d lvl=%x tp=%d ev=%x}", g_party_x, g_party_y, g_party_facing, g_level, g_party_teleported, g_pending_story_event);
    lg_reset();
}
static const int whos[] = { -1, -2, 0, 1, 2, 3, 399, 400, 401 };
#define NWHO 9
/* the five probes around C = (row 5, col 6): centre, the box over cols 6-7, over rows 4-5, over rows/cols 5-6, far */
static const int prow[5] = { FX(5, 0x8000), FX(5, 0x8000), FX(4, 0xb000), FX(5, 0xc000), FX(1, 0x8000) };
static const int pcol[5] = { FX(6, 0x8000), FX(7, 0x3000), FX(6, 0x8000), FX(5, 0xc000), FX(1, 0x8000) };
typedef void (*setup_fn)(void);
static void cs_case(const char *name, setup_fn s, int nw)
{
    int w, p;
    for (w = 0; w < nw; w++) {
        out[0] = 0;
        for (p = 0; p < 5; p++) { world(); s(); cs1(prow[p], pcol[p], whos[w]); }
        t_line("cs.%s who=%d:%s", name, whos[w], out);
    }
}
#define C_ROW 5
#define C_COL 6
#define CW (g_level_map[C_ROW * MW + C_COL])
static void v_empty(void) { }
static void v_wall(void) { CW = 5; }
static void v_wall_max(void) { CW = 0x3f; }
static void v_mirror(void) { CW = 6; }
static void v_mirror247(void) { CW = 7; }
static void v_mirror248(void) { CW = 8; }
static void v_mirror241(void) { CW = 9; }
static void v_mirror_flag10(void) { CW = 6; qf[0x3e] = 1; g_level = 0x10; }
static void v_mirror_flag11(void) { CW = 7; qf[0x3e] = 1; g_level = 0x11; }
static void v_mirror_flag3(void) { CW = 6; qf[0x3e] = 1; g_level = 3; }
static void v_mirror_flag_plain(void) { CW = 5; qf[0x3e] = 1; g_level = 0x10; }
static void v_pass_nomk(void) { CW = 0x1005; }
static void v_pass_k8(void) { CW = 0x1005; setmk(C_ROW, C_COL, 8, 0, 0, 0, 4, 2, 3, 1); }
static void v_pass_k8same(void) { CW = 0x1005; setmk(C_ROW, C_COL, 8, 0, 0, 0, 3, 8, 7, 2); }
static void v_pass_k1(void) { CW = 0x1005; setmk(C_ROW, C_COL, 1, 0, 0, 0, 0, 0, 0, 0); }
static void v_pass_k3(void) { CW = 0x1005; setmk(C_ROW, C_COL, 3, 4, 0, 0, 0, 0, 0, 0); }
static void v_pass_k0(void) { CW = 0x1005; setmk(C_ROW, C_COL, 0, 0, 0, 0, 0, 0, 0, 0); }
static void v_mark(void) { CW = 0x805; }
static void v_markpass(void) { CW = 0x1805; setmk(C_ROW, C_COL, 3, 0, 0, 0, 0, 0, 0, 0); }
static void v_mark0(void) { CW = 0x1800; setmk(C_ROW, C_COL, 3, 0, 0, 0, 0, 0, 0, 0); }
static void v_door_s0(void) { CW = 0x80; setmk(C_ROW, C_COL, 3, 4, 0, 0, 0, 0, 0, 0); }
static void v_door_nomk(void) { CW = 0x80; ds[C_ROW * MW + C_COL] = 0x8000; }
static void v_door_k8(void) { CW = 0x80; ds[C_ROW * MW + C_COL] = 0x8000; setmk(C_ROW, C_COL, 8, 4, 0, 0, 0, 0, 0, 0); }
static void v_door_open(void) { CW = 0x80; ds[C_ROW * MW + C_COL] = 0x8000; setmk(C_ROW, C_COL, 3, 0x04 | 0x80 | 0x38, 0, 0, 0, 0, 0, 0); }
static void v_door_a7(void) { CW = 0x80; ds[C_ROW * MW + C_COL] = 0x8000; setmk(C_ROW, C_COL, 3, 4, 0, 0, 0, 1, 0, 0); }
static void v_door_off(void) { CW = 0x80; ds[C_ROW * MW + C_COL] = 0x8000; setmk(C_ROW, C_COL, 3, 0xbb, 0, 0, 0, 0, 0, 0); }
static void v_door_lock(void) { CW = 0x80; ds[C_ROW * MW + C_COL] = 0x8000; setmk(C_ROW, C_COL, 3, 0x44, 0, 0, 0, 0, 0, 0); }
static void v_door_4000(void) { CW = 0x80; ds[C_ROW * MW + C_COL] = 0x4000; setmk(C_ROW, C_COL, 3, 4, 0, 0, 0, 0, 0, 0); }
static void v_door_1(void) { CW = 0x80; ds[C_ROW * MW + C_COL] = 1; setmk(C_ROW, C_COL, 0, 0, 0, 0, 0, 0, 0, 0); }
static void v_door_wall(void) { CW = 0x85; ds[C_ROW * MW + C_COL] = 0x8000; setmk(C_ROW, C_COL, 3, 4, 0, 0, 0, 0, 0, 0); }
static void v_door_pass8(void) { CW = 0x1085; ds[C_ROW * MW + C_COL] = 0x8000; setmk(C_ROW, C_COL, 8, 4, 0, 0, 4, 2, 3, 0); }
static void v_two(void) { CW = 0x80; ds[C_ROW * MW + C_COL] = 0x8000; setmk(C_ROW, C_COL, 3, 4, 0, 0, 0, 0, 0, 0);
                          g_level_map[C_ROW * MW + C_COL + 1] = 0x80; ds[C_ROW * MW + C_COL + 1] = 0x8000; setmk(C_ROW, C_COL + 1, 5, 4, 0, 0, 0, 0, 0, 0); }
static void v_mon(void) { g_level_header.n_monsters = 4; monster_rec(0, FX(5, 0x8000), FX(6, 0x8000), 0, 0); }
static void v_mon_dead(void) { g_level_header.n_monsters = 4; monster_rec(0, FX(5, 0x8000), FX(6, 0x8000), 1, 0); }
static void v_mon_wall(void) { v_mon(); CW = 5; }
static void fixtypes(void) { memset(g_ftypes, 0, sizeof g_ftypes); put(g_ftypes, 2 * 7 + 2, 0x6000, 2); put(g_ftypes, 0x54 * 7 + 2, 0x6000, 2); put(g_ftypes, 0x7a * 7 + 2, 0x6000, 2); put(g_ftypes, 1 * 7 + 2, 1, 2); }
static void v_fix2(void) { g_level_header.n_fixtures = 1; fixture_rec(0, FX(5, 0x8000), FX(6, 0x8000), 2, 0); }
static void v_fix1(void) { g_level_header.n_fixtures = 1; fixture_rec(0, FX(5, 0x8000), FX(6, 0x8000), 1, 0); }
static void v_fix54(void) { g_level_header.n_fixtures = 1; fixture_rec(0, FX(5, 0x8000), FX(6, 0x8000), 0x54, 1); g_level = 0x17; }
static void v_fix54a(void) { g_level_header.n_fixtures = 1; fixture_rec(0, FX(5, 0x8000), FX(6, 0x8000), 0x54, 1); g_level = 0xa; }
static void v_fix54st0(void) { g_level_header.n_fixtures = 1; fixture_rec(0, FX(5, 0x8000), FX(6, 0x8000), 0x54, 0); g_level = 0x17; }
static void v_fix7a(void) { g_level_header.n_fixtures = 1; fixture_rec(0, FX(5, 0x8000), FX(6, 0x8000), 0x7a, 0); }
static void v_near(void) { g_party_x = FX(6, 0x8000); g_party_y = FX(5, 0x8000); }
static void v_tp(void) { CW = 5; g_party_teleported = 1; }
static void v_tp_mon(void) { v_mon(); CW = 5; g_party_teleported = 1; }
static void v_swap(void) { g_level_map[C_COL * MW + C_ROW] = 5; }     /* a wall at row 6, col 5: the swapped coordinates of C */

/* party_move ------------------------------------------------------------ */
static void pm_show(const char *name, int d_row, int d_col)
{
    unsigned long before, after; unsigned px = g_party_x, py = g_party_y; int k; char w[1400];
    before = snap(G_POS | G_MOVE); party_move(d_row, d_col); after = snap(G_POS | G_MOVE);
    if (before != after) { bad++; t_line("CHANGED pm %s", name); }
    w[0] = 0; for (k = 0; k < lg_n && k < LG_MAX && strlen(w) < 1200; k++) { if (k) strcat(w, " "); strcat(w, lg_text[k]); }
    t_line("pm.%s d=(%x,%x) from=%08x,%08x -> pos=%08x,%08x face=%d lvl=%x prev=%08x,%08x last=%d,%d tp=%d saved=%x spin=%d ev=%x log=%s",
           name, d_row, d_col, py, px, g_party_y, g_party_x, g_party_facing, g_level, g_party_prev_row, g_party_prev_col, g_party_last_row, g_party_last_col,
           g_party_teleported, g_party_cell_saved, g_view_spin, g_pending_story_event, w);
    t_line("pm.%s map crc=%08lx cell(5,6)=%x cell(5,5)=%x cell(4,6)=%x", name, t_crc(0, g_level_map, MW * MH * 2), g_level_map[5 * MW + 6], g_level_map[5 * MW + 5], g_level_map[4 * MW + 6]);
    lg_reset();
}
/* the party in the centre of cell (row 5, col 5), last cell = that cell */
static void at55(void) { world(); g_party_x = FX(5, 0x8000); g_party_y = FX(5, 0x8000); g_party_last_col = 5; g_party_last_row = 5; }

/* party_motion_update --------------------------------------------------- */
static void mot(const char *name, int turn, int acc, int step, int facing, int strafe, int fwd, int calls)
{
    unsigned long before, after; int k; unsigned px, py;
    at55(); g_party_x = FX(6, 0x8000); g_party_y = FX(5, 0x8000); g_party_last_col = 6;
    g_move_turn = turn; g_turn_accum = acc; g_opt_step_movement = (unsigned char)step; g_party_facing = facing; g_move_strafe = strafe; g_move_forward = fwd;
    g_party_prev_row = 0x5a5a; g_party_prev_col = 0x5a5a; px = g_party_x; py = g_party_y;
    before = snap(G_POS | G_MOVE | G_MOT);
    for (k = 0; k < calls; k++) party_motion_update();
    after = snap(G_POS | G_MOVE | G_MOT); if (before != after) { bad++; t_line("CHANGED mot %s", name); }
    t_line("mot.%s turn=%d acc0=%d step=%d face0=%d strafe=%d fwd0=%d x%d -> face=%d acc=%d fwd=%d d=(%d,%d) moved=%d calls=%d",
           name, turn, acc, step, facing, strafe, fwd, calls, g_party_facing, g_turn_accum, g_move_forward, (int)(g_party_y - py), (int)(g_party_x - px),
           g_party_prev_row != 0x5a5a, lg_n);
    lg_reset(); g_opt_step_movement = 0;
}

int main(void)
{
    int k;
    t_region("m3c800.data", &dlo, &dhi); t_check("region m3c800.bss", t_region("m3c800.bss", &blo, &bhi), 1);
    for (k = 0; k < 360; k++) { costab[k] = sn(k + 90); sintab[k] = sn(k); }
    P32_SET(g_sintab_block_a_part, costab); P32_SET(g_sintab_block_a, sintab); g_snd_base_world = 1000;
    P32_SET(g_monster_types, g_mtypes); P32_SET(g_fixture_types, g_ftypes);
    memset(g_mtypes, 0, sizeof g_mtypes); for (k = 0; k < 4; k++) put(g_mtypes, k * 0x45 + 0x16, 0x2000, 2);
    g_mtypes[1 * 0x45 + 0x39] = 0x40; g_mtypes[2 * 0x45 + 0x39] = 0x80; g_mtypes[3 * 0x45 + 0x39] = 0xc0;
    fixtypes();

    /* move_can_stand_at ---------------------------------------------------------------------------------------- */
    cs_case("empty", v_empty, NWHO);
    cs_case("wall", v_wall, NWHO);
    cs_case("wall3f", v_wall_max, 3);
    cs_case("mirror", v_mirror, NWHO);
    cs_case("mirror247", v_mirror247, 2);
    cs_case("mirror_248", v_mirror248, 2);
    cs_case("mirror_241", v_mirror241, 2);
    cs_case("mirror_flag_l10", v_mirror_flag10, 3);
    cs_case("mirror_flag_l11", v_mirror_flag11, 2);
    cs_case("mirror_flag_l3", v_mirror_flag3, 2);
    cs_case("mirror_flag_plain", v_mirror_flag_plain, 2);
    { static const int flv[] = { 8, 0x12, 0x17, 0x18, 0x19, 0x1a, 0x1f, 0x13, 8, 8 }, esc[] = { -1, -1, -1, -1, -1, -1, -1, -1, 3, 0x20 };   /* the flight levels: the whole flight runs (count + CRC of the log) */
      for (k = 0; k < 10; k++) { int r, j; unsigned long c = 0; world(); CW = 6; qf[0x3e] = 1; g_level = flv[k]; key_i = 0; esc_at = esc[k]; g_res_base_view_pics = 40;
        r = move_can_stand_at(FX(5, 0x8000), FX(6, 0x8000), -1);
        for (j = 0; j < lg_n && j < LG_MAX; j++) c = t_crc(c, lg_text[j], strlen(lg_text[j]));
        t_line("cs.flight level=%x esc_at=%d -> %d calls=%d logcrc=%08lx first=%s last=%s row,col=%08x,%08x face=%d lvl=%x overlay=%d", flv[k], esc[k], r, lg_n, c, lg_n ? lg_text[0] : "-",
               lg_n ? lg_text[(lg_n < LG_MAX ? lg_n : LG_MAX) - 1] : "-", g_party_y, g_party_x, g_party_facing, g_level, g_view_overlay_mode); lg_reset(); } }
    cs_case("pass_nomk", v_pass_nomk, NWHO);
    cs_case("pass_k8", v_pass_k8, NWHO);
    cs_case("pass_k8same", v_pass_k8same, 1);
    cs_case("pass_k1", v_pass_k1, NWHO);
    cs_case("pass_k3", v_pass_k3, NWHO);
    cs_case("pass_k0", v_pass_k0, 3);
    cs_case("mark", v_mark, NWHO);
    cs_case("markpass", v_markpass, NWHO);
    cs_case("mark_lo0", v_mark0, 3);
    cs_case("door_s0", v_door_s0, NWHO);
    cs_case("door_nomk", v_door_nomk, NWHO);
    cs_case("door_k8", v_door_k8, NWHO);
    cs_case("door_open", v_door_open, NWHO);
    cs_case("door_a7", v_door_a7, NWHO);
    cs_case("door_off", v_door_off, NWHO);
    cs_case("door_lock", v_door_lock, NWHO);
    cs_case("door_4000", v_door_4000, NWHO);
    cs_case("door_1", v_door_1, NWHO);
    cs_case("door_wall", v_door_wall, NWHO);
    cs_case("door_pass8", v_door_pass8, NWHO);
    cs_case("two_doors", v_two, NWHO);
    cs_case("mon", v_mon, NWHO);
    cs_case("mon_dead", v_mon_dead, 3);
    cs_case("mon_wall", v_mon_wall, NWHO);
    cs_case("fix2", v_fix2, NWHO);
    cs_case("fix1", v_fix1, 3);
    cs_case("fix54", v_fix54, 3);
    cs_case("fix54_la", v_fix54a, 2);
    cs_case("fix54_st0", v_fix54st0, 2);
    cs_case("fix7a", v_fix7a, 3);
    cs_case("near", v_near, NWHO);
    cs_case("tp", v_tp, NWHO);
    cs_case("tp_mon", v_tp_mon, 3);
    cs_case("swap", v_swap, 1);
    /* the map borders: probes whose box leaves the map on each side, and fully outside */
    { static const int er[] = { FX(0, 0x2000), FX(MH - 1, 0xe000), FX(4, 0x8000), FX(4, 0x8000), FX(-3, 0), FX(MH + 3, 0), FX(0, 0x2000), FX(MH - 1, 0xe000) };
      static const int ec[] = { FX(4, 0x8000), FX(4, 0x8000), FX(0, 0x2000), FX(MW - 1, 0xe000), FX(4, 0), FX(4, 0), FX(0, 0x2000), FX(MW - 1, 0xe000) };
      int e;
      for (e = 0; e < 8; e++) { int i; out[0] = 0; world(); for (i = 0; i < MW * MH; i++) g_level_map[i] = 0x1000;   /* passable, no marker: nothing blocks */
        for (i = 0; i < 128 * 4; i++) g_level_map[MW * MH + i] = 5;     /* walls behind the map: an index past the end would block */
        cs1(er[e], ec[e], -2); world(); for (i = 0; i < MW * MH; i++) g_level_map[i] = 5; cs1(er[e], ec[e], -2);
        t_line("cs.edge %d row=%08x col=%08x (free map, walled map):%s", e, er[e], ec[e], out); } }

    /* party_move ------------------------------------------------------------------------------------------------ */
    at55(); pm_show("same", 0x1000, -0x2000);
    at55(); pm_show("free", 0x10000, 0);
    at55(); pm_show("free_diag", -0x9000, 0x9000);
    at55(); g_level_map[6 * MW + 6] = 5; pm_show("slide_row", 0x10000, 0x10000);
    at55(); g_level_map[6 * MW + 6] = 5; g_level_map[6 * MW + 5] = 5; pm_show("slide_col", 0x10000, 0x10000);
    at55(); g_level_map[6 * MW + 6] = 5; g_level_map[6 * MW + 5] = 5; g_level_map[5 * MW + 6] = 5; pm_show("stuck", 0x10000, 0x10000);
    at55(); g_level_map[6 * MW + 5] = 5; pm_show("stuck_row", 0x10000, 0);
    at55(); g_level_map[6 * MW + 6] = 0x1005; setmk(6, 6, 8, 0, 0, 0, 3, 2, 3, 1); pm_show("tele_full", 0x10000, 0x10000);
    at55(); g_level_map[6 * MW + 6] = 5; g_level_map[6 * MW + 5] = 0x1005; setmk(6, 5, 8, 0, 0, 0, 3, 2, 3, 1); pm_show("tele_row", 0x10000, 0x10000);
    at55(); g_level_map[6 * MW + 6] = 5; g_level_map[6 * MW + 5] = 5; tp_on_lookup = 1; pm_show("synth_tp", 0x10000, 0x10000);
    at55(); g_level_header.n_fixtures = 1; fixture_rec(0, FX(6, 0x8000), FX(5, 0x8000), 0x54, 1); g_level = 0x17; pm_show("fix54", 0x10000, 0);
    at55(); g_level_header.n_monsters = 1; monster_rec(0, FX(6, 0x8000), FX(5, 0x8000), 0, 0); pm_show("monster", 0x10000, 0);
    at55(); g_party[0x14] = 5; g_level_map[5 * MW + 5 + MW] = 0x800; pm_show("elf", 0, 0x10000);
    at55(); g_party[0x14] = 5; g_level_map[5 * MW + 7] = 0x800; pm_show("elf_new", 0, 0x10000);
    at55(); g_level_map[5 * MW + 5] = 0x800; g_party_cell_saved = 0x2b; pm_show("mark_leave", 0, 0x10000);
    at55(); g_level_map[5 * MW + 6] = 0x812; g_party_cell_saved = 0x2b; pm_show("mark_enter", 0, 0x10000);
    at55(); g_level_map[5 * MW + 6] = 0x812; g_party_cell_saved = 0x2b; pm_show("mark_enter2", 0, 0x10000); pm_show("mark_back", 0, -0x10000);
    at55(); g_party_last_row = -1; g_party_last_col = 5 * MW + 5 + MW; setmk(5, 5, 3, 4, 9, 10, 0, 0, 0, 0); pm_show("first", 0, 0x10000);
    at55(); g_party_last_row = -1; g_party_last_col = 5 * MW + 5 + MW; g_level_map[5 * MW + 5] = 0x815; pm_show("first_mark", 0, 0x10000);
    at55(); setmk(5, 5, 3, 4, 9, 10, 0, 0, 0, 0); pm_show("leave_k3on", 0, 0x10000);
    at55(); setmk(5, 5, 3, 0xfb, 9, 10, 0, 0, 0, 0); pm_show("leave_k3off", 0, 0x10000);
    at55(); setmk(5, 5, 6, 4, 0, 0, 1, 0, 0, 0); g_view_spin = 1; pm_show("leave_k6on_a6", 0, 0x10000);
    at55(); setmk(5, 5, 6, 4, 0, 0, 0, 0, 0, 0); g_view_spin = 1; pm_show("leave_k6on", 0, 0x10000);
    at55(); setmk(5, 5, 6, 0, 0, 0, 1, 0, 0, 0); g_view_spin = 1; pm_show("leave_k6off", 0, 0x10000);
    at55(); setmk(5, 5, 8, 4, 0, 0, 1, 2, 3, 4); pm_show("leave_k8", 0, 0x10000);
    at55(); setmk(5, 6, 3, 4, 9, 10, 0, 0, 0, 0); pm_show("enter_k3on", 0, 0x10000);
    at55(); setmk(5, 6, 3, 0, 9, 10, 0, 0, 0, 0); pm_show("enter_k3off", 0, 0x10000);
    at55(); setmk(5, 6, 8, 0, 0, 0, 4, 2, 3, 1); pm_show("enter_k8", 0, 0x10000);
    at55(); setmk(5, 6, 8, 0, 0, 0, 3, 8, 7, 0); pm_show("enter_k8same", 0, 0x10000);
    at55(); setmk(5, 6, 6, 4, 0, 0, 0, 0, 0, 0); g_party_facing = 300; pm_show("enter_k6on", 0, 0x10000);
    at55(); setmk(5, 6, 6, 4, 0, 0, 0, 0, 0, 0); g_party_facing = 10; pm_show("enter_k6on_10", 0, 0x10000);
    at55(); setmk(5, 6, 6, 4, 0, 0, 2, 0, 0, 0); pm_show("enter_k6on_a6", 0, 0x10000);
    at55(); setmk(5, 6, 6, 0, 0, 0, 2, 0, 0, 0); pm_show("enter_k6off", 0, 0x10000);
    at55(); setmk(5, 6, 1, 4, 9, 10, 0, 0, 0, 0); pm_show("enter_k1", 0, 0x10000);
    at55(); g_party_teleported = 1; pm_show("tp_set", 0, 0x10000);
    at55(); g_party_last_col = 3; g_party_last_row = 2; setmk(2, 3, 3, 4, 9, 10, 0, 0, 0, 0); pm_show("last_elsewhere", 0x1000, 0);

    /* party_move_dir --------------------------------------------------------------------------------------------- */
    { static const int ang[] = { 0, 45, 90, 135, 180, 270, 359, -90, 400, 30 }; static const int dist[] = { 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0x8000, 0xc000 };
      int m;
      for (m = 0; m < 2; m++) for (k = 0; k < 10; k++) { unsigned long before, after; unsigned px, py;
        at55(); g_opt_step_movement = (unsigned char)m; px = g_party_x; py = g_party_y; before = snap(G_POS | G_MOVE);
        party_move_dir(ang[k], dist[k]); after = snap(G_POS | G_MOVE); if (before != after) { bad++; t_line("CHANGED pmd"); }
        t_line("pmd.m%d ang=%d dist=%x -> d=(%d,%d) prev=%08x,%08x last=%d,%d calls=%d", m, ang[k], dist[k], (int)(g_party_y - py), (int)(g_party_x - px),
               g_party_prev_row, g_party_prev_col, g_party_last_row, g_party_last_col, lg_n); lg_reset(); }
      g_opt_step_movement = 0;
      at55(); g_level_map[5 * MW + 6] = 5; party_move_dir(90, 0x10000); t_line("pmd.wall pos=%08x,%08x", g_party_y, g_party_x);
      at55(); g_level_map[5 * MW + 6] = 5; party_move_dir(270, 0x10000); t_line("pmd.wall270 pos=%08x,%08x", g_party_y, g_party_x); lg_reset(); }

    /* party_motion_update --------------------------------------------------------------------------------------- */
    mot("idle", 0, 0, 0, 10, 0, 0, 1);
    mot("turn5", 5, 0, 0, 10, 0, 0, 1);
    mot("turn19", 19, 0, 0, 10, 0, 0, 1);
    mot("turn20", 20, 0, 0, 10, 0, 0, 1);
    mot("turn41", 41, 0, 0, 10, 0, 0, 1);
    mot("turn-1", -1, 0, 0, 10, 0, 0, 1);
    mot("turn-19", -19, 0, 0, 10, 0, 0, 1);
    mot("turn-20", -20, 0, 0, 10, 0, 0, 1);
    mot("turn-41", -41, 0, 0, 350, 0, 0, 1);
    mot("turn_wrap_lo", 300, 0, 0, 10, 0, 0, 1);
    mot("turn_wrap_hi", -300, 0, 0, 350, 0, 0, 1);
    mot("turn_zero", 200, 0, 0, 10, 0, 0, 1);
    mot("turn_360", -200, 0, 0, 350, 0, 0, 1);
    mot("big", 7300, 0, 0, 0, 0, 0, 1);
    mot("big_neg", -7300, 0, 0, 359, 0, 0, 1);
    mot("acc", 7, 15, 0, 10, 0, 0, 2);
    mot("acc_neg", -7, -15, 0, 10, 0, 0, 3);
    mot("step0", 0, 0, 1, 90, 0, 0, 1);
    mot("step5", 5, 0, 1, 90, 0, 0, 1);
    mot("step25", 25, 0, 1, 90, 0, 0, 1);
    mot("step-25", -25, 0, 1, 90, 0, 0, 1);
    mot("step_wrap", 25, 0, 1, 45, 0, 0, 1);
    mot("step_wrap_hi", -25, 0, 1, 300, 0, 0, 1);
    mot("step_acc", 5, 18, 1, 180, 0, 0, 1);
    mot("fwd1", 0, 0, 0, 0, 0, 1, 1);
    mot("fwd80", 0, 0, 0, 0, 0, 0x80, 1);
    mot("fwd80_90", 0, 0, 0, 90, 0, 0x80, 1);
    mot("fwd80_200", 0, 0, 0, 200, 0, 0x80, 1);
    mot("fwd-1", 0, 0, 0, 0, 0, -1, 1);
    mot("fwd-80", 0, 0, 0, 0, 0, -0x80, 1);
    mot("fwd-80_90", 0, 0, 0, 90, 0, -0x80, 1);
    mot("fwd-80_270", 0, 0, 0, 270, 0, -0x80, 1);
    mot("fwd-10000", 0, 0, 0, 0, 0, -0x10000, 1);
    mot("fwd-10001", 0, 0, 0, 0, 0, -0x10001, 1);
    mot("fwd-7fff", 0, 0, 0, 0, 0, -0x7fff, 1);
    mot("fwd-8000", 0, 0, 0, 0, 0, -0x8000, 1);
    mot("fwd10000", 0, 0, 0, 90, 0, 0x10000, 1);
    mot("fwd200", 0, 0, 0, 45, 0, 0x200, 1);
    mot("strafe80", 0, 0, 0, 0, 0x80, 0, 1);
    mot("strafe-80", 0, 0, 0, 0, -0x80, 0, 1);
    mot("strafe80_300", 0, 0, 0, 300, 0x80, -0x40, 1);
    mot("strafe-80_30", 0, 0, 0, 30, -0x80, 0x40, 1);
    mot("strafe1_step", 0, 0, 1, 90, 1, 0, 1);
    mot("turn_fwd", 100, 0, 0, 10, 0, -0x80, 1);
    mot("turn_strafe_step", -40, 0, 1, 0, -0x80, 0, 1);
    mot("neg_facing_fwd", 7300, 0, 0, 0, 0, -0x80, 1);
    /* into a wall: the move goes through party_move's collision (facing 270, forward > 0 walks at 90: toward lower columns; wall at col 4) */
    { unsigned long before, after; at55(); g_party_x = FX(6, 0x8000); g_party_y = FX(5, 0x8000); g_party_last_col = 6; g_level_map[5 * MW + 4] = 5;
      g_move_turn = 0; g_turn_accum = 0; g_party_facing = 270; g_move_strafe = 0; g_move_forward = 0x200; before = snap(G_POS | G_MOVE | G_MOT);
      for (k = 0; k < 4; k++) party_motion_update();
      after = snap(G_POS | G_MOVE | G_MOT); if (before != after) bad++;
      t_line("mot.wall x4 -> pos=%08x,%08x face=%d", g_party_y, g_party_x, g_party_facing); lg_reset(); }

    t_check("property failures", bad, 0);
    return t_done();
}
