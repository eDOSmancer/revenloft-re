/* TWIN TEST: the picture drawing wrappers, the timed input wait and the beep of m3e340 (CODE.1: m184d0), unmodified objects.
   gfx_draw_frame (outline from two vertical and two horizontal lines, drawn only when wide / high enough), gfx_remap_picture,
   gfx_draw_picture_part_clip / gfx_draw_picture_part (rows first..last of a picture, last == -1 for all, the y step from
   the picture header) and the wrappers gfx_draw_picture_clip / gfx_draw_picture, and clock_wait_ticks (wait up to t ticks, counted from
   the frame mark when set, for a key / a mouse button; returns the key, 0x1f8 + button or 0) and sys_beep.
   Fakes (logging): gfx_vline / gfx_hline / pf_video_sprite_remap / gfx_draw_image / gfx_draw_image_clipped, the timer pf_ticks (a script: 3 ticks per
   call), pf_key_pending / pf_key_wait / pf_mouse_read_status (scripted by call number), the C library's sound / nosound (logged, no
   hardware), and an idle hook that counts the polls of sys_poll_quit (real, same object) made by the wait loop.  The mouse
   record g_mouse_state is the driver's. */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "p32.h"
/* branch-review: clock_wait_ticks CODE2 (4.V2)
 *   source: src/engine/core/sys.c at phase3; case ids of tests/expected/code2/mdraw.txt (`wait` rows named by their
 *           f= / t= / key@ / mouse columns; mouse0 = no mouse, mouse1 = button 2 down on the first three reads)
 *   if#1    g_frame_mark_tick (mark set): taken wait.all (crc only: the mk=1 half of cases=576, mark 100, tick 98 -
 *           counts once its mutant is killed, see GAPS); not taken wait (every printed row: mark=0, ticks=3 for t=5)
 *   if#2    flags & 4 (clear it): taken wait (f=4: polls=2 -> 0, not 0x1f0; f=7 t=5 key@0 mouse0 -> 0); not taken
 *           wait (f=1, f=2, f=3)
 *   if#3    (flags & 1) && pf_key_pending(): flag 1 clear wait (f=2: keypend=0; f=4 key@1 -> 0); not pending wait
 *           (f=1 t=5 key@0 mouse0: keypend=2 -> 0); both wait (f=1 key@1 -> 28, keyget=1)
 *   if#4    (flags & 2) && pf_mouse_present(): flag 2 clear wait (f=1 key@0 mouse1: mouse=0); pf_mouse_present() false wait
 *           (f=2 key@0 mouse0: mouse=0 -> 0) no (no mouse -> 0 mouse calls=0); both wait (f=2 mouse1) click
 *   if#5    *status: taken wait (f=2 t=5 key@0 mouse1 -> 506, mouse=4) click (-> 506); not taken click (first poll
 *           status 0: polls=2, mouse calls=5)
 *   if#6    flags & 4 (return 0x1f0): not taken every wait row (f=4, f=7 included) click no; unreached: taken - flag 4
 *           is cleared by if#2 before the loop (B096, original behaviour)
 *   loop#1  do ... while (clock_ticks() < deadline): exit at the bound wait (f=1 t=5 key@0 mouse0: ticks=3 -> 0) no
 *           (ticks=6); body repeated wait (t=40 key@0 mouse0: polls=14); early exit by return wait (key@1 -> 28) wait
 *           (f=2 mouse1 -> 506)
 *   loop#2  while (*pf_mouse_read_status()) (release): body wait (f=2 mouse1: reads 2, 3 nonzero) click (mouse calls=5);
 *           exit wait (f=2 mouse1: read 4 is 0, mouse=4)
 *   mutate-branches: 10 of 10 killed (CONFIG=reference)
 */
/* branch-review: clock_wait_ticks CODE1 (4.V2)
 *   source: src/engine/core/sys.c at phase3; case ids of tests/expected/code1/mdraw.txt (`wait` rows named by their
 *           f= / t= / key@ / mouse columns; mouse0 = no mouse, mouse1 = button 2 down on the first three reads)
 *   if#1    g_frame_mark_tick (mark set): taken wait.all (crc only: the mk=1 half of cases=576 - counts with its
 *           mutant killed); not taken wait (every printed row: mark=0, ticks=3 for t=5)
 *   if#2    flags & WAIT_RETURN (clear it): taken wait (f=4: polls=2 -> 0, not 0x1f0); not taken wait (f=1, f=2, f=3)
 *   if#3    (flags & WAIT_KEY) && pf_key_pending(): flag clear wait (f=2: keypend=0); not pending wait (f=1 t=5
 *           key@0 mouse0: keypend=2 -> 0); both wait (f=1 key@1 -> 28, keyget=1)
 *   if#4    (flags & WAIT_MOUSE) && pf_mouse_present() && *status: flag clear wait (f=1 key@0 mouse1: mouse=0);
 *           pf_mouse_present() false wait (f=2 key@0 mouse0: mouse=0 -> 0) no (no mouse -> 0 mouse calls=0); status 0
 *           click (first poll status 0: polls=2, mouse calls=5); all three wait (f=2 t=5 key@0 mouse1 -> 506) click
 *   if#5    flags & WAIT_RETURN (return 0x1f0): not taken every wait row (f=4 included) click no; unreached: taken -
 *           WAIT_RETURN is cleared by if#2 before the loop (B021, original behaviour)
 *   loop#1  do ... while (clock_ticks() < deadline): exit at the bound wait (f=1 t=5 key@0 mouse0: ticks=3 -> 0) no
 *           (ticks=6); body repeated wait (t=40 key@0 mouse0: polls=14); early exit by return wait (key@1 -> 28) wait
 *           (f=2 mouse1 -> 506)
 *   loop#2  while (*pf_mouse_read_status()) (release): body wait (f=2 mouse1: reads 2, 3 nonzero) click (mouse calls=5);
 *           exit wait (f=2 mouse1: read 4 is 0, mouse=4)
 *   mutate-branches: 10 of 10 killed (CONFIG=reference)
 */
/* covers: gfx_draw_frame gfx_remap_picture gfx_draw_picture_part_clip gfx_draw_picture_clip gfx_draw_picture_part gfx_draw_picture clock_wait_ticks sys_beep */
extern void gfx_draw_frame(int x, int y, int w, int h, unsigned char col), gfx_remap_picture(int a, char *p);
extern void gfx_draw_picture_part_clip(int y, int x, int first, int last, unsigned short *img), gfx_draw_picture_part(int y, int x, int first, int last, unsigned short *img);
extern void gfx_draw_picture_clip(int a, int b, int c), gfx_draw_picture(int a, int b, int c);
extern int clock_wait_ticks(unsigned t, int flags);
extern void sys_beep(void), sys_set_idle_hook(void (*)(void));
extern P32T(short) g_mouse_state; extern unsigned g_frame_mark_tick; extern unsigned char g_sys_flags;

static char lg[1500]; static int ln;
void gfx_vline(int x, int y, int h, int c) { ln += sprintf(lg + ln, "V%d,%d,%d,%d;", x, y, h, c & 255); }
void gfx_hline(int x, int y, int w, int c) { ln += sprintf(lg + ln, "H%d,%d,%d,%d;", x, y, w, c & 255); }
#ifdef TEST_CODE1
/* CODE.1 names the callee pf_video_sprite_remap FUN_0001ae0c (twins.csv has no pair for CODE.2 FUN_0003aa9c) */
void FUN_0001ae0c(int i, int a, char *p) { ln += sprintf(lg + ln, "M%d,%d,%d;", i, a, p ? 1 : 0); }
#else
void pf_video_sprite_remap(int i, int a, char *p) { ln += sprintf(lg + ln, "M%d,%d,%d;", i, a, p ? 1 : 0); }
#endif
void gfx_draw_image(int k, int y, int x, unsigned short *img) { ln += sprintf(lg + ln, "I%d,%d,%d,%d;", k, y, x, img ? 1 : 0); }
void gfx_draw_image_clipped(int k, int y, int x, unsigned short *img) { ln += sprintf(lg + ln, "K%d,%d,%d,%d;", k, y, x, img ? 1 : 0); }
static int snd_calls; static unsigned snd_hz;
void sound(unsigned hz) { snd_hz = hz; snd_calls += 1; ln += sprintf(lg + ln, "S%u;", hz); }
void nosound(void) { snd_calls += 100; ln += sprintf(lg + ln, "N;"); }

static unsigned tick, tick_step; static int nticks, nkeypend, nkeyget, nmouse, polls;
static int key_at, key_val, m_first, m_len, m_btn;
unsigned pf_ticks(void) { nticks++; tick += tick_step; return tick; }
int pf_key_pending(void) { nkeypend++; return key_at && nkeypend >= key_at; }
int pf_key_wait(void) { nkeyget++; return key_val; }
static short mst;
short *pf_mouse_read_status(void) { nmouse++; mst = (short)((m_first && nmouse >= m_first && nmouse < m_first + m_len) ? m_btn : 0); return &mst; }
static void hook(void) { polls++; }

int main(void)
{
    static unsigned short img[8]; static char pic[8]; static short rec[3];
    static const int ws[] = { 0, 1, 2, 3, 6 }, hs[] = { 0, 1, 2, 5 };
    int w, h, i, j, f, mk, tt, kk, mm, calls; unsigned long crc; int r;
    t_stub_counting = 1;
    for (w = 0; w < 5; w++) for (h = 0; h < 4; h++) { ln = 0; lg[0] = 0; gfx_draw_frame(10 + w, 20 + h, ws[w], hs[h], (unsigned char)(0x80 + w)); t_line("frame w=%d h=%d %s", ws[w], hs[h], lg); }
    for (i = 0; i < 5; i++) { memset(pic, 0, 8); *(unsigned short *)(pic + 2) = (unsigned short)i; ln = 0; lg[0] = 0; gfx_remap_picture(77, pic); t_line("remap n=%d %s", i, lg); }
    {
        static const int firsts[] = { 0, 1, 3 }, lasts[] = { -1, 0, 1, 2, 5 };
        for (i = 0; i < 3; i++) for (j = 0; j < 5; j++) {
            memset(img, 0, sizeof img); img[1] = 4; img[2] = 12;
            ln = 0; lg[0] = 0; gfx_draw_picture_part_clip(100, 50, firsts[i], lasts[j], img); t_line("partclip first=%d last=%d %s", firsts[i], lasts[j], lg);
            ln = 0; lg[0] = 0; gfx_draw_picture_part(100, 50, firsts[i], lasts[j], img); t_line("part first=%d last=%d %s", firsts[i], lasts[j], lg);
        }
        for (i = 0; i < 4; i++) {
            memset(img, 0, sizeof img); img[1] = (unsigned short)i; img[2] = (unsigned short)(7 * i);
            ln = 0; lg[0] = 0; gfx_draw_picture_clip(30, 40, (int)img); t_line("pictureclip rows=%d %s", i, lg);
            ln = 0; lg[0] = 0; gfx_draw_picture(30, 40, (int)img); t_line("picture rows=%d %s", i, lg);
        }
    }
    ln = 0; lg[0] = 0; snd_calls = 0; tick = 0; tick_step = 3; nticks = 0; sys_beep(); t_line("beep %s calls=%d hz=%u ticks=%d", lg, snd_calls, snd_hz, nticks);

    /* clock_wait_ticks: flags x frame mark x length x key script x mouse script */
    P32_SET(g_mouse_state, rec); sys_set_idle_hook(hook); crc = 0; calls = 0;
    for (f = 0; f < 8; f++) for (mk = 0; mk < 2; mk++) for (tt = 0; tt < 3; tt++) for (kk = 0; kk < 3; kk++) for (mm = 0; mm < 4; mm++) {
        static const unsigned lens[] = { 0, 5, 40 }; static const int kat[] = { 0, 1, 3 };
        rec[0] = (short)(mm == 0 ? 0 : 1);               /* the mouse is present unless the scenario is mm 0 */
        key_at = kat[kk]; key_val = 0x1b + kk; m_first = mm >= 2 ? mm - 1 : (mm == 1 ? 1 : 0); m_len = 3; m_btn = 1 + (mm & 1);
        g_frame_mark_tick = mk ? 100u : 0u; tick = mk ? 98u : 10u; tick_step = 3; nticks = nkeypend = nkeyget = nmouse = polls = 0; g_sys_flags = 0;
        r = clock_wait_ticks(lens[tt], f);
        crc = t_crc_long(crc, r); crc = t_crc_long(crc, (long)g_frame_mark_tick); crc = t_crc_long(crc, polls * 1000 + nkeypend * 100 + nkeyget * 10 + nmouse); crc = t_crc_long(crc, nticks);
        calls++;
        if (mm < 2 && kk < 2 && tt >= 1 && mk == 0 && (f == 1 || f == 2 || f == 3 || f == 4 || f == 7))
            t_line("wait f=%d mark=%d t=%u key@%d mouse%d -> %d mark=%u polls=%d keypend=%d keyget=%d mouse=%d ticks=%d", f, mk, lens[tt], kat[kk], mm, r, g_frame_mark_tick, polls, nkeypend, nkeyget, nmouse, nticks);
    }
    t_line("wait.all cases=%d crc=%08lx", calls, crc);
    /* click scenarios in detail: button 2 held for three polls with the release loop */
    rec[0] = 1; key_at = 0; m_first = 2; m_len = 3; m_btn = 2; g_frame_mark_tick = 0; tick = 0; tick_step = 1; nticks = nkeypend = nkeyget = nmouse = polls = 0;
    r = clock_wait_ticks(20, 2); t_line("click -> %d mouse calls=%d polls=%d ticks=%d", r, nmouse, polls, nticks);
    rec[0] = 0; nticks = nmouse = polls = 0; tick = 0; r = clock_wait_ticks(5, 2); t_line("no mouse -> %d mouse calls=%d polls=%d ticks=%d", r, nmouse, polls, nticks);
    sys_set_idle_hook(0);
    return t_done();
}
