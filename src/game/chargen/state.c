/* @modular CODE1 */
/* The state object of CODE.1 (include/c1state.h, lane 4.G1), defined here and nowhere else.  Initialised data: the
   member being created and the text file handle start at -1, the screen at 0 (the member selection) and every card
   without a sprite (-1), as the original globals did; the rest is 0. */
#include "c1state.h"
#include "c1stchk.h"

struct chargen_state g_chargen = {
    { 0 },                              /* party */
    -1,                                 /* slot */
    0,                                  /* step */
    { { -1, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 },
      { -1, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 }, { -1, -1 } },  /* card_state */
    0,                                  /* stat_selected */
    0,                                  /* hp_min */
    0,                                  /* hp_max */
    -1                                  /* text_fd; the members behind it are 0 */
};
