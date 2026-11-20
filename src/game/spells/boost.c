/* @modular CODE2 */
#include "c2state.h"
/* The effects of the spells that buff the party or a member (docs/REFACTOR.md 6.4 step 3.11): what spell_party_buff,
   spell_invisibility, spell_strength_boost and spell_dexterity_boost (cast.c) do to the party once their sound, panel
   redraw and animation are over.  Made in
   phase 3: no original, no row in the symbol database. */
#include "records.h"
#include "codes.h"
#include "c2rules.h"
#include "c2hud.h"
#define g_portrait_dirty ((unsigned char *)&g_portrait_dirty) /* STANDIN: view, the four portrait-redraw flags (g_portrait_dirty_1.._3 follow) as an array */
extern int party_class_level(int, int), clock_game_ticks(void), member_add_strength(int, int);
#define EFFECT_STRENGTH  0x1000     /* effect bit 12 */
#define EFFECT_DEXTERITY 0x2000     /* effect bit 13 */

/* Strength (effect bit 12) on `member`: the effect runs for cleric level hours of the game clock; the bonus is
   1 + cleric level / 3, capped so that the rolled strength reaches at most 17 for race 2 and 18 for the others; it is
   added through member_add_strength, whose result is kept to be taken back when the effect ends. */
void spell_strength_boost_apply(int member)
{
    struct party_member *p = &g->party[member];
    int duration, bonus;
    p->effects |= EFFECT_STRENGTH;
    duration = party_class_level(CLASS_CLERIC, member) * CLOCK_TICKS_PER_HOUR;
    p->effect_timer[12] = clock_game_ticks() + duration;
    bonus = party_class_level(CLASS_CLERIC, member) / 3 + 1;
    if (p->race == 2) { if (p->ability[ABIL_STR][AB_ROLLED] + bonus > 0x11) bonus = 0x11 - p->ability[ABIL_STR][AB_ROLLED]; }
    else if (p->ability[ABIL_STR][AB_ROLLED] + bonus > 0x12) bonus = 0x12 - p->ability[ABIL_STR][AB_ROLLED];
    p->strength_boost = member_add_strength(member, bonus);
}

/* Dexterity (effect bit 13) on `member`: as strength, for the current dexterity, capped at 19 for races 2 and 5 and 18
   for the others; the bonus is added to the current dexterity and kept. */
void spell_dexterity_boost_apply(int member)
{
    struct party_member *p = &g->party[member];
    int duration, bonus;
    p->effects |= EFFECT_DEXTERITY;
    duration = party_class_level(CLASS_CLERIC, member) * CLOCK_TICKS_PER_HOUR;
    p->effect_timer[13] = clock_game_ticks() + duration;
    bonus = party_class_level(CLASS_CLERIC, member) / 3 + 1;
    if (p->race == 2 || p->race == 5) { if (p->ability[ABIL_DEX][AB_CUR] + bonus > 0x13) bonus = 0x13 - p->ability[ABIL_DEX][AB_CUR]; }
    else if (p->ability[ABIL_DEX][AB_CUR] + bonus > 0x12) bonus = 0x12 - p->ability[ABIL_DEX][AB_CUR];
    p->dex_boost = bonus;
    p->ability[ABIL_DEX][AB_CUR] += bonus;
}

/* The party buff (effect bit 21) cast by `caster`: every member who is not gone gets it (portrait marked for redraw),
   running for the caster's cleric level hours of the game clock (the level and the clock are read per member). */
void spell_party_buff_apply(int caster)
{
    int member, duration;
    for (member = 0; member < 4; member++) {
        if (g->party[member].status & MEMBER_GONE) continue;
        g_portrait_dirty[member] = 1;
        g->party[member].effects |= 0x200000;
        duration = party_class_level(CLASS_CLERIC, caster) * CLOCK_TICKS_PER_HOUR;
        g->party[member].effect_timer[21] = clock_game_ticks() + duration;
    }
}

/* Invisibility cast by `caster`: the portraits of the members who are not gone are marked for redraw and the caster
   becomes invisible (EFFECT_INVISIBLE; set once per such member, so not at all when every member is gone). */
void spell_invisibility_apply(int caster)
{
    int member;
    for (member = 0; member < 4; member++) {
        if (g->party[member].status & MEMBER_GONE) continue;
        g_portrait_dirty[member] = 1;
        g->party[caster].effects |= EFFECT_INVISIBLE;
    }
}
