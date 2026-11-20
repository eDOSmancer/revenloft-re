/* @modular CODE2 */
#include "c2state.h"
/* The member target of the spells cast on a party member (docs/REFACTOR.md 6.4 step 3.11): which portrait a click
   hits, whether the member may receive the spell, and the effect it gets.  spell_cast_on_member (cast.c) keeps the
   prompt, the party panels, the mouse wait, the sound, the animation and the cures (spell_apply_cure).  Made in phase
   3: no original, no row in the symbol database. */
#include "records.h"
#include "codes.h"
#include "spells.h"
#include "c2rules.h"
#include "c2world.h"
#define g_click_boxes ((short (*)[4])g_click_boxes) /* STANDIN: view of the click boxes as rows of four shorts (x0, y0, x1, y1) */
extern int clock_game_ticks(void), dice_roll(int, int, int, int), party_class_level(int, int);
#pragma aux dice_roll modify [ebx ecx edx];

/* The member whose portrait box (click boxes 4, 8, 12, 16, edges included) holds the click; the first box that holds
   it counts; -1 when none does. */
int spell_member_at_click(int click_x, int click_y)
{
    int box;
    for (box = 4; box <= 16; box += 4)
        if (click_x >= g_click_boxes[box][0] && click_x <= g_click_boxes[box][2] && click_y >= g_click_boxes[box][1] && click_y <= g_click_boxes[box][3]) return box / 4 - 1;
    return -1;
}

/* May member `target` receive `spell_or_effect`?  Raise Dead: any member not gone; Remove Paralysis: a paralysed one;
   Neutralize / Slow Poison: a poisoned one; Cure Disease: a diseased one; everything else: a living one. */
int spell_member_targetable(int spell_or_effect, int target)
{
    unsigned short st = g->party[target].status;
    if (spell_or_effect == SPELL_RAISE_DEAD) return !(st & MEMBER_GONE);
    if (spell_or_effect == SPELL_REMOVE_PARALYSIS) return (st & MEMBER_PARALYSED) != 0;
    if (spell_or_effect == SPELL_NEUTRALIZE_POISON || spell_or_effect == SPELL_SLOW_POISON) return (st & MEMBER_POISONED) != 0;
    if (spell_or_effect == SPELL_CURE_DISEASE) return (st & MEMBER_DISEASED) != 0;
    return st < MEMBER_DEAD;
}

/* The effect of a spell that is not a cure on member `target`: the effect bits `effect_mask`; with a duration, effect
   timer `spell_or_effect` runs until the game clock + duration * tick_unit; Stoneskin adds 1d4 + (caster's mage level /
   2) to +0x1f2, effect bit 11 1d8 to the second absorption pool. */
void spell_member_effect_apply(int effect_mask, int spell_or_effect, int duration, int caster, int tick_unit, int target)
{
    struct party_member *p = &g->party[target];
    p->effects |= effect_mask;
    if (duration) p->effect_timer[spell_or_effect] = clock_game_ticks() + duration * tick_unit;
    if (effect_mask == EFFECT_STONESKIN) p->unk_1f2 += dice_roll(1, 4, 0, party_class_level(CLASS_MAGE, caster) / 2);
    if (effect_mask == 0x800) p->absorb_extra += dice_roll(1, 8, 0, 0);
}

/* After the cast on `target`: effect 0 (Armour) clears its timer and gives the member's mage level + 8 points of armour
   absorption. */
void spell_member_cast_end(int spell_or_effect, int target)
{
    if (spell_or_effect != 0) return;
    g->party[target].effect_timer[0] = 0;
    g->party[target].armour_absorb = party_class_level(CLASS_MAGE, target) + 8;
}
