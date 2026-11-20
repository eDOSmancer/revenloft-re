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
#include "chars.h"
#define g_portrait_dirty ((unsigned char *)&g_portrait_dirty) /* STANDIN: view, the four portrait-redraw flags (g_portrait_dirty_1.._3 follow) as an array */
#include "chars.h"
#include "chars.h"
#include "dice.h"
#include "world.h"
#include "world.h"
#include "chars.h"
#include "dice.h"
#include "world.h"
int rng_next(void);
#define g_member0_flags (g->party[0].status)
#define PARTY_BYTES ((char *)&g->party)
#define g_member0_hp (*(short *)((char *)&g->party + 28)) /* STANDIN: view, g_party + 0x1c */
extern int g_party0_last_dmg_taken, g_party0_hurt_until, g_party0_armour_hp; extern char g_irmgarde[];
#define g_spellpanel_member ((int *)&g_spellpanel_member) /* STANDIN: view, the members of the two spell panels (g_spellpanel_member_1 follows) as an array */
#undef PARTY_BYTES
#include "chars.h"
#include "dice.h"
#include "chars.h"
#include "dice.h"
/* @fragment CODE2:m1c704:2 */

#define CLASS_BASE ((signed char *)&g_member0_class0)
#define LEVEL_BASE ((short *)&g_member0_level)
extern signed char g_class_hit_die[], g_con_hp_bonus[];
#define g_member0_con ((unsigned char *)((char *)&g->party + 55)) /* STANDIN: view, g_party + 0x37 */

/* Largest hit point total member `member` can have: for every class slot (up to 3) the sum over its levels of the class hit die
   plus the constitution bonus (a fixed gain once past the highest die level: +3 for fighters, paladins and rangers after 9,
   +2 for clerics after 9, +1 for mages after 10, +2 for thieves after 10), divided by the number of classes (multi-class
   members split their hit points).
   NOTE (original behaviour): the switch tests the class SLOT k (0..2), not the class code, so only the first case group
   (the fighter rule, die level 10, +3) is ever used; the cases for clerics, mages and thieves cannot be reached. */
int advance_max_hp(int member)
{
    int lv, total, hit_die, class_level, con_bonus, gain, k, class_code;
    total = 0;
    for (k = 0; k != 3; k++) {
        class_code = CLASS_BASE[member * MEMBER_SIZE + k];
        class_level = *(short *)((char *)LEVEL_BASE + member * MEMBER_SIZE + k * 2);
        if (class_code == -1) break;
        hit_die = g_class_hit_die[class_code];
        con_bonus = g_con_hp_bonus[class_code / 3 * 0x13 + g_member0_con[member * MEMBER_SIZE]];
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

#undef CLASS_BASE
#undef LEVEL_BASE

#define HP_BASE ((short *)&g_member0_hp)

#pragma aux dice_roll modify [ebx ecx edx];
extern signed char g_class_hit_die[], g_con_hp_bonus[];
#define g_member0_maxhp ((short *)((char *)&g->party + 30)) /* STANDIN: view, g_party + 0x1e */

/* Level drain, hit point part: member `member` loses the hit points of the level `old_level` it just lost in class `class_code`
   (a roll of the class hit die plus the constitution bonus, or the fixed gain at high levels; at least 1). The maximum hit
   points drop by that amount (not below 1, not above advance_max_hp) and the current hit points are clamped to the maximum. */
void advance_drain_level_hp(int member, int class_code, int old_level)
{
    int roll, loss, con_bonus, hp_limit;
    hp_limit = advance_max_hp(member);
    roll = dice_roll(1, g_class_hit_die[class_code], 0, 0);
    con_bonus = g_con_hp_bonus[class_code / 3 * 0x13 + g_member0_con[member * MEMBER_SIZE]];
    loss = 0;
    switch (class_code) {
    case 0: case 1: case 2: if (old_level < 10) loss = roll + con_bonus; else loss = con_bonus + 3; break;
    case 4: if (old_level < 11) loss = roll + con_bonus; else loss = con_bonus + 1; break;
    case 3: if (old_level < 10) loss = roll + con_bonus; else loss = con_bonus + 2; break;
    case 5: if (old_level < 11) loss = roll + con_bonus; else loss = con_bonus + 2; break;
    }
    if (loss < 1) loss = 1;
    *(short *)((char *)g_member0_maxhp + member * MEMBER_SIZE) -= loss;
    if (*(short *)((char *)g_member0_maxhp + member * MEMBER_SIZE) < 1) *(short *)((char *)g_member0_maxhp + member * MEMBER_SIZE) = 1;
    if (*(short *)((char *)g_member0_maxhp + member * MEMBER_SIZE) > hp_limit) *(short *)((char *)g_member0_maxhp + member * MEMBER_SIZE) = hp_limit;
    if (*(short *)((char *)HP_BASE + member * MEMBER_SIZE) > *(short *)((char *)g_member0_maxhp + member * MEMBER_SIZE)) *(short *)((char *)HP_BASE + member * MEMBER_SIZE) = *(short *)((char *)g_member0_maxhp + member * MEMBER_SIZE);
}

#undef HP_BASE

#define g_spellpanel_open ((unsigned char *)&g_spellpanel_open)
#define PARTY_BYTES ((char *)&g->party)
#define STATUS_BASE ((char *)&g_member0_flags)
#define HP_BASE ((char *)&g_member0_hp)
#define LEVEL_BASE ((char *)&g_member0_level)
int rng_next(void);
int sprintf(char *, const char *, ...);
/* the high byte of the member status word (bit 0x100 and up) */
struct status_hi { unsigned char possessed_held : 2, ailments : 3, state_2000 : 1, dead : 1, gone : 1; };
extern struct status_hi g_party0_state_hi[];
#define PARTY_S8(o, i) ((signed char)PARTY_BYTES[(i) + (o)])
extern char g_text_buf[];
#define g_member0_xp ((int *)((char *)&g->party + 38)) /* STANDIN: view, g_party + 0x26 */
extern unsigned short g_xp_table_head[][20], g_xp_table[][20];
#define LEVEL_OF(member, class_slot) (*(short *)(PARTY_BYTES + 0x20 + (class_slot) * 2 + (member) * MEMBER_SIZE))
#define LEVEL0 (*(short *)(PARTY_BYTES + 0x20 + member * MEMBER_SIZE))
#define LEVEL1 (*(short *)(PARTY_BYTES + 0x22 + member * MEMBER_SIZE))
#define LEVEL2 (*(short *)(PARTY_BYTES + 0x24 + member * MEMBER_SIZE))
/* Level drain (undead touch) on party member `member`: picks the class to drain (the one with the highest level, a random one
   among equals), lowers its level by one, sets its experience to the middle of the new level's range (tables in thousands),
   refits the spell books of mage and priest classes, closes the member's spell panel if it needs a refresh, posts the
   message and takes the hit points of the lost level (advance_drain_level_hp). A level 1 member dies instead: hit points 0,
   class level 0, status dead with disease/poison/paralysis cleared. */
void advance_drain_level(int member)
{
    int class_slot, old_level;
    if (PARTY_S8(0x16, member * MEMBER_SIZE) == CLASS_NONE) class_slot = 0;
    else if (PARTY_S8(0x17, member * MEMBER_SIZE) == CLASS_NONE) {
        class_slot = (unsigned)rng_next() * 2 >> 15;
        if (LEVEL1 > LEVEL0) class_slot = 1;
        if (LEVEL0 > LEVEL1) class_slot = 0;
    } else {
        class_slot = (unsigned)rng_next() * 3 >> 15;
        if (LEVEL2 > LEVEL0 && LEVEL2 > LEVEL1) class_slot = 2;
        if (LEVEL1 > LEVEL0 && LEVEL1 > LEVEL2) class_slot = 1;
        if (LEVEL0 > LEVEL1 && LEVEL0 > LEVEL2) class_slot = 0;
    }
    old_level = LEVEL_OF(member, class_slot);
    if (old_level > 1) {
        LEVEL_OF(member, class_slot)--;
        *(int *)(PARTY_BYTES + 0x26 + member * MEMBER_SIZE + class_slot * 4) = g_xp_table_head[PARTY_S8(0x15, member * MEMBER_SIZE + class_slot)][LEVEL_OF(member, class_slot)] * 1000 + (g_xp_table[PARTY_S8(0x15, member * MEMBER_SIZE + class_slot)][LEVEL_OF(member, class_slot)] - g_xp_table_head[PARTY_S8(0x15, member * MEMBER_SIZE + class_slot)][LEVEL_OF(member, class_slot)]) * 1000 / 2;
        if (PARTY_S8(0x15, member * MEMBER_SIZE) == CLASS_PALADIN) spellbook_fit_priest_slots(member, LEVEL0);
        if (PARTY_S8(0x15, member * MEMBER_SIZE) == CLASS_MAGE) spellbook_fit_mage_slots(member, LEVEL0);
        if (PARTY_S8(0x16, member * MEMBER_SIZE) == CLASS_MAGE) spellbook_fit_mage_slots(member, LEVEL1);
        if (PARTY_S8(0x17, member * MEMBER_SIZE) == CLASS_MAGE) spellbook_fit_mage_slots(member, LEVEL2);
        if (PARTY_S8(0x15, member * MEMBER_SIZE) == CLASS_CLERIC) spellbook_fit_priest_slots(member, LEVEL0);
        if (PARTY_S8(0x16, member * MEMBER_SIZE) == CLASS_CLERIC) spellbook_fit_priest_slots(member, LEVEL1);
        if (PARTY_S8(0x17, member * MEMBER_SIZE) == CLASS_CLERIC) spellbook_fit_priest_slots(member, LEVEL2);
        g_portrait_dirty[member] = 1;
        if (g_spellpanel_open[member / 2] && g_spellpanel_member[member / 2] == member) g_spellpanel_open[member / 2] = 2;
        sprintf(g_text_buf, g_fmt_loses_level, PARTY_BYTES + member * MEMBER_SIZE);
        hud_msg_post(g_text_buf);
        advance_drain_level_hp(member, PARTY_S8(0x15, class_slot + member * MEMBER_SIZE), old_level);
        return;
    }
    if (old_level == 1) {
        *(short *)(PARTY_BYTES + 0x1c + member * MEMBER_SIZE) = 0;
        LEVEL_OF(member, class_slot) = 0;
        ((struct status_hi *)(PARTY_BYTES + 0x11 + member * MEMBER_SIZE))->dead = 1;
        ((struct status_hi *)(PARTY_BYTES + 0x11 + member * MEMBER_SIZE))->ailments = 0;
        if (g_spellpanel_open[member / 2] && g_spellpanel_member[member / 2] == member) {
            g_portrait_dirty[member / 2 * 2] = 1;
            g_spellpanel_open[member / 2] = 0;
            g_portrait_dirty[member / 2 * 2 + 1] = 1;
        }
    }
}
/* @modular CODE2 */
#undef g_spellpanel_open
#undef PARTY_BYTES
#undef STATUS_BASE
#undef HP_BASE
#undef LEVEL_BASE
#undef PARTY_S8
#undef LEVEL_OF
#undef LEVEL0
#undef LEVEL1
#undef LEVEL2
#include <stdlib.h>
#include "records.h"
#define g_spellpanel_open ((unsigned char *)&g_spellpanel_open)
#undef g_spellpanel_open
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

#define CLASS_BASE ((signed char *)&g_member0_class0)
#define HP_BASE ((short *)&g_member0_hp)

#pragma aux dice_roll modify [ebx ecx edx];
#define g_member0_class1 ((signed char *)((char *)&g->party + 22)) /* STANDIN: view, g_party + 0x16 */
#define g_member0_class2 ((signed char *)((char *)&g->party + 23)) /* STANDIN: view, g_party + 0x17 */
extern signed char g_class_hit_die[], g_con_hp_bonus[];

/* Hit points for a level gained by member `member` in class slot `class_slot` (new level `new_level`): rolls the class hit die (at
   least 1) and adds the constitution bonus, or takes the fixed gain at high levels (+3 fighters, paladins, rangers after level 9;
   +2 clerics after 9; +1 mages after 10; +2 thieves after 10); at least 1; a multi-class member gets half (two classes) or a
   third (three) of it. Added to the maximum and the current hit points. */
void advance_gain_level_hp(int member, int class_slot, int new_level)
{
    int roll, hp_roll, con_bonus, gain;
    roll = dice_roll(1, g_class_hit_die[CLASS_BASE[member * MEMBER_SIZE + class_slot]], 0, 0);
    hp_roll = roll;
    con_bonus = g_con_hp_bonus[CLASS_BASE[member * MEMBER_SIZE + class_slot] / 3 * 0x13 + g_member0_con[member * MEMBER_SIZE]];
    if (roll < 1) hp_roll = 1;
    switch ((unsigned char)CLASS_BASE[member * MEMBER_SIZE + class_slot]) {
    case 0: case 1: case 2: if (new_level < 10) gain = hp_roll + con_bonus; else gain = con_bonus + 3; break;
    case 4: if (new_level < 11) gain = hp_roll + con_bonus; else gain = con_bonus + 1; break;
    case 3: if (new_level < 10) gain = hp_roll + con_bonus; else gain = con_bonus + 2; break;
    case 5: if (new_level < 11) gain = hp_roll + con_bonus; else gain = con_bonus + 2; break;
    }
    if (gain < 1) gain = 1;
    if (g_member0_class1[member * MEMBER_SIZE] != -1) {
        if (g_member0_class2[member * MEMBER_SIZE] != -1) gain /= 3;
        else gain /= 2;
    }
    *(short *)((char *)g_member0_maxhp + member * MEMBER_SIZE) += gain;
    *(short *)((char *)HP_BASE + member * MEMBER_SIZE) += gain;
}
