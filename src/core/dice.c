/* @modular CODE1 */
#include "records.h"
#include "codes.h"
#include "c1chgen.h"
#include "c1color.h"
#include "c1cursor.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1lib.h"
#include "c1pf.h"
#include "c1res.h"
#include "c1snd.h"
#include "c1text.h"
/* @fragment CODE1:m10010:2 */
/* Rolls `count` dice of `sides` sides, adds `per_die_bonus` to every die and `bonus` to the sum; the result is at least 1.
   Uses the C library rng_next(), seeded from the timer by the review screen. */
int rng_next(void);
int dice_roll(int count, int sides, int per_die_bonus, int bonus)
{
    int total, i;
    total = 0;
    for (i = 0; i < count; i++) {
        total += ((unsigned)rng_next() * sides >> 15) + 1;
        total += per_die_bonus;
    }
    total += bonus;
    if (total < 1) total = 1;
    return total;
}
/* @modular CODE2 */
#include "farproc.h"
#include "records.h"
#include "codes.h"
#include "c2clock.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2front.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2save.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
#include <stdlib.h>
/* @fragment CODE2:m2c0c0:5 */

int rng_next(void);
/* Roll n dice of d sides, each plus b, add bonus and return at least 1 (the game's dice roll). */
#pragma aux dice_roll modify [ebx ecx edx];
int dice_roll(int n, int d, int b, int bonus)
{
    int t, k;
    t = 0;
    for (k = 0; k < n; k++) {
        t += ((unsigned)rng_next() * d >> 15) + 1;
        t += b;
    }
    t += bonus;
    if (t < 1) t = 1;
    return t;
}
