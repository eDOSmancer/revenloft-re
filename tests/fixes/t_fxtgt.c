/* Fix test (phase 6, docs/fixes.md FIX_B050), CODE.2: spell_view_has_monster (src/game/spells/target.c), the test of
   the monster picker whether the previous frame's draw list holds a monster sprite.  The original scans the entries
   0 .. count (one past the list): a list without a monster whose next entry (a stale one of an older frame) is no
   monster either counts as "has a monster", and the player gets the "pick a monster" prompt with nothing to pick; with
   FIX_B050 the scan stops at the count.  Expected values written by hand (tests/expected-fix/). */
#include <stdio.h>
#include <string.h>
#include "fixes.h"
#include "records.h"
#include "t.h"
extern int spell_view_has_monster(void);
extern struct draw_entry g_view_draw_list[2][400];
extern unsigned short g_view_draw_count[2];
extern int g_draw_page;

static void list(int page, int count, const short *kinds, short stale)
{
    int k;
    memset(g_view_draw_list, 0, sizeof g_view_draw_list);
    for (k = 0; k < 400; k++) g_view_draw_list[page][k].kind = 2;
    for (k = 0; k < count; k++) g_view_draw_list[page][k].kind = kinds[k];
    g_view_draw_list[page][count].kind = stale;      /* the entry behind the list: left from an older frame */
    g_view_draw_count[page] = (unsigned short)count;
}

int main(void)
{
    static const short none[3] = { 1, 2, 3 }, one[3] = { 1, 0, 3 };
    t_check("fix.B050 switch on", FIX_B050, 1);
    g_draw_page = 0;                                 /* the previous frame's list is page 1 */
    list(1, 3, none, 2); t_check("no monster, stale entry no monster", spell_view_has_monster(), 0);
    list(1, 3, none, 0); t_check("no monster, stale entry a monster", spell_view_has_monster(), 0);
    list(1, 3, one, 2);  t_check("a monster in the list", spell_view_has_monster(), 1);
    list(1, 0, none, 2); t_check("empty list", spell_view_has_monster(), 0);
    g_draw_page = 1;
    list(0, 3, one, 2);  t_check("page 0: a monster in the list", spell_view_has_monster(), 1);
    list(0, 2, none, 1); t_check("page 0: no monster", spell_view_has_monster(), 0);
    return t_done();
}
