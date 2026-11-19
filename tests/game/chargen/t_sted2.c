/* The attribute editor's rules alone, CODE.1 (docs/REFACTOR.md 6.4 step 3.11; modular-only: the functions are made
   in phase 3): src/game/chargen/statedit.c with chargen.c (for chargen_apply_limits and the module's limit tables;
   nothing of the UI is called, the UI imports are stubs that fail the test).  The cases are sted1's (stedcase.c); the
   driver does what chargen_edit_attributes does with the clicks - the stat panel click selects the line, each raise /
   lower click sets the button state and adjusts, leaving clears the selection - and prints sted1's result lines.
   Expected file: sted1's expected file (from the reference) without its "ui" lines. */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
#include "c1rules.h"
/* covers: chargen_stat_line_at chargen_stat_adjust */
extern struct party_member g_chargen_party[4]; extern int g_stat_selected, g_chargen_buttons;
struct sted_act { int raise, button; };
extern int sted_slot, sted_x, sted_nact; extern struct sted_act sted_act[5]; void sted_case(void); unsigned long sted_state(void);

int main(void)
{
    int n, k; unsigned long cc = 0; struct party_member *p;
    t_seed(3112);
    for (n = 0; n < 600; n++) {
        sted_case();
        g_stat_selected = chargen_stat_line_at(sted_x);
        for (k = 0; k < sted_nact; k++) { g_chargen_buttons = sted_act[k].button; chargen_stat_adjust(sted_act[k].raise); }
        g_stat_selected = -1;
        p = &g_chargen_party[sted_slot];
        cc = t_crc_long(cc, sted_state());
        if (n < 60)
            t_line("sted.%d slot=%d race=%d cls=%d,%d,%d x=%d acts=%d -> str=%d/%d abil=%d,%d,%d,%d,%d hpmax=%d sel=%d state=%08lx", n, sted_slot, p->race, p->cls[0], p->cls[1], p->cls[2], sted_x, sted_nact,
                   p->ability[0][0], p->ability[6][0], p->ability[1][0], p->ability[2][0], p->ability[3][0], p->ability[4][0], p->ability[5][0], p->hp_max, g_stat_selected, sted_state());
    }
    t_line("sted.crc=%08lx", cc);
    return t_done();
}
