/* @modular CODE2 */
#include "c2state.h"
/* The depth-shading limit of the 3D view (docs/REFACTOR.md 6.5, lane 4.U4): the rule part of options_drag_distancing
   (src/game/ui/menu.c), which keeps the slider.  Made in phase 4: no original, no row in the symbol database. */
#include "c2scrn.h"

/* The depth-shading limit (g_view_fog_limit) for the level's fog range and the Distancing option (0 .. 0x80):
   0x80 - ((0x80 - fog_range) * distancing + 0x40) / 128. */
int view_fog_limit_for(int fog_range, int distancing)
{
    return 0x80 - ((0x80 - fog_range) * distancing + 0x40) / 128;
}
