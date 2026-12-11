/* Class 3 unit test, CODE.1 (Watcom 9.5b): the wait / quit-poll glue of the engine module m184d0 (clock_wait_ticks with every
   combination of its flags: timeout, key, mouse button, frame mark; sys_poll_quit and sys_request_quit on the paths that do not
   open the quit dialog; the picture drawing of gfx_draw_resource_picture) from the unmodified object build/CODE1/cc/M184D0.OBJ.
   Time, keys, the mouse status and the resource lookup are scripted fakes; every call is logged.  Observation: the branch of
   clock_wait_ticks that returns 0x1f0 for flag 4 can never run (the flag is cleared first).
   Not reached: the dialog path of sys_poll_quit (ui_msgbox, in this module and too large for this test). */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "p32.h"
/* covers: clock_wait_ticks sys_poll_quit sys_request_quit gfx_draw_resource_picture */
extern int clock_wait_ticks(int t, int f);
extern void sys_poll_quit(void), sys_request_quit(void), clock_frame_mark(void), sys_set_idle_hook(int v);
extern void gfx_draw_resource_picture(int a, int b, int c, int d);
extern int g_frame_mark_tick; extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern int g_sys_idle_hook; extern P32T(short) g_mouse_state;
static char lg[1500]; static unsigned ll; static int ln; static unsigned long lcrc;
static void put(const char *s) { unsigned l = (unsigned)strlen(s); lcrc = t_crc(lcrc, s, l + 1); ln++; if (ll + l + 2 < sizeof lg) { if (ll) lg[ll++] = ' '; memcpy(lg + ll, s, l + 1); ll += l; } }
static void lreset(void) { ll = 0; lg[0] = 0; ln = 0; lcrc = 0; }
static void lprint(const char *label) { char t[260]; strncpy(t, lg, 250); t[250] = 0; t_line("%s n=%d crc=%08lx | %s%s", label, ln, lcrc, t, ll > 250 ? " ..." : ""); }
static unsigned now; static int key_at = -1, key_val, mouse_at = -1, mouse_btn;   /* scripted: key pending from the n-th poll on, mouse button down until read */
static int npoll, nstat; static short mst[2];
unsigned pf_ticks(void) { char t[30]; now++; sprintf(t, "ticks=%u", now); put(t); return now; }
int pf_key_pending(void) { npoll++; put(key_at >= 0 && npoll > key_at ? "key?1" : "key?0"); return key_at >= 0 && npoll > key_at; }
int pf_key_wait(void) { char t[30]; sprintf(t, "key_get=%d", key_val); put(t); key_at = -1; return key_val; }
short *pf_mouse_read_status(void) { char t[30]; nstat++; mst[0] = (short)(mouse_at >= 0 && nstat > mouse_at && nstat <= mouse_at + 3 ? mouse_btn : 0); sprintf(t, "mouse=%d", mst[0]); put(t); return mst; }
void chargen_finish_and_exit(int c) { char t[30]; sprintf(t, "finish_and_exit(%d)", c); put(t); }
void sys_idle_probe(void) { put("idle_hook"); }
void *res_get(int a, int b) { static unsigned short img[4] = { 0x20, 3, 20, 0 }; char t[30]; sprintf(t, "res_get(%d,%d)", a, b); put(t); return img; }
void gfx_draw_image(int k, int x, int y, int img) { char t[40]; sprintf(t, "image(%d,%d,%d,%s)", k, x, y, img ? "I" : "0"); put(t); }
extern void chargen_register_esc(void);   /* step 3.9z (modular build only) */
int main(void)
{
    static const int flags[] = { 0, 1, 2, 3, 4, 5, 6, 7 }; int i, j, r, bad = 0; char nm[60];
    static short ms[3] = { 1, 3, 0 };
#if defined(TEST_MODULAR) && defined(TEST_CODE1)
    chargen_register_esc();   /* step 3.9z: CODE.1 registers its Esc action with the engine at start-up (the reference has it built in) */
#endif
    t_stub_counting = 1;
    for (i = 0; i < 8; i++) for (j = 0; j < 6; j++) {
        /* j: 0 nothing happens (times out), 1 key at once, 2 key later, 3 mouse at once, 4 mouse later, 5 frame mark set */
        P32_SET(g_mouse_state, (i & 2) ? ms : ms + 2);   /* mouse present or not */
        now = 100; npoll = 0; nstat = 0; key_at = (j == 1) ? 0 : (j == 2 ? 2 : -1); key_val = 65 + i; mouse_at = (j == 3) ? 0 : (j == 4 ? 2 : -1); mouse_btn = 1 + j;
        g_frame_mark_tick = j == 5 ? 90 : 0; g_sys_flags = 0; g_sys_idle_hook = 0;
        lreset(); r = clock_wait_ticks(3 + j, flags[i]); sprintf(nm, "wait.f%d.j%d -> %d", flags[i], j, r); lprint(nm); t_line("  mark=%d", g_frame_mark_tick);
    }
    lreset(); now = 50; clock_frame_mark(); lprint("frame_mark"); t_line("  mark=%d", g_frame_mark_tick);
    /* the quit poll: idle hook, flags 2 (exit code 10), 2 with the dialog busy / disabled (0x80), flags 0 */
    { static const int fl[] = { 0, 2, 2, 2, 0x82, 0x80, 1, 1 }, busy[] = { 0, 0, 1, 0, 0, 0, 1, 0 }, hook[] = { 0, 0, 0, 1, 0, 1, 1, 0 };
      for (i = 0; i < 8; i++) {
        if (fl[i] == 1 && !busy[i]) continue;              /* would open the quit dialog */
        g_sys_flags = (unsigned char)fl[i]; g_sys_quit_prompt_busy = (unsigned char)busy[i]; g_sys_idle_hook = hook[i] ? (int)sys_idle_probe : 0;
        lreset(); sys_poll_quit(); sprintf(nm, "poll.f%x.busy%d.hook%d", fl[i], busy[i], hook[i]); lprint(nm); t_line("  flags=%d busy=%d", g_sys_flags, g_sys_quit_prompt_busy);
      } }
    g_sys_flags = 0x10; g_sys_quit_prompt_busy = 1; g_sys_idle_hook = 0; lreset(); sys_request_quit(); lprint("request_quit"); t_line("  flags=%02x busy=%d", g_sys_flags, g_sys_quit_prompt_busy);
    g_sys_flags = 0x82; g_sys_quit_prompt_busy = 1; lreset(); sys_request_quit(); lprint("request_quit2"); t_line("  flags=%02x busy=%d", g_sys_flags, g_sys_quit_prompt_busy);
    /* the resource picture: three frames of width 20 */
    lreset(); gfx_draw_resource_picture(10, 20, 33, 7); lprint("picture");
    t_line("stubs reached:"); t_stub_report();
    t_check("property failures", bad, 0);
    return t_done();
}
