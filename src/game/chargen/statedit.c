/* @modular CODE1 */
/* The attribute editor's rules (docs/REFACTOR.md 6.4 step 3.11): what a click on the stat panel selects and what the
   raise / lower cards do to the selected score of the member being made.  chargen_edit_attributes (chargen.c) keeps
   the cards, the cursor, the drawing and the waits.  Made in phase 3: no original, no row in the symbol database. */
#include "records.h"
#include "codes.h"
#include "c1rules.h"
extern struct party_member g_chargen_party[4];
extern int g_chargen_slot, g_stat_selected, g_chargen_buttons;
extern void chargen_apply_limits(void);
#define MEMBER (&g_chargen_party[g_chargen_slot])
#define SCORE  MEMBER->ability[g_stat_selected][AB_ROLLED_COL]
#define STR_PCT MEMBER->ability[ABIL_STR_PCT][AB_ROLLED_COL]
#define AB_ROLLED_COL 0

/* The line of the stat panel under cursor column `col`: 0..5 the abilities, 10 the hit points, -1 none.  The lines
   are 10 columns apart from 0x60; a column left of 0x60 by less than 10 still gives line 0 (the division truncates
   towards zero). */
int chargen_stat_line_at(int col)
{
    int line = (col - 0x60) / 10;
    if (line >= 0 && line < 6 || line == 10) return line;
    return -1;
}

/* A raise (`raise` 1) or lower (0) of the selected line (g_stat_selected) with the button state g_chargen_buttons: the
   left button changes the score by one, another button sets it to the maximum (20; strength also percentile 100; hit
   points 1000) or to 0; a strength of 18 is raised in its percentile for a fighter, paladin or ranger (first class)
   and lowered in the percentile down to 1 before the score itself; then chargen_apply_limits clamps everything into
   the legal range.  Returns 0 (nothing done) when no line is selected, else 1. */
int chargen_stat_adjust(int raise)
{
    short *max_hp = &MEMBER->hp_max;
    if (g_stat_selected == -1) return 0;
    if (g_stat_selected < 6) {
        if (g_stat_selected == 0) {
            if (g_chargen_buttons & 1) {
                if (SCORE == 18) {
                    if (raise) { if (MEMBER->cls[0] == CLASS_PALADIN || MEMBER->cls[0] == CLASS_RANGER || MEMBER->cls[0] == CLASS_FIGHTER) STR_PCT++; }
                    else if (STR_PCT != 1) STR_PCT--;
                    else SCORE--;
                } else if (raise) SCORE++;
                else SCORE--;
            } else {
                SCORE = raise ? 20 : 0;
                STR_PCT = raise ? 100 : 0;
            }
        } else if (g_chargen_buttons & 1) { if (raise) SCORE++; else SCORE--; }
        else SCORE = raise ? 20 : 0;
    } else if (g_stat_selected == 10) {
        if (g_chargen_buttons & 1) { if (raise) (*max_hp)++; else (*max_hp)--; }
        else *max_hp = raise ? 1000 : 0;
    }
    chargen_apply_limits();
    return 1;
}
