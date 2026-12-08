/* Fix test (phase 6, docs/fixes.md FIX_B202), CODE.2: story_possess_member (src/game/script/trigger.c), Strahd's
   possession of a party member.  When no member qualifies (every one gone or dead, or a guest named Irmgarde, Vladislav
   or Tatian) the original's index stays 4: it sets the possessed bit in the status word of a fifth party record (the
   quest flags behind the party) and portrait flag 4 (the spare byte behind the four flags).  With FIX_B202 nobody is
   marked; the rest - encounter 9, the quest flag "possession active" - is as before.  A member who qualifies is marked
   as before.  Expected values written by hand (tests/expected-fix/). */
#include <stdio.h>
#include <string.h>
#include "fixes.h"
#include "records.h"
#include "codes.h"
#include "story.h"
#include "t.h"
extern void story_possess_member(void);
extern struct party_member g_party[4];
extern unsigned char g_portrait_dirty[4];
extern unsigned char g_quest_flags[32];
extern unsigned char g_pad_0005cf5e[2];

static int encounters, set_flag[256];
int quest_flag_test(int q) { return set_flag[q & 0xff]; }
void quest_flag_set(int q) { set_flag[q & 0xff] = 1; }
void quest_flag_clear(int q) { set_flag[q & 0xff] = 0; }
void dialogue_start_encounter(int n) { encounters += n == 9; }

static void party(unsigned short s0, unsigned short s1, unsigned short s2, unsigned short s3)
{
    int k;
    memset(g_party, 0, sizeof g_party); memset(g_portrait_dirty, 0, 4); memset(set_flag, 0, sizeof set_flag); encounters = 0;
    for (k = 0; k < 4; k++) strcpy(g_party[k].name, "MEMBER");
    g_party[0].status = s0; g_party[1].status = s1; g_party[2].status = s2; g_party[3].status = s3;
}

int main(void)
{
    unsigned char quest[32], spill[2];
    t_check("fix.B202 switch on", FIX_B202, 1);
    /* nobody to possess: all four dead */
    party(MEMBER_DEAD, MEMBER_DEAD, MEMBER_DEAD | MEMBER_GONE, MEMBER_DEAD);
    memset(g_quest_flags, 0x11, sizeof g_quest_flags); g_pad_0005cf5e[0] = 0x22; g_pad_0005cf5e[1] = 0x33;
    memcpy(quest, g_quest_flags, sizeof quest); memcpy(spill, g_pad_0005cf5e, 2);
    story_possess_member();
    t_check("none: encounter 9 played", encounters, 1);
    t_check("none: possession active", set_flag[QUEST_POSSESSION_ACTIVE], 1);
    t_check("none: quest flags behind the party unchanged", memcmp(quest, g_quest_flags, sizeof quest) == 0, 1);
    t_check("none: the byte behind the portrait flags unchanged", memcmp(spill, g_pad_0005cf5e, 2) == 0, 1);
    t_check("none: portrait flags", g_portrait_dirty[0] | g_portrait_dirty[1] << 1 | g_portrait_dirty[2] << 2 | g_portrait_dirty[3] << 3, 0);
    /* member 1 qualifies (member 0 dead) */
    party(MEMBER_DEAD, 0, 0, 0);
    story_possess_member();
    t_check("member 1: status", g_party[1].status, MEMBER_POSSESSED);
    t_check("member 1: portrait flags", g_portrait_dirty[0] | g_portrait_dirty[1] << 1 | g_portrait_dirty[2] << 2 | g_portrait_dirty[3] << 3, 2);
    t_check("member 1: possession active", set_flag[QUEST_POSSESSION_ACTIVE], 1);
    return t_done();
}
