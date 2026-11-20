/* Class 1 / 2 unit test with state fixtures, CODE.2 (docs/REFACTOR.md, section 5.5): the small state functions of m2c0c0
   that are not the dice, the quest flags, the party records or the map (t_dice, t_party2, t_mapq), from the unmodified
   object build/CODE2/cc/M2C0C0.OBJ.  The module's own data (g_move_vel .., g_msg_text) is real; the three limit /
   clock words that belong to other modules (g_move_limit .. g_move_limit_5 of m2af90, g_game_clock of m29c80) are data
   stubs.  Fakes: the tick counter pf_ticks (returns the value the driver sets) and the music start snd_sfx_queue
   (records its four arguments).  rand() is the C library's, pinned by srand.
   view_set_facing  compass angle -> stored facing (g_party_facing), plain or rounded to 90 degrees by g_opt_step_movement
   hud_msg_post  post a message: deadline = tick + 0x5a, text copied, flag set
   clock_set  set the game clock and its mark
   move_clamp_axis  clamp axis i of the 6-short block g_move_vel to +- its limit g_move_limit[i]
   move_set_limit  store a limit;  move_clear_velocity  clear the 12-byte block;  move_reset_limits  the six default limits
   snd_start_area_music  start the music of the area g_level (night variants by the hour in the high word of g_time_of_day)
   Per case the property "nothing else changed" is a CRC of the module's data and bss and of all data stubs
   without the objects the function may write. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
/* covers: view_set_facing hud_msg_post clock_set move_clamp_axis move_set_limit move_clear_velocity move_reset_limits snd_start_area_music */
extern void view_set_facing(int a), hud_msg_post(const char *s), clock_set(int t), move_clamp_axis(int i), move_set_limit(int i, int v),
            move_clear_velocity(void), move_reset_limits(void), snd_start_area_music(void);
extern unsigned char g_opt_step_movement, g_msg_pending;
extern int g_party_facing, g_msg_expire_tick, g_clock_hour_mark, g_game_clock, g_level;
extern unsigned g_time_of_day;
extern short g_move_vel[6], g_move_limit[6];
extern char g_msg_text[2048];
extern unsigned char t_stubdata_lo[], t_stubdata_hi[];             /* all data stubs (were named by the first and last one, g_detect_magic_count and g_move_intent_b: the same bytes; the stub region is described as the reference has it in the modular configuration, step 3.10) */

static int tick; static int mlog[8][4]; static int mn;
int pf_ticks(void) { return tick; }
void snd_sfx_queue(int a, int b, int c, int d) { if (mn < 8) { mlog[mn][0] = a; mlog[mn][1] = b; mlog[mn][2] = c; mlog[mn][3] = d; } mn++; }

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long snap(const t_span *ex, int n)
{
    return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(blo, bhi, ex, n) ^ t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, n);
}

int main(void)
{
    int a, f, i, j, v, area, hour, bad = 0, s; unsigned long crc, before, after; t_span ex[6]; char msg[200];
    t_check("region m2c0c0.data known", t_region("m2c0c0.data", &dlo, &dhi), 1);
    t_check("region m2c0c0.bss known", t_region("m2c0c0.bss", &blo, &bhi), 1);

    /* view_set_facing: every angle -400 .. 799 with the rounding off and on (the quotient of a negative angle is kept as found) */
    for (f = 0; f < 2; f++) {
        g_opt_step_movement = (unsigned char)(f ? 1 : 0); crc = 0;
        ex[0].p = &g_party_facing; ex[0].n = 4; before = snap(ex, 1);
        for (a = -400; a < 800; a++) { view_set_facing(a); crc = t_crc_long(crc, g_party_facing); }
        after = snap(ex, 1); if (before != after) bad++;
        t_line("facing.%s crc=%08lx", f ? "rounded" : "plain", crc);
        if (f) { char w[120]; w[0] = 0; for (a = 0; a <= 360; a += 15) { view_set_facing(a); sprintf(w + strlen(w), " %d", g_party_facing); } t_line("facing.rounded step 15:%s", w); }
    }
    g_opt_step_movement = 0; view_set_facing(-1); t_line("facing.plain -1 -> %d", g_party_facing);
    g_opt_step_movement = 2; view_set_facing(100); t_line("facing.flag=2 100 -> %d", g_party_facing);   /* any non-zero flag rounds */
    g_opt_step_movement = 0;

    /* hud_msg_post: messages of several lengths, two clock values; g_msg_text holds 2048 bytes */
    ex[0].p = &g_msg_expire_tick; ex[0].n = 4; ex[1].p = &g_msg_pending; ex[1].n = 1; ex[2].p = g_msg_text; ex[2].n = 2048;
    for (s = 0; s < 6; s++) {
        static const int lens[] = { 0, 1, 2, 31, 100, 199 }; static const int ticks[] = { 0, 1000, -5, 7, 123456, 99 };
        for (i = 0; i < lens[s]; i++) msg[i] = (char)('A' + (i * 7 + s) % 26); msg[lens[s]] = 0;
        memset(g_msg_text, 0x77, sizeof g_msg_text); g_msg_expire_tick = 0x1234; g_msg_pending = 0; tick = ticks[s];
        before = snap(ex, 3); hud_msg_post(msg); after = snap(ex, 3); if (before != after) bad++;
        t_line("msg.%d len=%d deadline=%d flag=%d text=%08lx tail=%02x,%02x", s, lens[s], g_msg_expire_tick, g_msg_pending,
               t_crc(0, g_msg_text, lens[s] + 1), (unsigned char)g_msg_text[lens[s] + 1], (unsigned char)g_msg_text[lens[s] + 2]);
        if (strcmp(g_msg_text, msg) != 0) bad++;
    }
    g_msg_pending = 1; tick = 5; hud_msg_post("X"); t_check("flag stays 1", g_msg_pending, 1);

    /* clock_set */
    ex[0].p = &g_game_clock; ex[0].n = 4; ex[1].p = &g_clock_hour_mark; ex[1].n = 4;
    { static const int tv[] = { 0, 1, -1, 0x438, 0x7fffffff, -0x80000000L }; for (i = 0; i < 6; i++) {
        g_game_clock = 0x55; g_clock_hour_mark = 0x66; before = snap(ex, 2); clock_set(tv[i]); after = snap(ex, 2); if (before != after) bad++;
        t_line("clock set %d -> now=%d mark=%d", tv[i], g_game_clock, g_clock_hour_mark); } }

    /* move_reset_limits / f7f8 / f80c / f7b0 on the 6-short blocks */
    memset(g_move_limit, 0x5a, 12); memset(g_move_vel, 0x6b, 12);
    ex[0].p = g_move_limit; ex[0].n = 12; before = snap(ex, 1); move_reset_limits(); after = snap(ex, 1); if (before != after) bad++;
    t_line("limits default %d %d %d %d %d %d", g_move_limit[0], g_move_limit[1], g_move_limit[2], g_move_limit[3], g_move_limit[4], g_move_limit[5]);
    for (i = 0; i < 6; i++) { ex[0].p = g_move_limit + i; ex[0].n = 2; before = snap(ex, 1); move_set_limit(i, 0x10000 + 100 + i * 3); after = snap(ex, 1); if (before != after) bad++; }
    t_line("limits stored %d %d %d %d %d %d (the value is truncated to 16 bits)", g_move_limit[0], g_move_limit[1], g_move_limit[2], g_move_limit[3], g_move_limit[4], g_move_limit[5]);
    move_set_limit(2, -7); t_check("limit stored negative", g_move_limit[2], -7);
    ex[0].p = g_move_vel; ex[0].n = 12; before = snap(ex, 1); move_clear_velocity(); after = snap(ex, 1); if (before != after) bad++;
    t_line("block cleared %d %d %d %d %d %d", g_move_vel[0], g_move_vel[1], g_move_vel[2], g_move_vel[3], g_move_vel[4], g_move_vel[5]);
    { static const int lim[] = { -3, 0, 1, 5, 0x7fff }; static const int val[] = { -0x8000, -0x7fff, -9, -6, -5, -4, -1, 0, 1, 4, 5, 6, 9, 0x7ffe, 0x7fff };
      for (i = 0; i < 6; i++) { crc = 0;
        for (a = 0; a < 5; a++) for (j = 0; j < 15; j++) {
            for (v = 0; v < 6; v++) { g_move_vel[v] = 0x4321; g_move_limit[v] = 0x1111; }
            g_move_limit[i] = (short)lim[a]; g_move_vel[i] = (short)val[j];
            ex[0].p = g_move_vel + i; ex[0].n = 2; before = snap(ex, 1); move_clamp_axis(i); after = snap(ex, 1); if (before != after) bad++;
            crc = t_crc_long(crc, g_move_vel[i]);
        }
        t_line("clamp.axis%d crc=%08lx", i, crc); }
      for (a = 0; a < 5; a++) { char w[160]; w[0] = 0; for (j = 0; j < 15; j++) { g_move_limit[1] = (short)lim[a]; g_move_vel[1] = (short)val[j]; move_clamp_axis(1); sprintf(w + strlen(w), " %d", g_move_vel[1]); }
        t_line("clamp.limit%d:%s", lim[a], w); } }

    /* snd_start_area_music: every area code from -1 to 40 at day and night hours, rand() pinned; the music calls are recorded */
    for (area = -1; area <= 40; area++) {
        char w[200]; w[0] = 0; crc = 0;
        for (hour = 0; hour < 24; hour++) {
            for (s = 0; s < 2; s++) {
                g_level = area; g_time_of_day = (unsigned)hour << 16 | 0x1234; srand(area * 31 + hour * 3 + s); mn = 0;
                snd_start_area_music();
                crc = t_crc_long(crc, mn ? mlog[0][0] : -99);
                if (mn > 1) bad++;
                if (mn && (mlog[0][1] != 0xff || mlog[0][2] != 1 || mlog[0][3] != 6)) bad++;
                if (s == 0 && (hour == 12 || hour == 22 || hour == 4 || hour == 5 || hour == 20 || hour == 21)) sprintf(w + strlen(w), " h%d=%d", hour, mn ? mlog[0][0] : -1);
            }
        }
        t_line("music.area%d crc=%08lx%s", area, crc, w);
    }
    t_check("property failures", bad, 0);
    return t_done();
}
