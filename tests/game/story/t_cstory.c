/* Unit test, CODE.2 (modular-only: the functions are made in phase 3, step 3.12): the story side of the cut-scene
   player, src/game/story/cine_story.c - cine_story_may_play (scene 7 plays once: quest flag 0x25), cine_story_closed
   (the endings are followed by the credits), cine_story_effect (per scene: quest flags, the party put on a level at a
   cell and facing, the music stopped, the item and the door of scene 7, the turn of scene 9; the music group it
   returns) and cine_story_register.  Every callee is a driver fake that LOGS its call; quest_flag_test / quest_flag_set
   are fakes over a flag word of the driver.  The party position g_party_x / g_party_y (16.16) and g_party_facing are
   data stubs, set before each call to values with non-zero fractions; the case lines print them after the call.
   Per case "nothing else changed": CRC of the data stubs, the party position excluded (the module has no data of
   its own but its constant hook table). */
/* branch-review: cine_story_effect CODE2 (4.S10)
 *   source: src/game/story/cine_story.c at phase3; case ids of tests/expected/code2/cstory.txt (`effect` lines: scenes 0 .. 12,
 *   two start positions with non-zero fractions and two music groups each)
 *   case#1  1: quest flag 0x2b effect (scene=1)
 *   case#2  2: level 12 at (0x16, 0xd) effect (scene=2)
 *   case#3  3: effect (scene=3)
 *   case#4  4: effect (scene=4)
 *   case#5  5: effect (scene=5)
 *   case#6  6: level 12 at (0x17, 0x17) facing 0x10e effect (scene=6)
 *   case#7  7: level 11, flag 0x25, item 0x6e, the door effect (scene=7)
 *   case#8  9: the cells only, fractions kept effect (scene=9); no label (0, 8, 10, 11, 12): group returned unchanged effect
 *   mutate-branches: 1 of 1 killed (CONFIG=modular); the switch is a table jump with one range test
 */
#include <stdio.h>
#include <stdarg.h>
#include <string.h>
#include "t.h"
/* covers: cine_story_may_play cine_story_closed cine_story_effect cine_story_register */
extern int cine_story_may_play(int), cine_story_effect(int, int);
extern void cine_story_closed(int), cine_story_register(void);
extern int g_party_x, g_party_y, g_party_facing;

static char lg[600];
static void LOGF(const char *fmt, ...)
{
    va_list ap; va_start(ap, fmt); if (strlen(lg) < 500) vsprintf(lg + strlen(lg), fmt, ap); va_end(ap);
}
static unsigned flags;
int quest_flag_test(int i) { LOGF(" test(%x)", i); return i == 0x25 ? (int)(flags & 1) : 0; }
void quest_flag_set(int i) { LOGF(" set(%x)", i); if (i == 0x25) flags |= 1; }
void credits_run(void) { LOGF(" credits"); }
void snd_music_wait_fade(void) { LOGF(" fade"); }
void snd_music_stop(void) { LOGF(" stop"); }
void level_enter(int n) { LOGF(" level(%d) x=%08x y=%08x facing=%d", n, g_party_x, g_party_y, g_party_facing); }
void party_give_item(int n) { LOGF(" give(%x)", n); }
void level_remove_story_door(void) { LOGF(" door"); }
void view_redraw_screen(void) { LOGF(" redraw"); }
struct ops { int (*may_play)(int); void (*closed)(int); int (*effect)(int, int); void (*redraw)(void); };
static const struct ops *reg;
void cine_set_story_ops(const struct ops *o) { LOGF(" register"); reg = o; }

extern unsigned char t_stubdata_lo[], t_stubdata_hi[];
static unsigned long snap(void)
{
    t_span ex[3]; ex[0].p = &g_party_x; ex[0].n = 4; ex[1].p = &g_party_y; ex[1].n = 4; ex[2].p = &g_party_facing; ex[2].n = 4;
    return t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, 3);
}

int main(void)
{
    int scene, k, r, bad = 0; unsigned long before, after;
    for (scene = 0; scene <= 12; scene++) for (k = 0; k < 2; k++) {
        flags = (unsigned)k; lg[0] = 0; before = snap(); r = cine_story_may_play(scene); after = snap(); if (before != after) bad++;
        t_line("may_play scene=%d flag25=%d -> %d log:%s", scene, k, r, lg);
    }
    for (scene = 0; scene <= 12; scene++) {
        lg[0] = 0; before = snap(); cine_story_closed(scene); after = snap(); if (before != after) bad++;
        t_line("closed scene=%d log:%s", scene, lg);
    }
    for (scene = 0; scene <= 12; scene++) for (k = 0; k < 2; k++) {
        g_party_x = k ? (int)0x0123abcd : (int)0xfedc4321u; g_party_y = k ? 0x0456ef01 : 0x7fff8001; g_party_facing = 77; flags = 0; lg[0] = 0;
        before = snap(); r = cine_story_effect(scene, k ? 5 : -1); after = snap(); if (before != after) bad++;
        t_line("effect scene=%d group=%d -> %d x=%08x y=%08x facing=%d log:%s", scene, k ? 5 : -1, r, g_party_x, g_party_y, g_party_facing, lg);
    }
    lg[0] = 0; reg = 0; cine_story_register();
    t_line("register log:%s ops=%d,%d,%d,%d", lg, reg && reg->may_play == cine_story_may_play, reg && reg->closed == cine_story_closed,
           reg && reg->effect == cine_story_effect, reg && reg->redraw == view_redraw_screen);
    t_check("property failures", bad, 0);
    return t_done();
}
