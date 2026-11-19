/* The spell target rules alone, CODE.2 (docs/REFACTOR.md 6.4 step 3.11; modular-only: the functions are made in
   phase 3): src/game/spells/target.c (with cast.c for spell_monster_at_point; nothing of the UI is called, the other
   imports are stubs that fail the test).  The cases are tgt1's (tgtcase.c); the driver does what the pickers do
   with the clicks - the first click that gives a target ends the pick, a right click cancels the monster pick - and
   prints tgt1's result lines.  Expected file: tgt1's expected file (from the reference) without its "ui" lines. */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "c2rules.h"
/* the cases of tgt1 / tgt2: tests/game/spells/tgtcase.c */
extern unsigned char g_view_draw_list[17600], g_monsters[2200];
extern unsigned short g_view_draw_count[2];
extern int g_draw_page, g_party_facing;
#define DIR_CASES 400
#define MON_CASES 500
struct tgt_click { short x, y, buttons; };
struct tgt_case { int mode, step, facing, nclicks; struct tgt_click click[6]; };
extern struct tgt_case tc;
void tgt_dir_case(void), tgt_mon_case(void);
/* covers: spell_direction_of_click spell_direction_default spell_view_has_monster spell_monster_at_click */

int main(void)
{
    int n, q, r; long sum = 0; unsigned long cc = 0;
    t_seed(3110);
    for (n = 0; n < DIR_CASES; n++) {
        tgt_dir_case();
        if (tc.step) r = spell_direction_default(tc.mode);
        else for (q = 0, r = -1; r == -1; q++) r = spell_direction_of_click(tc.mode, tc.click[q].x, tc.click[q].y);
        sum += r; cc = t_crc_long(t_crc_long(cc, n), r);
        if (n < 16) t_line("dir.%d mode=%d step=%d facing=%d clicks=%d last=(%d,%d) -> %d", n, tc.mode, tc.step, tc.facing, tc.nclicks, tc.click[tc.nclicks - 1].x, tc.click[tc.nclicks - 1].y, r);
    }
    t_line("dir.crc=%08lx sum=%ld", cc, sum);
    sum = 0; cc = 0;
    for (n = 0; n < MON_CASES; n++) {
        tgt_mon_case();
        r = -1;
        if (spell_view_has_monster())
            for (q = 0; q < tc.nclicks && !(tc.click[q].buttons & 2); q++)
                if ((r = spell_monster_at_click(tc.click[q].x, tc.click[q].y)) != -1) break;
        sum += r != -1; cc = t_crc_long(t_crc_long(cc, n), r);
        if (n < 24) t_line("mon.%d page=%d count=%d clicks=%d -> %d", n, g_draw_page, g_view_draw_count[g_draw_page ^ 1], tc.nclicks, r);
    }
    t_line("mon.crc=%08lx picked=%ld", cc, sum);
    return t_done();
}
