/* The mirror rule alone, CODE.2 (docs/REFACTOR.md 6.4 step 3.11; modular-only: the function is made in phase 3):
   src/game/party/mirror.c (with move.c for the data it imports; nothing of it is called, its UI imports are stubs
   that fail the test).  The cases are mirr1's (mirrcase.c); the driver does what
   story_mirror_touch does with the rule's answer, without the drawing - the flight's end state (story_mirror_flight:
   the party at column 0xd, row 0x23, facing 180, level 0x11, overlay off), the gate (column 0x21, row 2, facing 0,
   level 0x1f), the hurt (back to the previous position, 1d2 for every living member, turned round, story event 0x2e) -
   and prints mirr1's result lines.  Expected file: mirr1's expected file (from the reference) without its "ui" lines. */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "c2rules.h"
/* covers: story_mirror_kind */
extern unsigned char g_party[];
extern unsigned g_party_x, g_party_y;
extern int g_party_prev_col, g_party_prev_row, g_party_facing, g_pending_story_event, g_view_overlay_mode;
extern void level_enter(int), combat_damage_member(int, int); extern int dice_roll(int, int, int, int);
#define MS 0x248
/* the cases of mirr1 / mirr2: tests/game/party/mirrcase.c */
#define CASES 3000
int mirr_case(void); unsigned long mirr_state_crc(void); extern char mirr_log[400];

int main(void)
{
    int n, slot, r, i; unsigned long cc = 0, after;
    t_seed(3112);
    for (n = 0; n < CASES; n++) {
        slot = mirr_case();
        r = 1;
        switch (story_mirror_kind(slot)) {
        case MIRROR_FLIGHT:
            g_party_x = 0x000d8000UL; g_party_y = 0x00238000UL; g_party_facing = 180; level_enter(0x11); g_view_overlay_mode = 0;
            break;
        case MIRROR_GATE:
            g_party_x = 0x00218000UL; g_party_y = 0x00028000UL; g_party_facing = 0; level_enter(0x1f);
            break;
        case MIRROR_HURT:
            g_party_x = (unsigned)g_party_prev_col; g_party_y = (unsigned)g_party_prev_row;
            for (i = 0; i < 4; i++) if (*(unsigned short *)(g_party + i * MS + 0x10) < 0x4000) combat_damage_member(i, dice_roll(1, 2, 0, 0));
            g_party_facing = (g_party_facing + 180) % 360; g_pending_story_event = 0x2e;
            break;
        default: r = 0;
        }
        after = mirr_state_crc();
        cc = t_crc(t_crc_long(t_crc_long(t_crc_long(cc, n), r), (long)after), mirr_log, strlen(mirr_log));
        if (n < 40) t_line("mirr.%d slot=%d -> %d state=%08lx log:%s", n, slot, r, after, mirr_log);
    }
    t_line("mirr.crc=%08lx cases=%d", cc, CASES);
    return t_done();
}
