/* Fix test (phase 6, docs/fixes.md FIX_B200, FIX_B201, FIX_B204), CODE.2: the rays of a damage spell fan
   (src/game/spells/strike.c, spell_ray_fan_next) with the fakes of t_strike (the step of a heading, the party's area,
   the door state, the record removal).  One case per switch, chosen by the argument:
     b200  the missile table holds 148 records and a ray crosses six open cells: the original appends a record per cell
           (154: four behind the 150-record table, over g_party_x / g_party_y ...); with FIX_B200 the table stops at 150
           and the party position behind it keeps its value.
     b201  two monsters in the level, a third record (behind the count) hunting in the ray's cell: the original's loop
           `monster <= n_monsters` strikes it; with FIX_B201 only monsters 0 .. n_monsters - 1 are looked at.
     b204  a ray from column 0 heading west (left of the map): the original takes the negative column as a cell
           (in row 0 the cells -1, -2: the map words ahead of g_level_map, and a record each); with FIX_B204 positions
           left of / above the map are outside it, as those right of / below it are: no record.
   Expected values written by hand (tests/expected-fix/). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fixes.h"
#include "world.h"
#include "c2strike.h"
#include "t.h"
extern unsigned char g_monsters[2200];
extern P32T(char) g_monster_types;
extern unsigned short g_level_map[16384];
extern unsigned char g_missiles[150 * 0x16];
extern int g_party_x, g_party_y, g_party_facing, g_missile_count;

static unsigned char mtypes[0x60 * 0x45];
int move_point_near_party(unsigned y, unsigned x) { (void)y; (void)x; return 0; }
unsigned short level_door_open_state(int pos) { (void)pos; return 0; }
void move_step_vector(int *dx, int *dy, int len, int heading)
{
    static const int C[8] = { 0x10000, 0xb505, 0, -0xb505, -0x10000, -0xb505, 0, 0xb505 };
    int o = heading / 45 % 8;
    *dx = (int)((long)C[o] * (len >> 8) >> 8); *dy = (int)((long)C[(o + 6) % 8] * (len >> 8) >> 8);
}
void missile_remove(int i) { (void)i; }
static unsigned char *mrec(int i) { return g_monsters + i * 0x16; }
static void level(int n_monsters)
{
    memset(mtypes, 0, sizeof mtypes); P32_SET(g_monster_types, (char *)mtypes);
    memset(&g_level_header, 0, sizeof g_level_header);
    g_level_header.width = 30; g_level_header.height = 28; g_level_header.n_monsters = (short)n_monsters;
    memset(g_monsters, 0, sizeof g_monsters); memset(g_missiles, 0, sizeof g_missiles);
    memset(g_level_map, 0, 30 * 28 * 2);
    g_missile_count = 0; g_party_facing = 0;
}
/* fires one ray of `range` steps at angle 0 (the party facing) from (x, y), cells not marked; returns the monsters
   struck, one decimal digit each */
static void fire(int range, int x, int y, char *struck)
{
    struct ray_fan rf; struct spell_hit h; int r, n = 0;
    spell_ray_fan_begin(&rf, 0, 0, range, 5, 0, 0, 3, x, y);
    while ((r = spell_ray_fan_next(&rf, &h)) == RAYS_HIT) if (n < 9) struck[n++] = (char)('0' + h.monster);
    struck[n] = 0;
    t_check("ray result (0 done, 2 off the map)", r, RAYS_DONE);
}

int main(int argc, char **argv)
{
    char struck[10]; const char *c = argc > 1 ? argv[1] : "";
    if (!strcmp(c, "b200")) {
        t_check("fix.B200 switch on", FIX_B200, 1);
        level(0); g_party_facing = 0;
        g_missile_count = 148; g_party_x = 0x12345678; g_party_y = 0x23456789;
        fire(5, 5 << 16 | 0x8000, 10 << 16 | 0x8000, struck);
        t_check("records after six cells (table of 150)", g_missile_count, 150);
        t_check("g_party_x behind the table unchanged", g_party_x == 0x12345678, 1);
        t_check("g_party_y behind the table unchanged", g_party_y == 0x23456789, 1);
    } else if (!strcmp(c, "b201")) {
        unsigned char *m; int k;
        t_check("fix.B201 switch on", FIX_B201, 1);
        level(2);
        for (k = 0; k < 3; k++) {          /* 0, 1 far away; 2 (behind the count) in the second cell the ray enters */
            m = mrec(k); *(unsigned short *)(m + 12) = (unsigned short)(k < 2 ? 27 * 30 + 29 - k : 10 * 30 + 7);
            *(int *)(m + 8) = 0x10000000; *(short *)(m + 18) = 9;
        }
        fire(3, 5 << 16 | 0x8000, 10 << 16 | 0x8000, struck);
        t_line("monsters struck: [%s]", struck);
        t_check("records", g_missile_count, 4);
    } else if (!strcmp(c, "b204")) {
        t_check("fix.B204 switch on", FIX_B204, 1);
        level(0); g_party_facing = 180;      /* heading 180: west, the column decreases; row 0: cells -1, -2 */
        fire(4, 0x8000, 0x8000, struck);
        t_check("records (every step left of the map)", g_missile_count, 0);
    } else t_line("unknown case %s", c);
    return t_done();
}
