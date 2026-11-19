/* The strength and dexterity spell effects alone, CODE.2 (docs/REFACTOR.md 6.4 step 3.11; modular-only: the
   functions are made in phase 3): src/game/spells/boost.c with the generator spbcase.c only (nothing of the UI is
   linked; class level, clock and adding strength are the generator's fakes).  The driver does what the two spells do
   - refuse when the member has the effect already, else apply it - and prints spb1's result lines.  Expected file:
   spb1's expected file (from the reference) without its "ui" lines. */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
#include "c2rules.h"
/* covers: spell_strength_boost_apply spell_dexterity_boost_apply */
extern struct party_member g_party[4];
extern char spb_log[]; extern int spb_member; void spb_case(void); unsigned long spb_state(void);

int main(void)
{
    int n, r, dex; unsigned long cc = 0;
    t_seed(3113);
    for (n = 0; n < 800; n++) {
        spb_case(); dex = n & 1;
        r = 0;
        if (!(g_party[spb_member].effects & (dex ? 0x2000 : 0x1000))) { if (dex) spell_dexterity_boost_apply(spb_member); else spell_strength_boost_apply(spb_member); r = 1; }
        cc = t_crc(t_crc_long(t_crc_long(cc, r), spb_state()), spb_log, strlen(spb_log));
        if (n < 40) t_line("boost.%d %s member=%d -> %d state=%08lx%s", n, dex ? "dex" : "str", spb_member, r, spb_state(), spb_log);
    }
    t_line("boost.crc=%08lx", cc);
    return t_done();
}
