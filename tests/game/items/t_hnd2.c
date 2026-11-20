/* The hand slot and healing potion rules alone, CODE.2 (docs/REFACTOR.md 6.4 step 3.11; modular-only: the functions
   are made in phase 3): src/game/items/hands.c with the generator hndcase.c only (nothing of the UI is linked; the
   identified flag and the clock are the generator's fakes).  The driver does what the three functions do with the
   rules - clear the slot; set the cooldown; for the potion: nothing when no healing is needed, else heal, clear the
   hand, mark the portrait and set the 10-tick cooldown - and prints hnd1's result lines.  Expected file: hnd1's
   expected file (from the reference) without its "ui" lines. */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "c2rules.h"
/* covers: member_hand_clear member_hand_cooldown member_needs_healing member_heal */
extern char hnd_log[]; extern int hnd_kind, hnd_member, hnd_hand, hnd_state, hnd_duration, hnd_amount; void hnd_case(void); unsigned long hnd_state_crc(void);
extern unsigned char g_portrait_dirty[4];

int main(void)
{
    int n; unsigned long cc = 0;
    t_seed(3116);
    for (n = 0; n < 900; n++) {
        hnd_case();
        if (hnd_kind == 0) member_hand_clear(hnd_member, hnd_hand);
        else if (hnd_kind == 1) member_hand_cooldown(hnd_member, hnd_hand, hnd_duration);
        else if (member_needs_healing(hnd_member)) {
            member_heal(hnd_member, (short)hnd_amount);
            member_hand_clear(hnd_member, hnd_hand);
            g_portrait_dirty[hnd_member] = 1;
            member_hand_cooldown(hnd_member, hnd_hand, 10);
        }
        cc = t_crc(t_crc_long(cc, hnd_state_crc()), hnd_log, strlen(hnd_log));
        if (n < 45) t_line("hand.%d kind=%d member=%d hand=%d state=%08lx%s", n, hnd_kind, hnd_member, hnd_hand, hnd_state_crc(), hnd_log);
    }
    t_line("hand.crc=%08lx", cc);
    return t_done();
}
