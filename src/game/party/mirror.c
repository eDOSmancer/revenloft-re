/* @modular CODE2 */
#include "c2state.h"
/* The mirror rule (docs/REFACTOR.md 6.4 step 3.11): what touching a wall texture slot does.  story_mirror_touch
   (move.c) keeps the flight, the level change, the renders, pictures and page presents, the damage of the members and
   the turn of the party.  Made in phase 3: no original, no row in the symbol database. */
#include "c2level.h"
#include "c2story.h"
#include "world.h"
#include "c2rules.h"
#define IS_MIRROR(slot) (gd->level_header.wall_tex0[slot] >= 0x242 && gd->level_header.wall_tex0[slot] <= 0x247)

/* The kind of wall texture slot slot for the party touching it: MIRROR_NONE unless it is one of the mirror textures
   0x242..0x247.  With quest flag 0x3e set, the mirror in levels 8, 0x12, 0x17-0x1a and 0x1f is MIRROR_FLIGHT, the ones
   in levels 0x10 / 0x11 are MIRROR_GATE (to level 0x1f), the others nothing; without the flag every mirror is
   MIRROR_HURT. */
int story_mirror_kind(int slot)
{
    if (quest_flag_test(0x3e)) {
        if (!IS_MIRROR(slot)) return MIRROR_NONE;
        if (g_level == 8 || g_level == 0x12 || g_level == 0x17 || g_level == 0x18 || g_level == 0x19 || g_level == 0x1a || g_level == 0x1f)
            return MIRROR_FLIGHT;
        if (g_level == 0x10 || g_level == 0x11) return MIRROR_GATE;
        return MIRROR_NONE;
    }
    return IS_MIRROR(slot) ? MIRROR_HURT : MIRROR_NONE;
}
