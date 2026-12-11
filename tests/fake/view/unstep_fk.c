/* Helpers of the redraw test of FIX_B1125 (tests/integ/unstep1.txt; lane 6.E, stage E3: docs/REFACTOR.md 6.7, docs/fixes.md
   B1125), linked into that relinked program only, together with the site helpers of tests/fake/view/rstep_fk.c
   (fk_rs_flame, fk_rs_ray_fan, fk_rs_eye, fk_rs_mirror, fk_rs_redraw).  They count the world steps a call makes, as
   rstep_fk.c does, and check them against the number the script gives:
     fk_us_mark      appends two counter records behind the level's lists on map cell 0x3fff (outside every level): a
                     monster with timer 30000 (the world step decrements it while g_world_active is set: "active") and a
                     fixture of the level's type with the most animation frames (its frame advances with every world
                     step: "all", modulo the frame count); and keeps the timers of the level's other monsters
     fk_us_check S T DUMP.TXT: "steps active A all M mod P" and whether the other monsters' timers are as kept; the property:
                     A = S and M = S modulo P, and with T = 1 the timers unchanged (not for a spell that damages a
                     monster: combat_damage_monster sets the hit-reaction timer); a failure adds "UNEXPECTED" to the line
                     and is remembered; the counter records are removed again
     fk_us_end       ends the program: exit code 0x4d when every check held, 0x70 otherwise (the manifest's exit=4d is
                     the test's verdict)
   Every function returns 0, so the log shows no stray eax of a void game function. */
#include <stdlib.h>
#include "script.h"
#include "fixes.h"
#include "p32.h"
struct fk_rec22 { int row, col; int flags; unsigned short cell, type; short timer, count; unsigned short bits; };
struct fk_lev { unsigned char unk_0; short width, height, scenery_right, scenery_left; unsigned char wall_height;
                short wall_tex0[64], wall_tex1[64], wall_tex2[64], wall_tex3[64]; unsigned char unk_20a[0x80];
                short n_monsters, n_floor_items, n_fixtures; };
extern struct fk_lev g_level_header;
extern struct fk_rec22 g_monsters[100], g_fixtures[450];
extern P32T(uchar) g_fixture_types;

#define FK_CELL 0x3fff
#define FK_POS 0x7f8000
static int mon_at = -1, fix_at = -1, fix_period, failed, n_kept;
static short kept[100];
int fk_us_mark(void)
{
    int i, t, best = -1, p = 0; struct fk_rec22 *r;
    mon_at = fix_at = -1; fix_period = 0;
    n_kept = g_level_header.n_monsters;
    for (i = 0; i < n_kept && i < 100; i++) kept[i] = g_monsters[i].timer;
    if (g_level_header.n_monsters < 100 && g_level_header.n_monsters > 0) {
        mon_at = g_level_header.n_monsters++; r = &g_monsters[mon_at];
        r->type = g_monsters[0].type;
        r->row = r->col = FK_POS; r->flags = 0; r->cell = FK_CELL; r->timer = 30000; r->count = 0; r->bits = 0;
    }
    for (i = 0; i < g_level_header.n_fixtures; i++) {
        t = g_fixtures[i].type;
        if (t != 0x54 && P32_GET(g_fixture_types)[t * 7 + 5] > p) { p = P32_GET(g_fixture_types)[t * 7 + 5]; best = t; }
    }
    if (best >= 0 && p >= 2 && g_level_header.n_fixtures < 450) {
        fix_at = g_level_header.n_fixtures++; r = &g_fixtures[fix_at];
        r->type = best; fix_period = p > 8 ? 8 : p;
        r->row = r->col = FK_POS; r->flags = 0; r->cell = FK_CELL; r->timer = 0; r->count = 0; r->bits = 0;
    }
    return 0;
}
int fk_us_check(int want, int timers)
{
    int active = -1, all = -1, i, same = 1, ok;
    if (mon_at >= 0) active = 30000 - g_monsters[mon_at].timer;
    if (fix_at >= 0) all = (g_fixtures[fix_at].bits >> 6) & 7;
    for (i = 0; i < n_kept && i < 100; i++) if (g_monsters[i].timer != kept[i]) same = 0;
    ok = active == want && fix_period > 0 && all == want % fix_period && (!timers || same);
    if (!ok) failed = 1;
    fk_out("  steps active %d all %d mod %d (want %d); the level's monster timers %s%s", active, all, fix_period, want,
           same ? "unchanged" : "changed", ok ? "" : "  UNEXPECTED");
    if (mon_at >= 0 && g_level_header.n_monsters == mon_at + 1) g_level_header.n_monsters--;
    if (fix_at >= 0 && g_level_header.n_fixtures == fix_at + 1) g_level_header.n_fixtures--;
    mon_at = fix_at = -1;
    return 0;
}
int fk_us_end(void) { fk_out("  %s", failed ? "a check failed" : "every check held"); exit(failed ? 0x70 : 0x4d); return 0; }
