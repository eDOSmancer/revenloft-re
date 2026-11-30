/* Cases of the party spell tests pbf1 (spell_party_buff and spell_invisibility of cast.c, class 3: the sound, the party
   panels and the spell animation over the party) and pbf2 (their effect rules in boost.c alone), docs/REFACTOR.md 6.4
   step 3.11.  Both drivers link this file and print the same result lines (pbf1 adds the UI calls on lines of their
   own, "ui...").  So pbf2's expected file is pbf1's without the ui lines: reference -> pbf1 -> pbf2.  The game callees
   that are not UI (the class level, the game clock) are fakes defined here; they log into the result line.
   A case: the four members' statuses (gone or not, other bits), effects and timers, the caster, the cleric level, the
   clock. */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
#include "state.h"
extern struct party_member g_party[4];
T_STATEDEF4 unsigned char g_portrait_dirty[4];   /* the effect code indexes it by member: defined here with its full size (as a data stub it would be one byte followed by an unrelated stub) */
char pbf_log[200];
int pbf_caster, pbf_level, pbf_clock;
static void cl(const char *s) { if (strlen(pbf_log) + strlen(s) < sizeof pbf_log - 1) strcat(pbf_log, s); }
int party_class_level(int c, int m) { char b[32]; sprintf(b, " lvl(%d,%d)=%d", c, m, pbf_level); cl(b); return pbf_level; }
int clock_game_ticks(void) { char b[24]; sprintf(b, " clock=%d", pbf_clock); cl(b); return pbf_clock; }
void pbf_case(void)
{
    static const unsigned short ST[] = { 0, 0, 0x8000, 0x4000, 0x1000, 0x8400, 0x0800 };
    int m;
    memset(g_party, 0, sizeof g_party);
    for (m = 0; m < 4; m++) { g_party[m].status = ST[t_rand_n(7)]; g_party[m].effects = (int)t_rand(); g_party[m].effect_timer[21] = (int)t_rand_n(1000); g_party[m].effect_timer[0] = (int)t_rand(); }
    pbf_caster = (int)t_rand_n(4); pbf_level = (int)t_rand_n(20); pbf_clock = (int)t_rand_n(100000);
    pbf_log[0] = 0;
}
unsigned long pbf_state(void) { return t_crc(0, g_party, sizeof g_party); }
