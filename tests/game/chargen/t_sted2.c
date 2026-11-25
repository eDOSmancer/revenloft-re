/* The attribute editor's rules alone, CODE.1 (docs/REFACTOR.md 6.4 step 3.11; modular-only: the functions are made
   in phase 3): src/game/chargen/statedit.c with chargen.c (for chargen_apply_limits and the module's limit tables;
   nothing of the UI is called, the UI imports are stubs that fail the test).  The cases are sted1's (stedcase.c); the
   driver does what chargen_edit_attributes does with the clicks - the stat panel click selects the line, each raise /
   lower click sets the button state and adjusts, leaving clears the selection - and prints sted1's result lines.
   Expected file: sted1's expected file (from the reference) without its "ui" lines. */
/* branch-review: chargen_stat_adjust CODE1 (4.G1)
 *   source: src/game/chargen/statedit.c at phase3; case ids of tests/expected/code1/sted2.txt (the adjustments of the
 *   600 seeded cases, counted per path from their inputs in the line sted.paths; sted.crc the members after them)
 *   if#1    g_stat_selected == -1 (nothing done, 0): taken sted.paths (none=374); not taken sted.paths
 *   if#2    g_stat_selected < 6 (an ability): taken sted.paths (str.* abil.*); not taken sted.paths (hp.*)
 *   if#3    g_stat_selected == 0 (strength): taken sted.paths (str.*); not taken sted.paths (abil.*)
 *   if#4    g_chargen_buttons & 1 (strength, the left button): taken sted.paths (str.left*); not taken (str.other)
 *   if#5    SCORE == 18: taken sted.paths (str.left18.*); not taken sted.paths (str.left)
 *   if#6    raise (strength 18): taken sted.paths (str.left18.raise); not taken sted.paths (str.left18.lower)
 *   if#7    cls[0] == CLASS_PALADIN (first counter of str.left18.raise; not: the others) || == CLASS_RANGER (second) ||
 *           == CLASS_FIGHTER (third): the percentile raised sted.paths; not (fourth counter) sted.paths
 *   if#8    STR_PCT != 1 (lowered in the percentile): taken sted.paths (first counter of str.left18.lower); not taken (the
 *           score lowered, second counter) sted.paths
 *   if#9    raise (strength not 18, left button): taken sted.paths (first counter of str.left); not taken (second)
 *   cond#1  raise ? 20 : 0 (strength, another button): 20 sted.paths (first counter of str.other) / 0 (second)
 *   cond#2  raise ? 100 : 0 (the percentile, another button): 100 sted.paths (first counter of str.other) / 0 (second)
 *   if#10   g_chargen_buttons & 1 (abilities 1..5): taken sted.paths (abil.left); not taken sted.paths (abil.other)
 *   if#11   raise (abilities 1..5, left button): taken sted.paths (first counter of abil.left); not taken (second)
 *   cond#3  raise ? 20 : 0 (abilities 1..5, another button): 20 sted.paths (first counter of abil.other) / 0 (second)
 *   if#12   g_stat_selected == 10 (the hit points): taken sted.paths (hp.*); unreached: not taken - g_stat_selected is
 *           -1, 0..5 or 10 (chargen_stat_line_at, chargen_edit_attributes)
 *   if#13   g_chargen_buttons & 1 (hit points): taken sted.paths (hp.left); not taken sted.paths (hp.other)
 *   if#14   raise (hit points, left button): taken sted.paths (first counter of hp.left); not taken (second)
 *   cond#4  raise ? 1000 : 0 (hit points, another button): 1000 sted.paths (first counter of hp.other) / 0 (second)
 *   mutate-branches: 19 of 19 killed (CONFIG=modular: the build of the review commit, the phase 3 code)
 *   cases added: sted.paths (4.G1)
 */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
#include "c1rules.h"
/* covers: chargen_stat_line_at chargen_stat_adjust */
extern struct party_member g_chargen_party[4]; extern int g_stat_selected, g_chargen_buttons, g_chargen_slot;
struct sted_act { int raise, button; };
extern int sted_slot, sted_x, sted_nact; extern struct sted_act sted_act[5]; void sted_case(void); unsigned long sted_state(void);

/* 4.G1: the path each adjustment takes through chargen_stat_adjust, counted from its inputs (the line selected, the
   button, raise / lower, the score and percentile, the first class) - the counters of the line sted.paths, which the
   branch review names for the branches decided inside the seeded cases */
static int np[19];
static void path(int raise)
{
    struct party_member *m = &g_chargen_party[g_chargen_slot]; int left = g_chargen_buttons & 1, cls = m->cls[0];
    if (g_stat_selected == -1) np[0]++;
    else if (g_stat_selected == 0) {
        if (left && m->ability[0][0] == 18) {
            if (raise) np[cls == 1 ? 1 : cls == 2 ? 2 : cls == 0 ? 3 : 4]++;                 /* paladin, ranger, fighter, other */
            else np[m->ability[6][0] != 1 ? 5 : 6]++;
        } else if (left) np[raise ? 7 : 8]++;
        else np[raise ? 9 : 10]++;
    } else if (g_stat_selected < 6) np[left ? (raise ? 11 : 12) : (raise ? 13 : 14)]++;
    else if (g_stat_selected == 10) np[left ? (raise ? 15 : 16) : (raise ? 17 : 18)]++;
}

int main(void)
{
    int n, k; unsigned long cc = 0; struct party_member *p;
    t_seed(3112);
    for (n = 0; n < 600; n++) {
        sted_case();
        g_stat_selected = chargen_stat_line_at(sted_x);
        for (k = 0; k < sted_nact; k++) { g_chargen_buttons = sted_act[k].button; path(sted_act[k].raise); chargen_stat_adjust(sted_act[k].raise); }
        g_stat_selected = -1;
        p = &g_chargen_party[sted_slot];
        cc = t_crc_long(cc, sted_state());
        if (n < 60)
            t_line("sted.%d slot=%d race=%d cls=%d,%d,%d x=%d acts=%d -> str=%d/%d abil=%d,%d,%d,%d,%d hpmax=%d sel=%d state=%08lx", n, sted_slot, p->race, p->cls[0], p->cls[1], p->cls[2], sted_x, sted_nact,
                   p->ability[0][0], p->ability[6][0], p->ability[1][0], p->ability[2][0], p->ability[3][0], p->ability[4][0], p->ability[5][0], p->hp_max, g_stat_selected, sted_state());
    }
    t_line("sted.crc=%08lx", cc);
    t_line("sted.paths none=%d str.left18.raise=%d,%d,%d,%d str.left18.lower=%d,%d str.left=%d,%d str.other=%d,%d abil.left=%d,%d abil.other=%d,%d hp.left=%d,%d hp.other=%d,%d", np[0],
           np[1], np[2], np[3], np[4], np[5], np[6], np[7], np[8], np[9], np[10], np[11], np[12], np[13], np[14], np[15], np[16], np[17], np[18]);
    return t_done();
}
