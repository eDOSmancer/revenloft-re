/* The member damage rules alone, CODE.2 (docs/REFACTOR.md 6.4 step 3.11; modular-only: the functions are made in phase
   3): src/game/combat/damage.c with the generator cdmcase.c only (nothing of the UI is linked; the clock, dispel magic,
   the NPC lookup and the quest flag test are the generator's fakes).  The driver does what combat_damage_member does
   - the clock read, the rule, dispel magic and the death rules for a member who died, the game over test - and prints
   cdm1's result lines.  Expected file: cdm1's expected file (from the reference) without its "ui" lines. */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "c2rules.h"
/* covers: combat_member_absorb_damage combat_member_died combat_party_all_down */
extern char cdm_log[]; extern int cdm_member, cdm_dmg; void cdm_case(void); unsigned long cdm_state(void);
extern int clock_game_ticks(void), party_find_npc(char *); extern void spell_dispel_magic(int);

int main(void)
{
    int n, over; unsigned long cc = 0;
    t_seed(3111);
    for (n = 0; n < 1500; n++) {
        cdm_case();
        if (combat_member_absorb_damage(cdm_member, cdm_dmg, clock_game_ticks())) {
            spell_dispel_magic(cdm_member);
            combat_member_died(cdm_member, party_find_npc("IRMGARDE"));
        }
        over = combat_party_all_down();
        cc = t_crc(t_crc_long(t_crc_long(cc, cdm_state()), over), cdm_log, strlen(cdm_log));
        if (n < 30 || over && n < 400) t_line("dmg.%d member=%d dmg=%d over=%d state=%08lx%s", n, cdm_member, cdm_dmg, over, cdm_state(), cdm_log);
    }
    t_line("dmg.crc=%08lx", cc);
    return t_done();
}
