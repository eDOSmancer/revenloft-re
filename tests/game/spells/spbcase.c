/* Cases of the strength / dexterity spell tests spb1 (spell_strength_boost and spell_dexterity_boost of cast.c, class
   3: the sound, the party panels and the spell animation) and spb2 (the effect rules of boost.c alone),
   docs/REFACTOR.md 6.4 step 3.11.  Both drivers link this file: the same generator gives the same inputs, and both
   print the same result lines (spb1 adds the UI calls on lines of their own, "ui...").  So spb2's expected file is
   spb1's without the ui lines: reference -> spb1 -> spb2.  The game callees that are not UI (the class level, the game
   clock, adding strength) are fakes defined here; they log into the result line. */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
extern struct party_member g_party[4];
char spb_log[200];
int spb_member, spb_level, spb_clock;
static void cl(const char *s) { if (strlen(spb_log) + strlen(s) < sizeof spb_log - 1) strcat(spb_log, s); }
int party_class_level(int c, int m) { char b[32]; sprintf(b, " lvl(%d,%d)=%d", c, m, spb_level); cl(b); return spb_level; }
int clock_game_ticks(void) { char b[24]; sprintf(b, " clock=%d", spb_clock); cl(b); return spb_clock; }
int member_add_strength(int m, int n) { char b[32]; sprintf(b, " addstr(%d,%d)", m, n); cl(b); return n * 3 + m; }
/* the member: the two effect bits (12 strength, 13 dexterity) set or not, race, rolled strength and current dexterity
   around the caps (17 / 18 strength, 18 / 19 dexterity), the cleric level, the clock */
void spb_case(void)
{
    int m;
    memset(g_party, 0, sizeof g_party);
    for (m = 0; m < 4; m++) {
        int keep = t_rand_n(3) ? 0x3000 : 0;    /* lane 5.E: drawn before the word, as the original compiler does */
        g_party[m].effects = (int)(t_rand() & 0x3fff) & ~keep;
        g_party[m].race = (unsigned char)t_rand_n(6);
        g_party[m].ability[0][0] = (unsigned char)(t_rand_n(2) ? 3 + t_rand_n(16) : 15 + t_rand_n(4));
        g_party[m].ability[1][1] = (unsigned char)(t_rand_n(2) ? 3 + t_rand_n(17) : 16 + t_rand_n(4));
        g_party[m].strength_boost = (int)t_rand_n(5); g_party[m].dex_boost = (int)t_rand_n(5);
        g_party[m].effect_timer[12] = 11; g_party[m].effect_timer[13] = 22;
    }
    spb_member = (int)t_rand_n(4); spb_level = (int)t_rand_n(22); spb_clock = (int)t_rand_n(200000);
    spb_log[0] = 0;
}
unsigned long spb_state(void) { return t_crc(0, g_party, sizeof g_party); }
