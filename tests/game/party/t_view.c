/* Class 2 unit test with state fixtures, CODE.2 (docs/REFACTOR.md, section 5.5): the "is the party enclosed" ray cast
   rest_area_enclosed, the rest check rest_blocked and the lectern flag save_update_fixture_flag of m13a78, from the unmodified objects of
   the build.  Their callees are real: m3c800 (move_step_vector step vector, move_point_in_hostile monster hit test), m3ac80
   (mon_type_is_hostile person-monster test), m2c0c0 (level_door_open_state wall decoration, level_find_cell_object object entry; also the owner of
   the map, the monster list and the object lists), a45680 (the fixed-point multiply fixed_mul_trig); everything else those
   objects import is a generated stub.  The state is set by name: the level header (map size, entity count), the map
   g_level_map (a rim of wall cells around every random room, interior walls, doors with and without decoration,
   flag bits), the party position g_party_x / g_party_y (16.16), the monster records g_monsters, the monster
   type table g_monster_types (a driver buffer; radius at +0x16 of 0x45-byte records), the area g_level and the two
   trigonometry table pointers (g_sintab_block_a_part holds the pointer in its first four bytes, g_sintab_block_a): 360-entry 16.16
   tables built here with an integer sine formula (no floating point; the multiply of a45680 reads the sign from bit 31 and
   a magnitude of at most 0xffff), so the result is repeatable on any compiler.
   Per scenario: the results, and the property that the map, the monsters and the level header are unchanged. */
/* branch-review: rest_blocked CODE2 (4.S11)
 *   source: src/game/party/rest.c at phase3; case ids of tests/expected/code2/view.txt (36 random rooms x 5 areas, CRC view.crc;
 *           view.r* in step mode; the area rules "rest area ...")
 *   if#1    area 0x1d && column > 0x41: refused rest (area 0x1d x=0x42 -> 1); column 0x41 rest (x=0x41 -> 0); other areas view.s3
 *   if#2    area 0xb && column 4..7 && row 7..0xb (five operands): allowed rest (area 0xb x=4 y=9 -> 0 flag=0); each bound fails rest
 *           (x=3, x=8, y=6, y=12: flag=1 from if#3); area 0 view.s3
 *   if#3    rest_area_enclosed: allowed with the flag view.s0 (flag=1); not enclosed view.s2
 *   loop#1  monsters 0 .. n_monsters - 1: exit at the bound view.s2 (0); early return view.s3 (1)
 *   if#4    absent (flag bit at +0xb): skipped view.crc (a fifth of the monsters); present view.s3
 *   if#5    not hostile: skipped view.crc; hostile view.s3
 *   if#6    the monster's cell in view: refused view.s3 / not in view view.s18 (in-view bits set at random in view.crc; refused by
 *           the in-view test or the distance test, the mutations of both killed)
 *   if#7    within 14 rows && within 14 columns && cell seen (three operands): refused / each operand fails view.crc (mutations of
 *           all three killed); view.s18 (area 0xb allowed by if#2, the others refused)
 *   mutate-branches: 16 of 16 killed (CONFIG=reference)
 *   4.G3: g_party_x and g_party_y are members of g_world (gw->party_x, gw->party_y; include/c2state.h): no -oa
 *         memory nodes, other registers and addressing; the text is otherwise as the earlier lanes left it, the
 *         branches are those above (rule 2a)
 *   mutate-branches: 16 of 16 killed (CONFIG=modular)
 */
#include <stdio.h>
#include <string.h>
#include "world.h"
#include "t.h"
/* branch-review: save_update_fixture_flag CODE2 (4.S12)
 *   source: src/game/save/save.c at phase3; case ids of tests/expected/code2/view.txt
 *   if#1    object && object[0] == 6 && (*(int *)(object + 1) & 4) && object[6]: all four true lectern (hits=16); object null lectern (the "lectern no list" line); kind not 6 lectern (t != 6); flag 4 clear lectern (f = 0); byte +6 zero lectern (p6 = 0)
 *   mutate-branches: 4 of 23 killed (CONFIG=modular: the phase 3 code, allow.txt 3.5); survivors: +0xaf je, +0x196 jge, +0x1a6 jle, +0x1ef jne, +0x1ff jne, +0x211 je, +0x21d je, +0x229 jne, +0x23c je, +0x248 je, +0x254 jne, +0x267 jne, +0x2ef je, +0x325 jl, +0x350 jne, +0x35d jne, +0x3c2 jne, +0x3e4 jne, +0x3f1 jne (the body of save_read, which WCC386 placed in this function's extent - allow.txt 3.5; view does not call save_read; reviewed in svgame4, where 18 of the 23 are killed)
 *   4.X1: today's code (the record carries its code key since lane 4.X1, phase4-rules section 2 step 4; run again on
 *          the build of 2026-12-01): mutate-branches: 4 of 23 killed (CONFIG=modular); survivors: the 19 of the line
 *          above, the first twelve two bytes on - +0xb1 je, +0x198 jge, +0x1a8 jle, +0x1f1 jne, +0x201 jne, +0x213
 *          je, +0x21f je, +0x22b jne, +0x23e je, +0x24a je, +0x256 jne, +0x269 jne (the same branches with the same
 *          reasons: checked in the object, the member loop's cmp eax, 0x920 / jne is +0x269), then +0x2ef je, +0x325
 *          jl, +0x350 jne, +0x35d jne, +0x3c2 jne, +0x3e4 jne, +0x3f1 jne as before
 */
/* branch-review: rest_area_enclosed CODE2 (4.G3)
 *   source: src/game/party/rest.c at phase3; case ids of tests/expected/code2/view.txt (view.s<n>: a random room with interior walls and
 *   doors, n % 7 monsters, the party inside - `enclosed=`; view.crc over the rest results)
 *   loop#1  angle < 360: exit at the bound view.s0 (enclosed=1); early exit by the return view.s2 (enclosed=0)
 *   loop#2  for (;;) along a ray: left at a wall or a shut door view.s0; by the return view.s2
 *   if#1    MAPC[cell].wall: taken view.s0 (the ray's end); not taken view.s0 (the open cells on the way)
 *   if#2    !MAPC[cell].door: taken (a plain wall: break) view.s0; not taken (a door cell) view.crc (the rooms' doors, with and
 *           without a decoration: the 36 results; the mutant is killed)
 *   if#3    level_door_open_state(cell) == 0x8000: shut (break) view.crc; open (the ray goes on) view.crc (the mutant is killed)
 *   if#4    move_point_in_hostile: taken (return 0) view.s2 (enclosed=0, two monsters); not taken view.s0
 *   mutate-branches: 5 of 5 killed (CONFIG=reference)
 */
/* covers: rest_area_enclosed rest_blocked save_update_fixture_flag */
extern int rest_area_enclosed(void), rest_blocked(void);
extern void save_update_fixture_flag(void);
extern unsigned short g_level_map[128 * 128];
extern unsigned char g_monsters[];
extern int g_party_x, g_party_y, g_rest_enclosed, g_level, g_view_spin;
extern unsigned char g_sintab_block_a_part[100], g_opt_step_movement;
extern P32T(void) g_sintab_block_a;
extern P32T(uchar) g_monster_types;
extern P32T(uchar) g_level_col_wall_objects[]; extern P32T(uchar) g_level_col_doors[];

static int costab[360], sintab[360];
static unsigned char types[0x60 * 0x45];
static unsigned char lists[40][2][10 * 8];

static int sn(int a)            /* sine of a degrees in 16.16, at most 0xffff, the sign in bit 31 (integer only: Bhaskara's formula) */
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

static int w, h;
static void room(unsigned seed)
{
    int x, y, k, n; unsigned char *e;
    t_seed(seed); w = 8 + (int)t_rand_n(12); h = 8 + (int)t_rand_n(12);
    g_level_header.width = (short)w; g_level_header.height = (short)h;
    memset(g_level_map, 0, sizeof g_level_map); memset(lists, 0, sizeof lists);
    for (x = 0; x < 40; x++) { P32_SET(g_level_col_wall_objects[x], 0); P32_SET(g_level_col_doors[x], 0); }
    for (y = 0; y < h; y++) for (x = 0; x < w; x++) {
        unsigned v = t_rand_n(9) == 0 ? 0x400 : 0;                                      /* flag bit read by rest_blocked */
        if (t_rand_n(10) == 0) v |= 0x40;                                               /* the "seen" bit */
        if (x == 0 || y == 0 || x == w - 1 || y == h - 1) v = (v & 0x440) | 1;          /* rim: a plain wall */
        else if (t_rand_n(7) == 0) { v |= 1 + t_rand_n(5); if (t_rand_n(3) == 0) v |= 0x80; }   /* interior wall, one in three a door */
        g_level_map[y * w + x] = (unsigned short)v;
    }
    for (x = 1; x < w - 1; x++) {                                                      /* decorations of the doors, some blocking (p6 == 8) */
        e = lists[x][1]; n = 0;
        for (y = 1; y < h - 1; y++) if ((g_level_map[y * w + x] & 0x80) && t_rand_n(2)) { e[0] = 1; e[4] = (unsigned char)y; e[6] = (unsigned char)(t_rand_n(3) ? t_rand_n(16) : 8); e += 10; if (++n == 7) break; }
        e[0] = 0; P32_SET(g_level_col_doors[x], lists[x][1]);
    }
    for (k = 0; k < 0x60; k++) { *(unsigned short *)(types + k * 0x45 + 0x16) = (unsigned short)(0x2000 + t_rand_n(0xa000)); }
    P32_SET(g_monster_types, types);
}

static void monsters(unsigned seed, int n)
{
    static const unsigned short ty[] = { 0x10, 0x21, 0x22, 0x50, 0x30, 0x00, 0x20 };
    int k; unsigned char *m;
    t_seed(seed); g_level_header.n_monsters = (short)n;
    memset(g_monsters, 0, 100 * 0x16);
    for (k = 0; k < n; k++) {
        m = g_monsters + k * 0x16;
        *(int *)(m + 0) = (int)(((1 + t_rand_n(w - 2)) << 16) | (t_rand() & 0xffff)); *(int *)(m + 4) = (int)(((1 + t_rand_n(h - 2)) << 16) | (t_rand() & 0xffff));
        m[0xb] = (unsigned char)(t_rand_n(4) == 0 ? 2 : 0);                              /* bit 1: dead */
        *(unsigned short *)(m + 0xc) = (unsigned short)t_rand_n(w * h); *(unsigned short *)(m + 0xe) = ty[t_rand_n(7)];
    }
}

int main(void)
{
    int s, k, a, r1, r2, bad = 0, n, lastr; unsigned long cm, ce, ch, cm2, ce2, ch2, crc = 0;
    static const int areas[] = { 0, 5, 0xb, 0x1d, -1 };
    unsigned char saved[100]; memcpy(saved, g_sintab_block_a_part, 100);
    trig();
    /* every scenario: a random room, a few monsters near enough to be hit, a random party position inside */
    for (s = 0; s < 36; s++) {
        int px, py, enc = 0, rest[5];
        room(4000 + s); n = (int)(s % 4 == 0 ? 0 : (s % 7)); monsters(5000 + s, n);
        px = 1 + (int)t_rand_n(w - 2); py = 1 + (int)t_rand_n(h - 2);
        g_party_x = (px << 16) | (int)(t_rand() & 0xffff); g_party_y = (py << 16) | (int)(t_rand() & 0xffff);
        if (s % 5 == 0) g_level_map[py * w + px] = 0;                          /* open cell under the party */
        cm = t_crc(0, g_level_map, sizeof g_level_map); ce = t_crc(0, g_monsters, 100 * 0x16); ch = t_crc(0, &g_level_header, sizeof g_level_header);
        g_rest_enclosed = 77;
        enc = rest_area_enclosed();
        for (a = 0; a < 5; a++) { g_level = areas[a]; g_rest_enclosed = 77; rest[a] = rest_blocked(); crc = t_crc_long(crc, rest[a] * 4 + g_rest_enclosed); lastr = g_rest_enclosed; (void)lastr; }
        cm2 = t_crc(0, g_level_map, sizeof g_level_map); ce2 = t_crc(0, g_monsters, 100 * 0x16); ch2 = t_crc(0, &g_level_header, sizeof g_level_header);
        if (cm != cm2 || ce != ce2 || ch != ch2) bad++;
        g_level = 0; g_rest_enclosed = 77; r1 = rest_blocked(); r2 = g_rest_enclosed;
        t_line("view.s%d room=%dx%d ent=%d party=%d,%d enclosed=%d rest(area 0,5,0xb,0x1d,-1)=%d,%d,%d,%d,%d flag=%d", s, w, h, n, px, py, enc, rest[0], rest[1], rest[2], rest[3], rest[4], r2);
        if (r1 != rest[0]) bad++;                                            /* repeatable */
    }
    t_line("view.crc %08lx", crc);

    /* the rounded mode (g_opt_step_movement): eight fixed steps instead of 360 rays */
    g_opt_step_movement = 1;
    for (s = 0; s < 6; s++) {
        int px, py; room(4100 + s); monsters(4200 + s, (int)(s % 3));
        px = 1 + (int)t_rand_n(w - 2); py = 1 + (int)t_rand_n(h - 2); g_party_x = (px << 16) | 0x8000; g_party_y = (py << 16) | 0x8000;
        g_rest_enclosed = 77; g_level = 0; r1 = rest_area_enclosed(); r2 = rest_blocked();
        t_line("view.r%d room=%dx%d party=%d,%d enclosed=%d rest=%d flag=%d", s, w, h, px, py, r1, r2, g_rest_enclosed);
    }
    g_opt_step_movement = 0;

    /* the area rules before any map access: area 0x1d with the party past row 0x41; area 0xb inside its box */
    room(4300); monsters(4301, 0);
    g_level = 0x1d; g_party_y = 5 << 16;                                  /* (the test is on the column cell, g_party_x) */
    for (k = 0x40; k < 0x44; k++) { g_party_x = k << 16; g_rest_enclosed = 77; r1 = rest_blocked(); t_line("rest area 0x1d x=0x%x -> %d flag=%d", k, r1, g_rest_enclosed); }
    g_level = 0xb;
    for (k = 3; k < 9; k++) for (n = 6; n < 13; n += 3) {
        g_party_x = k << 16; g_party_y = n << 16; g_rest_enclosed = 77; r1 = rest_blocked(); t_line("rest area 0xb x=%d y=%d -> %d flag=%d", k, n, r1, g_rest_enclosed);
    }

    /* save_update_fixture_flag: object entry at the party cell: type 6, flag 4 in the int at +1, payload byte at +6 */
    for (s = 0; s < 1; s++) {
        int t, f, p6, x, y, in; unsigned long c = 0; int hit = 0;
        room(4400 + s);                                                           /* only for a defined level header */
        for (y = 0; y < h + 2; y += 3) for (x = 0; x < w + 2; x += 5) for (t = 0; t < 8; t++) for (f = 0; f < 2; f++) for (p6 = 0; p6 < 2; p6++) for (in = 0; in < 2; in++) {
            unsigned char *e = lists[x % 40][0]; int col = x % 40;
            memset(e, 0, 10 * 8);
            e[0] = (unsigned char)t; *(int *)(e + 1) = f ? 4 : 0; e[4] = (unsigned char)(y + (in ? 0 : 1)); e[6] = (unsigned char)(p6 ? 3 : 0); e[1] |= 0x10;   /* 0x10: the list goes on */
            e[10] = 0; *(int *)(e + 11) = 0;                                          /* terminator */
            P32_SET(g_level_col_wall_objects[col], e); g_level_header.width = (short)(x + 3); g_level_header.height = (short)(y + 3);   /* the cell is inside the map */
            g_party_x = (col << 16) | 0x1234; g_party_y = (y << 16) | 0x4321;
            g_view_spin = 55; save_update_fixture_flag(); c = t_crc_long(c, g_view_spin); hit += g_view_spin == 1;
            if (g_view_spin != 0 && g_view_spin != 1) bad++;
            P32_SET(g_level_col_wall_objects[col], 0);
        }
        t_line("lectern crc=%08lx hits=%d", c, hit);
    }
    /* outside the map and with no list: flag 0 */
    g_level_header.width = 5; g_level_header.height = 5; g_party_x = 6 << 16; g_party_y = 1 << 16; g_view_spin = 9; save_update_fixture_flag(); t_check("lectern outside the map", g_view_spin, 0);
    g_party_x = 1 << 16; P32_SET(g_level_col_wall_objects[1], 0); P32_SET(g_level_col_doors[1], 0); g_view_spin = 9; save_update_fixture_flag(); t_check("lectern no list", g_view_spin, 0);
    memcpy(g_sintab_block_a_part, saved, 100);
    t_check("property failures", bad, 0);
    return t_done();
}
