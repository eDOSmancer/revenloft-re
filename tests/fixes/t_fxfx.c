/* Fix test (phase 6, docs/fixes.md FIX_B1084), CODE.2: spell_play_fx (src/game/spells/cast.c), the spell effect
   animation over the portraits.  With all_members set the row of the final panel copy is the one of the last living
   member the frames were drawn for; with no living member (or an animation of no frames) the original never assigns it
   and copies the panel strip at whatever row its stack slot held.  With FIX_B1084 the row starts as the one of member
   `who` (whose portrait the end of the function redraws).  With a living member the copy is as before (that member's
   row).  Expected values written by hand (tests/expected-fix/). */
#include <stdio.h>
#include <string.h>
#include "fixes.h"
#include "records.h"
#include "codes.h"
#include "t.h"
extern void spell_play_fx(int who, int anim_index, int all_members);
#pragma pack(1)
struct fx { int image, x, y; unsigned char frame_count, frames[20]; };
#pragma pack()
extern struct fx g_spell_fx_anims[6];
extern struct party_member g_party[4];
static int draws, copies, last_copy[5];
void clock_frame_mark(void) { }
void hud_draw_party_panels(int f) { (void)f; }
void gfx_draw_res(int a, int b, int c, int d, int e) { draws++; (void)a; (void)b; (void)c; (void)d; (void)e; }
void gfx_page_copy_region(int a, int b, int c, int d, int e) { copies++; last_copy[0] = a; last_copy[1] = b; last_copy[2] = c; last_copy[3] = d; last_copy[4] = e; }
void snd_sfx_flush_queue(void) { }
int clock_wait_ticks(unsigned t, int f) { (void)t; (void)f; return 0; }

static int dirty(int n) { volatile unsigned char b[512]; int k; for (k = 0; k < (int)sizeof b; k++) b[k] = 0x5a; return b[n & 511] + n; }
static void run(const char *what, unsigned short s1)
{
    int k;
    memset(g_party, 0, sizeof g_party);
    for (k = 0; k < 4; k++) g_party[k].status = MEMBER_DEAD;
    g_party[1].status = s1;
    memset(&g_spell_fx_anims[2], 0, sizeof g_spell_fx_anims[2]); g_spell_fx_anims[2].frame_count = 2; g_spell_fx_anims[2].x = 0x120; g_spell_fx_anims[2].y = 4;
    draws = copies = 0; dirty(1);
    spell_play_fx(3, 2, 1);
    t_line("%s: draws %d, copies %d, last copy (%d, %x, %x, %x, %x)", what, draws, copies, last_copy[0], last_copy[1], last_copy[2], last_copy[3], last_copy[4]);
}

int main(void)
{
    t_check("fix.B1084 switch on", FIX_B1084, 1);
    run("all members, none alive", MEMBER_DEAD);
    run("all members, member 1 alive", 0);
    return t_done();
}
