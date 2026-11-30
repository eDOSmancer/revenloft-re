/* @modular CODE1 */
/* g_chargen_rules, rule tables of character generation (include/c1state.h, struct chargen_rules; lane 4.A1c): defined
   here and nowhere else (a state object's definitions file holds nothing else: the tests replace it by a generated
   object). */
#include "c1state.h"

struct chargen_rules g_chargen_rules = {
    0,   /* buttons */
    {   /* con_hp_adjust: scores 1 .. 19 */
        { -3, -2, -2, -1, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5 },
        { -3, -2, -2, -1, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 2, 2, 2 }
    },
    { { 1, 1 }, { 1, 1 }, { 1, 1 }, { 2, 3 }, { 1, 3 }, { 1, 2 } },   /* thac0 */
    {   /* race_ability: a row per race, { least, most } per ability */
        { { 3, 18 }, { 3, 18 }, { 3, 18 }, { 3, 18 }, { 3, 18 }, { 3, 18 } },
        { { 3, 18 }, { 6, 18 }, { 6, 18 }, { 4, 18 }, { 3, 18 }, { 3, 18 } },
        { { 7, 18 }, { 7, 18 }, { 10, 18 }, { 6, 18 }, { 3, 17 }, { 3, 18 } },
        { { 6, 18 }, { 3, 18 }, { 8, 18 }, { 6, 18 }, { 3, 18 }, { 3, 18 } },
        { { 8, 18 }, { 3, 17 }, { 11, 18 }, { 3, 18 }, { 3, 18 }, { 3, 17 } },
        { { 3, 18 }, { 6, 18 }, { 7, 18 }, { 8, 18 }, { 3, 18 }, { 8, 18 } }
    },
    { { 15, 1, 4 }, { 15, 1, 6 }, { 20, 3, 4 }, { 60, 3, 12 }, { 40, 5, 6 }, { 100, 5, 6 } },   /* age: base, dice, sides */
    { 5, 5, 4, 3, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, -1, -2, -3, -4, -4 }   /* dex_ac_adjust: dexterity 1 .. 19 */
};
