/* @modular CODE2 */
#include "c2state.h"
#include "bssalign.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2world.h"
#include "codes.h"
#include "spells.h"
#include "dice.h"
#include "world.h"
#include <stdio.h>
int rng_next(void);
/* @fragment CODE2:m1c704:2 */

/* Largest hit point total member `member` can have: for every class slot (up to 3) the sum over its levels of the class hit die
   plus the constitution bonus (a fixed gain once past the highest die level: +3 for fighters, paladins and rangers after 9,
   +2 for clerics after 9, +1 for mages after 10, +2 for thieves after 10), divided by the number of classes (multi-class
   members split their hit points).
   NOTE (original behaviour, B054): the switch tests the class SLOT k (0..2), not the class code, so only the first case group
   (the fighter rule, die level 10, +3) is ever used; the cases for clerics, mages and thieves cannot be reached. */
int advance_max_hp(int member)
{
    int lv, total, hit_die, class_level, con_bonus, gain, k, class_code;
    struct party_member *p = &g->party[member];
    total = 0;
    for (k = 0; k != 3; k++) {
        class_code = p->cls[k];
        class_level = p->level[k];
        if (class_code == CLASS_NONE) break;
        hit_die = g_class_hit_die[class_code];
        con_bonus = g_con_hp_bonus[class_code / 3 * 0x13 + p->ability[ABIL_CON][AB_CUR]];
        for (lv = 1; lv <= class_level; lv++) {
            switch (k) {
            case 0: case 1: case 2: if (lv < 10) gain = hit_die + con_bonus; else gain = con_bonus + 3; break;
            case 4: if (lv < 11) gain = hit_die + con_bonus; else gain = con_bonus + 1; break;
            case 3: if (lv < 10) gain = hit_die + con_bonus; else gain = con_bonus + 2; break;
            case 5: if (lv < 11) gain = hit_die + con_bonus; else gain = con_bonus + 2; break;
            }
            total += gain;
        }
    }
    return total / k;
}

#pragma aux dice_roll modify [ebx ecx edx];

/* Level drain, hit point part: member `member` loses the hit points of the level `old_level` it just lost in class `class_code`
   (a roll of the class hit die plus the constitution bonus, or the fixed gain at high levels; at least 1). The maximum hit
   points drop by that amount (not below 1, not above advance_max_hp) and the current hit points are clamped to the maximum. */
void advance_drain_level_hp(int member, int class_code, int old_level)
{
    int roll, loss, con_bonus, hp_limit;
    struct party_member *p = &g->party[member];
    hp_limit = advance_max_hp(member);
    roll = dice_roll(1, g_class_hit_die[class_code], 0, 0);
    con_bonus = g_con_hp_bonus[class_code / 3 * 0x13 + p->ability[ABIL_CON][AB_CUR]];
    loss = 0;
    switch (class_code) {
    case 0: case 1: case 2: if (old_level < 10) loss = roll + con_bonus; else loss = con_bonus + 3; break;
    case 4: if (old_level < 11) loss = roll + con_bonus; else loss = con_bonus + 1; break;
    case 3: if (old_level < 10) loss = roll + con_bonus; else loss = con_bonus + 2; break;
    case 5: if (old_level < 11) loss = roll + con_bonus; else loss = con_bonus + 2; break;
    }
    if (loss < 1) loss = 1;
    p->hp_max -= loss;
    if (p->hp_max < 1) p->hp_max = 1;
    if (p->hp_max > hp_limit) p->hp_max = hp_limit;
    if (p->hp > p->hp_max) p->hp = p->hp_max;
}

/* Level drain (undead touch) on party member `member`: picks the class to drain (the one with the highest level, a random one
   among equals), lowers its level by one, sets its experience to the middle of the new level's range (tables in thousands),
   refits the spell books of mage and priest classes, closes the member's spell panel if it needs a refresh, posts the
   message and takes the hit points of the lost level (advance_drain_level_hp). A level 1 member dies instead: hit points 0,
   class level 0, status dead with disease/poison/paralysis cleared. */
void advance_drain_level(int member)
{
    int class_slot, old_level, cls, level;
    struct party_member *p = &g->party[member];
    if (p->cls[1] == CLASS_NONE) class_slot = 0;
    else if (p->cls[2] == CLASS_NONE) {
        class_slot = (unsigned)rng_next() * 2 >> 15;
        if (p->level[1] > p->level[0]) class_slot = 1;
        if (p->level[0] > p->level[1]) class_slot = 0;
    } else {
        class_slot = (unsigned)rng_next() * 3 >> 15;
        if (p->level[2] > p->level[0] && p->level[2] > p->level[1]) class_slot = 2;
        if (p->level[1] > p->level[0] && p->level[1] > p->level[2]) class_slot = 1;
        if (p->level[0] > p->level[1] && p->level[0] > p->level[2]) class_slot = 0;
    }
    old_level = p->level[class_slot];
    if (old_level > 1) {
        level = --p->level[class_slot];
        cls = p->cls[class_slot];
        /* the experience table holds the minimum of level L + 1 at [L]: the new level's range is [level - 1] .. [level] */
        p->xp[class_slot] = g_xp_table[cls][level - 1] * 1000 + (g_xp_table[cls][level] - g_xp_table[cls][level - 1]) * 1000 / 2;
        if (p->cls[0] == CLASS_PALADIN) spellbook_fit_priest_slots(member, p->level[0]);
        if (p->cls[0] == CLASS_MAGE) spellbook_fit_mage_slots(member, p->level[0]);
        if (p->cls[1] == CLASS_MAGE) spellbook_fit_mage_slots(member, p->level[1]);
        if (p->cls[2] == CLASS_MAGE) spellbook_fit_mage_slots(member, p->level[2]);
        if (p->cls[0] == CLASS_CLERIC) spellbook_fit_priest_slots(member, p->level[0]);
        if (p->cls[1] == CLASS_CLERIC) spellbook_fit_priest_slots(member, p->level[1]);
        if (p->cls[2] == CLASS_CLERIC) spellbook_fit_priest_slots(member, p->level[2]);
        (&g_portrait_dirty)[member] = 1;
        if ((&g_spellpanel_open)[member / 2] && (&g_spellpanel_member)[member / 2] == member) (&g_spellpanel_open)[member / 2] = 2;
        sprintf(g_text_buf, g_fmt_loses_level, p->name);
        hud_msg_post(g_text_buf);
        advance_drain_level_hp(member, p->cls[class_slot], old_level);
        return;
    }
    if (old_level == 1) {
        p->hp = 0;
        p->level[class_slot] = 0;
        p->status |= MEMBER_DEAD;
        p->status &= ~(MEMBER_DISEASED | MEMBER_POISONED | MEMBER_PARALYSED);
        if ((&g_spellpanel_open)[member / 2] && (&g_spellpanel_member)[member / 2] == member) {
            (&g_portrait_dirty)[member / 2 * 2] = 1;
            (&g_spellpanel_open)[member / 2] = 0;
            (&g_portrait_dirty)[member / 2 * 2 + 1] = 1;
        }
    }
}
/* @modular CODE2 */
#include <stdlib.h>
#include "records.h"
/* @fragment CODE2:m1c704:4 */

#include "chars.h"

#define REC_S8(member, o) (*(signed char *)(CHAR_REC(member) + (o)))
#define REC_S16(member, o) (*(short *)(CHAR_REC(member) + (o)))
/* THAC0 of member `member` from its highest class level: 20 minus (level divided by the class's levels-per-step) times the
   class's points per step (tables g_thac0_table_div0 / g_thac0_table, two bytes per class). */
int advance_thac0(int member)
{
    int class_count, k, best_level, best_slot;
    class_count = 1;
    if (REC_S8(member, 0x16) != -1) class_count = 2;
    if (REC_S8(member, 0x17) != -1) class_count++;
    best_level = 0;
    for (k = 0; k < class_count; k++) {
        if (REC_S16(member, 0x20 + k * 2) > best_level) { best_level = REC_S16(member, 0x20 + k * 2); best_slot = k; }
    }
    return 0x14 - best_level / *((unsigned char *)&g_thac0_table_div0 + REC_S8(member, 0x15 + best_slot) * 2) * *((unsigned char *)&g_thac0_table + REC_S8(member, 0x15 + best_slot) * 2);
}

#undef REC_S8
#undef REC_S16

#pragma aux dice_roll modify [ebx ecx edx];

/* Hit points for a level gained by member `member` in class slot `class_slot` (new level `new_level`): rolls the class hit die (at
   least 1) and adds the constitution bonus, or takes the fixed gain at high levels (+3 fighters, paladins, rangers after level 9;
   +2 clerics after 9; +1 mages after 10; +2 thieves after 10); at least 1; a multi-class member gets half (two classes) or a
   third (three) of it. Added to the maximum and the current hit points. */
void advance_gain_level_hp(int member, int class_slot, int new_level)
{
    int roll, hp_roll, con_bonus, gain;
    struct party_member *p = &g->party[member];
    roll = dice_roll(1, g_class_hit_die[p->cls[class_slot]], 0, 0);
    hp_roll = roll;
    con_bonus = g_con_hp_bonus[p->cls[class_slot] / 3 * 0x13 + p->ability[ABIL_CON][AB_CUR]];
    if (roll < 1) hp_roll = 1;
    switch (p->cls[class_slot]) {
    case 0: case 1: case 2: if (new_level < 10) gain = hp_roll + con_bonus; else gain = con_bonus + 3; break;
    case 4: if (new_level < 11) gain = hp_roll + con_bonus; else gain = con_bonus + 1; break;
    case 3: if (new_level < 10) gain = hp_roll + con_bonus; else gain = con_bonus + 2; break;
    case 5: if (new_level < 11) gain = hp_roll + con_bonus; else gain = con_bonus + 2; break;
    }
    if (gain < 1) gain = 1;
    if (p->cls[1] != CLASS_NONE) {
        if (p->cls[2] != CLASS_NONE) gain /= 3;
        else gain /= 2;
    }
    p->hp_max += gain;
    p->hp += gain;
}
