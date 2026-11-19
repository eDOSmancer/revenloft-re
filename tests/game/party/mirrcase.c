#include <string.h>
#include <stdio.h>
#include <stdarg.h>
#include "world.h"
#include "t.h"
/* Cases of the mirror tests mirr1 (story_mirror_touch through its UI, class 3) and mirr2 (the mirror rule
   story_mirror_kind alone), docs/REFACTOR.md 6.4 step 3.11.  Both drivers link this file: the same generator gives the
   same inputs, and both print the same result lines (mirr1 adds the log of the drawing, page, picture, wait and key
   calls on lines of their own, "ui...").  So mirr2's expected file is mirr1's without the ui lines: reference -> mirr1
   -> mirr2.
   The game callees are fakes defined here and log into mirr_log (the quest flag test, the level change, the dice and
   the damage of a member); the state the function changes is CRC'd by mirr_state_crc. */
extern unsigned char g_party[];
extern unsigned g_party_x, g_party_y;
extern int g_party_prev_col, g_party_prev_row, g_party_facing, g_pending_story_event, g_level, g_view_overlay_mode, g_res_base_view_pics, g_draw_page;
#define MS 0x248

unsigned char mirr_flags[256]; static int dice_vals[4], dice_i;
int mirr_esc_at;                        /* the key peek call that sees Esc in the flight (mirr1's UI fake), -1 none */

/* ---- the game-side log */
char mirr_log[400]; static int ll;
static void L(const char *fmt, ...)
{
    va_list a; char b[60]; int n;
    va_start(a, fmt); n = vsprintf(b, fmt, a); va_end(a);
    if (ll + n < (int)sizeof mirr_log - 12) { strcpy(mirr_log + ll, b); ll += n; }
    else if (ll < (int)sizeof mirr_log - 12) { strcpy(mirr_log + ll, " OVERFLOW"); ll = sizeof mirr_log - 12; }
}

/* ---- fakes of the game callees */
int quest_flag_test(int f) { L(" qt%x", f); return mirr_flags[f & 255]; }
void level_enter(int l) { L(" lvl%x", l); }
int dice_roll(int a, int b, int c, int d) { int v = dice_vals[dice_i & 3]; dice_i++; L(" dice(%d,%d,%d,%d)=%d", a, b, c, d, v); return v; }
void combat_damage_member(int i, int d) { L(" dmg(%d,%d)", i, d); }

/* ---- one case: the quest flag 0x3e, the level number, the wall texture of the slot (mirror range 0x242..0x247 and
   around it), the party position, facing and previous position, the member statuses (dead: 0x4000 or more), the dice;
   returns the slot */
int mirr_case(void)
{
    static const int lvls[] = { 8, 0x12, 0x17, 0x18, 0x19, 0x1a, 0x1f, 0x10, 0x11, 0, 1, 7, 9, 0xf, 0x13, 0x1b, 0x1e, 0x20 };
    static const unsigned short sts[] = { 0, 0x100, 0x3fff, 0x4000, 0x4001, 0x8000, 0xffff, 0x2000 };
    int slot = (int)t_rand_n(64), i;
    ll = 0; mirr_log[0] = 0; dice_i = 0;
    memset(mirr_flags, 0, sizeof mirr_flags); mirr_flags[0x3e] = (unsigned char)t_rand_n(2); mirr_flags[0x3f] = 1;
    g_level = lvls[t_rand_n(18)];
    memset(&g_level_header, 0, sizeof g_level_header);
    for (i = 0; i < 64; i++) g_level_header.wall_tex0[i] = (short)(t_rand_n(2) ? 0x240 + t_rand_n(10) : t_rand());
    g_level_header.wall_tex0[slot] = (short)(t_rand_n(4) ? 0x242 + t_rand_n(6) : (t_rand_n(2) ? 0x240 + t_rand_n(10) : t_rand()));
    g_party_x = (unsigned)t_rand(); g_party_y = (unsigned)t_rand(); g_party_prev_col = (int)t_rand(); g_party_prev_row = (int)t_rand();
    g_party_facing = (int)t_rand_n(360); g_pending_story_event = (int)t_rand_n(3) ? 0 : (int)t_rand_n(100);
    g_view_overlay_mode = (int)t_rand_n(3); g_res_base_view_pics = (int)t_rand_n(1000); g_draw_page = (int)t_rand_n(2);
    for (i = 0; i < 4; i++) *(unsigned short *)(g_party + i * MS + 0x10) = sts[t_rand_n(8)];
    for (i = 0; i < 4; i++) dice_vals[i] = 1 + (int)t_rand_n(2);
    mirr_esc_at = t_rand_n(3) ? -1 : (int)t_rand_n(0x50);
    return slot;
}

/* the state the function may change, as one CRC (party position, facing, the pending story event, the overlay mode,
   the member records, the quest flags) */
unsigned long mirr_state_crc(void)
{
    unsigned long c = t_crc_long(0, (long)g_party_x);
    c = t_crc_long(c, (long)g_party_y); c = t_crc_long(c, g_party_facing); c = t_crc_long(c, g_pending_story_event);
    c = t_crc_long(c, g_view_overlay_mode); c = t_crc_long(c, g_level); c = t_crc_long(c, g_draw_page);
    c = t_crc(c, g_party, 4 * MS); c = t_crc(c, mirr_flags, sizeof mirr_flags);
    return c;
}
