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
    { { 1, 1 }, { 1, 1 }, { 1, 1 }, { 2, 3 }, { 1, 3 }, { 1, 2 } }   /* thac0 */
};
