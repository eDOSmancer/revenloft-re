/* The party buff and Invisibility effects alone, CODE.2 (docs/REFACTOR.md 6.4 step 3.11; modular-only: the functions
   are made in phase 3): src/game/spells/boost.c with the generator pbfcase.c only (nothing of the UI is linked; class
   level and clock are the generator's fakes).  The cases are pbf1's; the driver applies the effect as the two spells
   do after their animation and prints pbf1's result lines.  Expected file: pbf1's expected file (from the reference)
   without its "ui" lines. */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "c2rules.h"
/* covers: spell_party_buff_apply spell_invisibility_apply */
extern char pbf_log[]; extern int pbf_caster; void pbf_case(void); unsigned long pbf_state(void);

int main(void)
{
    int n, r, dex; unsigned long cc = 0;
    t_seed(3115);
    for (n = 0; n < 600; n++) {
        pbf_case(); dex = n & 1; r = 0;
        if (dex) spell_invisibility_apply(pbf_caster); else spell_party_buff_apply(pbf_caster);
        cc = t_crc(t_crc_long(t_crc_long(cc, r), pbf_state()), pbf_log, strlen(pbf_log));
        if (n < 40) t_line("party.%d %s caster=%d state=%08lx%s", n, dex ? "invis" : "buff", pbf_caster, pbf_state(), pbf_log);
    }
    t_line("party.crc=%08lx", cc);
    return t_done();
}
