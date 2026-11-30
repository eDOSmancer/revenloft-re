/* Cases of the member damage tests cdm1 (combat_damage_member of combat.c, class 3: the game over sequence) and cdm2
   (the damage rules of damage.c alone), docs/REFACTOR.md 6.4 step 3.11.  Both drivers link this file: the same
   generator gives the same inputs, and both print the same result lines (cdm1 adds the calls of the game over
   sequence on lines of their own, "ui...").  So cdm2's expected file is cdm1's without the ui lines: reference ->
   cdm1 -> cdm2.  The game callees that are not UI (the game clock, dispel magic, the NPC lookup, the quest flag test)
   are fakes defined here; they log into the result line. */
#include <stdio.h>
#include <string.h>
#include "t.h"
/* the objects the damage code indexes by member or panel are defined here with their full sizes (as data stubs each
   would be a single element followed by an unrelated stub) */
#include "state.h"
T_STATEDEF unsigned char g_party[0x920];
T_STATEDEF4 unsigned char g_portrait_dirty[4], g_spellpanel_open[2];
T_STATEDEF4 int g_spellpanel_member[2]; int g_pending_story_event;

char cdm_log[300];
int cdm_member, cdm_dmg, cdm_clock, cdm_irmgarde, cdm_quest46;
static void cl(const char *s) { if (strlen(cdm_log) + strlen(s) < sizeof cdm_log - 1) strcat(cdm_log, s); }
int clock_game_ticks(void) { char b[24]; sprintf(b, " clock=%d", cdm_clock); cl(b); return cdm_clock; }
void spell_dispel_magic(int m) { char b[24]; sprintf(b, " dispel(%d)", m); cl(b); }
int party_find_npc(char *s) { char b[40]; sprintf(b, " npc(%.10s)=%d", s, cdm_irmgarde); cl(b); return cdm_irmgarde; }
int quest_flag_test(int f) { char b[24]; sprintf(b, " quest(%x)=%d", f, cdm_quest46); cl(b); return cdm_quest46; }

#define I32(m, off) (*(int *)(g_party + (m) * 0x248 + (off)))
#define I16(m, off) (*(unsigned short *)(g_party + (m) * 0x248 + (off)))
/* the four members: status (alive, dead, gone, paralysed, state 0x40, poisoned / diseased bits), hit points, the
   armour pool (+0x117) with the Armour effect bit (+0x132 bit 0), the second absorption pool (+0x1ea), temporary hit
   points (+0x113); the spell panels, Irmgarde's place, quest flag 0x46; the member hit and the damage */
void cdm_case(void)
{
    static const unsigned short ST[] = { 0, 0, 0, 0, 0x4000, 0x8000, 0x1000, 0x40, 0x0c00, 0x1400 };
    int m;
    memset(g_party, 0, sizeof g_party);
    for (m = 0; m < 4; m++) {
        I16(m, 0x10) = ST[t_rand_n(10)];
        I16(m, 0x1c) = (unsigned short)(t_rand_n(8) ? 1 + t_rand_n(30) : t_rand_n(2));
        I32(m, 0x117) = t_rand_n(3) ? 0 : (int)t_rand_n(20);
        I32(m, 0x132) = (int)(t_rand() & 0x1ff);
        I32(m, 0x1ea) = t_rand_n(3) ? 0 : (int)t_rand_n(15);
        I32(m, 0x113) = t_rand_n(3) ? 0 : (int)t_rand_n(15);
        I32(m, 0x1b2) = 77; I32(m, 0x1a6) = 88;
    }
    memset(g_portrait_dirty, 0, 4);
    g_spellpanel_open[0] = (unsigned char)t_rand_n(2); g_spellpanel_open[1] = (unsigned char)t_rand_n(2);
    g_spellpanel_member[0] = (int)t_rand_n(2); g_spellpanel_member[1] = 2 + (int)t_rand_n(2);
    g_pending_story_event = 5;
    cdm_member = (int)t_rand_n(4); cdm_dmg = t_rand_n(6) ? (int)t_rand_n(25) : 40 + (int)t_rand_n(40);
    cdm_clock = (int)t_rand_n(100000); cdm_irmgarde = (int)t_rand_n(6) - 1; cdm_quest46 = (int)t_rand_n(2);
    if (t_rand_n(3) == 0) for (m = 0; m < 4; m++) if (m != cdm_member) I16(m, 0x10) |= ST[4 + t_rand_n(4)];   /* the others down: game over possible */
    cdm_log[0] = 0;
}
unsigned long cdm_state(void)
{
    unsigned long c = t_crc(0, g_party, sizeof g_party);
    c = t_crc(c, g_portrait_dirty, 4);
    c = t_crc(c, g_spellpanel_open, 2);
    return t_crc_long(c, g_pending_story_event);
}
