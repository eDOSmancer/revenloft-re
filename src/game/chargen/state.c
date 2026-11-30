/* @modular CODE1 */
/* The state object of CODE.1 (include/c1state.h, lane 4.G1), defined here and nowhere else.  Initialised data: the
   member being created and the text file handle start at -1, the screen at 0 (the member selection) and every card
   without a sprite (-1), as the original globals did; the flyer tables (lane 4.A1c); the rest is 0. */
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
    -1,                                 /* text_fd */
    { 0 }, 0, 0, 0, 0, 0,               /* text_buf, item_types, item_type_count, face_res_base, sfx_base, title_sprite */
    { 0 }, { 0 }, { 0 },                /* fade_tables, card_edge_colour, grey_tables */
    { 0 },                              /* card_sprites */
    { 0x15, 0x27, 0x28, 0x29, 0x28, 0x27, 0x15, 0x27, 0x28, 0x29, 0x28, 0x27 },   /* flyer_frames */
    { 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 1 }   /* flyer_flip; text_colour_map and made behind it are 0 */
};
