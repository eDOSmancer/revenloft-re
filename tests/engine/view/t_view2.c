/* Class 1 / 2 unit test with state fixtures, CODE.2: the small view and movement helpers of m3ac80 (view code: type
   predicates, light sources, sprite frame choice, cursor target, label row, nearest hostile) and m3c800 (movement: hit
   tests against monsters, party box, exit gate, step vector), from the unmodified objects of the build.  Real callees:
   m2c0c0 (quest flags, the map / monster / column data), a45680 (fixed_mul_trig, math_abs); the rest generated stubs
   (none is expected to be reached).  g_fixtures, g_ui_screen, g_level_header (m307e8) are data stubs set by name.
   Per case the property "nothing else changed" is a CRC of the data and bss of m3ac80 / m3c800 / m2c0c0 without the
   objects the function may write, plus all data stubs.
   Findings recorded as found (see comments): view_target_at_cursor skips hostile monsters nearer than 0x7fc8 only;
   move_hits_monster and move_point_in_hostile compare the FIRST parameter (named y by the source) with the monster's
   row and the second with its column - the names in the source are y, x but the 16.16 coordinates are (row, col);
   view_pick_sprite_frame for t < 2 divides negatives (group 0, s = -2 / -1). */
/* branch-review: view_pick_sprite_frame CODE2 (4.G4)
 *   source: src/engine/view/sprites.c at phase3; case ids of tests/expected/code2/view2.txt (6000 seeded cases in
 *           pick.crc, 24 + 9 of them printed pick.s*; the two-layer fixtures in pick.layer)
 *   if#1    group 0 .. 9 (type 2 .. 31): pick.s1 (t=12: group 3); outside pick.s3 (t=38: group 12)
 *   if#2    kind 1 && in group && slot > 0 (the group's facing): pick.s1 (t=12: slot 1); kind 0 pick.s0; out of the
 *           groups pick.s16 (t=41); slot 0 pick.s22 (t=29)
 *   if#3    kind 1 && in group && slot 0 (sets the group's direction): pick.s22 (g_view_group_dir in pick.crc); kind 0
 *           pick.s0, slot 1 pick.s1
 *   if#4    16 direction frames: pick.s0; other counts pick.s1
 *   loop#1  angle >= 360 (16 frames): pick.crc; not pick.s0
 *   loop#2  angle < 0 (16 frames): pick.crc; not pick.s0
 *   if#5    kind 1 && two-layer type: pick.layer; kind 0 pick.s0, kind 1 other type pick.s18
 *   if#6    angle < 8 (two-layer): pick.layer (nonzero=352: both halves); the rest pick.layer
 *   if#7    2 direction frames: pick.s3; others pick.s2
 *   loop#3  angle >= 360 (2 frames): pick.crc; not pick.s3
 *   loop#4  angle < 0 (2 frames): pick.crc; not pick.s3
 *   loop#5  angle >= 360 (1 / 4 / 8 frames): pick.crc; not pick.s2
 *   loop#6  angle < 0 (1 / 4 / 8 frames): pick.crc; not pick.s2
 *   if#8    state 1 || 2: state 1 pick.s9, state 2 pick.s6; state 0 / 3 pick.s4
 *   if#9    kind != 0 || type != 0x21: kind 1 pick.s9, kind 0 other type pick.s6; kind 0 type 0x21 pick.s21
 *   if#10   state 0: pick.s4; state 3 pick.s2
 *   mutate-branches: 24 of 24 killed (CONFIG=reference)
 *   cases added: pick.layer (4.G4)
 */
/* branch-review: move_hits_monster CODE2 (4.S11)
 *   source: src/game/party/move.c at phase3; case ids of tests/expected/code2/view2.txt (120 seeded monster sets, CRC hits.crc;
 *           the exact box edges hits.edge.*, hits.low, the skip and the dead monster)
 *   loop#1  monsters 0 .. n_monsters - 1: exit at the bound hits.skip (no hit with skip 0: 0); early return hits.skip (1)
 *   if#1    i == skip: skipped hits.skip (skip 0 -> 0); not taken hits.skip (skip -1 -> 1)
 *   if#2    absent: skipped hits.dead (0); present hits.skip
 *   if#3    point inside the box (four operands): inside hits.edge.0 (1 at offsets <= +1000); col above hits.edge.0 (offset +1001: 0);
 *           row below hits.low (first 0); the other operands hits.crc (mutations of all four killed)
 *   mutate-branches: 7 of 7 killed (CONFIG=reference)
 */
/* branch-review: move_point_in_hostile CODE2 (4.S11)
 *   source: src/game/party/move.c at phase3; case ids of tests/expected/code2/view2.txt (CRC inhostile in hits.crc; hits.edge.*, hits.dead)
 *   loop#1  monsters 0 .. n_monsters - 1: exit at the bound hits.dead (0); early return hits.edge.0 (hostile=1)
 *   if#1    i == skip: skipped / not hits.crc (seeded skip -1 .. n_monsters)
 *   if#2    type not hostile: skipped hits.crc (types 0x21, 0x50 ..); hostile hits.edge.0
 *   if#3    absent: skipped hits.dead; present hits.edge.0
 *   if#4    point inside the box (four operands): inside hits.edge.0 (1 up to offset 0); outside hits.edge.0 (offset 999: 0); the
 *           other operands hits.crc
 *   mutate-branches: 8 of 8 killed (CONFIG=reference)
 */
/* branch-review: move_step_vector CODE2 (4.M1)
 *   source: src/game/party/move.c at phase3; case ids of tests/expected/code2/view2.txt (step.m0: the table mode, 14
 *           distances x angles -360 .. 719, a CRC per distance; step.m1: the step mode, angles -1000 .. 1999; step.unit,
 *           step.fixed: one angle per 45-degree sector)
 *   if#1    ang >= DEG_360: taken step.m0 (angles 360 .. 719) step.m1; not taken step.unit step.fixed
 *   if#2    ang < 0: taken step.m0 (angles -360 .. -1) step.m1; not taken step.unit step.fixed
 *   if#3    !g_opt_step_movement: taken step.m0 step.unit; not taken step.m1 step.fixed
 *   if#4    dist.s.i >= 0: taken step.m0 (dist=0 .. dist=7fff0000); not taken step.m0 (dist=ffffffff, ffff8000, ffff0000, fffe7fff)
 *   if#5    dist.s.i == 0 && dist.s.f >= 0xb000: taken step.m0 (dist=b000, dist=ffff: the CRC of dist=afff); first operand
 *           false step.m0 (dist=10000); second false step.m0 (dist=8000, dist=afff)
 *   case#1  0: step.fixed (ang=7)
 *   case#2  1: step.fixed (ang=52)
 *   case#3  2: step.fixed (ang=97)
 *   case#4  3: step.fixed (ang=142)
 *   case#5  4: step.fixed (ang=187)
 *   case#6  5: step.fixed (ang=232)
 *   case#7  6: step.fixed (ang=277)
 *   case#8  7: step.fixed (ang=322); no case (angles still outside 0 .. 359 after one correction): step.m1 (untouched=26264)
 *   mutate-branches: 8 of 8 killed (CONFIG=reference)
 */
/* branch-review: move_cell_has_exit_gate CODE2 (4.S11)
 *   source: src/game/party/move.c at phase3; case ids of tests/expected/code2/view2.txt (50 seeded fixture sets, CRC gate.crc)
 *   loop#1  fixtures 0 .. n_fixtures - 1: exit at the bound gate.empty (no fixture: 0) gate.axes (0); early return gate.axes (1)
 *   if#1    type 0xad: taken gate.axes; other types gate.crc (a third of the fixtures)
 *   if#2    column and row match (two operands): match gate.axes (y=5,x=3)=1; swapped axes gate.axes (y=3,x=5)=0; each operand gate.crc
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 */
#include <stdio.h>
#include <string.h>
#include "world.h"
#include "t.h"
/* covers: fixture_type_is_clickable mon_type_is_hostile mon_type_is_talk_target mon_type_is_bystander fixture_type_is_two_layer view_label_row view_add_light_source view_pick_sprite_frame view_target_at_cursor mon_nearest_hostile_dist move_hits_monster move_point_in_hostile move_point_near_party move_cell_has_exit_gate move_step_vector
   (the empty function between the gate test and the step vector is only called: its RET mutant is identical, so it is not declared) */
extern int fixture_type_is_clickable(int), mon_type_is_hostile(int), mon_type_is_talk_target(int), mon_type_is_bystander(int), fixture_type_is_two_layer(int);
extern int view_label_row(int), view_target_at_cursor(int, int), mon_nearest_hostile_dist(void);
extern void view_add_light_source(int, int), view_pick_sprite_frame(void *, void *, int, int, int);
extern int move_hits_monster(unsigned, unsigned, int), move_point_in_hostile(unsigned, unsigned, int), move_point_near_party(unsigned, unsigned), move_cell_has_exit_gate(int, int);
extern void move_stub_empty(void), move_step_vector(int *, int *, int, int);
extern void quest_flag_set(int), quest_flag_clear(int);
extern int quest_flag_test(int);
extern unsigned char g_monsters[];
extern unsigned char g_fixtures[];
extern unsigned char g_view_columns[];
extern unsigned char g_ui_screen, g_opt_step_movement;
extern P32T(uchar) g_monster_types;
extern int g_party_x, g_party_y, g_draw_page, g_sintab_param3, g_party_facing;
extern unsigned short g_view_draw_count[2];
extern unsigned char g_view_draw_list[];
extern short g_view_group_dir[10], g_view_group_fixture[10], g_cell_ring1[16], g_cell_ring2[16];
extern unsigned char g_sintab_block_a_part[100];
extern P32T(void) g_sintab_block_a;

static unsigned char types[0x60 * 0x45];
static int costab[360], sintab[360];

static int sn(int a)
{
    int neg = 0; unsigned long v; a %= 360; if (a < 0) a += 360; if (a >= 180) { a -= 180; neg = 1; }
    v = 262144UL * (unsigned long)(a * (180 - a)) / (unsigned long)(40500 - a * (180 - a)); if (v > 0xffff) v = 0xffff;
    return neg ? (int)(0x80000000UL | v) : (int)v;
}
static void trig(void)
{
    int a;
    for (a = 0; a < 360; a++) { costab[a] = sn(a + 90); sintab[a] = sn(a); }
    P32_SET(*(P32T(int) *)g_sintab_block_a_part, costab); P32_SET(g_sintab_block_a, sintab);
}

static unsigned char *d1, *d2, *b1, *b2, *d3, *b3;      /* m3ac80, m3c800, m2c0c0 regions (data and bss) */
static unsigned char *e1, *e2, *e3, *f1, *f2, *f3;   /* (statics: zero when a region is absent) */
static unsigned long snap(const t_span *ex, int n)
{
    return t_crc_except(d1, e1, ex, n) ^ t_crc_except(b1, f1, ex, n) ^ t_crc_except(d2, e2, ex, n) ^ t_crc_except(b2, f2, ex, n)
         ^ t_crc_except(d3, e3, ex, n) ^ t_crc_except(b3, f3, ex, n) ^ t_crc_stubdata();
}
static int bad, skipc;
static unsigned long snapq(const t_span *ex, int n) { return (skipc++ & 15) ? 0 : snap(ex, n); }   /* the state CRC on every 16th call (speed) */
static void same(unsigned long a, unsigned long b, const char *w) { if (a != b) { bad++; t_line("CHANGED %s", w); } }

#define W16(p, o, v) (*(unsigned short *)((p) + (o)) = (unsigned short)(v))
#define W32(p, o, v) (*(int *)((p) + (o)) = (int)(v))
#define R16(p, o) (*(unsigned short *)((p) + (o)))

static void setmon(int i, int row, int col, int dead, int type, int cell)
{
    unsigned char *m = g_monsters + i * 0x16;
    memset(m, 0, 0x16); W32(m, 0, row); W32(m, 4, col); m[0xb] = (unsigned char)(dead ? 2 : 0); W16(m, 0xc, cell); W16(m, 0xe, type);
}

extern void scene_ops_register(void);   /* step 3.9z (modular build only) */
int main(void)
{
    int s, i, j, k, t, n, nf, r, c; unsigned long crc, before, after; t_span ex[8];
    unsigned char saved[100];
#ifdef TEST_MODULAR
    scene_ops_register();   /* the game registers its scene with the engine at start-up (lane 4.G4: also the scene description) */
#endif
    t_check("region m3ac80.data", t_region("m3ac80.data", &d1, &e1), 1); t_check("region m3ac80.bss", t_region("m3ac80.bss", &b1, &f1), 1);
    t_region("m3c800.data", &d2, &e2); t_region("m3c800.bss", &b2, &f2);   /* (m3c800 has bss only; absent regions stay empty) */
    t_check("region m2c0c0.data", t_region("m2c0c0.data", &d3, &e3), 1); t_check("region m2c0c0.bss", t_region("m2c0c0.bss", &b3, &f3), 1);
    memcpy(saved, g_sintab_block_a_part, 100); trig();
    memset(types, 0, sizeof types); P32_SET(g_monster_types, types);

    /* type predicates: every value -3 .. 0x120 and a few large ones; talk target under all 8 combinations of the three quest flags */
    {
        static const int big[] = { 0x7fff, 0x8000, 0xffff, 0x10000, -0x8000, 0x7fffffff };
        char w[2000]; int a, b, d, x;
        for (k = 0; k < 5; k++) {
            unsigned long cr = 0; int cnt = 0; w[0] = 0;
            for (t = -3; t < 0x120 + 6; t++) {
                x = t < 0x120 ? t : big[t - 0x120];
                switch (k) { case 0: r = fixture_type_is_clickable(x); break; case 1: r = mon_type_is_hostile(x); break; case 2: r = mon_type_is_bystander(x); break;
                             case 3: r = fixture_type_is_two_layer(x); break; default: r = 0; }
                cr = t_crc_long(cr, r); if (r) { cnt++; if (strlen(w) < 1900) sprintf(w + strlen(w), " %x", x); }
                if (r != 0 && r != 1) bad++;
            }
            if (k < 4) t_line("pred.%d crc=%08lx n=%d true:%s", k, cr, cnt, k == 1 ? " (all below 0x22 and 0x50)" : w);
        }
        for (t = -3; t < 0x120; t++) { if (mon_type_is_hostile(t) != (t < 0x22 || t == 0x50)) bad++; }
        for (a = 0; a < 2; a++) for (b = 0; b < 2; b++) for (d = 0; d < 2; d++) {
            unsigned long cr = 0; w[0] = 0;
            if (a) quest_flag_set(0x48); else quest_flag_clear(0x48);
            if (b) quest_flag_set(0x35); else quest_flag_clear(0x35);
            if (d) quest_flag_set(0x36); else quest_flag_clear(0x36);
            ex[0].p = d3; ex[0].n = 0; before = snapq(ex, 0);
            for (t = -3; t < 0x120; t++) { r = mon_type_is_talk_target(t); cr = t_crc_long(cr, r); if (r && strlen(w) < 1900) sprintf(w + strlen(w), " %x", t); }
            after = before ? snap(ex, 0) : 0; same(before, after, "talk_target");
            t_line("talk.f48=%d f35=%d f36=%d crc=%08lx true:%s", a, b, d, cr, w);
            t_line("talk.f48=%d f35=%d f36=%d t3a=%d t3b=%d t3c=%d big=%d,%d", a, b, d, mon_type_is_talk_target(0x3a), mon_type_is_talk_target(0x3b), mon_type_is_talk_target(0x3c), mon_type_is_talk_target(0x7fff), mon_type_is_talk_target(0x10000));
        }
        quest_flag_clear(0x48); quest_flag_clear(0x35); quest_flag_clear(0x36);
    }

    /* view_label_row: pure arithmetic of the distance, -50 .. 3000 (negative halves round toward zero) */
    { unsigned long cr = 0; char w[200]; for (t = -50; t < 3000; t++) cr = t_crc_long(cr, view_label_row(t));
      w[0] = 0; for (t = -9; t < 40; t += 3) sprintf(w + strlen(w), " %d:%d", t, view_label_row(t));
      t_line("label crc=%08lx%s big=%d", cr, w, view_label_row(0x7fff)); }

    /* view_add_light_source: runs of equal cells, the two rings, n = 0 .. 4, source cell c */
    for (s = 0; s < 40; s++) {
        int ncell = 0; unsigned long cr = 0; static int cells[256], shades[256];
        t_seed(100 + s);
        for (i = 0; i < 16; i++) { g_cell_ring1[i] = (short)((int)t_rand_n(9) - 4); g_cell_ring2[i] = (short)((int)t_rand_n(15) - 7); }
        for (i = 0; i < 256; ) { int run = 1 + (int)t_rand_n(5); int cell = (int)t_rand_n(24) + (s % 3 == 0 ? 0 : 1);
            for (j = 0; j < run && i < 256; j++, i++) { cells[i] = cell; shades[i] = (int)t_rand_n(4); } }
        for (n = 0; n < 5; n++) for (c = 0; c < 24; c += (s % 2 ? 5 : 3)) {
            for (i = 0; i < 256; i++) { W32(g_view_columns, i * 28 + 0x14, cells[i]); W32(g_view_columns, i * 28 + 0x18, shades[i]); W32(g_view_columns, i * 28, 0x1234 + i); }
            ex[0].p = g_view_columns; ex[0].n = 256 * 28; before = snapq(ex, 1);
            view_add_light_source(n, c);
            after = before ? snap(ex, 1) : 0; same(before, after, "light");
            for (i = 0; i < 256; i++) { cr = t_crc_long(cr, *(int *)(g_view_columns + i * 28 + 0x18)); if (*(int *)(g_view_columns + i * 28 + 0x14) != cells[i] || *(int *)(g_view_columns + i * 28) != 0x1234 + i) bad++; }
            ncell++;
        }
        if (s < 12 || s % 8 == 0) t_line("light.s%d calls=%d crc=%08lx", s, ncell, cr);
        else crc = t_crc_long(0, (int)cr), (void)crc;
    }

    /* view_pick_sprite_frame: o, e records, k, t, nf; group state in g_view_group_dir / g_view_group_fixture / g_fixtures */
    {
        static const int nfs[] = { 1, 2, 4, 8, 16 };
        unsigned long cr = 0; unsigned char o[0x16], e[22]; char w[400]; int cnt = 0, np = 0, cases = 0;
        for (s = 0; s < 6000; s++) {
            int a2; unsigned st, face, ty;
            t_seed(7000 + s);
            for (i = 0; i < 10; i++) { g_view_group_dir[i] = (short)t_rand_n(360); g_view_group_fixture[i] = (short)t_rand_n(4); }
            for (i = 0; i < 4; i++) { memset(g_fixtures + i * 0x16, 0, 0x16); W16(g_fixtures + i * 0x16, 0x14, t_rand_n(8) << 3); }
            k = (int)t_rand_n(2); t = s % 5 == 0 ? (int)t_rand_n(3) : (int)t_rand_n(45); nf = nfs[t_rand_n(5)];
            st = t_rand_n(4); face = t_rand_n(8); ty = t_rand_n(3) == 0 ? 0x21 : t_rand_n(0x60);
            memset(o, 0, sizeof o); W16(o, 0xe, ty); W16(o, 0x14, (st << 1) | (face << 3) | t_rand_n(2));
            memset(e, 0, sizeof e); W16(e, 0, t_rand_n(360)); W16(e, 4, t_rand_n(100));
            g_sintab_param3 = (int)t_rand_n(2900); g_party_facing = (int)t_rand_n(360);
            a2 = R16(e, 4); (void)a2;
            ex[0].p = g_view_group_dir; ex[0].n = 20; before = snapq(ex, 1);
            view_pick_sprite_frame(o, e, k, t, nf);
            after = before ? snap(ex, 1) : 0; if (before != after) { bad++; if (np++ < 3) t_line("CHANGED pick s=%d", s); }
            cr = t_crc_long(cr, R16(e, 4)); cr = t_crc(cr, g_view_group_dir, 20); cases++;
            if (s < 24 || (s % 700 == 0)) { sprintf(w, "pick.s%d k=%d t=%d nf=%d st=%u face=%u type=%x facing=%d param3=%d f0=%d -> h=%d", s, k, t, nf, st, face, ty, g_party_facing, g_sintab_param3, R16(e, 0), R16(e, 4)); t_line("%s", w); cnt++; }
        }
        t_line("pick.crc cases=%d crc=%08lx", cases, cr);
        /* the sprite base is added last: h grows by g_view_sprite_base[k] */
        { extern short g_view_sprite_base[4]; for (k = 0; k < 2; k++) { unsigned char o2[0x16], e2b[22]; short sv = g_view_sprite_base[k];
            memset(o2, 0, sizeof o2); W16(o2, 0xe, 5); memset(e2b, 0, sizeof e2b); W16(e2b, 0, 100); W16(e2b, 4, 3); g_view_sprite_base[k] = 1000; g_sintab_param3 = 1000; g_party_facing = 7;
            view_pick_sprite_frame(o2, e2b, k, 9, 8); t_line("pick.base k=%d h=%d", k, R16(e2b, 4)); g_view_sprite_base[k] = sv; } }
        /* lane 4.G4: the two-layer fixtures (types 0x3c .. 0x43, 16 direction frames): the second half of the angles
           counts down (7 - angle % 8) */
        { unsigned long cl = 0; unsigned char o3[0x16], e3[22]; int up = 0;
          for (s = 0; s < 400; s++) {
            t_seed(8800 + s);
            memset(o3, 0, sizeof o3); W16(o3, 0xe, 0x3c + s % 8); W16(o3, 0x14, t_rand_n(8) << 3);
            memset(e3, 0, sizeof e3); W16(e3, 0, t_rand_n(360)); W16(e3, 4, 0);
            g_sintab_param3 = (int)t_rand_n(2900); g_party_facing = (int)t_rand_n(360);
            view_pick_sprite_frame(o3, e3, 1, 0x3c + s % 8, 16);
            if (R16(e3, 4) != 0) up++;
            cl = t_crc_long(cl, R16(e3, 4));
          }
          t_line("pick.layer cases=400 crc=%08lx nonzero=%d", cl, up); }
    }

    /* view_target_at_cursor: two draw lists, kinds 0 (monster) 1 (fixture) 2 (other), distances at the 0x7fc8 threshold */
    {
        static const int mt[] = { 0, 0x21, 0x22, 0x30, 0x3a, 0x3b, 0x3c, 0x46, 0x47, 0x48, 0x4a, 0x4b, 0x4d, 0x4e, 0x4f, 0x50, 0x52, 0x60 };
        static const int ft[] = { 0x52, 0x71, 0x6e, 0x91, 0x10, 0x90, 0 };
        static const int dists[] = { 0, 0x7cff, 0x7d00, 0x7fc7, 0x7fc8, 0x7fc9, 0x8000, 0xffff };
        unsigned long cr = 0; int hist[3]; hist[0] = hist[1] = hist[2] = 0;
        for (s = 0; s < 600; s++) {
            int pg, cnt2, x, y; unsigned long cp;
            t_seed(9000 + s);
            quest_flag_clear(0x48); quest_flag_clear(0x35); quest_flag_clear(0x36);
            if (t_rand_n(3) == 0) quest_flag_set(0x48); if (t_rand_n(2)) quest_flag_set(0x35); if (t_rand_n(2)) quest_flag_set(0x36);
            g_ui_screen = (unsigned char)(s % 25 == 0 ? 1 + t_rand_n(3) : 0);
            pg = (int)t_rand_n(2); g_draw_page = pg;
            for (i = 0; i < 6; i++) setmon(i, 0, 0, 0, mt[t_rand_n(18)], 0);
            for (i = 0; i < 4; i++) { memset(g_fixtures + i * 0x16, 0, 0x16); W16(g_fixtures + i * 0x16, 0xe, ft[t_rand_n(7)]); }
            cnt2 = (int)t_rand_n(7); g_view_draw_count[pg ^ 1] = (unsigned short)cnt2; g_view_draw_count[pg] = 3;
            memset(g_view_draw_list, 0xee, 2 * 0x2260 > 0 ? 2 * 0x2260 : 0);
            for (i = 0; i < cnt2; i++) {
                unsigned char *e = g_view_draw_list + (pg ^ 1) * 0x2260 + i * 22;
                int kind = (int)t_rand_n(3); int x0 = (int)t_rand_n(60), y0 = (int)t_rand_n(60);
                memset(e, 0, 22); W16(e, 2, dists[t_rand_n(8)]); W16(e, 6, kind == 0 ? t_rand_n(6) : t_rand_n(4)); W16(e, 8, kind);
                W16(e, 14, x0); W16(e, 16, x0 + (int)t_rand_n(30)); W16(e, 18, y0); W16(e, 20, y0 + (int)t_rand_n(30));
            }
            cp = t_crc(0, g_view_draw_list, 2 * 0x2260);
            ex[0].p = g_view_draw_count; ex[0].n = 4; ex[1].p = g_view_columns; ex[1].n = 0;
            for (x = 0; x < 90; x += 17) for (y = 0; y < 90; y += 23) {
                before = snapq(ex, 1); r = view_target_at_cursor(x, y); after = before ? snap(ex, 1) : 0; same(before, after, "cursor");
                if (r < 0 || r > 2) bad++; hist[r]++; cr = t_crc_long(cr, r);
            }
            if (cp != t_crc(0, g_view_draw_list, 2 * 0x2260)) bad++;
            if (s < 10) t_line("cursor.s%d ui=%d page=%d n=%d at(0,0)=%d (17,23)=%d (34,46)=%d (51,69)=%d", s, g_ui_screen, pg, cnt2, view_target_at_cursor(0, 0), view_target_at_cursor(17, 23), view_target_at_cursor(34, 46), view_target_at_cursor(51, 69));
        }
        t_line("cursor.crc %08lx results 0/1/2 = %d %d %d", cr, hist[0], hist[1], hist[2]);
        g_ui_screen = 0; quest_flag_clear(0x48); quest_flag_clear(0x35); quest_flag_clear(0x36);
        /* the near-hostile skip: one hostile monster, cursor inside its box, by distance */
        g_draw_page = 0; g_view_draw_count[1] = 1;
        for (j = 0; j < 8; j++) {
            unsigned char *e = g_view_draw_list + 0x2260;
            setmon(0, 0, 0, 0, 0x10, 0); memset(e, 0, 22); W16(e, 2, dists[j]); W16(e, 6, 0); W16(e, 8, 0); W16(e, 14, 0); W16(e, 16, 50); W16(e, 18, 0); W16(e, 20, 50);
            t_line("cursor.hostile dist=%x -> %d", dists[j], view_target_at_cursor(10, 10));
        }
        g_view_draw_count[0] = g_view_draw_count[1] = 0;
    }

    /* mon_nearest_hostile_dist: 0xf when nothing counts; max of |dx|, |dy| rounded (+0x8000 >> 16) */
    {
        static const int mt[] = { 0, 8, 0x10, 0x21, 0x22, 0x50, 0x51, 0x30 };
        unsigned long cr = 0; int hist[17]; memset(hist, 0, sizeof hist);
        for (s = 0; s < 300; s++) {
            int nm = (int)t_rand_n(8);
            t_seed(11000 + s);
            g_level_header.n_monsters = (short)nm;
            for (i = 0; i < 8; i++) { int ty = mt[t_rand_n(8)], dead = t_rand_n(4) == 0, c = (int)(t_rand_n(18) << 16 | t_rand_n(0x10000)), r = (int)(t_rand_n(18) << 16 | t_rand_n(0x10000));
                /* lane 5.E: drawn in the order the original compiler evaluates the arguments (right to left) */ setmon(i, r, c, dead, ty, 0); }
            g_party_x = (int)(t_rand_n(18) << 16 | t_rand_n(0x10000)); g_party_y = (int)(t_rand_n(18) << 16 | t_rand_n(0x10000));
            ex[0].p = g_view_draw_count; ex[0].n = 0; before = snapq(ex, 0);
            r = mon_nearest_hostile_dist(); after = before ? snap(ex, 0) : 0; same(before, after, "nearest");
            if (r < 0 || r > 15) bad++; hist[r]++; cr = t_crc_long(cr, r);
            if (s < 8) t_line("nearest.s%d n=%d -> %d", s, nm, r);
        }
        { char w[200]; w[0] = 0; for (i = 0; i < 16; i++) sprintf(w + strlen(w), " %d", hist[i]); t_line("nearest.crc %08lx histogram%s", cr, w); }
        /* rounding at the half: one hostile monster 3.5 / 3.4999 cells away on the column axis */
        g_level_header.n_monsters = 1; g_party_x = 0; g_party_y = 0;
        for (j = 0; j < 6; j++) { static const int off[] = { 0x37fff, 0x38000, 0x38001, 0xefffff, 0xf8000, 0x2ffff };
            setmon(0, 0, off[j], 0, 0x10, 0); t_line("nearest.off %x -> %d", off[j], mon_nearest_hostile_dist()); }
        g_level_header.n_monsters = 0; t_line("nearest.none -> %d", mon_nearest_hostile_dist());
    }

    /* move_hits_monster / move_point_in_hostile: the first parameter is compared with the monster's row, the second with its column */
    {
        unsigned long c1 = 0, c2 = 0; int hits1 = 0, hits2 = 0; static const int mt[] = { 0, 0x10, 0x21, 0x22, 0x50, 0x30 };
        for (i = 0; i < 0x60; i++) W16(types + i * 0x45, 0x16, 0x1000 + i * 0x100);
        for (s = 0; s < 120; s++) {
            int nm, skip, a, b;
            t_seed(13000 + s); nm = 1 + (int)t_rand_n(5); g_level_header.n_monsters = (short)nm;
            for (i = 0; i < 8; i++) { int ty = mt[t_rand_n(6)], dead = t_rand_n(5) == 0, c = (int)(t_rand_n(30) << 16), r = (int)(t_rand_n(30) << 16); /* lane 5.E: drawn in the order the original compiler evaluates the arguments (right to left) */ setmon(i, r, c, dead, ty, 0); }
            skip = (int)t_rand_n(nm + 1) - (s % 3 == 0 ? 0 : 1);
            ex[0].p = g_view_draw_count; ex[0].n = 0;
            for (a = 0; a < 30; a += 7) for (b = 0; b < 30; b += 5) {
                unsigned y = (unsigned)a << 16 | 0x4000, x = (unsigned)b << 16 | 0x4000;
                before = snapq(ex, 0); r = move_hits_monster(y, x, skip); after = before ? snap(ex, 0) : 0; same(before, after, "hits");
                c1 = t_crc_long(c1, r); hits1 += r;
                before = snapq(ex, 0); r = move_point_in_hostile(y, x, skip); after = before ? snap(ex, 0) : 0; same(before, after, "inhostile");
                c2 = t_crc_long(c2, r); hits2 += r;
            }
            for (i = 0; i < nm; i++) for (a = -2; a <= 2; a++) for (b = -2; b <= 2; b++) {      /* points around each monster's centre */
                unsigned y = (unsigned)(*(int *)(g_monsters + i * 0x16) + a * 0x1800), x = (unsigned)(*(int *)(g_monsters + i * 0x16 + 4) + b * 0x1800);
                before = snapq(ex, 0); r = move_hits_monster(y, x, skip); after = before ? snap(ex, 0) : 0; same(before, after, "hits");
                c1 = t_crc_long(c1, r); hits1 += r;
                before = snapq(ex, 0); r = move_point_in_hostile(y, x, skip); after = before ? snap(ex, 0) : 0; same(before, after, "inhostile");
                c2 = t_crc_long(c2, r); hits2 += r;
            }
        }
        t_line("hits.crc %08lx hits=%d inhostile.crc %08lx hits=%d", c1, hits1, c2, hits2);
        /* the exact edges: radius of type 0x10 is 0x1000 + 16 * 0x100 = 0x2000 (+1000 for move_hits_monster) */
        g_level_header.n_monsters = 1; setmon(0, 0x100000, 0x200000, 0, 0x10, 0);
        { static const int d[] = { -1001, -1000, -999, 0, 999, 1000, 1001 }; char w1[200], w2[200]; int u, v;
          for (u = 0; u < 2; u++) { w1[0] = w2[0] = 0;
            for (j = 0; j < 7; j++) for (v = 0; v < 2; v++) {
                unsigned a = 0x100000 + 0x2000 + d[j] * (u ? 1 : 1), b = 0x200000 + 0x2000 + d[j];
                sprintf(w1 + strlen(w1), "%d", move_hits_monster(v ? a : 0x100000, v ? 0x200000 : b, -1));
                sprintf(w2 + strlen(w2), "%d", move_point_in_hostile(v ? a : 0x100000, v ? 0x200000 : b, -1));
            }
            t_line("hits.edge.%d hits=%s hostile=%s", u, w1, w2); }
          t_line("hits.low edge rows: %d %d %d", move_hits_monster(0x100000 - 0x2000 - 1000 - 1, 0x200000, -1), move_hits_monster(0x100000 - 0x2000 - 1000, 0x200000, -1), move_hits_monster(0x100000 - 0x2000 - 1000 + 1, 0x200000, -1));
          t_line("hits.skip %d %d %d", move_hits_monster(0x100000, 0x200000, 0), move_hits_monster(0x100000, 0x200000, 1), move_hits_monster(0x100000, 0x200000, -1));
          setmon(0, 0x100000, 0x200000, 1, 0x10, 0); t_line("hits.dead %d %d", move_hits_monster(0x100000, 0x200000, -1), move_point_in_hostile(0x100000, 0x200000, -1)); }
        g_level_header.n_monsters = 0;
    }

    /* move_point_near_party: box +-0x8fa0 around the party in both axes (first parameter against g_party_x) */
    {
        static const int pp[] = { 0x100000, 0x8000, 0x7fff0000, -0x100000, 0x20 };
        static const int dd[] = { -0x8fa1, -0x8fa0, -0x8f9f, 0, 0x8f9f, 0x8fa0, 0x8fa1 };
        unsigned long cr = 0; int hits = 0, a, b, p;
        for (p = 0; p < 5; p++) { g_party_x = pp[p]; g_party_y = pp[(p + 2) % 5];
            for (a = 0; a < 7; a++) for (b = 0; b < 7; b++) {
                ex[0].p = g_view_draw_count; ex[0].n = 0; before = snapq(ex, 0);
                r = move_point_near_party((unsigned)(g_party_y + dd[b]), (unsigned)(g_party_x + dd[a])); after = before ? snap(ex, 0) : 0; same(before, after, "near");
                cr = t_crc_long(cr, r); hits += r;
                if (p == 0 && b == 3) t_line("near.p0 x offset %x -> %d", dd[a], r); } }
        t_line("near.crc %08lx hits=%d", cr, hits);
        g_party_x = 0x100000; g_party_y = 0x200000;
        t_line("near.swap %d %d", move_point_near_party(0x200000, 0x100000), move_point_near_party(0x100000, 0x200000));
    }

    /* move_cell_has_exit_gate: fixtures of type 0xad at (x, y) = shorts at +2 and +6 */
    {
        unsigned long cr = 0; int hits = 0;
        for (s = 0; s < 50; s++) {
            int nf2, a, b; t_seed(15000 + s); nf2 = (int)t_rand_n(8); g_level_header.n_fixtures = (short)nf2;
            for (i = 0; i < 8; i++) { unsigned char *f = g_fixtures + i * 0x16; memset(f, 0, 0x16); W16(f, 2, t_rand_n(4)); W16(f, 6, t_rand_n(4)); W16(f, 0xe, t_rand_n(3) ? 0xad : t_rand_n(0x100)); }
            for (a = -1; a < 5; a++) for (b = -1; b < 5; b++) { ex[0].p = g_view_draw_count; ex[0].n = 0; before = snapq(ex, 0);
                r = move_cell_has_exit_gate(a, b); after = before ? snap(ex, 0) : 0; same(before, after, "gate"); cr = t_crc_long(cr, r); hits += r; }
        }
        t_line("gate.crc %08lx hits=%d", cr, hits);
        g_level_header.n_fixtures = 1; memset(g_fixtures, 0, 0x16); W16(g_fixtures, 2, 3); W16(g_fixtures, 6, 5); W16(g_fixtures, 0xe, 0xad);
        t_line("gate.axes (y=5,x=3)=%d (y=3,x=5)=%d", move_cell_has_exit_gate(5, 3), move_cell_has_exit_gate(3, 5));
        g_level_header.n_fixtures = 0; t_line("gate.empty %d", move_cell_has_exit_gate(5, 3));
        skipc = 0; ex[0].p = g_view_draw_count; ex[0].n = 0; before = snapq(ex, 0); move_stub_empty(); after = before ? snap(ex, 0) : 0; same(before, after, "stub_empty");
    }

    /* move_step_vector: both modes; angle -360 .. 719 for the table mode, -1000 .. 2000 for the step mode */
    {
        static const int dist[] = { 0, 1, 0x8000, 0xafff, 0xb000, 0xffff, 0x10000, 0x18000, 0x7fff0000, 0x30000, -1, -0x8000, -0x10000, -0x18001 };
        int mode, ang, di;
        for (mode = 0; mode < 2; mode++) {
            unsigned long cr = 0; int cnt = 0, unchanged = 0; g_opt_step_movement = (unsigned char)mode;
            for (di = 0; di < 14; di++) {
                unsigned long cd = 0;
                for (ang = mode ? -1000 : -360; ang < (mode ? 2000 : 720); ang++) {
                    int px = 0x11111111, py = 0x22222222;
                    ex[0].p = &px; ex[0].n = 0; before = snapq(ex, 0);
                    move_step_vector(&py, &px, dist[di], ang); after = before ? snap(ex, 0) : 0; same(before, after, "stepvec");
                    cd = t_crc_long(t_crc_long(cd, px), py); cnt++; if (px == 0x11111111 && py == 0x22222222) unchanged++;
                }
                if (di < 4 || mode == 1) cr = t_crc_long(cr, (int)cd);
                if (!mode || di < 1) t_line("step.m%d dist=%x crc=%08lx", mode, dist[di], cd);
            }
            t_line("step.m%d total crc=%08lx cases=%d untouched=%d", mode, cr, cnt, unchanged);
        }
        for (ang = 0; ang < 360; ang += 45) { int px = 0, py = 0; g_opt_step_movement = 0; move_step_vector(&py, &px, 0x10000, ang); t_line("step.unit ang=%d px=%d py=%d", ang, px, py); }
        for (ang = 0; ang < 360; ang += 45) { int px = 0, py = 0; g_opt_step_movement = 1; move_step_vector(&py, &px, 0x10000, ang + 7); t_line("step.fixed ang=%d px=%d py=%d", ang + 7, px, py); }
        g_opt_step_movement = 0;
    }

    memcpy(g_sintab_block_a_part, saved, 100);
    t_check("property failures", bad, 0);
    return t_done();
}
