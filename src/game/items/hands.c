/* @modular CODE2 */
/* The hand slots of a party member and the healing potion (docs/REFACTOR.md 6.4 step 3.11): the state part of
   hud_clear_hand, hud_set_hand_cooldown and item_potion_heal (use.c), which keep the hand button drawing, the page
   copy, the sound and the messages.  Made in phase 3: no original, no row in the symbol database. */
#include "records.h"
#include "c2rules.h"
extern struct party_member g_party[4]; extern unsigned char g_portrait_dirty[];
extern void party_set_slot_identified(int, int, int); extern int clock_game_ticks(void);

/* Empties hand slot `hand` of member `who`: the inventory entry becomes -1 and its identified flag is cleared. */
void member_hand_clear(int who, int hand)
{
    g_party[who].inv[14 + hand] = -1;   /* the two hand slots are inv[14], inv[15] */
    party_set_slot_identified(who, hand + 0xe, 0);
}

/* Hand `hand` of member `member` cannot be used for `duration` game ticks from now (nothing when `duration` is 0). */
void member_hand_cooldown(int member, int hand, int duration)
{
    if (duration) g_party[member].hand_cooldown[hand] = duration + clock_game_ticks();
}

/* Does member `member` need healing (hit points below - or above - the maximum)? */
int member_needs_healing(int member)
{
    return g_party[member].hp != g_party[member].hp_max;
}

/* A healing potion heals member `member` by `amount` hit points, capped at the maximum (a member above it is set to
   it). */
void member_heal(int member, int amount)
{
    g_party[member].hp += amount;
    if (g_party[member].hp > g_party[member].hp_max) g_party[member].hp = g_party[member].hp_max;
}
