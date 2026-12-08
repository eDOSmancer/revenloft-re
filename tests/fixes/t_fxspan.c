/* Fix test (phase 6, docs/fixes.md FIX_B500), CODE.2: spellpanel_click (src/game/ui/spellpanel.c), a click on an open
   spell panel.  The line under the click, (row - 0x147) / 11 + first shown, is bounded from above only: a click above
   the first line outside the scroll strip and the level tabs gives a negative line, and the original casts through the
   entry in front of the list (its member, level and slot bytes) and uses up a copy there; with FIX_B500 such a click
   does nothing.  A click on a line still casts it.  Expected values written by hand (tests/expected-fix/). */
#include <stdio.h>
#include <string.h>
#include "fixes.h"
#include "records.h"
#include "t.h"
extern void spellpanel_click(int panel, int row, int col);
extern struct party_member g_party[4];
extern int g_spellpanel_member[2], g_spellpanel_count[2], g_spellpanel_busy_until[2];
extern unsigned char g_spellpanel_open[2];
extern char g_spell_list[33];

static int casts, cast_no, cast_by, msgs;
int spell_cast(int spell, int member) { casts++; cast_no = spell; cast_by = member; return -1; }   /* -1: aborted, nothing used up */
void hud_msg_post(char *s) { msgs++; (void)s; }
unsigned clock_game_ticks(void) { return 1000; }

static void panel(void)
{
    struct spellpanel_line *L = (struct spellpanel_line *)g_spell_list; int k;
    memset(g_party, 0, sizeof g_party);
    g_spellpanel_member[0] = 1; g_spellpanel_busy_until[0] = 0; g_spellpanel_open[0] = 1; g_spellpanel_count[0] = 3;
    g_party[1].spell_first_shown = 0;
    for (k = 0; k < 3; k++) { memset(&L[k], 0, sizeof L[k]); L[k].level = 2; L[k].slot = (signed char)k; L[k].member = 1; L[k].kind = 0; }
    casts = msgs = 0; cast_no = cast_by = -1;
}

int main(void)
{
    t_check("fix.B500 switch on", FIX_B500, 1);
    panel(); spellpanel_click(0, 0x120, 0x20);       /* above the tabs: line (0x120 - 0x147) / 11 = -3 */
    t_check("row 0x120: casts", casts, 0);
    t_check("row 0x120: messages", msgs, 0);
    t_check("row 0x120: panel busy until", g_spellpanel_busy_until[0], 0);
    panel(); spellpanel_click(0, 0x135, 0x20);       /* line -1 (the row above the level tabs) */
    t_check("row 0x135: casts", casts, 0);
    panel(); spellpanel_click(0, 0x147 + 11, 0x20);  /* line 1 */
    t_check("line 1: casts", casts, 1);
    t_line("line 1: spell %d by member %d", cast_no, cast_by);
    t_check("line 1: panel busy until", g_spellpanel_busy_until[0], 1000 + 0x40);
    return t_done();
}
