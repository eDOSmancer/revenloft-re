/* Rule functions split out of CODE.1 functions that drew, asked or waited (docs/REFACTOR.md 6.4 step 3.11; the CODE.2
   ones are in c2rules.h).  The function keeps its name and place as the UI wrapper; the rule takes what was asked as
   arguments, draws nothing, reads no input and waits for nothing.  Made in phase 3: no original, no row in the symbol
   database. */
#ifndef C1RULES_H
#define C1RULES_H

/* src/game/chargen/statedit.c: the attribute editor (chargen_edit_attributes) */
int chargen_stat_line_at(int col);                                  /* 0..5, 10, or -1 */
int chargen_stat_adjust(int raise);                                 /* 0: no line selected */

#endif
