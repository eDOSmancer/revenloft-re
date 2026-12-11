/* Fix test (phase 6, docs/fixes.md FIX_B1122), CODE.2: the dice of the monster code do not depend on the clock.  The
   original reseeds the game's generator from the BIOS tick on entry to and exit from mon_think (src/game/monster/monster.c),
   from the tick counter in combat_monster_strike (src/game/combat/combrule.c) and in mon_respawn_random_cell
   (src/game/combat/combat.c); with FIX_B1122 none of them reads a clock.  The real objects (dice: src/core/dice.c; the
   tick seeding rng_seed_from_ticks and its drawing twin: src/engine/gfx/draw.c); the clocks are fakes that count their
   reads and either stand still (frozen) or advance by 37 at every read (moving).  The same 300 monster decisions, 300
   attacks and 40 respawns from the same seed, once with each clock: the results and the generator's position must be
   the same (6.C test 2).  Expected values written by hand (tests/expected-fix/code2/fx1122m.txt): properties only
   (the same outcomes; no clock read; the dice were drawn; another seed gives other outcomes), and the drawing twin of the
   tick seeding: rng_draw_seed_from_ticks(7) returns 7 and seeds the drawing generator only (its next value is the first
   value of the generator after seed 7, 19564); with 0 it takes the BIOS tick's low word. */
#include <stdio.h>
#include <string.h>
#include "fixes.h"
#include "records.h"
#include "world.h"
#include "c2rules.h"
#include "t.h"
extern void mon_think(struct monster *, int, int);
extern int mon_respawn_random_cell(int);
extern unsigned short rng_draw_seed_from_ticks(unsigned short);
extern void rng_draw_seed(unsigned);
extern int rng_draw_next(void);
extern struct party_member g_party[4];
extern struct monster g_monsters[100];
extern unsigned short g_level_map[128 * 128];
extern P32S(monster_type) g_monster_types;
extern unsigned char g_monster_target_by_dir[10];
extern int g_party_x, g_party_y, g_party_facing, g_snd_base_monster;

static int moving; static unsigned tick, reads;
static unsigned clock_read(void) { reads++; if (moving) tick += 37; return tick; }
unsigned clock_ticks(void) { return clock_read(); }
int clock_boot_ticks(void) { return (int)clock_read(); }
int pf_boot_ticks(void) { return (int)clock_read(); }
unsigned pf_ticks(void) { return clock_read(); }
int party_find_npc(char *s) { (void)s; return -1; }
short move_can_stand_at(int x, int y, int who) { (void)x; (void)y; (void)who; return 1; }

static struct monster_type types[48];
static void setup(void)
{
    int i;
    memset(types, 0, sizeof types);
    for (i = 0; i < 48; i++) {
        types[i].frames = (unsigned char)(2 + i % 5); types[i].wait = (short)(3 + i % 4); types[i].hit_dice = (unsigned char)(i % 6);
        types[i].attack_count = (unsigned char)(1 + i % 3); types[i].attack_sides = (unsigned char)(4 + i % 6); types[i].attack_add = (unsigned char)(i % 3);
        types[i].to_hit = (unsigned char)(i % 10);
    }
    P32_SET(g_monster_types, types); g_snd_base_monster = 1000;
    g_level_header.width = 64; g_level_header.height = 48; g_level_header.n_monsters = 4; g_level_header.sky_set = 0;
    memset(g_level_map, 0, 64 * 48 * 2);
    memset(g_party, 0, sizeof g_party);
    for (i = 0; i < 4; i++) { strcpy(g_party[i].name, "MEMBER"); g_party[i].status = 0; }
    { static const unsigned char by_dir[10] = { 4, 5, 6, 7, 4, 5, 6, 7, 0, 1 }; memcpy(g_monster_target_by_dir, by_dir, 10); }
}

/* one run: N decisions, N attacks, 40 respawns from the game seed `seed`; returns a CRC of every outcome and the
   generator's next value */
static unsigned long run(unsigned seed, int mov, int *distinct)
{
    int i, r, seen = 0; unsigned long crc = 0; struct monster m; struct monster_blow blow;
    moving = mov; tick = 1000; t_seed(4711); srand(seed); setup();
    g_party_x = (40 << 16) | 0x8000; g_party_y = (30 << 16) | 0x8000; g_party_facing = 0;
    for (i = 0; i < 300; i++) {
        memset(&m, 0, sizeof m);
        m.col = ((40 + (int)t_rand_n(25) - 12) << 16) | (int)t_rand_n(0x10000); m.row = ((30 + (int)t_rand_n(25) - 12) << 16) | (int)t_rand_n(0x10000);
        m.type = (unsigned short)(1 + t_rand_n(7)); m.face = t_rand_n(8); m.ai = t_rand_n(3); m.top = t_rand_n(2) ? 0 : t_rand_n(3);
        m.cell = (unsigned short)t_rand_n(64 * 48);
        mon_think(&m, 3, (int)t_rand_n(2));
        crc = t_crc(crc, &m, sizeof m);
    }
    for (i = 0; i < 300; i++) {
        memset(&m, 0, sizeof m); memset(&blow, 0, sizeof blow);
        m.col = g_party_x + (int)t_rand_n(0x20000) - 0x10000; m.row = g_party_y + (int)t_rand_n(0x20000) - 0x10000;
        m.type = (unsigned short)(1 + t_rand_n(7)); m.face = t_rand_n(8); g_party_facing = 45 * (int)t_rand_n(8);
        r = combat_monster_strike(&m, &types[m.type], &blow);
        seen |= 1 << r;
        crc = t_crc_long(crc, r); crc = t_crc(crc, &blow, sizeof blow);
    }
    for (i = 0; i < 40; i++) {
        memset(g_monsters, 0, 4 * sizeof g_monsters[0]);
        crc = t_crc_long(crc, mon_respawn_random_cell(i & 3)); crc = t_crc(crc, g_monsters, 4 * sizeof g_monsters[0]);
    }
    crc = t_crc_long(crc, rand());
    for (i = 0, *distinct = 0; i < 8; i++) *distinct += (seen >> i) & 1;
    return crc;
}

int main(void)
{
    unsigned long frozen, mov, other; int d1, d2, d3, k, r; unsigned v;
    t_check("fix.B1122 switch on", FIX_B1122, 1);
    t_stub_counting = 1;
    reads = 0; frozen = run(1234, 0, &d1); t_check("frozen tick: clock reads by the dice", (long)reads, 0);
    reads = 0; mov = run(1234, 1, &d2); t_check("moving tick: clock reads by the dice", (long)reads, 0);
    t_check("frozen and moving tick give the same dice", frozen == mov, 1);
    t_check("the attacks had more than one outcome", d1 > 1 && d1 == d2, 1);
    other = run(4321, 1, &d3);
    t_check("another seed gives other dice", other != frozen, 1);
    srand(1234); k = rand(); srand(1234); run(1234, 0, &d3);
    t_check("the dice drew from the game generator", rand() != k, 1);
    /* the drawing twin of the tick seeding (src/engine/gfx/draw.c) */
    srand(99); k = rand(); srand(99);
    v = rng_draw_seed_from_ticks(7); r = rng_draw_next();
    t_line("draw seed 7: returns %u, drawing next %d, game next is a fresh seed 99's: %d", v, r, rand() == k);
    moving = 0; tick = 0x12345; reads = 0;
    v = rng_draw_seed_from_ticks(0); rng_draw_seed(0x2345); k = rng_draw_next(); rng_draw_seed_from_ticks(0); r = rng_draw_next();
    t_line("draw seed 0: returns %04x (the tick's low word), clock reads %u, seeds the drawing generator with it: %d", v, reads, r == k);
    return t_done();
}
