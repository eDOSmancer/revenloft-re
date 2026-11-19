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
/* views of g_card_pos: the position of the card a hit code names, and the accept card */
#define g_card_pos_by_hit ((struct card_pos_hit_view *)((char *)g_card_pos + -0x8))
#define g_card_pos_accept_y (*(int *)((char *)g_card_pos + 0x24))
#define g_card_pos_accept_x (*(int *)((char *)g_card_pos + 0x68))
/* views of g_card_state (sprite shown now / sprite to show next per card; the entries 9 and 10 hold the caption text indexes) */
#define g_card_next ((struct sprite_view *)((char *)g_card_state + 0x4))
#define g_card2_old (*(int *)((char *)g_card_state + 0x10))
#define g_card2_next (*(int *)((char *)g_card_state + 0x14))
#define g_card3_old (*(int *)((char *)g_card_state + 0x18))
#define g_card3_next (*(int *)((char *)g_card_state + 0x1c))
#define g_card6_old (*(int *)((char *)g_card_state + 0x30))
#define g_card6_next (*(int *)((char *)g_card_state + 0x34))
#define g_card7_old (*(int *)((char *)g_card_state + 0x38))
#define g_card7_next (*(int *)((char *)g_card_state + 0x3c))
#define g_card8_old (*(int *)((char *)g_card_state + 0x40))
#define g_card8_next (*(int *)((char *)g_card_state + 0x44))
#define g_caption_bottom (*(int *)((char *)g_card_state + 0x4c))
#define g_caption_second (*(int *)((char *)g_card_state + 0x54))
extern volatile int g_chargen_step; /* STANDIN: volatile module-wide for chargen_step_select_member's inc dword ptr; the other increments are written prefix (a volatile postfix reloads the value), the decrements go through a plain view at g_chargen_slot + 4 (a volatile decrement is add -1, not dec) */
/* Rolls `count` dice of `sides` sides, adds `per_die_bonus` to every die and `bonus` to the sum; the result is at least 1.
   Uses the C library rng_next(), seeded from the timer by the review screen. */
unsigned rng_next(void);
int dice_roll(int count, int sides, int per_die_bonus, int bonus)
{
    int total, i;
    total = 0;
    for (i = 0; i < count; i++) {
        total += (rng_next() * sides >> 15) + 1;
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
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern int pf_ticks(void);
#define pf_ticks ((unsigned (*)(void))pf_ticks)
/* @fragment CODE2:m2c0c0:5 */

#undef pf_ticks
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
