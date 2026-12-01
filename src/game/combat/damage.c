/* @modular CODE2 */
#include "c2state.h"
/* Damage to a party member (docs/REFACTOR.md 6.4 step 3.11): the rules of combat_damage_member (combat.c), which keeps
   the game clock read, dispel magic on death, the Irmgarde lookup and the game over sequence.  Made in phase 3: no
   original, no row in the symbol database. */
#include "c2rules.h"
#include "c2story.h"
#include "c2world.h"
#include "c2hud.h"
#include "c2spbook.h"
#define MEMBER_DOWN_MASK 0xd040     /* gone, dead, paralysed or state 0x40 */
extern int quest_flag_test(int);

/* Member `member` takes `dmg` points at game clock `now`: records the damage and the tick until which the member shows
   the hurt portrait (now + 54); the damage is absorbed in turn by the armour spell pool (+0x117, ending Armour when used
   up), the second absorption pool (+0x1ea) and the temporary hit points (+0x113) before it reduces the hit points
   (+0x1c); the portrait is marked for redraw.  At 0 or less hit points the member dies (hit points 0, dead set,
   disease / poison / paralysis cleared) and 1 is returned, else 0. */
int combat_member_absorb_damage(int member, int dmg, int now)
{
    g->party[member].last_damage[2] = dmg;
    g->party[member].hand_ready[2] = now + 0x36;
    if (g->party[member].armour_absorb != 0) {
        g->party[member].armour_absorb -= dmg;
        if (g->party[member].armour_absorb <= 0) {
            g->party[member].armour_absorb = 0;
            g->party[member].effects &= ~1;
        }
    }
    if (g->party[member].absorb_extra != 0) {
        if (dmg >= g->party[member].absorb_extra) { dmg -= g->party[member].absorb_extra; g->party[member].absorb_extra = 0; }
        else { g->party[member].absorb_extra -= dmg; dmg = 0; }
    }
    if (g->party[member].temp_hp != 0) {
        if (dmg >= g->party[member].temp_hp) { dmg -= g->party[member].temp_hp; g->party[member].temp_hp = 0; }
        else { g->party[member].temp_hp -= dmg; dmg = 0; }
    }
    g->party[member].hp -= dmg;
    pnl->portrait_dirty[member] = 1;
    if (g->party[member].hp > 0) return 0;
    g->party[member].hp = 0;
    g->party[member].status |= 0x4000;
    g->party[member].status &= 0xe3ff;
    return 1;
}

/* After the death of `member` (its magic dispelled): an open spell panel of that member is closed (both portraits of
   the panel redrawn); when it is Irmgarde (`irmgarde`: her party index, -1 when she is not in the party) and quest flag
   0x46 is not set, story event 0x6a is queued. */
void combat_member_died(int member, int irmgarde)
{
    int panel = member / 2;
    if (pnl->spellpanel_open[panel] && member == pnl->spellpanel_member[panel]) {
        pnl->portrait_dirty[panel * 2] = 1;
        pnl->spellpanel_open[panel] = 0;
        pnl->portrait_dirty[panel * 2 + 1] = 1;
    }
    if (member == irmgarde && quest_flag_test(0x46) == 0) g_pending_story_event = 0x6a;
}

/* Is the whole party out of action (every member gone, dead, paralysed or in state 0x40)? */
int combat_party_all_down(void)
{
    return (g->party[0].status & MEMBER_DOWN_MASK) && (g->party[1].status & MEMBER_DOWN_MASK) && (g->party[2].status & MEMBER_DOWN_MASK) && (g->party[3].status & MEMBER_DOWN_MASK);
}
