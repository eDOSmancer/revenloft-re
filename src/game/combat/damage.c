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
#define MEMBER_SIZE      0x248
#define MEMBER_DOWN_MASK 0xd040     /* gone, dead, paralysed or state 0x40 */
#define REC(m) ((char *)&g->party + (m) * MEMBER_SIZE)
#define I32(m, off) (*(int *)(REC(m) + (off)))
#define I16(m, off) (*(short *)(REC(m) + (off)))
#define U16(m, off) (*(unsigned short *)(REC(m) + (off)))
#define g_portrait_dirty ((unsigned char *)&g_portrait_dirty) /* STANDIN: view, the four portrait-redraw flags (g_portrait_dirty_1.._3 follow) as an array */
#define g_spellpanel_member ((int *)&g_spellpanel_member) /* STANDIN: view, the members of the two spell panels (g_spellpanel_member_1 follows) as an array */
extern int quest_flag_test(int);

/* Member `member` takes `dmg` points at game clock `now`: records the damage and the tick until which the member shows
   the hurt portrait (now + 54); the damage is absorbed in turn by the armour spell pool (+0x117, ending Armour when used
   up), the second absorption pool (+0x1ea) and the temporary hit points (+0x113) before it reduces the hit points
   (+0x1c); the portrait is marked for redraw.  At 0 or less hit points the member dies (hit points 0, dead set,
   disease / poison / paralysis cleared) and 1 is returned, else 0. */
int combat_member_absorb_damage(int member, int dmg, int now)
{
    I32(member, 0x1b2) = dmg;
    I32(member, 0x1a6) = now + 0x36;
    if (I32(member, 0x117) != 0) {
        I32(member, 0x117) -= dmg;
        if (I32(member, 0x117) <= 0) {
            I32(member, 0x117) = 0;
            I32(member, 0x132) &= ~1;
        }
    }
    if (I32(member, 0x1ea) != 0) {
        if (dmg >= I32(member, 0x1ea)) { dmg -= I32(member, 0x1ea); I32(member, 0x1ea) = 0; }
        else { I32(member, 0x1ea) -= dmg; dmg = 0; }
    }
    if (I32(member, 0x113) != 0) {
        if (dmg >= I32(member, 0x113)) { dmg -= I32(member, 0x113); I32(member, 0x113) = 0; }
        else { I32(member, 0x113) -= dmg; dmg = 0; }
    }
    I16(member, 0x1c) -= dmg;
    g_portrait_dirty[member] = 1;
    if (I16(member, 0x1c) > 0) return 0;
    I16(member, 0x1c) = 0;
    U16(member, 0x10) |= 0x4000;
    U16(member, 0x10) &= 0xe3ff;
    return 1;
}

/* After the death of `member` (its magic dispelled): an open spell panel of that member is closed (both portraits of
   the panel redrawn); when it is Irmgarde (`irmgarde`: her party index, -1 when she is not in the party) and quest flag
   0x46 is not set, story event 0x6a is queued. */
void combat_member_died(int member, int irmgarde)
{
    int panel = member / 2;
    if ((&g_spellpanel_open)[panel] && member == g_spellpanel_member[panel]) {
        g_portrait_dirty[panel * 2] = 1;
        (&g_spellpanel_open)[panel] = 0;
        g_portrait_dirty[panel * 2 + 1] = 1;
    }
    if (member == irmgarde && quest_flag_test(0x46) == 0) g_pending_story_event = 0x6a;
}

/* Is the whole party out of action (every member gone, dead, paralysed or in state 0x40)? */
int combat_party_all_down(void)
{
    return (U16(0, 0x10) & MEMBER_DOWN_MASK) && (U16(1, 0x10) & MEMBER_DOWN_MASK) && (U16(2, 0x10) & MEMBER_DOWN_MASK) && (U16(3, 0x10) & MEMBER_DOWN_MASK);
}
