/* Cases of the attribute editor tests sted1 (chargen_edit_attributes of chargen.c, class 3: cards, cursor, drawing)
   and sted2 (the editing rules of statedit.c alone), CODE.1, docs/REFACTOR.md 6.4 step 3.11.  Both drivers link this
   file: the same generator gives the same member and the same actions, and both print the same result lines (sted1
   adds its UI log on lines of their own, "ui...").  So sted2's expected file is sted1's without the ui lines:
   reference -> sted1 -> sted2.
   A case: the member being made (slot, race, one to three classes - fighter, paladin, ranger and the others -, the
   rolled scores with strength 18 and its percentile often, hit points), then a click on the stat panel at a cursor
   column that selects a line (0..5 abilities, 10 hit points, others none; columns left of the first line count as
   line 0), then one to five raise / lower actions with the left button (one step) or another button (to the limit). */
#include <string.h>
#include "records.h"
#include "codes.h"
#include "t.h"
extern struct party_member g_chargen_party[4]; extern int g_chargen_slot; extern volatile int g_chargen_step;
struct sted_act { int raise, button; };
int sted_slot, sted_x, sted_nact; struct sted_act sted_act[5];
void sted_case(void)
{
    static const signed char CL[] = { 0, 0, 1, 2, 3, 4, 5, 0, 1, 2 };
    struct party_member *p; int k;
    sted_slot = (int)t_rand_n(2); g_chargen_slot = sted_slot; g_chargen_step = 6;
    memset(g_chargen_party, 0, sizeof g_chargen_party); p = &g_chargen_party[sted_slot];
    p->race = (unsigned char)t_rand_n(6); p->cls[0] = CL[t_rand_n(10)]; p->cls[1] = p->cls[2] = -1;
    if (t_rand_n(4) == 0) { p->cls[1] = CL[t_rand_n(10)]; if (t_rand_n(2)) p->cls[2] = CL[t_rand_n(10)]; }
    for (k = 0; k < 7; k++) p->ability[k][0] = p->ability[k][1] = (unsigned char)(3 + t_rand_n(16));
    if (t_rand_n(2)) { p->ability[0][0] = 18; p->ability[ABIL_STR_PCT][0] = (unsigned char)(t_rand_n(3) ? t_rand_n(101) : (t_rand_n(2) ? 1 : 100)); }
    p->hp_max = (short)(t_rand_n(6) ? 1 + t_rand_n(60) : t_rand_n(1100)); p->hp = p->hp_max;
    for (k = 0; k < 3; k++) p->level[k] = (short)(1 + t_rand_n(3));
    sted_x = 0x5b + (int)t_rand_n(0x7a);
    if (t_rand_n(3) == 0) sted_x = 0x60 + 10 * (int)t_rand_n(6) + (int)t_rand_n(10);
    else if (t_rand_n(4) == 0) sted_x = 0xc4 + (int)t_rand_n(10);
    sted_nact = 1 + (int)t_rand_n(5);
    for (k = 0; k < sted_nact; k++) { sted_act[k].raise = (int)t_rand_n(2); sted_act[k].button = t_rand_n(4) ? 1 : 2; }
}
unsigned long sted_state(void) { return t_crc(0, &g_chargen_party[sted_slot], sizeof g_chargen_party[0]); }
