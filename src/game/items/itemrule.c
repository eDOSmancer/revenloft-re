/* @modular CODE2 */
#include "c2state.h"
/* The rules of the item uses of item_use_hand (use.c; lane 4.U2): the charges of the charged items, the potions, the
   detect enemies charge, the staff that holds a monster, the ointment's test and the relics of the ending.  The
   dispatcher keeps the hand buttons, the sounds, the messages, the direction and monster pickers, the missiles (which
   draw) and the screens; the rules change the item, party and monster state and return what it has to show.  Made in
   phase 4: no original, no row in the symbol database. */
#include "records.h"
#include "world.h"
#include "codes.h"
#include "dice.h"
#include "c2rules.h"
#include "c2eng.h"
#include "c2items.h"
#include "c2lib.h"
#include "c2party.h"
#include "c2spell.h"
#include "c2story.h"

/* Has the charged item `id` a charge left (g_item_charges, indexed by the item's sub type)? */
int item_charge_left(int id)
{
    return cmbt->item_charges[ITEMS[id].sub] != 0;
}

/* One charge of item `id` is used; 1 when it was the last one (the item is used up). */
int item_charge_spend(int id)
{
    return --cmbt->item_charges[ITEMS[id].sub] == 0;
}

/* The missile kind a charged wand fires: 0 (items 0x4c, 0x14a .. 0x14d), 6 (0x4e) or 3 (0x4d, 0x14e, 0x14f). */
int item_wand_missile(int id)
{
    if (id == 0x4e) return 6;
    if (id == 0x4d || id == 0x14e || id == 0x14f) return 3;
    return 0;
}

/* Member `member` uses the detect enemies charge: the effect for 0x708 game ticks, one more detecting member. */
void member_detect_enemies(int member)
{
    g->party[member].effects |= EFFECT_DETECT_ENEMY;
    g->party[member].effect_timer[25] = clock_game_ticks() + 0x708;
    g_detect_enemies_count++;
}

/* The staff holds monster `mon`: unless it is of type 8 it gets flag 8 and a timer of 0 .. 4 times 180 ticks. */
void item_staff_hold(int mon)
{
    if (gh->monsters[mon].type != 8) {
        gh->monsters[mon].flags |= 8;
        gh->monsters[mon].timer = ((unsigned)(rng_next() * 5) >> 15) * 180;
    }
}

/* Member `member` drinks potion `id`: fire resistance (0x3d), giant strength (0x3e: strength raised by up to 0x14
   points, the change saved to be taken back) or speed (0x40), each for 1d4+4 times ten hours.  The dice are rolled
   before the clock is read (as in the original's code). */
void item_potion_drink(int member, int id)
{
    struct party_member *pm = &g->party[member];
    int duration;
    switch (id) {
    case 0x3d:
        pm->effects |= EFFECT_FIRE_RESIST;
        duration = dice_roll(1, 4, 0, 4) * CLOCK_TICKS_PER_TEN_HOURS;
        pm->effect_timer[19] = duration + clock_game_ticks();
        break;
    case 0x3e:
        pm->giant_strength_saved = member_add_strength(member, 0x14);
        pm->effects |= EFFECT_GIANT_STR;
        duration = dice_roll(1, 4, 0, 4) * CLOCK_TICKS_PER_TEN_HOURS;
        pm->effect_timer[23] = duration + clock_game_ticks();
        break;
    case 0x40:
        pm->effects |= EFFECT_SPEED;
        duration = dice_roll(1, 4, 0, 4) * CLOCK_TICKS_PER_TEN_HOURS;
        pm->effect_timer[24] = duration + clock_game_ticks();
        break;
    }
}

/* Is Keoghtom's ointment used on member `member` (it then cures, spell_apply_cure -1)?
   NOTE (original behaviour, B083): the second test is inverted: the ointment is used when the member is hurt or is
   NOT diseased or poisoned, and kept exactly when the member is at full hit points and diseased or poisoned. */
int member_ointment_helps(int member)
{
    return g->party[member].hp != g->party[member].hp_max || !(g->party[member].status & (MEMBER_DISEASED | MEMBER_POISONED));
}

/* The ending item (0x79): 1 when the party holds all five relics (items 0x74, 0x5c, 0x76, 0x8b, 0x77; asked in this
   order, up to the first one missing); otherwise story event 0x35 is queued and 0 returned. */
int item_relics_complete(void)
{
    if (party_has_item(0x74) && party_has_item(0x5c) && party_has_item(0x76) && party_has_item(0x8b) && party_has_item(0x77)) return 1;
    g_pending_story_event = 0x35;
    return 0;
}
