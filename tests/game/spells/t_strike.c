/* The damage spell rules alone, CODE.2 (lane 4.U1, docs/REFACTOR.md 6.5; modular-only: the functions are made in phase
   4): src/game/spells/strike.c with nothing of the UI linked (no sound, no frame).  The game callees are fakes logging
   into the case's line: rng_next is the generator (seeded per case), move_step_vector the step of the heading, the
   party's area (move_point_near_party), the door state, the hostility test, the monster damage and the record removal
   (the records behind it move down, as missile_remove does).  Seeded cases as spl2's (a 30 x 28 map, a tenth of the
   cells walls and a twelfth doors, six monsters around the party, random type tables), kept inside the map and the
   missile table (spl2 covers B200 / B204).  Per family the first cases' lines and a CRC of all (log, monsters,
   missile table and count).  Expected file from the modular build (no original; the spell functions are certified by
   spl2, whose expected file did not change with the split).  Lane 4.V6: the rules return each monster struck and the
   driver deals it as the UI side does (deal: the fake combat_damage_monster), so the log is the one of before. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world.h"
#include "c2strike.h"
#include "t.h"
/* covers: spell_ray_fan_begin spell_ray_fan_next spell_missiles_remove_kind spell_flame_strike_hit spell_death_spell_begin spell_death_spell_next */
extern unsigned char g_monsters[2200];
extern P32T(char) g_monster_types;
extern unsigned short g_level_map[16384];
extern unsigned char g_missiles[150 * 0x16];
extern int g_party_x, g_party_y, g_party_facing, g_missile_count;

static char flog[8000], ftmp[80];
static void lg(void) { if (strlen(flog) + strlen(ftmp) < sizeof flog - 2) strcat(flog, ftmp); }
static int near_left, door_open_ret, hostile_mask, dice_ret;
static int mon_idx(void *m) { int d = (int)((char *)m - (char *)g_monsters); return d >= 0 && d < 2200 ? d / 0x16 : -1; }
static unsigned char mtypes[0x60 * 0x45];
static int def_idx(void *m) { int d = (int)((char *)m - (char *)mtypes); return d >= 0 && d < (int)sizeof mtypes ? d / 0x45 : -1; }
int dice_roll(int n, int sides, int add, int bonus) { sprintf(ftmp, " d(%d,%d,%d,%d)=%d", n, sides, add, bonus, dice_ret); lg(); return dice_ret; }
void combat_damage_monster(void *m, void *def, int ctx, int dmg, int mode) { sprintf(ftmp, " dmgmon(%d,t%d,%d,%d,%d)", mon_idx(m), def_idx(def), ctx, dmg, mode); lg(); }
int mon_type_is_hostile(int t) { int r = (hostile_mask >> (t & 31)) & 1; sprintf(ftmp, " host(%x)=%d", t, r); lg(); return r; }
int move_point_near_party(unsigned y, unsigned x) { int r = near_left > 0; (void)y; (void)x; if (r) near_left--; sprintf(ftmp, " near=%d", r); lg(); return r; }
unsigned short level_door_open_state(int pos) { sprintf(ftmp, " door(%d)=%d", pos, door_open_ret); lg(); return (unsigned short)door_open_ret; }
void move_step_vector(int *dx, int *dy, int len, int heading)
{
    static const int C[8] = { 0x10000, 0xb505, 0, -0xb505, -0x10000, -0xb505, 0, 0xb505 };
    int o = heading / 45 % 8;
    *dx = (int)((long)C[o] * (len >> 8) >> 8); *dy = (int)((long)C[(o + 6) % 8] * (len >> 8) >> 8);
    sprintf(ftmp, " step(%d)", heading); lg();
}
void missile_remove(int i)
{
    sprintf(ftmp, " remove(%d)", i); lg();
    memmove(g_missiles + i * 0x16, g_missiles + (i + 1) * 0x16, (unsigned)((g_missile_count - i - 1) * 0x16)); g_missile_count--;
}
static unsigned char *mrec(int i) { return g_monsters + i * 0x16; }
static void world_fixture(void)
{
    int k;
    for (k = 0; k < (int)sizeof mtypes; k++) mtypes[k] = (unsigned char)t_rand();
    for (k = 0; k < 0x60; k++) { *(int *)(mtypes + k * 0x45 + 0x31) = (int)t_rand(); *(int *)(mtypes + k * 0x45 + 0x32) = (int)t_rand(); }
    P32_SET(g_monster_types, (char *)mtypes);
    memset(&g_level_header, 0, sizeof g_level_header);
    g_level_header.width = 30; g_level_header.height = 28; g_level_header.n_monsters = 6;
    memset(g_monsters, 0, sizeof g_monsters); memset(g_missiles, 0, sizeof g_missiles);
    for (k = 0; k < 30 * 28; k++) g_level_map[k] = (unsigned short)(t_rand_n(10) == 0 ? 0x80 + 1 : t_rand_n(12) == 0 ? 0x80 : 0);
    flog[0] = 0;
}
/* what the UI side does with a monster a rule struck (cast.c, lane 4.V6): the damage, through combat_damage_monster */
static void deal(const struct spell_hit *h)
{
    unsigned char *m = mrec(h->monster);
    combat_damage_monster(m, mtypes + *(unsigned short *)(m + 14) * 0x45, h->monster, h->damage, 0);
}
static int fire(int a0, int a1, int range, int dmg, int mask, int mark, int kind, int px, int py)
{
    struct ray_fan rf; struct spell_hit h; int r;
    spell_ray_fan_begin(&rf, a0, a1, range, dmg, mask, mark, kind, px, py);
    while ((r = spell_ray_fan_next(&rf, &h)) == RAYS_HIT) deal(&h);
    return r == RAYS_DONE;
}
static unsigned long state(unsigned long c)
{
    return t_crc(t_crc_long(t_crc(t_crc(c, g_monsters, sizeof g_monsters), g_missiles, sizeof g_missiles), g_missile_count), flog, (unsigned)strlen(flog));
}

int main(void)
{
    int n, e, k; unsigned long cc;
    /* ---- the rays: kinds 8, 0, 9, 0xb, 3; one to five rays, ranges 0..6; one origin in 25 off the map */
    cc = 0; t_seed(4101);
    for (n = 0; n < 400; n++) {
        static const int KD[] = { 8, 0, 9, 0xb, 3 };
        int a0 = (int)t_rand_n(720) - 360, a1 = a0 + (int)t_rand_n(5), range = (int)t_rand_n(7), dmg = (int)t_rand_n(30), mask = (int)t_rand(), mark = (int)t_rand_n(2), kind = KD[t_rand_n(5)], px, py, r;
        world_fixture(); g_missile_count = (int)t_rand_n(3); g_party_facing = (int)t_rand_n(360);
        px = (int)(t_rand_n(16) + 7) << 16 | (int)t_rand_n(0x10000); py = (int)(t_rand_n(14) + 7) << 16 | (int)t_rand_n(0x10000); if (t_rand_n(25) == 0) px = 40 << 16;
        for (e = 0; e < 6; e++) { unsigned char *m = mrec(e); *(unsigned short *)(m + 12) = (unsigned short)((py >> 16) * 30 + (px >> 16) + (int)t_rand_n(5) - 2 + 30 * ((int)t_rand_n(5) - 2)); *(unsigned short *)(m + 14) = (unsigned short)(t_rand_n(3) ? t_rand_n(0x60) : 8);
            *(int *)(m + 8) = (t_rand_n(4) ? 0 : 0x2000000) | (t_rand_n(5) ? 0x10000000 : 0); *(short *)(m + 18) = (short)(t_rand_n(5) ? 1 + (int)t_rand_n(12) : 0); }
        near_left = (int)t_rand_n(3); door_open_ret = (int)t_rand_n(2); srand(n);
        r = fire(a0, a1, range, dmg, mask, mark, kind, px, py);
        k = g_missile_count; if (r) spell_missiles_remove_kind(kind);
        cc = state(t_crc_long(cc, r));
        if (n < 6) t_line("ray.s%d a=%d..%d range=%d mark=%d kind=%d fired=%d records=%d left=%d%s", n, a0, a1, range, mark, kind, r, k, g_missile_count, flog);
    }
    t_line("ray.crc=%08lx", cc);
    /* ---- Flame Strike: the record behind the count, the damage unless immune */
    cc = 0; t_seed(4102);
    for (n = 0; n < 300; n++) {
        int mi = (int)t_rand_n(6);
        world_fixture(); memset(g_missiles, 0x11, sizeof g_missiles);
        for (e = 0; e < 6; e++) { unsigned char *m = mrec(e); *(int *)m = (int)t_rand(); *(int *)(m + 4) = (int)t_rand(); *(unsigned short *)(m + 12) = (unsigned short)t_rand_n(900); *(unsigned short *)(m + 14) = (unsigned short)t_rand_n(0x60); *(short *)(m + 18) = 5; }
        g_missile_count = (int)t_rand_n(8); dice_ret = 6 + (int)t_rand_n(43);
        { struct spell_hit h; if (spell_flame_strike_hit(mi, &h)) deal(&h); }
        cc = state(cc);
        if (n < 6) t_line("flame.s%d mi=%d count=%d%s", n, mi, g_missile_count, flog);
    }
    t_line("flame.crc=%08lx", cc);
    /* ---- Death Spell: kills 0..12 on the 2x2 cells ending at the party's cell (a fifth of the cases in a map corner) */
    cc = 0; t_seed(4103);
    for (n = 0; n < 500; n++) {
        int col, row, x0, y0, kills;
        world_fixture();
        col = (int)t_rand_n(30); row = (int)t_rand_n(28); if (n % 5 == 0) { col = (int)t_rand_n(2) ? 0 : 29; row = (int)t_rand_n(2) ? 0 : 27; }
        g_party_x = col << 16 | (int)t_rand_n(0x10000); g_party_y = row << 16 | (int)t_rand_n(0x10000); x0 = col - 1; y0 = row - 1; hostile_mask = (int)t_rand() | (int)t_rand();
        for (e = 0; e < 6; e++) { unsigned char *m = mrec(e); int cx = x0 + (int)t_rand_n(3), cy = y0 + (int)t_rand_n(3); *(unsigned short *)(m + 12) = (unsigned short)(cy * 30 + cx); *(unsigned short *)(m + 14) = (unsigned short)(t_rand_n(5) ? t_rand_n(32) : 8);
            m[11] = (unsigned char)(t_rand_n(5) == 0 ? 2 : 0); *(short *)(m + 18) = (short)(1 + t_rand_n(20)); }
        kills = n % 11 == 0 ? 0 : (int)t_rand_n(13);
        { struct death_spell ds; struct spell_hit h; spell_death_spell_begin(&ds, kills); while (spell_death_spell_next(&ds, &h)) deal(&h); }
        cc = state(cc);
        if (n < 6) t_line("death.s%d col=%d row=%d kills=%d%s", n, col, row, kills, flog);
    }
    t_line("death.crc=%08lx", cc);
    return t_done();
}
