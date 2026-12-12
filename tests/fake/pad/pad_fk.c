/* Helpers of the game pad's tests (FIX_B1131; lane 6.H: docs/fixes.md B1131; tests/fixes.txt fx1131m, fx1131a), linked
   into those relinked programs only (native builds: the switch's code exists there).  The pad is include/pf_pad.h's
   reader, defined here (the fake backend replaces src/platform/dos/irq.c, which defines it to 0 in a native build):
   0 (no pad support) or fk_pd_reader, which serves the path's input of the step it is called in - the main loop calls
   it once per world step, right after the mouse look (src/app/code2/main.c).

   Movement (tests/integ/padmove1.txt).  From one saved state (fk_pd_save) the real main loop (`frames N`) runs along
   paths that differ only in where the input of each step comes from:
     path 1  the pad: the sticks' values of the program below (pure axes: the left stick ahead / back or sideways, the
             right stick turning)
     path 2  no pad, the mouse look: the reader, called where the mouse look was just read, puts the values the stick's
             deflection stands for into the movement globals as mouse_poll_move_input would (forward = ly * 120 / 1024,
             turn = rx * 160 / 1024, strafe = lx * 160 / 1024) and answers "no pad"
     path 3  a pad present and idle (the sticks in the centre, no button)
     path 4  no pad support at all (pf_pad_read 0)
     path 5  step movement, the pad: the sticks held over several steps (each acts once, at its edge)
     path 6  step movement, the mouse look: a value at the steps where the stick's edge is, nothing else
   Per step the reader records the party's pose (position, facing, the turn accumulator) and the CRC of the monsters;
   fk_pd_done compares the path's record with that of the path named: 2 with 1 and 6 with 5 - the same pose at every
   step; 4 with 3 - the same world after the path (map, header, monsters, fixtures, missiles, floor items, party,
   quest flags; path 4 has no reader, so no record per step).  The clock is put back with the state (the fake's
   virtual clock, the game clock and its marks), so the monsters run the same steps on every path.  Besides: path 1
   moves and turns the party; path 3 leaves it in place; path 5 moves by whole cells only (a blocked cell stays: at
   least one position must move) and turns exactly 90 degrees.  fk_pd_end ends the program: exit code 0x4d when
   every check held, 0x70 otherwise (manifest option verdict).

   Attack (tests/integ/padatk1.txt): fk_pa_* below.  Every function returns 0. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "script.h"
#include "fixes.h"
#include "pf_pad.h"
#include "p32.h"
#include "records.h"
#include "codes.h"
#include "world.h"
extern unsigned short g_level_map[128 * 128];
extern unsigned char g_monsters[2200], g_fixtures[9900], g_missiles[3300], g_floor_items[6600];
extern unsigned char g_party[0x920], g_quest_flags[32];
extern int g_missile_count;
extern int g_party_x, g_party_y, g_party_facing, g_turn_accum, g_move_forward, g_move_turn, g_move_strafe, g_view_spin;
extern int g_game_clock, g_clock_hour_mark, g_clock_effect_mark, g_effect_tick_phase, g_pad_move_state[3];
extern short g_move_vel[6];
extern unsigned char g_opt_step_movement;

int (*pf_pad_read)(struct pf_pad *pad) = 0;    /* include/pf_pad.h: the platform's reader (this test's) */

#define NT 9
static const struct { const char *name; void *p; unsigned n; } tb[NT] = {
    { "map", g_level_map, sizeof g_level_map }, { "header", &g_level_header, 0x2a4 }, { "monsters", g_monsters, 2200 },
    { "fixtures", g_fixtures, 9900 }, { "missiles", g_missiles, 3300 }, { "items", g_floor_items, 6600 },
    { "nmissiles", &g_missile_count, 4 }, { "party", g_party, 0x920 }, { "flags", g_quest_flags, 32 },
};
static int *const ints[] = { &g_party_x, &g_party_y, &g_party_facing, &g_turn_accum, &g_view_spin, &g_game_clock,
    &g_clock_hour_mark, &g_clock_effect_mark, &g_effect_tick_phase, &g_pad_move_state[0], &g_pad_move_state[1], &g_pad_move_state[2] };
#define NI ((int)(sizeof ints / sizeof ints[0]))
#define SAVED_BYTES (32768L + 0x2a4 + 2200 + 9900 + 3300 + 6600 + 4 + 0x920 + 32)
static unsigned char saved[SAVED_BYTES]; static int saved_int[NI]; static short saved_vel[6]; static unsigned long saved_clock;
static int failed;

static void restore(void)
{
    int k; unsigned char *s = saved;
    for (k = 0; k < NT; k++) { memcpy(tb[k].p, s, tb[k].n); s += tb[k].n; }
    for (k = 0; k < NI; k++) *ints[k] = saved_int[k];
    memcpy(g_move_vel, saved_vel, sizeof saved_vel);
    fk_clock = saved_clock;
}
extern int g_epad_off;
int fk_pd_save(void)
{
    int k; unsigned char *s = saved;
    g_epad_off = 1;                     /* lane 6.O: these fakes model the pad of the main loop and the inventory only - their
                                           readers step their programs at every read and press B when a program has ended,
                                           which the game's own waits (src/engine/input/events.c) must not read */
    for (k = 0; k < NT; k++) { memcpy(s, tb[k].p, tb[k].n); s += tb[k].n; }
    for (k = 0; k < NI; k++) saved_int[k] = *ints[k];
    memcpy(saved_vel, g_move_vel, sizeof saved_vel);
    saved_clock = fk_clock;
    return 0;
}
static unsigned long world_crc(void)
{
    unsigned long c = 0; int k;
    for (k = 0; k < NT; k++) c = fk_crc(c, tb[k].p, tb[k].n);
    return c;
}

/* the input per step: lx, ly, rx (the sticks; 1024 full) */
#define NS 12
static const int prog_walk[NS][3] = { { 0, -1024, 0 }, { 0, -1024, 0 }, { 0, -1024, 0 }, { 0, 0, 512 }, { 0, 0, 512 },
    { 0, -512, -1024 }, { 0, -512, -1024 }, { 1024, 0, 0 }, { 1024, 0, 0 }, { -600, 0, 0 }, { 0, 700, 0 }, { 0, 0, 0 } };
static const int prog_step[NS][3] = { { 0, -1024, 0 }, { 0, -1024, 0 }, { 0, -700, 0 }, { 0, 0, 0 }, { 1024, 0, 0 },
    { 1024, 0, 0 }, { 0, 0, 0 }, { 0, 0, 1024 }, { 0, 0, 900 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } };
/* path 6: the mouse look's values where path 5's sticks have their edge (forward, turn, strafe) */
static const int mouse_step[NS][3] = { { -120, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 160 },
    { 0, 0, 0 }, { 0, 0, 0 }, { 0, 160, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 }, { 0, 0, 0 } };
#define NR 64
struct rec { int x, y, f, acc; unsigned long mon; };
static struct rec tr[7][NR]; static int ntr[7]; static unsigned long wcrc[7];
static int mode, step, step_moved, step_paths;

static void record(void)
{
    if (step < NR) { struct rec *r = &tr[mode][step]; r->x = g_party_x; r->y = g_party_y; r->f = g_party_facing; r->acc = g_turn_accum; r->mon = fk_crc(0, g_monsters, 2200); }
}
static int fk_pd_reader(struct pf_pad *p)
{
    const int *s = step < NS ? (mode >= 5 ? prog_step[step] : prog_walk[step]) : 0;
    record();
    memset(p, 0, sizeof *p);
    p->forward = PF_PAD_FORWARD; p->turn = PF_PAD_TURN; p->strafe = PF_PAD_STRAFE; p->attack = PF_PAD_ATTACK;
    step++;
    switch (mode) {
    case 1: case 5:
        p->present = 1;
        if (s) { p->axis[PF_PAD_LX] = s[0]; p->axis[PF_PAD_LY] = s[1]; p->axis[PF_PAD_RX] = s[2]; }
        return 1;
    case 2:                                 /* the mouse look's values (the program's axes are pure: no dominant-axis rule) */
        if (s) {
            if (s[1]) g_move_forward += s[1] * 120 / 1024;
            if (s[2]) g_move_turn += s[2] * 160 / 1024;
            if (s[0]) g_move_strafe = s[0] * 160 / 1024;
        }
        return 0;
    case 6:
        if (step - 1 < NS) { g_move_forward += mouse_step[step - 1][0]; g_move_turn += mouse_step[step - 1][1]; if (mouse_step[step - 1][2]) g_move_strafe = mouse_step[step - 1][2]; }
        return 0;
    case 3:
        p->present = 1;
        return 1;
    }
    return 0;
}
/* fk_pd_path M: the saved state back, path M's input from the next main-loop step on */
int fk_pd_path(int m)
{
    restore();
    mode = m; step = 0;
    pf_pad_read = m == 4 ? 0 : fk_pd_reader;
    return 0;
}
/* fk_pd_done M REF: after path M (the main loop's steps since fk_pd_path M): its record against path REF's (0: none) */
int fk_pd_done(int m, int ref)
{
    int k, same = 1, n; struct rec *a = tr[m], *b = tr[ref]; char why[120];
    record();                               /* the pose after the last step */
    ntr[m] = step + 1 > NR ? NR : step + 1; wcrc[m] = world_crc();
    pf_pad_read = 0;
    fk_out("  path %d: %d steps; pose %06x %06x %3d (accumulator %d) from %06x %06x %3d; world %08lx", m, step, a[ntr[m] - 1].x, a[ntr[m] - 1].y,
           a[ntr[m] - 1].f, a[ntr[m] - 1].acc, a[0].x, a[0].y, a[0].f, wcrc[m]);
    why[0] = 0;
    if (ref) {
        if (m == 4) {                       /* no reader: no record per step; the world after the path */
            same = wcrc[4] == wcrc[3] && step == 0;
            if (!same) sprintf(why, "the world differs from path 3's");
        } else {
            n = ntr[m] < ntr[ref] ? ntr[m] : ntr[ref];
            if (ntr[m] != ntr[ref]) { same = 0; sprintf(why, "%d records, path %d %d", ntr[m], ref, ntr[ref]); }
            for (k = 0; k < n && same; k++)
                if (a[k].x != b[k].x || a[k].y != b[k].y || a[k].f != b[k].f || a[k].acc != b[k].acc
                    || (m == 3 && a[k].mon != b[k].mon)) { same = 0; sprintf(why, "step %d: %06x %06x %d %d against %06x %06x %d %d", k, a[k].x, a[k].y, a[k].f, a[k].acc, b[k].x, b[k].y, b[k].f, b[k].acc); }
        }
    }
    if (m == 1 && a[ntr[m] - 1].x == a[0].x && a[ntr[m] - 1].y == a[0].y) { same = 0; strcpy(why, "the party did not move"); }
    if (m == 1 && a[ntr[m] - 1].f == a[0].f) { same = 0; strcpy(why, "the party did not turn"); }
    if (m == 3 && (a[ntr[m] - 1].x != a[0].x || a[ntr[m] - 1].y != a[0].y || a[ntr[m] - 1].f != a[0].f)) { same = 0; strcpy(why, "the idle pad moved the party"); }
    if (m == 5) {                           /* whole cells only (a blocked one stays), exactly a quarter turn */
        int dx = a[ntr[m] - 1].x - a[0].x, dy = a[ntr[m] - 1].y - a[0].y, df = (a[0].f - a[ntr[m] - 1].f + 360) % 360;
        if ((dx && dx != 0x10000 && dx != -0x10000) || (dy && dy != 0x10000 && dy != -0x10000) || df != 90) { same = 0; sprintf(why, "step movement: moved %x %x, turned %d", dx, dy, df); }
        if (dx || dy) step_moved = 1;
        step_paths++;
    }
    fk_out("  path %d%s%s: %s%s%s", m, ref ? " against path " : "", ref ? (ref == 1 ? "1" : ref == 3 ? "3" : "5") : "",
           same ? "as expected" : "UNEXPECTED", why[0] ? ": " : "", why);
    if (!same) failed = 1;
    return 0;
}
int fk_pd_end(void)
{
    if (step_paths && !step_moved) { fk_out("  UNEXPECTED: step movement moved the party at no position"); failed = 1; }
    fk_out("  %s", failed ? "a check failed" : "every check held"); exit(failed ? 0x70 : 0x4d); return 0;
}

/* ------------------------------------------------------------------ Attack */
extern void move_step_vector(int *col_step, int *row_step, int dist, int ang);
/* the cell offset (dcol, drow) of `ahead` cells along the facing and `aside` cells to its right */
static void offset(int facing, int ahead, int aside, int *dcol, int *drow)
{
    int c1, r1, c2, r2;
    move_step_vector(&c1, &r1, 0x10000, facing);
    move_step_vector(&c2, &r2, 0x10000, (facing + 270) % 360);
    *dcol = (ahead * c1 + aside * c2 + 0x8000 * (ahead * c1 + aside * c2 >= 0 ? 1 : -1)) / 0x10000;
    *drow = (ahead * r1 + aside * r2 + 0x8000 * (ahead * r1 + aside * r2 >= 0 ? 1 : -1)) / 0x10000;
}
int fk_pa_probe(void)
{
    int f, a, s, dc, dr, c, r; char line[200]; int n;
    for (f = 0; f < 360; f += 90) {
        n = sprintf(line, "  probe facing %3d:", f);
        for (a = 1; a <= 4; a++) for (s = -1; s <= 1; s++) {
            offset(f, a, s, &dc, &dr); c = (g_party_x >> 16) + dc; r = (g_party_y >> 16) + dr;
            n += sprintf(line + n, " %04x", g_level_map[r * g_level_header.width + c]);
        }
        fk_out("%s", line);
    }
    return 0;
}
#define g_monsters_v ((struct monster *)g_monsters)    /* the tables, typed (records.h) */
#define g_party_v ((struct party_member *)g_party)
extern P32S(item_type) g_item_types;
extern P32S(monster_type) g_monster_types;
extern struct container_type g_container_types[62];
extern unsigned char g_clock_state_depth;
extern unsigned short g_view_draw_count[2];
extern struct draw_entry g_view_draw_list[2][400];
extern int g_draw_page;
extern int party_attack_all(void);
extern void world_render_unstepped(void), world_step_unrendered(void), gfx_page_show(int), party_expire_hand_timers(void);
static int it_sword = -1, it_twoh = -1, it_stone = -1, it_arrow = -1, it_quiver = -1, it_scroll = -1, mon_ix = -1;
#define IT_SPEAR    0x2e
#define IT_OIL      0x41                /* ITEM_FIERY_OIL */
#define IT_BOW      0x30
#define IT_SLING    0x31
#define IT_POTION   0x3f                /* healing: drunk on a click */
#define IT_WAND     0x4c                /* a charged wand: a direction picker that waits for the mouse */
#define IT_DOCUMENT 0x38                /* a document: a screen that waits */
#define IT_ENDING   0x79                /* the item that ends the game with the five relics */
#define IT_SPELLC   0x81                /* a spell item used up by one attack */
#define N_ITEMS     0x130

/* fk_pa_items: the item numbers of the cases, found in the game's tables (printed) */
int fk_pa_items(void)
{
    int k, cls, ct;
    for (k = 0; k < g_level_header.n_monsters && mon_ix < 0; k++) if (g_monsters_v[k].type < 0x22 && !g_monsters_v[k].absent) mon_ix = k;
    for (k = 0; k < N_ITEMS; k++) {
        cls = P32_GET(g_item_types)[k].cls;
        if (k == IT_SPEAR || k == IT_OIL || k == 0x2f || k == 0x57 || k == 0x59 || k == 0x5a || (k >= 0x7e && k <= 0x86)) continue;
        if (it_sword < 0 && cls == ITEM_CLASS_EDGED && P32_GET(g_item_types)[k].grip != ITEM_GRIP_TWO_HANDED && !P32_GET(g_item_types)[k].enchantment) it_sword = k;
        if (it_twoh < 0 && (cls == ITEM_CLASS_EDGED || cls == ITEM_CLASS_BLUNT) && P32_GET(g_item_types)[k].grip == ITEM_GRIP_TWO_HANDED) it_twoh = k;
        if (it_stone < 0 && cls == ITEM_CLASS_BULLET) it_stone = k;
        if (it_arrow < 0 && cls == ITEM_CLASS_ARROW) it_arrow = k;
        if (it_scroll < 0 && cls == ITEM_CLASS_SCROLL) it_scroll = k;
        if (it_quiver < 0 && cls == ITEM_CLASS_CONTAINER && strstr(P32_GET(g_item_types)[k].name, "QUIVER")) it_quiver = k;
    }
    ct = it_quiver >= 0 ? P32_GET(g_item_types)[it_quiver].sub : 0;
    fk_out("  items: sword %x %s, two-handed %x %s, stone %x %s, arrow %x %s, quiver %x %s (container %d: %d slots, kind %d), scroll %x, bow grip %d",
           it_sword, it_sword >= 0 ? P32_GET(g_item_types)[it_sword].name : "-", it_twoh, it_twoh >= 0 ? P32_GET(g_item_types)[it_twoh].name : "-",
           it_stone, it_stone >= 0 ? P32_GET(g_item_types)[it_stone].name : "-", it_arrow, it_arrow >= 0 ? P32_GET(g_item_types)[it_arrow].name : "-",
           it_quiver, it_quiver >= 0 ? P32_GET(g_item_types)[it_quiver].name : "-", ct, g_container_types[ct].capacity, g_container_types[ct].kind, it_scroll,
           P32_GET(g_item_types)[IT_BOW].grip);
    fk_out("  damage dice: arrow %dd%d+%d, stone %dd%d+%d, spear %dd%d+%d; the monster type %d: radius %x",
           P32_GET(g_item_types)[it_arrow].dmg_dice, P32_GET(g_item_types)[it_arrow].dmg_sides, P32_GET(g_item_types)[it_arrow].dmg_add,
           P32_GET(g_item_types)[it_stone].dmg_dice, P32_GET(g_item_types)[it_stone].dmg_sides, P32_GET(g_item_types)[it_stone].dmg_add,
           P32_GET(g_item_types)[IT_SPEAR].dmg_dice, P32_GET(g_item_types)[IT_SPEAR].dmg_sides, P32_GET(g_item_types)[IT_SPEAR].dmg_add, mon_ix < 0 ? -1 : g_monsters_v[mon_ix].type,
           mon_ix < 0 ? 0 : P32_GET(g_monster_types)[g_monsters_v[mon_ix].type].radius);
    fk_out("  items: spear %s, oil %s, bow %s, sling %s, potion %s, wand %s, document %s, ending %s, spell %s",
           P32_GET(g_item_types)[IT_SPEAR].name, P32_GET(g_item_types)[IT_OIL].name, P32_GET(g_item_types)[IT_BOW].name, P32_GET(g_item_types)[IT_SLING].name,
           P32_GET(g_item_types)[IT_POTION].name, P32_GET(g_item_types)[IT_WAND].name, P32_GET(g_item_types)[IT_DOCUMENT].name, P32_GET(g_item_types)[IT_ENDING].name, P32_GET(g_item_types)[IT_SPELLC].name);
    return 0;
}

/* the cases: per member the two hands (-1 empty, -2 the potion, codes below for the found items), the monster `ahead`
   cells ahead and `aside` to the right (ahead 0: none in view), with `hp`; flags: DUNGEON the level without sky,
   COOL member 0's hand 0 cooling down, DEAD0 / DEAD1 / PARA1 statuses, QUIVER / QEMPTY the quiver of member 0 with one arrow /
   empty; expected: the hands clicked (bit 2 * member + hand), the hands that must be empty afterwards (used up), and
   whether the monster must be hurt (hp lower or dead) after the missiles flew (1 yes, 0 no, -1 either; -2 an arrow - the
   game's ARROW has no damage dice, so missile_hit_monsters hurts nobody with it: the arrow must be the newest floor
   item, in flight, along the party's facing) */
enum { P = -2, SWORD = -3, TWOH = -4, STONE = -5, ARROW = -6, SCROLL = -7 };
#define DUNGEON 1
#define COOL    2
#define DEAD0   4
#define DEAD1   8
#define PARA1   16
#define QUIVER  32
#define QEMPTY  64
#define GONE01  128             /* members 0 and 1 gone (empty slots) */
#define BYSTAND 256             /* the monster made a type that is no hostile (0x22: talks) */
#define MAGE0   512             /* member 0 a mage */
#define WALL1   1024            /* after the view is drawn (the monster in the draw list on screen), the cell one ahead made
                                   a solid wall: a hostile visible but behind a wall on the line ahead */
struct pacase { const char *name; int hands[4][2], ahead, aside, hp, flags, clicked, emptied, hurt; };
static const struct pacase cases[] = {
    { "melee.reach",        { { SWORD, P }, { P, P }, { P, P }, { P, P } }, 1, 0, 1, 0, 0x01, 0, 1 },
    { "melee.out.of.reach", { { SWORD, P }, { P, P }, { P, P }, { P, P } }, 3, 0, 1, 0, 0, 0, 0 },
    { "fists.both",         { { -1, -1 }, { P, P }, { P, P }, { P, P } }, 1, 0, 50, 0, 0x03, 0, -1 },
    { "rear.one.handed",    { { P, P }, { P, P }, { SWORD, P }, { P, P } }, 1, 0, 1, DUNGEON, 0, 0, 0 },
    { "rear.two.handed",    { { P, P }, { P, P }, { TWOH, -1 }, { P, P } }, 1, 0, 1, DUNGEON, 0x10, 0, -1 },
    { "rear.front.dead",    { { P, P }, { P, P }, { SWORD, P }, { P, P } }, 1, 0, 1, DUNGEON | DEAD0 | DEAD1, 0, 0, 0 },
    { "rear.front.gone",    { { P, P }, { P, P }, { SWORD, P }, { P, P } }, 1, 0, 1, DUNGEON | GONE01, 0, 0, 0 },
    { "rear.fists.dead",    { { P, P }, { P, P }, { -1, -1 }, { P, P } }, 1, 0, 1, DUNGEON | DEAD0 | DEAD1, 0, 0, 0 },
    { "cooldown",           { { SWORD, P }, { P, P }, { P, P }, { P, P } }, 1, 0, 1, COOL, 0, 0, 0 },
    { "bow.arrow",          { { IT_BOW, -1 }, { P, P }, { P, P }, { P, P } }, 3, 0, 1, QUIVER, 0x01, 0, -2 },
    { "bow.no.arrow",       { { IT_BOW, -1 }, { P, P }, { P, P }, { P, P } }, 3, 0, 1, QEMPTY, 0, 0, 0 },
    { "bow.beside",         { { IT_BOW, -1 }, { P, P }, { P, P }, { P, P } }, 3, 1, 1, QUIVER, 0, 0, 0 },
    { "sling.stone",        { { IT_SLING, STONE }, { P, P }, { P, P }, { P, P } }, 3, 0, 1, 0, 0x01, 0x02, 1 },
    { "sling2.ahead",       { { 0x5b, STONE }, { P, P }, { P, P }, { P, P } }, 3, 0, 1, 0, 0x01, 0x02, 1 },
    { "sling2.beside",      { { 0x5b, STONE }, { P, P }, { P, P }, { P, P } }, 3, 1, 1, 0, 0, 0, 0 },
    { "sling.stone.first",  { { STONE, IT_SLING }, { P, P }, { P, P }, { P, P } }, 3, 0, 1, 0, 0x02, 0x01, 1 },
    { "thrown.ahead",       { { IT_SPEAR, P }, { P, P }, { P, P }, { P, P } }, 2, 0, 1, 0, 0x01, 0x01, 1 },
    { "thrown.beside",      { { IT_SPEAR, P }, { P, P }, { P, P }, { P, P } }, 3, 1, 1, 0, 0, 0, 0 },
    { "thrown.behind.wall", { { IT_SPEAR, P }, { P, P }, { P, P }, { P, P } }, 2, 0, 1, WALL1, 0, 0, 0 },
    { "thrown.none",        { { IT_SPEAR, P }, { P, P }, { P, P }, { P, P } }, 0, 0, 1, 0, 0, 0, 0 },
    { "stone.loose",        { { STONE, P }, { P, P }, { P, P }, { P, P } }, 2, 0, 1, 0, 0x01, 0x01, 1 },
    { "arrow.loose",        { { ARROW, P }, { P, P }, { P, P }, { P, P } }, 2, 0, 1, 0, 0x01, 0x01, -2 },
    { "oil",                { { IT_OIL, P }, { P, P }, { P, P }, { P, P } }, 2, 0, 1, 0, 0x01, 0x01, 1 },
    { "oil.near",           { { IT_OIL, P }, { P, P }, { P, P }, { P, P } }, 1, 0, 1, 0, 0x01, 0x01, 1 },
    { "never",              { { P, IT_WAND }, { IT_DOCUMENT, IT_ENDING }, { SCROLL, P }, { P, P } }, 1, 0, 1, 0, 0, 0, 0 },
    { "dead.paralysed",     { { SWORD, P }, { SWORD, P }, { P, P }, { P, P } }, 1, 0, 1, DEAD0 | PARA1, 0, 0, 0 },
    { "dead.fists",         { { -1, -1 }, { P, P }, { P, P }, { P, P } }, 1, 0, 1, DEAD0, 0, 0, 0 },
    { "two.weapons",        { { SWORD, SWORD }, { P, P }, { P, P }, { P, P } }, 1, 0, 200, 0, 0x01, 0, 1 },
    { "scroll.mage",        { { SCROLL, P }, { P, P }, { P, P }, { P, P } }, 1, 0, 1, MAGE0, 0, 0, 0 },
    { "bystander.ahead",    { { IT_SPEAR, P }, { P, P }, { P, P }, { P, P } }, 2, 0, 1, BYSTAND, 0, 0, 0 },
    { "two.handed",         { { TWOH, -1 }, { P, P }, { P, P }, { P, P } }, 1, 0, 1, 0, 0x01, 0, 1 },
    { "spell.reach",        { { IT_SPELLC, P }, { P, P }, { P, P }, { P, P } }, 1, 0, 1, 0, 0x01, 0x01, -1 },
    { "spell.far",          { { IT_SPELLC, P }, { P, P }, { P, P }, { P, P } }, 3, 0, 1, 0, 0, 0, 0 },
    { "two.members",        { { SWORD, P }, { SWORD, P }, { P, P }, { P, P } }, 1, 0, 200, 0, 0x05, 0, 1 },
};
#define NCASES ((int)(sizeof cases / sizeof cases[0]))
static int item_of(int code) { return code == P ? IT_POTION : code == SWORD ? it_sword : code == TWOH ? it_twoh : code == STONE ? it_stone : code == ARROW ? it_arrow : code == SCROLL ? it_scroll : code; }
static int in_view(int mon)
{
    int k;
    for (k = 0; k < g_view_draw_count[g_draw_page ^ 1]; k++) if (g_view_draw_list[g_draw_page ^ 1][k].kind == 0 && g_view_draw_list[g_draw_page ^ 1][k].index == mon) return 1;
    return 0;
}
static unsigned char pa_saved[SAVED_BYTES]; static int pa_saved_int[NI]; static int pa_have;
/* fk_pa_case K: case K from the state saved at the first case (put back first) */
int fk_pa_case(int k)
{
    const struct pacase *c = &cases[k]; struct monster *mon; int m, h, dc, dr, n, nfloor, flew = -1, clicked = 0, emptied = 0, hurt, ok, inv0[4][2], depth, i, ct, hp_party = 0, hp_after = 0;
    char why[160]; unsigned char sky;
    if (!pa_have) { fk_pd_save(); memcpy(pa_saved, saved, sizeof saved); memcpy(pa_saved_int, saved_int, sizeof saved_int); pa_have = 1; }
    memcpy(saved, pa_saved, sizeof saved); memcpy(saved_int, pa_saved_int, sizeof saved_int); restore();
    if (mon_ix < 0)                         /* a hostile monster of the level's own (its pictures are loaded) */
        for (i = 0; i < g_level_header.n_monsters && mon_ix < 0; i++) if (g_monsters_v[i].type < 0x22 && !g_monsters_v[i].absent) mon_ix = i;
    for (i = 0; i < g_level_header.n_monsters; i++) g_monsters_v[i].absent = 1;   /* only the case's monster */
    for (m = 0; m < 4; m++) {
        struct party_member *pm = &g_party_v[m];
        pm->status = 0; pm->cls[0] = CLASS_FIGHTER; pm->cls[1] = pm->cls[2] = -1; pm->thac0 = 1; pm->hp = pm->hp_max = 60;
        pm->effects = EFFECT_INVISIBLE; pm->hand_cooldown[0] = pm->hand_cooldown[1] = 0; pm->inv[SLOT_KEY] = -1;
        for (h = 0; h < 2; h++) inv0[m][h] = pm->inv[SLOT_HAND0 + h] = item_of(c->hands[m][h]);
        for (i = 0; i < 12; i++) pm->inv[i] = -1;          /* no spare to rearm a hand from */
    }
    if (c->flags & DEAD0) g_party_v[0].status = MEMBER_DEAD;
    if (c->flags & DEAD1) g_party_v[1].status = MEMBER_DEAD;
    if (c->flags & PARA1) g_party_v[1].status = MEMBER_PARALYSED;
    if (c->flags & GONE01) g_party_v[0].status = g_party_v[1].status = MEMBER_GONE;
    if (c->flags & MAGE0) g_party_v[0].cls[0] = CLASS_MAGE;
    if (c->flags & COOL) g_party_v[0].hand_cooldown[0] = g_game_clock + 200;
    ct = P32_GET(g_item_types)[it_quiver].sub;
    if (c->flags & (QUIVER | QEMPTY)) {
        g_party_v[0].inv[SLOT_KEY] = it_quiver;
        for (i = 0; i < g_container_types[ct].capacity; i++) P32_GET(g_container_types[ct].slots)[i] = -1;
        if (c->flags & QUIVER) P32_GET(g_container_types[ct].slots)[0] = it_arrow;
    }
    sky = g_level_header.sky_set;
    if (c->flags & DUNGEON) g_level_header.sky_set = SKY_NONE;
    mon = &g_monsters_v[mon_ix];
    if (c->ahead) {
        offset(g_party_facing, c->ahead, c->aside, &dc, &dr);
        mon->col = (((g_party_x >> 16) + dc) << 16) | 0x8000; mon->row = (((g_party_y >> 16) + dr) << 16) | 0x8000;
        mon->cell = (unsigned short)((mon->row >> 16) * g_level_header.width + (mon->col >> 16));
        mon->absent = 0; mon->ambient = 0; mon->ai = 1; mon->hp = (short)c->hp; mon->timer = 0; mon->state = 0;
        if (c->flags & BYSTAND) mon->type = 0x22;
    }
    world_render_unstepped(); gfx_page_show(g_draw_page); g_draw_page ^= 1;   /* the view on screen: the case's */
    if (c->flags & WALL1) {                 /* the wall between: wall number 1, no mark / pass / door bit (a solid wall) */
        offset(g_party_facing, 1, 0, &dc, &dr);
        i = ((g_party_y >> 16) + dr) * g_level_header.width + (g_party_x >> 16) + dc;
        g_level_map[i] = (unsigned short)((g_level_map[i] & ~0x3fu & ~0x1880u) | 1);
    }
    for (m = 0; m < 4; m++) hp_party += g_party_v[m].hp_max - g_party_v[m].hp;   /* wounds (a level gained raises both) */
    depth = g_clock_state_depth;
    nfloor = g_level_header.n_floor_items;
    n = party_attack_all();
    if (c->hurt == -2) {                    /* the arrow left straight ahead */
        struct placed_object *fl = &((struct placed_object *)g_floor_items)[g_level_header.n_floor_items - 1];
        flew = g_level_header.n_floor_items == nfloor + 1 && fl->type == it_arrow && fl->flying && fl->dir == g_party_facing;
    }
    for (m = 0; m < 4; m++) for (h = 0; h < 2; h++) {
        if (g_party_v[m].hand_cooldown[h] && !((c->flags & COOL) && m == 0 && h == 0)) clicked |= 1 << (2 * m + h);
        if (g_party_v[m].inv[SLOT_HAND0 + h] == -1 && inv0[m][h] != -1) emptied |= 1 << (2 * m + h);
    }
    if (c->name[0] == 'f' && c->name[1] == 'i') clicked = clicked;   /* fists: a swing sets the cooldown as any */
    for (i = 0; i < 12; i++) world_step_unrendered();    /* the missiles fly */
    for (m = 0; m < 4; m++) hp_after += g_party_v[m].hp_max - g_party_v[m].hp;
    hurt = c->ahead && (mon->absent || mon->hp < c->hp);
    ok = clicked == c->clicked && n == __builtin_popcount(c->clicked) && emptied == c->emptied && (c->hurt < 0 || hurt == c->hurt) && (c->hurt != -2 || flew == 1)
         && g_clock_state_depth == depth && (c->clicked || (g_party_v[0].effects & EFFECT_INVISIBLE));
    sprintf(why, "clicked %02x (%d), emptied %02x, monster %s%s, clock depth %d -> %d, invisible %d, party wounds %d -> %d%s",
            clicked, n, emptied, !c->ahead ? "none" : mon->absent ? "dead" : hurt ? "hurt" : "unhurt", c->ahead && !in_view(mon_ix) ? " (not in view)" : "",
            depth, g_clock_state_depth, (g_party_v[0].effects & EFFECT_INVISIBLE) != 0, hp_party, hp_after,
            flew == 1 ? ", the arrow flew ahead" : flew == 0 ? ", NO ARROW AHEAD" : "");
    fk_out("  case %-20s %s: %s", c->name, ok ? "as expected" : "UNEXPECTED", why);
    if (!ok) failed = 1;
    g_level_header.sky_set = sky;
    return 0;
}
/* fk_pa_repeat: Attack held over 400 steps of the game clock - member 0's sword clicked again as soon as its cooldown
   ends, never while it lasts (the clock never left pushed) */
int fk_pa_repeat(void)
{
    int i, n, clicks = 0, early = 0, depth, first = -1, second = -1; struct party_member *pm = &g_party_v[0];
    fk_pa_case(0);                          /* the set-up of melee.reach (one swing done) */
    memcpy(saved, pa_saved, sizeof saved); memcpy(saved_int, pa_saved_int, sizeof saved_int);
    g_monsters_v[mon_ix].hp = 30000; g_monsters_v[mon_ix].absent = 0; pm->hand_cooldown[0] = 0;
    world_render_unstepped(); gfx_page_show(g_draw_page); g_draw_page ^= 1;
    depth = g_clock_state_depth;
    for (i = 0; i < 400; i++) {
        int cool = pm->hand_cooldown[0] != 0;
        n = party_attack_all();
        if (n) { clicks++; if (cool) early++; if (first < 0) first = i; else if (second < 0) second = i; }
        g_game_clock++;
        party_expire_hand_timers();
    }
    n = clicks >= 3 && early == 0 && first == 0 && g_clock_state_depth == depth;
    fk_out("  case %-20s %s: %d swings in 400 ticks (the first at %d, the second at %d), %d while cooling down, clock depth %d -> %d",
           "held.repeat", n ? "as expected" : "UNEXPECTED", clicks, first, second, early, depth, g_clock_state_depth);
    if (!n) failed = 1;
    return 0;
}
int fk_pa_all(void) { int k; for (k = 0; k < NCASES; k++) { srand(4321); fk_pa_case(k); } return 0; }
