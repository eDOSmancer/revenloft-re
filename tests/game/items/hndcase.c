/* Cases of the hand tests hnd1 (hud_clear_hand, hud_set_hand_cooldown and item_potion_heal of use.c, class 3: the hand
   buttons, the sound, the messages) and hnd2 (their rules in hands.c alone), docs/REFACTOR.md 6.4 step 3.11.  Both
   drivers link this file and print the same result lines (hnd1 adds the UI calls on lines of their own, "ui...").  So
   hnd2's expected file is hnd1's without the ui lines: reference -> hnd1 -> hnd2.  The game callees that are not UI
   (the identified flag of a slot, the game clock) are fakes defined here; they log into the result line.
   A case: the party (hit points at, below and above the maximum, hand items, cooldowns), the kind (clear a hand, set a
   cooldown with a button state and a duration that may be 0, a healing potion with an amount), member, hand, clock. */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
#include "state.h"
extern struct party_member g_party[4];
T_STATEDEF4 unsigned char g_portrait_dirty[4];   /* indexed by member: defined here with its full size (as a data stub it is one byte followed by an unrelated stub) */
char hnd_log[200];
int hnd_kind, hnd_member, hnd_hand, hnd_state, hnd_duration, hnd_amount, hnd_clock;
static void cl(const char *s) { if (strlen(hnd_log) + strlen(s) < sizeof hnd_log - 1) strcat(hnd_log, s); }
void party_set_slot_identified(int m, int slot, int v) { char b[40]; sprintf(b, " setident(%d,%d,%d)", m, slot, v); cl(b); }
int clock_game_ticks(void) { char b[24]; sprintf(b, " clock=%d", hnd_clock); cl(b); return hnd_clock; }
void hnd_case(void)
{
    int m;
    memset(g_party, 0, sizeof g_party); memset(g_portrait_dirty, 0, 4);
    for (m = 0; m < 4; m++) {
        sprintf(g_party[m].name, "HERO%d", m);
        g_party[m].hp_max = (short)(1 + t_rand_n(40)); g_party[m].hp = (short)(t_rand_n(3) ? t_rand_n(g_party[m].hp_max + 1) : g_party[m].hp_max);
        g_party[m].inv[0] = (short)t_rand_n(0x150); g_party[m].inv[1] = (short)t_rand_n(0x150);
        g_party[m].hand_cooldown[0] = (int)t_rand_n(1000); g_party[m].hand_cooldown[1] = (int)t_rand_n(1000); g_party[m].identified = (int)t_rand();
    }
    hnd_kind = (int)t_rand_n(3); hnd_member = (int)t_rand_n(4); hnd_hand = (int)t_rand_n(2); hnd_state = (int)t_rand_n(3) - 1;
    hnd_duration = t_rand_n(3) ? (int)t_rand_n(50) : 0; hnd_amount = (int)t_rand_n(3) ? 1 + (int)t_rand_n(20) : 40 + (int)t_rand_n(1000); hnd_clock = (int)t_rand_n(100000);
    hnd_log[0] = 0;
}
unsigned long hnd_state_crc(void) { return t_crc(t_crc(0, g_party, sizeof g_party), g_portrait_dirty, 4); }
