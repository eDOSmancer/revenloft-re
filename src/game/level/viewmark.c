/* @modular CODE2 */
/* The view's marks on the level map (docs/REFACTOR.md 6.4 step 3.7).  Bit 6 of a map cell word is "in view": set for
   the cells the rays of the last cast crossed, clear for every other cell (the monster wake-up rule mon_move_ambient,
   mon_think of type 0xf, missile_play_sound and the sprite pass read it); bit 10 is "seen": set once a ray crossed the
   cell and never cleared here (the automap reads it; the level work file saves it).  The original ray caster wrote
   both into the map itself; the engine's cast now leaves the crossed cells in g_view_cast_cells and the game applies
   them here, called by the "step and render" wrapper view_render_frame between the scene and world_step (nothing in
   between reads or writes the two bits).  Made in phase 3: no original, no row in the symbol database. */
#include "world.h"
extern unsigned short g_level_map[];
extern unsigned long g_view_cast_cells[];      /* src/engine/view/x86/castcell.asm: bit n = cell n crossed */

/* The original's order was: bit 6 cleared in every cell of the map (width * height words), then 0x440 ORed into each
   crossed cell, once per crossing.  The OR is idempotent and the cells are independent, so one pass per cell gives the
   same words: clear bit 6, then set bits 6 and 10 if the cell was crossed. */
void level_apply_view_cells(void)
{
    unsigned n = (unsigned)(unsigned short)g_level_header.width * (unsigned)(unsigned short)g_level_header.height, i;
    for (i = 0; i < n; i++) {
        g_level_map[i] &= ~0x40;
        if (g_view_cast_cells[i >> 5] & (1UL << (i & 31))) g_level_map[i] |= 0x440;
    }
}
