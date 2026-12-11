/* @modular CODE2 */
#include "c2state.h"
#include "fixes.h"
/* The combat resolution rules (lane 4.U2): the state part of party_attack, combat_monster_attack and
   combat_damage_monster (combat.c), which keep the sounds, the message lines, the redraw of the view and every call
   of a function that draws, posts or runs a dialogue or a script (combat_damage_member, combat_damage_monster itself,
   missile_launch, advance_drain_level, party_award_xp, party_check_all_down).  The rules take the attack's data,
   change the party, monster and level state and return what the caller has to show; they call the dice, the random
   generator and the game rules they need, in the order of the original.  Made in phase 4: no original, no row in the
   symbol database.
   The attack roll is the rule combat_monster_hit_roll: a Stoneskin it finds is used up by the caller of
   combat_monster_strike (spell_effect_expire posts a message; lane 4.V6). */
#include <stdlib.h>
#include "records.h"
#include "world.h"
#include "codes.h"
#include "spells.h"
#include "dice.h"
#include "c2rules.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2level.h"
#include "c2lib.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2spbook.h"
#include "c2story.h"
#include "c2svc.h"
#include "c2world.h"

#define STRENGTH_EXCEPTIONAL 0x12   /* strength 18: has an exceptional percentile */
#define EFFECT_WARD          0x4000 /* the ward against undead and drain attacks (effect timer 14) */
#define MISS_RANGE           0x15000

/* ------------------------------------------------------------------ a monster attacks (combat_monster_attack) */

/* Is member `member` slain by the gaze of a monster of type 0xf?  An active member who fails the saving throw is;
   `*damage` is then all it has left (hit points, the second absorption pool and the temporary hit points). */
int combat_monster_slays(int member, int *damage)
{
    struct party_member *pm = &g->party[member];
    if (pm->status >= MEMBER_DEAD || combat_saving_throw(member)) return 0;
    *damage = pm->hp + pm->absorb_extra + pm->temp_hp;
    return 1;
}

/* The attack roll of a monster (instance `monster`, type record `monster_type`) against party member `member`: 1d20, a
   natural 20 hits, a natural 1 misses; an active Stoneskin absorbs the blow (MHIT_STONESKIN: the caller uses it up);
   Invisible lowers the roll by 2, Bless by 1, Blur by 2; the roll must reach the monster's to-hit value (type +0x22)
   minus the member's armour class (+4 when the monster instance has flag 0x80).  MHIT_HIT or MHIT_MISS otherwise. */
int combat_monster_hit_roll(int member, struct monster_type *monster_type, struct monster *monster)
{
    int roll, need, ac, to_beat, effects;
    roll = dice_roll(1, 20, 0, 0);
    need = roll;
    if (roll == 20) return MHIT_HIT;
    if (roll == 1) return MHIT_MISS;
    ac = party_armour_class(member);
    effects = g->party[member].effects;
    if (effects & EFFECT_STONESKIN) return MHIT_STONESKIN;
    if (effects & EFFECT_INVISIBLE) need = roll - 2;
    if (effects & EFFECT_BLESS) need--;
    if (effects & EFFECT_BLUR) need -= 2;
    to_beat = monster_type->to_hit - ac;
    if (MONSTER_FLAG_WORD(monster) & 0x80) to_beat += 4;
    return need >= to_beat ? MHIT_HIT : MHIT_MISS;
}

/* The first part of a monster's attack: what kind of attack it is, whom it is aimed at and whether it hits.  Type 0xf
   slays (MSTRIKE_SLAY: combat_monster_slays for each member); type 8 in state 2 shoots (MSTRIKE_SHOOT, `blow->angle`
   from its facing); a monster further than 0x15000 from the party on either axis does nothing (MSTRIKE_NONE).  The
   target member comes from the monster's facing relative to the party's (g_monster_target_by_dir; codes 4..7 pick one
   of two members at random after seeding the generator from the clock), and when that member cannot be attacked the
   next one in line (with no sky only the front row or the other member of the same column); nobody (MSTRIKE_NOBODY).
   The attack roll decides MSTRIKE_MISSED, MSTRIKE_STONESKIN (missed: the target's Stoneskin took the blow and is
   to be used up) or MSTRIKE_HIT; a hit rolls the damage dice of the type and the
   ward (effect 0x4000) against undead makes the target strike back.  A target other than Vladislav is then drained
   of a level unless the ward stops it or the saving throw succeeds (`blow->drain`: the caller calls
   advance_drain_level, then combat_monster_afflict). */
int combat_monster_strike(struct monster *monster, struct monster_type *monster_type, struct monster_blow *blow)
{
    int target, first_target, k;
    struct party_member *pm;
    if (monster->type == 0xf) return MSTRIKE_SLAY;
    if (monster->type == 8 && monster->top == 2) {
        blow->angle = (8 - monster->face) * 45;
        if (blow->angle >= 360) blow->angle -= 360;
        return MSTRIKE_SHOOT;
    }
    if (abs(gw->party_x - monster->col) > MISS_RANGE) return MSTRIKE_NONE;
    if (abs(gw->party_y - monster->row) > MISS_RANGE) return MSTRIKE_NONE;
    target = cmbt->monster_target_by_dir[(gvr->party_facing / 45 + monster->face) & 7];
#if FIX_B1122
    /* FIX_B1122 (docs/fixes.md): the game's generator is not reseeded from the tick counter here */
#else
    rng_seed(clock_ticks());
#endif
    switch (target) {
    case 5: case 7: target = (unsigned)rng_next() * 2 >> 15; break;
    case 4: case 6: target = ((unsigned)rng_next() * 2 >> 15) + 1; break;
    }
    first_target = target;
    if (gd->level_header.sky_set != SKY_NONE) {
        while (combat_member_untargetable(target, monster_type)) {
            target = (target + 3) % 4;
            if (target == first_target) return MSTRIKE_NOBODY;
        }
    } else {
        if (g->party[0].status >= MEMBER_DEAD && g->party[1].status >= MEMBER_DEAD && target < 2) target += 2;
        if (combat_member_untargetable(target, monster_type)) {
            k = target ^ 1;
            if (combat_member_untargetable(k, monster_type)) return MSTRIKE_NOBODY;
            target = k;
        }
    }
    blow->target = target;
    blow->vladislav = party_find_npc("VLADISLAV") == target;
    switch (combat_monster_hit_roll(target, monster_type, monster)) {
    case MHIT_MISS: return MSTRIKE_MISSED;
    case MHIT_STONESKIN: return MSTRIKE_STONESKIN;
    }
    pm = &g->party[target];
    blow->damage = dice_roll(monster_type->attack_count, monster_type->attack_sides, monster_type->attack_add, 0);
    blow->retaliate = (monster_type->flags & MTYPE_UNDEAD) && (pm->effects & EFFECT_WARD);
    blow->drain = 0;
    if (!blow->vladislav && (monster_type->flags & 2)) {
        if (pm->effects & EFFECT_WARD) blow->retaliate = 1;
        else if (!combat_saving_throw(target)) blow->drain = 1;
    }
    return MSTRIKE_HIT;
}

/* Strength drain (1 point, back after 2d4 times ten hours) of member `target` unless the ward stops it (the monster
   is struck back) or the saving throw succeeds.  The original's expression `clock_game_ticks() + dice_roll(..) * K`
   leaves the order of the two calls to the compiler; Watcom rolls first: written as two statements in that order. */
static void strength_drain(int target, struct monster_blow *blow)
{
    struct party_member *pm = &g->party[target];
    int recovery;
    if (pm->effects & EFFECT_WARD) blow->retaliate = 1;
    else if (!combat_saving_throw(target)) {
        member_add_strength(target, -1);
        recovery = dice_roll(2, 4, 0, 0) * CLOCK_TICKS_PER_TEN_HOURS;    /* the dice before the clock, as the original's code */
        pm->str_drain_tick = clock_game_ticks() + recovery;
    }
}

/* The second part of a hit (after the level drain): unless the target is Vladislav, the special attacks of the type -
   strength drain (+0x3a bit 4; type 8 only in state 1), paralysis (+0x39 bit 0x20: not an elf against type 0x11, not
   with item 0x86 in a hand or ring 0x45 worn, not when the saving throw succeeds; the target's open spell panel is
   closed), poison (+0x39 bit 1) and disease (+0x3a bit 0x10, not a paladin), each against a saving throw.  Then
   `blow->wound`: the damage is applied (Vladislav is never brought to 10 hit points or below). */
void combat_monster_afflict(struct monster *monster, struct monster_type *monster_type, struct monster_blow *blow)
{
    int target = blow->target, panel;
    struct party_member *pm = &g->party[target];
    if (!blow->vladislav) {
        if (monster_type->flags & 4) {
            if (monster->type != 8) strength_drain(target, blow);
            else if (monster->top == 1) strength_drain(target, blow);
        }
        if ((MTYPE_WORD_39(monster_type) & 0x20) && (monster->type != 0x11 || pm->race != RACE_ELF)
            && pm->inv[SLOT_HAND0] != 0x86 && pm->inv[SLOT_HAND1] != 0x86
            && !party_wears_ring(target, 0x45) && !combat_saving_throw(target)) {
            pm->status |= MEMBER_PARALYSED;
            panel = target / 2;
            if (pnl->spellpanel_open[panel] && target == pnl->spellpanel_member[panel]) {
                pnl->portrait_dirty[panel * 2] = 1;
                pnl->spellpanel_open[panel] = 0;
                pnl->portrait_dirty[panel * 2 + 1] = 1;
            }
        }
        if ((MTYPE_WORD_39(monster_type) & 1) && !combat_saving_throw(target)) pm->status |= MEMBER_POISONED;
        if ((monster_type->flags & 0x10) && pm->cls[0] != CLASS_PALADIN && !combat_saving_throw(target)) pm->status |= MEMBER_DISEASED;
    }
    blow->wound = !blow->vladislav || pm->hp - blow->damage > 10;
}

/* The ward strikes back: 2d6 points of damage to the monster. */
int combat_ward_damage(void)
{
    return dice_roll(2, 6, 0, 0);
}

/* The ward of member `member` is spent (its timer cleared). */
void combat_ward_spent(int member)
{
    g->party[member].effect_timer[14] = 0;
    g->party[member].effects &= ~EFFECT_WARD;
}

/* ------------------------------------------------------------------ damage to a monster (combat_damage_monster) */

/* The monster (instance `monster`, type record `monster_type`) takes `damage`, mode 0 from the party's attack: the
   flee state when the type has a flee threshold, the hit-reaction timer (2 / 1), the hit points (type 0xf takes
   none; type 8 is kept at 10 or more unless in state 3 and only loses them above 10); a hostile type turns aggressive.
   With hit points left: MDMG_HURT.  At 0 or less the death effects of the types: type 0x18 on level 0x19 with quest
   flag 0x3b unset and no company rises again with 1d3 hit points (quest flag 0x3b; MDMG_REVIVED); 0x21 opens the
   wall; 0x12 sets quest flag 0x20; type 9 drops four items and queues story event 1; 0x50 sets quest flag 0x43; type 8
   sets quest flag 0x51 and drops an item (MDMG_TYPE8_DEAD: its scripts and the music follow); else MDMG_DEAD. */
int combat_monster_take_damage(struct monster *monster, struct monster_type *monster_type, int damage, int mode)
{
    if (monster_type->flee) monster->state = 3;
    monster->timer = mode ? 1 : 2;
    if (monster->type == 8) {
        if (monster->top != 3 && monster->hp > 10) {
            monster->hp -= damage;
            if (monster->hp <= 0) monster->hp = 10;
        }
    } else if (monster->type != 0xf) monster->hp -= damage;
    if (mon_type_is_hostile(monster->type)) monster->ai = 1;
    if (monster->hp > 0) return MDMG_HURT;
    switch (monster->type) {
    case 0x18:
        if (!quest_flag_test(0x3b) && g_level == 0x19 && !mon_type18_has_company()) {
            monster->hp = dice_roll(1, 3, 0, 0);
            quest_flag_set(0x3b);
            return MDMG_REVIVED;
        }
        break;
    case 0x21:
        level_open_wall_by_monster(monster);
        break;
    case 0x12:
        quest_flag_set(0x20);
        break;
    case 9:
        floor_item_drop(0x6e, 0x88, 0, monster->col, monster->row, 1, 0);
        floor_item_drop(0x78, 0x87, 0, monster->col, monster->row, 1, 0);
        floor_item_drop(0x82, 0xe9, 0, monster->col, monster->row, 1, 0);
        floor_item_drop(0x8c, 0x74, 0, monster->col, monster->row, 1, 0);
        g_pending_story_event = 1;
        break;
    case 0x50:
        quest_flag_set(0x43);
        break;
    case 8:
        quest_flag_set(0x51);
        floor_item_drop(0x80, 0x74, 0, monster->col, monster->row, 1, 0);
        return MDMG_TYPE8_DEAD;
    }
    return MDMG_DEAD;
}

/* A dead monster leaves: it respawns in a free cell (mon_respawn_random_cell) when its type is one of the three respawn
   types of the level header, otherwise (or when no cell is found) it is marked absent. */
void combat_monster_remove(struct monster *monster, int monster_index)
{
    int k;
    for (k = 0; k < 3; k++)
        if (monster->type == gd->level_header.respawn_types[k] && mon_respawn_random_cell(monster_index)) break;
    if (k == 3) monster->absent = 1;
}

/* ------------------------------------------------------------------ a member attacks (party_attack) */

/* Damage bonus of exceptional strength (18 with a percentile) for the warrior classes: +3 up to 75, +4 up to 90, +5 up
   to 99, +6 for 00. */
static int exceptional_damage_bonus(int str_pct)
{
    if (str_pct <= 0x4b) return 3;
    if (str_pct <= 0x5a) return 4;
    if (str_pct <= 0x63) return 5;
    return 6;
}

/* Damage of the spell items 0x7e..0x86 on monster `mon`, and their sound (`*sfx`: offset from g_snd_base_combat, -1
   none): 0x84 cuts the monster's hit points to its roll and does no damage of its own; 0x7f (Vampiric Touch) rolls
   1d6 per two mage levels of the member. */
static int spell_item_damage(int member, unsigned weapon, struct monster *mon, int *sfx)
{
    int damage = 0;
    switch (weapon) {
    case 0x81: damage = dice_roll(1, 8, 0, 0); break;
    case 0x82: damage = dice_roll(2, 8, 1, 0); *sfx = 9; break;
    case 0x83: damage = dice_roll(3, 8, 3, 0); *sfx = 9; break;
    case 0x7e: damage = dice_roll(1, 4, 0, 0); break;
    case 0x85: damage = dice_roll(1, 4, 4, 2); break;
    case 0x80: *sfx = 0xc; damage = dice_roll(2, 6, 0, 0); break;
    case 0x84:
        damage = dice_roll(1, 4, 0, 0);
        *sfx = 0x24;
        if (mon->hp > damage) mon->hp = damage;
        damage = 0;
        break;
    case 0x86: damage = dice_roll(1, 10, 0, 0); break;
    case 0x7f: damage = dice_roll(party_class_level(4, member) / 2 + 1, 6, 0, 0); break;
    }
    return damage;
}

/* The first part of an attack of member `member` with `weapon` (item number, -1 bare-handed) on monster `target` (-1:
   picked, combat_pick_target): the attack breaks Invisibility; in a level without sky a member of the rear row
   reaches a monster only with a two-handed weapon (`blow->monster` -1: nobody in reach).  The attack roll gives
   `blow->hit`; a hit rolls the damage - bare hands 1d2, the spell items their dice and sound (`blow->sfx`, -1 none),
   weapons their dice plus the strength damage bonus (the table, or the exceptional strength steps for the paladin,
   thief, fighter and ranger) - and applies the staff 0x4a's rules or the monster's immunities.
   NOTE (original behaviour, B057): the staff's tests against a natural 20 compare the attack roll's result (0 or 1)
   with 0x14, so its special effects (kill with a charge, triple damage) never trigger; against monster types 0x17 and
   0x1f it always deals 2d8+6. */
void party_attack_resolve(int member, unsigned weapon, int target, struct member_blow *blow)
{
    int damage, strength, str_pct, str_dmg_adj;
    struct party_member *pm = &g->party[member]; struct monster *mon; struct monster_type *mon_type;
    if (target == -1) target = combat_pick_target(member);
    party_break_invisibility(member);
    if (gd->level_header.sky_set == SKY_NONE && target != -1 && (member & 2) && (weapon == -1 || ITEMS[weapon].grip != ITEM_GRIP_TWO_HANDED)) target = -1;
    blow->monster = target;
    blow->hit = 0;
    blow->damage = 0;
    blow->sfx = -1;
    if (target == -1) return;
    mon = &gh->monsters[target];
    mon_type = &P32_GET(gw->monster_types)[mon->type];
    blow->hit = combat_member_attack_roll(member, mon, mon_type, weapon, 1);
    if (!blow->hit) return;
    strength = pm->ability[ABIL_STR][1];
    str_pct = pm->ability[ABIL_STR_PCT][1];
    if (strength == STRENGTH_EXCEPTIONAL && (member_has_class(member, CLASS_PALADIN) || member_has_class(member, CLASS_THIEF) || member_has_class(member, CLASS_FIGHTER) || member_has_class(member, CLASS_RANGER)))
        str_dmg_adj = exceptional_damage_bonus(str_pct);
    else str_dmg_adj = cmbt->str_dmg_adj[strength - 1];
    if (weapon == -1) damage = dice_roll(1, 2, 0, 0);
    else if (weapon >= ITEM_SPELL_FIRST && weapon <= ITEM_SPELL_LAST) damage = spell_item_damage(member, weapon, mon, &blow->sfx);
    else damage = dice_roll(ITEMS[weapon].dmg_dice, ITEMS[weapon].dmg_sides, ITEMS[weapon].dmg_add, str_dmg_adj);
    if (weapon == 0x4a) {
        if (mon->type == 0x17 || mon->type == 0x1f) {
            if (blow->hit == 0x14) {                                        /* B057: never */
                if (cmbt->item_charges[ITEMS[weapon].sub]) {
                    damage = mon->hp;
                    cmbt->item_charges[ITEMS[weapon].sub]--;
                }
            } else damage = dice_roll(2, 8, 6, 0);
        } else if (blow->hit == 0x14 && cmbt->item_charges[ITEMS[weapon].sub]) {   /* B057: never */
            cmbt->item_charges[ITEMS[weapon].sub]--;
            damage *= 3;
        }
    } else damage = combat_apply_resistance(damage, mon_type, weapon);
    blow->damage = damage;
}

/* The last part of the attack, after the damage is dealt or the miss shown: a hit with Vampiric Touch (0x7f) gives
   the member its damage as temporary hit points; the hand's recovery time is the weapon speed times 9 ticks (18 for
   bare hands and spell items), halved under Haste or Speed; on a hit the hand's ready time (half the recovery from
   now) and its last damage are stored.  Returns the recovery time (the hand's cooldown). */
int party_attack_recovery(int member, int hand, unsigned weapon, const struct member_blow *blow)
{
    int recovery;
    struct party_member *pm = &g->party[member];
    if (blow->hit && weapon == 0x7f) pm->temp_hp = blow->damage;
    if (weapon == -1 || (weapon >= ITEM_SPELL_FIRST && weapon <= ITEM_SPELL_LAST)) recovery = 0x12;
    else recovery = ITEMS[weapon].speed * 9;
    if (pm->effects & (EFFECT_HASTE | EFFECT_SPEED)) recovery /= 2;
    if (blow->hit) {
        pm->hand_ready[hand] = clock_game_ticks() + recovery / 2;
        pm->last_damage[hand] = blow->damage;
    }
    return recovery;
}
