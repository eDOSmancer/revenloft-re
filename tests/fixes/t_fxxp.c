/* Fix test (phase 6, docs/fixes.md FIX_B058), CODE.2: party_award_xp (src/game/combat/combat.c).  The award is divided
   by the number of members who can act; with none (every member dead, gone, asleep, paralysed ...) the original divides
   by zero (a divide fault under DOS/4GW, a signal natively).  With FIX_B058 nothing is awarded then.  With members who
   can act the share is as before (100 points, two members: 50 each).  Expected values written by hand
   (tests/expected-fix/). */
#include <stdio.h>
#include <string.h>
#include "fixes.h"
#include "records.h"
#include "codes.h"
#include "t.h"
extern void party_award_xp(int xp);
extern struct party_member g_party[4];
extern P32T(char) g_fmt_gains_level;

int spell_caster_slot(int a, int b) { (void)a; (void)b; return -1; }
void hud_msg_post(char *s) { (void)s; }
void advance_gain_level_hp(int a, int b, int c) { (void)a; (void)b; (void)c; }
int advance_thac0(int m) { (void)m; return 20; }

static void party(unsigned short s0, unsigned short s1, unsigned short s2, unsigned short s3)
{
    int k; static char fmt[] = "%s gains a level";
    memset(g_party, 0, sizeof g_party); P32_SET(g_fmt_gains_level, fmt);
    for (k = 0; k < 4; k++) { strcpy(g_party[k].name, "MEMBER"); g_party[k].cls[0] = 0; g_party[k].cls[1] = g_party[k].cls[2] = CLASS_NONE; g_party[k].xp[0] = 1000 * k; }
    g_party[0].status = s0; g_party[1].status = s1; g_party[2].status = s2; g_party[3].status = s3;
}

int main(void)
{
    t_check("fix.B058 switch on", FIX_B058, 1);
    party(MEMBER_DEAD, MEMBER_DEAD | MEMBER_GONE, MEMBER_DEAD, MEMBER_DEAD);
    party_award_xp(100);
    t_line("nobody can act: xp %d %d %d %d", g_party[0].xp[0], g_party[1].xp[0], g_party[2].xp[0], g_party[3].xp[0]);
    party(MEMBER_DEAD, 0, MEMBER_DEAD, 0);
    party_award_xp(100);
    t_line("members 1 and 3 can act: xp %d %d %d %d", g_party[0].xp[0], g_party[1].xp[0], g_party[2].xp[0], g_party[3].xp[0]);
    return t_done();
}
