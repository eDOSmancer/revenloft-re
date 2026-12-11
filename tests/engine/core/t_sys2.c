/* TWIN TEST: the message box, the quit prompt, the shutdown and fatal-error paths and the start-up of m3e340 (CODE.1: m184d0),
   unmodified objects: ui_msgbox, sys_poll_quit, sys_request_quit, sys_shutdown_devices, sys_shutdown, sys_exit, sys_fatal, sys_init.
   The video state words of the drawing module that these functions read and write are the driver's (CODE.2: separate objects
   g_gfx_mode .. g_gfx_flag68; CODE.1: the record VID_000323d4, offsets mode 0, message rows 2, split row 0xb, draw page 0x11, show page 0x12,
   word 0x17 (0x182), flag 0x2c: the macros GFX_* below), as are the sound-ready flags.  Fakes (all logging): the drawing and text calls
   (get / put block, draw line, set text position, text width, draw string - the string is kept - , set draw page, split row), the key source pf_key_wait
   (a script per case; when it runs out the case's fallback key ends the loop), the device calls (mouse, sound, music, interrupts, rng seed),
   the file calls of sound.cfg, the allocator (bump), the video mode call, pf_dos_print, app_exit_hook and the C library's exit (it longjmps
   back to the driver while a case has it armed, so every path that ends in exit() can be seen), _harderr (logs whether the handler is the module's),
   and outp is the library's.  Mouse record, timer and wait loop of clock_wait_ticks (for timed boxes) are real / faked as in t_mdraw.
   A timed box (mode > 1) returns an uninitialised local in both programs (their stack leftovers differ): the value is not recorded.
   CODE.1 differences recorded by the macros: sys_poll_quit calls chargen_finish_and_exit(10) when flag bit 1 is set; sys_init has no serial-port
   branch for the config value 0x79; sys_fatal calls sys_shutdown(0) and sys_exit(1) where CODE.2 calls the pieces itself. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <conio.h>
#include "t.h"
#ifdef TEST_MODULAR
#include "pf_host.h"                       /* step 3.13: the engine's fatal error registered with the platform (as sys_register_hooks does) */
#endif
#include "p32.h"
/* branch-review: sys_init CODE1 (4.X5)
 *   source: src/engine/core/sys.c at phase3; case ids of tests/expected/code1/sys2.txt
 *   if#1    _argc != 2: taken init.0 .. init.11 (cfg=own, A256); not taken init.12 .. init.23 (cfg=argument)
 *   if#2    !g_cfg->loaded: taken init.0 .. init.17 (O(sound.cfg);R59@55;C55); not taken init.18 .. init.23
 *   if#3    device word != 0x71: taken init.19 init.20 init.22 init.23 (MUS(22,1,2,3,4)); not taken init.18 init.21 (MR then MX)
 *   if#4    the sound-effect word: taken init.22 init.23 (SFX(36,544,7,1,5)); not taken init.19 init.20
 *   if#5    res_name: taken init.3 init.7 init.19 init.23 (O(INFO.DAT) ... X1: res_open_files ends the run); not taken init.0
 *   mutate-branches: 5 of 5 killed (CONFIG=reference)
 *   device: none in this function; it calls _harderr(pf_critical_error_handler) first of its calls (HE(module); in the log:
 *           the library call is faked here; test herr runs the real one and sees the vector of interrupt 24h change and
 *           the handler answer), then pf_irq_install (II;).  The change may hand the install to a platform service that
 *           makes the same library call with the same handler, at the same place in the order of the calls
 *   4.X5: today's code: mutate-branches: 5 of 5 killed (CONFIG=modular) - one call of pf_critical_error_install() where the two
 *           pushes and the call of _harderr were; the fake of the service writes HE(module); (rule 2b: the old fake for the
 *           reference and tag phase3), test herr runs the real service
 */
/* branch-review: sys_init CODE2 (4.X5)
 *   source: src/engine/core/sys.c at phase3; case ids of tests/expected/code2/sys2.txt
 *   if#1    _argc != 2: taken init.0 .. init.11 (cfg=own, A256); not taken init.12 .. init.23 (cfg=argument)
 *   if#2    !g_cfg->loaded: taken init.0 .. init.17 (O(sound.cfg);R59@55;C55); not taken init.18 .. init.23
 *   if#3    device word != 0x71: taken init.19 init.20 init.22 init.23 (MUS(22,1,2,3,4)); not taken init.18 init.21 (MR then MX)
 *   if#4    device word == 0x79: taken mixer.0 (the two port writes: colour 83 becomes 0b 26 27) and init.19 init.22 (not
 *           visible there); not taken mixer.1 (15 16 17 stays) init.20 init.23
 *   if#5    the sound-effect word: taken init.22 init.23 (SFX(36,544,7,1,5)); not taken init.19 init.20 mixer.0
 *   if#6    res_name: taken init.3 init.7 init.19 init.23 (O(INFO.DAT) ... X1: res_open_files ends the run); not taken init.0
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 *   cases added: mixer.0 mixer.1 mixer.2 (4.X5) - before them the jump of if#4 survived: no case saw the mixer write
 *   device: the two port writes of if#4 (index 0x83, data 0x0b at io + 4 / io + 5; pf_mixer_write since step 3.1) stay as
 *           they are, between pf_mouse_reset and the sound initialisation.  _harderr(pf_critical_error_handler) is the first
 *           of the function's calls (HE(module); the library call is faked here; test herr runs the real one and sees the
 *           vector of interrupt 24h change and the handler answer), then pf_irq_install (II;).  The change may hand the
 *           install to a platform service that makes the same library call with the same handler, at the same place in
 *           the order of the calls
 *   4.X5: today's code: mutate-branches: 6 of 6 killed (CONFIG=modular) - one call of pf_critical_error_install() where the two
 *           pushes and the call of _harderr were; the fake of the service writes HE(module); (rule 2b: the old fake for the
 *           reference and tag phase3), test herr runs the real service
 */
/* branch-review: ui_msgbox CODE1 (4.V2)
 *   source: src/engine/ui/msgbox.c at phase3; case ids of tests/expected/code1/sys2.txt (`msgbox` rows named by
 *           their mode= / pages=draw/show / ans= / split= columns; all printed rows have font=3 msg=1)
 *   if#1    g_vmode_mode != VMODE_TEXT: taken msgbox (mode=00, mode=05); not taken msgbox (mode=ff: P(Hello box) -> 0)
 *   if#2    g_vmode_mode != 5 && g_vmode_draw_page != g_vmode_show_page: both msgbox (mode=00 pages=0/1: DP1 first;
 *           mode=00 pages=1/0: DP0 first); mode 5 msgbox (mode=05 pages=0/1); pages equal msgbox (mode=00 pages=1/1:
 *           no DP before A3840)
 *   if#3    else if (g_vmode_mode == 5): taken msgbox (mode=05: DP0, lines to 311); not taken msgbox (mode=00 pages=1/1)
 *   loop#1  for k < g_vmode_msgbox_rows: body and exit at the bound msgbox (mode=00: L0 .. L11, 12 rows)
 *   if#4    g_ui_font_index != -1 && msg: both msgbox (font=3 msg=1: TW3;TS3); font -1: msgbox.all (crc only, ft=0
 *           rows of cases=324); msg null: msgbox.all (crc only, mg=0 rows), see GAPS
 *   if#5    g_vmode_mode == 5 && g_vmode_show_page: both msgbox (mode=05 pages=0/1, pages=1/1); mode not 5 msgbox
 *           (mode=00: no SR); show page 0 msgbox (mode=05 pages=1/0: no SR)
 *   if#6    g_vmode_split_row > SCREEN_ROWS - g_vmode_msgbox_rows: taken msgbox (mode=05 pages=0/1 split=199: SR188);
 *           not taken msgbox (mode=05 pages=0/1 split=150: no SR188)
 *   if#7    mode > 1: taken msgbox (ans=7: no key read); not taken msgbox (ans=0, ans=1)
 *   if#8    else if (mode == 1): taken msgbox (ans=1: K09;K53 -> 89); not taken msgbox (ans=0: K09;K20 -> 32)
 *   loop#2  do key = pf_key_wait() (mode 1): body repeated msgbox (ans=1: K09 refused) msgbox.key (4f: reads=2)
 *   loop#3  while (key != 'N' && key != 'Y' && key != 'S'): exit on N msgbox.key (4e mode=1 -> 4e); on Y msgbox.key
 *           (59 -> 59); on S msgbox.key (53 -> 59) msgbox (ans=1); continue msgbox.key (4f, then 59)
 *           (loop#2 / loop#3 are one brace-less do-while, counted as a `do` and a `while (` by phase4check)
 *   if#9    key == 'S': taken msgbox.key (53 -> 59) msgbox (ans=1 -> 89); not taken msgbox.key (4e -> 4e, 59 -> 59)
 *   loop#4  do key = pf_key_wait() (mode 0): body repeated msgbox (ans=0: K09 refused, then K20)
 *   loop#5  while (key != ' ' && key != 'T'): exit on space msgbox.key (20 mode=0 -> 20) msgbox (ans=0 -> 32); on T
 *           msgbox.key (54 mode=0 -> 54); continue msgbox (ans=0: K09)
 *           (loop#4 / loop#5: one brace-less do-while, as above)
 *   if#10   g_vmode_mode == 5 && saved_split_row != 0xff && g_vmode_show_page: all three msgbox (mode=05 pages=0/1
 *           split=150: SR150 at the end; split=199: SR199); mode not 5 msgbox (mode=00); saved 0xff msgbox (mode=05
 *           pages=1/0: if#5 not taken, no SR); show page 0 with saved != 0xff: unreached: saved_split_row != 0xff only
 *           after if#5 took its body with g_vmode_show_page != 0, and nothing between (clock_wait_ticks, pf_key_wait,
 *           gfx_put_block, gfx_set_draw_page) writes g_vmode_show_page - a redundant operand
 *   unreached: the result of a timed box (mode > 1) is the unassigned local key - masked by the driver (r = -1,
 *           CODE.1 leftover 2), not a branch; B760 (pinned: key stays unassigned there)
 *   mutate-branches: 21 of 21 killed (CONFIG=reference)
 */
/* branch-review: ui_msgbox CODE2 (4.V2)
 *   source: src/engine/ui/msgbox.c at phase3; case ids of tests/expected/code2/sys2.txt (`msgbox` rows named by
 *           their mode= / pages=draw/show / ans= / split= columns; all printed rows have font=3 msg=1)
 *   if#1    g_gfx_mode != 0xff: taken msgbox (mode=00, mode=05); not taken msgbox (mode=ff: P(Hello box) -> 0)
 *   if#2    g_gfx_mode != 5 && g_gfx_draw_page != g_gfx_show_page: both msgbox (mode=00 pages=0/1: DP1; mode=00
 *           pages=1/0: DP0); mode 5 msgbox (mode=05 pages=0/1); pages equal msgbox (mode=00 pages=1/1: no DP first)
 *   if#3    else if (g_gfx_mode == 5): taken msgbox (mode=05: DP0, width 0x140 - 8 - 1 = 311); not taken msgbox
 *           (mode=00 pages=1/1)
 *   loop#1  for row < g_gfx_msgbox_rows: body and exit at the bound msgbox (mode=00: L0 .. L11)
 *   if#4    g_ui_font_index != -1 && msg: both msgbox (font=3 msg=1: TW3;TS3); font -1: msgbox.all (crc only, ft=0
 *           rows of cases=324); msg null: msgbox.all (crc only, mg=0 rows), see GAPS
 *   if#5    g_gfx_mode == 5 && g_gfx_show_page: both msgbox (mode=05 pages=0/1, pages=1/1); mode not 5 msgbox
 *           (mode=00: no SR); show page 0 msgbox (mode=05 pages=1/0: no SR)
 *   if#6    g_gfx_split_row > max_split_row: taken msgbox (mode=05 pages=0/1 split=199: SR188); not taken msgbox
 *           (mode=05 pages=0/1 split=150)
 *   if#7    mode > 1: taken msgbox (ans=7: no key read); not taken msgbox (ans=0, ans=1)
 *   if#8    else if (mode == 1): taken msgbox (ans=1: K09;K53 -> 89); not taken msgbox (ans=0: K09;K20 -> 32)
 *   loop#2  do key = pf_key_wait() (mode 1): body repeated msgbox (ans=1: K09 refused) msgbox.key (4f: reads=2)
 *   loop#3  while (key != 0x4e && key != 0x59 && key != 0x53): exit on 0x4e msgbox.key (4e mode=1 -> 4e); on 0x59
 *           msgbox.key (59 -> 59); on 0x53 msgbox.key (53 -> 59) msgbox (ans=1); continue msgbox.key (4f, then 59)
 *           (loop#2 / loop#3 are one brace-less do-while, counted as a `do` and a `while (` by phase4check)
 *   if#9    key == 0x53: taken msgbox.key (53 -> 59) msgbox (ans=1 -> 89); not taken msgbox.key (4e -> 4e, 59 -> 59)
 *   loop#4  do key = pf_key_wait() (mode 0): body repeated msgbox (ans=0: K09 refused, then K20)
 *   loop#5  while (key != 0x20 && key != 0x54): exit on 0x20 msgbox.key (20 mode=0 -> 20) msgbox (ans=0 -> 32); on
 *           0x54 msgbox.key (54 mode=0 -> 54); continue msgbox (ans=0: K09)
 *           (loop#4 / loop#5: one brace-less do-while, as above)
 *   if#10   g_gfx_mode == 5 && saved_split_row != 0xff && g_gfx_show_page: all three msgbox (mode=05 pages=0/1
 *           split=150: SR150; split=199: SR199); mode not 5 msgbox (mode=00); saved 0xff msgbox (mode=05 pages=1/0);
 *           show page 0 with saved != 0xff: unreached: saved_split_row != 0xff only after if#5 took its body with
 *           g_gfx_show_page != 0, and nothing between writes g_gfx_show_page - a redundant operand
 *   unreached: the result of a timed box (mode > 1) is the unassigned local key - masked by the driver (r = -1,
 *           CODE.2 leftover 1), not a branch; B760 (pinned: key stays unassigned there)
 *   mutate-branches: 21 of 21 killed (CONFIG=reference)
 *   4.X1: the declaration order of the locals, which was written in the order of the original's frame
 *          slots: no statement and no branch changes - the branches are those above; CODE.1's text stays as it is
 */
/* covers: ui_msgbox sys_poll_quit sys_request_quit sys_shutdown_devices sys_shutdown sys_exit sys_fatal sys_init */
extern int ui_msgbox(char *msg, int mode);
extern void sys_poll_quit(void), sys_request_quit(void), sys_shutdown_devices(void), sys_shutdown(int), sys_exit(int), sys_fatal(char *), sys_init(int a, int b), sys_set_idle_hook(void (*)(void));
extern int g_ui_font_index; extern P32T(char) g_cfg; extern P32T(char) g_game_title; extern P32T(char) g_res_groups; extern unsigned char g_sys_flags, g_sys_quit_prompt_busy, g_msgbox_colour; extern P32T(short) g_mouse_state;
extern int _argc; extern char **_argv;
#ifdef TEST_CODE1
unsigned char VID_000323d4[0x40];
#define GFX_MODE VID_000323d4[0]
#define GFX_ROWS VID_000323d4[2]
#define GFX_SPLIT (*(short *)(VID_000323d4 + 0xb))
#define GFX_DRAW VID_000323d4[0x11]
#define GFX_SHOW VID_000323d4[0x12]
#define GFX_182 (*(short *)(VID_000323d4 + 0x17))
#define GFX_F68 VID_000323d4[0x2c]
extern void FUN_00015014(int);
/* CODE.1: sys_request_quit is FUN_00019bc4 (twins.csv: only1 / only2), the DOS error word of the critical-error handler DAT_000323d0 */
extern void FUN_00019bc4(void);
#define sys_request_quit FUN_00019bc4
unsigned DAT_000323d0;
#else
#include "state.h"
/* members of g_vmode in modular (lane 4.A1) */
T_STATEDEF4 unsigned char g_gfx_mode, g_gfx_msgbox_rows, g_gfx_draw_page, g_gfx_show_page, g_gfx_flag68; T_STATEDEF4 short g_gfx_split_row, g_gfx_unknown_182;
#define GFX_MODE g_gfx_mode
#define GFX_ROWS g_gfx_msgbox_rows
#define GFX_SPLIT g_gfx_split_row
#define GFX_DRAW g_gfx_draw_page
#define GFX_SHOW g_gfx_show_page
#define GFX_182 g_gfx_unknown_182
#define GFX_F68 g_gfx_flag68
#endif
int g_snd_music_ready, g_snd_sfx_ready;

/* ---- fakes */
static char lg[3000]; static int ln; static char title_seen[100];
static unsigned char arena[2000]; static unsigned abump;
static jmp_buf jb; static int exit_armed, nexit, exit_code;
static int keys[8], nkeys, keyi, key_fallback;
static unsigned tickv;
static short mrec[3], mst;
void exit(int c) { nexit++; exit_code = c; ln += sprintf(lg + ln, "X%d;", c); if (exit_armed) { exit_armed = 0; longjmp(jb, 2); } _exit(c); }
#ifdef TEST_CODE1
/* twins.csv has no pair for these two: CODE.1 FUN_0001ede0 = app_exit_hook, FUN_0001e6ea = pf_audio_shutdown */
void FUN_0001ede0(void) { ln += sprintf(lg + ln, "Z;"); }
void FUN_0001e6ea(int a) { ln += sprintf(lg + ln, "AIL%d;", a); }
#else
void app_exit_hook(void) { ln += sprintf(lg + ln, "Z;"); }
void pf_audio_shutdown(int a) { ln += sprintf(lg + ln, "AIL%d;", a); }
#endif
void gfx_set_mode(int m) { ln += sprintf(lg + ln, "SM%d;", m); }
void pf_dos_print(char *s) { ln += sprintf(lg + ln, "P(%.30s);", s ? s : "<null>"); }
int text_get_row(void) { return 11; }
int text_get_col(void) { return 22; }
void gfx_set_draw_page(unsigned char p) { ln += sprintf(lg + ln, "DP%d;", p); }
void *pf_mem_alloc(int n) { unsigned char *q = arena + abump; abump += (unsigned)n + 8; if (abump > sizeof arena) { abump = 0; q = arena; } ln += sprintf(lg + ln, "A%d;", n); return q; }
void pf_mem_free(void *p) { (void)p; ln += sprintf(lg + ln, "F;"); }
void gfx_get_block(void *p, int a, int b, int c, int d) { (void)p; ln += sprintf(lg + ln, "GB%d,%d,%d,%d;", a, b, c, d); }
void gfx_put_block(void *p, int a, int b, int c, int d) { (void)p; ln += sprintf(lg + ln, "PB%d,%d,%d,%d;", a, b, c, d); }
void pf_video_draw_line(int a, int b, int c, int d, int e) { ln += sprintf(lg + ln, "L%d,%d,%d,%d,%d;", a, b, c, d, e & 0xff); }
void text_set_pos(int a, int b) { ln += sprintf(lg + ln, "TP%d,%d;", a, b); }
int text_width(char *s, int f) { ln += sprintf(lg + ln, "TW%d;", f); return s ? 2 * (int)strlen(s) : 0; }
void text_draw_string(char *s, int f) { strncpy(title_seen, s, 99); title_seen[99] = 0; ln += sprintf(lg + ln, "TS%d(%.28s);", f, s); }
void pf_video_set_split_row(int r) { ln += sprintf(lg + ln, "SR%d;", r); }
int pf_key_wait(void) { int k = keyi < nkeys ? keys[keyi] : key_fallback; keyi++; ln += sprintf(lg + ln, "K%02x;", k); return k; }
int pf_key_pending(void) { return 0; }
unsigned pf_ticks(void) { tickv += 50; return tickv; }
short *pf_mouse_read_status(void) { return &mst; }
void pf_mouse_set_range_x(int a, int b) { ln += sprintf(lg + ln, "MX%d,%d;", a, b); }
void pf_mouse_set_range_y(int a, int b) { ln += sprintf(lg + ln, "MY%d,%d;", a, b); }
short *pf_mouse_reset(void) { ln += sprintf(lg + ln, "MR;"); return mrec; }
void snd_music_shutdown(void) { ln += sprintf(lg + ln, "MS;"); }
void snd_sfx_shutdown(void) { ln += sprintf(lg + ln, "SS;"); }
void pf_irq_uninstall(void) { ln += sprintf(lg + ln, "IR;"); }
void pf_irq_install(void) { ln += sprintf(lg + ln, "II;"); }
unsigned short rng_seed_from_ticks(unsigned short a) { ln += sprintf(lg + ln, "RNG%d;", a); return a; }
void snd_sfx_init(char *p, int a, int b, int c, int d) { ln += sprintf(lg + ln, "SFX(%ld,%d,%d,%d,%d);", (long)(p - (char *)P32_GET(g_cfg)), a, b, c, d); }
void snd_music_init(char *p, int a, int b, int c, int d) { ln += sprintf(lg + ln, "MUS(%ld,%d,%d,%d,%d);", (long)(p - (char *)P32_GET(g_cfg)), a, b, c, d); }
static int fopens;
int pf_file_open_read(char *n) { ln += sprintf(lg + ln, "O(%s);", n); return strcmp(n, "sound.cfg") == 0 ? 55 : -1; }
int pf_file_read(void *p, unsigned n, int h) { unsigned i; ln += sprintf(lg + ln, "R%u@%d;", n, h); for (i = 0; i < n; i++) ((unsigned char *)p)[i] = (unsigned char)(0x70 + i); return (int)n; }
void pf_file_close(int h) { ln += sprintf(lg + ln, "C%d;", h); }
void pf_file_seek_entry(int a, int b) { (void)a; (void)b; }
static int ncloses_hook; static void hook(void) { ln += sprintf(lg + ln, "IDLE;"); ncloses_hook++; }
#ifdef TEST_CODE1
void FUN_00015014(int c) { ln += sprintf(lg + ln, "CHARGEN%d;", c); }
#endif
#if !defined(TEST_MODULAR) || defined(TEST_PHASE3)     /* reference and tag phase3: sys_init calls the library's _harderr itself */
void *_harderr_h;
void _harderr(int (__far *h)(unsigned, unsigned, unsigned __far *)) { extern int __far pf_critical_error_handler(unsigned, unsigned, unsigned __far *); ln += sprintf(lg + ln, "HE(%s);", h == pf_critical_error_handler ? "module" : "other"); }
#else                                                    /* phase 4 (lane 4.X5): sys_init calls the platform's install service; its fake writes the
                                                            same log line (test herr runs the real service and sees the handler installed) */
void pf_critical_error_install(void) { ln += sprintf(lg + ln, "HE(module);"); }
#endif

static void clear(void) { ln = 0; lg[0] = 0; abump = 0; nexit = 0; exit_code = 0; keyi = 0; tickv = 0; title_seen[0] = 0; }
static int guarded_exit(void (*f)(void)) { exit_armed = 1; if (setjmp(jb) == 0) { f(); exit_armed = 0; return 0; } return 1; }
static int a_int, a_int2; static char *a_str;
static void f_poll(void) { sys_poll_quit(); }
static void f_req(void) { sys_request_quit(); }
static void f_shut(void) { sys_shutdown(a_int); }
static void f_exit(void) { sys_exit(a_int); }
static void f_fatal(void) { sys_fatal(a_str); }
static void f_init(void) { sys_init(a_int, a_int2); }
static void f_dev(void) { sys_shutdown_devices(); }

extern void chargen_register_esc(void);   /* step 3.9z (modular build only) */
int main(void)
{
    static unsigned char cfg[0x100];
    int md, ds, ft, mg, mo, sp, i, k, fl, bz, hk, tl, an, ex; unsigned long crc, c2;
#ifdef TEST_MODULAR
    { struct pf_host_ops h; memset(&h, 0, sizeof h); h.fatal = (void (*)(char *))sys_fatal; pf_set_host_ops(&h); }
#endif
#if defined(TEST_MODULAR) && defined(TEST_CODE1)
    chargen_register_esc();   /* step 3.9z: CODE.1 registers its Esc action with the engine at start-up (the reference has it built in) */
#endif
    t_stub_counting = 1; P32_SET(g_mouse_state, mrec); mrec[0] = 0;
    GFX_ROWS = 12; g_msgbox_colour = 0x30; g_sys_flags = 0; g_sys_quit_prompt_busy = 0;

    /* ui_msgbox: video mode (off, 0, 5) x pages x font x message x answer mode x split row */
    crc = 0; c2 = 0;
    for (md = 0; md < 3; md++) for (ds = 0; ds < 3; ds++) for (ft = 0; ft < 2; ft++) for (mg = 0; mg < 2; mg++) for (mo = 0; mo < 3; mo++) for (sp = 0; sp < 3; sp++) {
        static const int modes[] = { 0xff, 0, 5 }, dr[] = { 0, 1, 1 }, sh[] = { 1, 1, 0 }, answers[] = { 0, 1, 7 }, splits[] = { 50, 150, 199 };
        int r;
        clear(); GFX_MODE = (unsigned char)modes[md]; GFX_DRAW = (unsigned char)dr[ds]; GFX_SHOW = (unsigned char)sh[ds]; GFX_SPLIT = (short)splits[sp]; g_ui_font_index = ft ? 3 : -1;
        nkeys = 2; keys[0] = 9; keys[1] = mo == 0 ? 0x20 : (mo == 1 ? 0x53 : 0x41); key_fallback = mo == 0 ? 0x54 : 0x4e; g_sys_flags = 0;
        r = ui_msgbox(mg ? "Hello box" : 0, answers[mo]);
        if (mo == 2) r = -1;   /* the timed box returns its uninitialised key variable (CODE.1: 2, CODE.2: 1 in this fixture): masked */
        crc = t_crc(c2 ? crc : 0, lg, (unsigned)ln); crc = t_crc_long(crc, r); c2++;
        if (sp != 0 && ft == 1 && mg == 1 && !(md == 0 && (ds || mo || sp > 1)))
            t_line("msgbox mode=%02x pages=%d/%d font=%d msg=%d ans=%d split=%d -> %d log=%s", modes[md], dr[ds], sh[ds], g_ui_font_index, mg, answers[mo], splits[sp], r, lg);
    }
    t_line("msgbox.all cases=%d crc=%08lx", (int)c2, crc);
    /* an untouched ESC key list: the first accepted key ends it and is returned (0x20 and 0x54 for mode 0, 0x4e 0x59 0x53 for mode 1) */
    for (k = 0; k < 6; k++) {
        static const int ks[] = { 0x20, 0x54, 0x4e, 0x59, 0x53, 0x4f }; int r;
        clear(); GFX_MODE = 0; GFX_DRAW = GFX_SHOW = 0; g_ui_font_index = -1; nkeys = 1; keys[0] = ks[k]; key_fallback = ks[k == 5 ? 3 : k];
        r = ui_msgbox("x", k < 2 ? 0 : 1); t_line("msgbox.key %02x mode=%d -> %02x reads=%d", ks[k], k < 2 ? 0 : 1, r, keyi);
    }

    /* sys_poll_quit / sys_request_quit.  The exit path shuts the devices down by the configuration block's device words
       (+8: 0x71 = none; +14h: music); before lane 5.C g_cfg was still 0 here and the words were read from address 0 (under
       DOS/4GW the real-mode interrupt table: +8 not 0x71, +14h not 0).  A block with those values instead */
    { static unsigned char cfg0[0x100]; *(short *)(cfg0 + 0x14) = 1; P32_SET(g_cfg, (char *)cfg0); }
    crc = 0; c2 = 0;
    for (fl = 0; fl < 7; fl++) for (bz = 0; bz < 2; bz++) for (hk = 0; hk < 2; hk++) for (tl = 0; tl < 2; tl++) for (an = 0; an < 3; an++) for (k = 0; k < 2; k++) {
        static const int flags[] = { 0, 1, 2, 3, 0x80, 0x81, 0x82 }, ans[] = { 0x4e, 0x59, 0x53 };
        int ex2;
        clear(); GFX_MODE = 0; GFX_DRAW = GFX_SHOW = 0; g_ui_font_index = 3; g_sys_flags = (unsigned char)flags[fl]; g_sys_quit_prompt_busy = (unsigned char)bz; P32_SET(g_game_title, tl ? "RAVENLOFT" : 0);
        sys_set_idle_hook(hk ? hook : 0); nkeys = 1; keys[0] = ans[an]; key_fallback = 0x4e;
        ex2 = guarded_exit(k ? f_req : f_poll);
        crc = t_crc(c2 ? crc : 0, lg, (unsigned)ln); crc = t_crc_long(crc, ex2 * 1000 + g_sys_flags * 10 + g_sys_quit_prompt_busy); c2++;
        if (hk == 1 && tl == 1 && an == 1 && k == 0 && bz == 0) t_line("poll flags=%02x -> exited=%d flags=%02x busy=%d title=%s log=%s", flags[fl], ex2, g_sys_flags, g_sys_quit_prompt_busy, title_seen, lg);
        if (hk == 0 && tl == 0 && an == 0 && k == 1 && bz == 0) t_line("request start flags=%02x -> exited=%d flags=%02x busy=%d title=%s log=%.150s", flags[fl], ex2, g_sys_flags, g_sys_quit_prompt_busy, title_seen, lg);
    }
    t_line("poll.all cases=%d crc=%08lx", (int)c2, crc);
    sys_set_idle_hook(0); g_sys_flags = 0; g_sys_quit_prompt_busy = 0;

    /* sys_shutdown_devices, sys_shutdown, sys_exit */
    crc = 0; c2 = 0;
    for (k = 0; k < 3; k++) for (i = 0; i < 2; i++) for (mg = 0; mg < 4; mg++) for (ex = 0; ex < 2; ex++) {
        static const int cv[] = { 0x71, 0x79, 0x05 }; static unsigned char grp[16];
        clear(); memset(cfg, 0, sizeof cfg); *(short *)(cfg + 8) = (short)cv[k]; *(short *)(cfg + 0x14) = (short)i; P32_SET(g_cfg, (char *)cfg);
        g_snd_music_ready = mg & 1; g_snd_sfx_ready = mg >> 1; P32_SET(g_res_groups, 0); (void)grp;
        guarded_exit(f_dev); crc = t_crc(c2 ? crc : 0, lg, (unsigned)ln); c2++;
        if (ex == 0 && mg == 3) t_line("devices cfg8=%02x cfg14=%d ready=%d%d -> %s", cv[k], i, g_snd_music_ready, g_snd_sfx_ready, lg);
    }
    t_line("devices.all cases=%d crc=%08lx", (int)c2, crc);
    for (k = 0; k < 3; k++) { clear(); a_int = k; guarded_exit(f_shut); t_line("shutdown(%d) log=%s", k, lg); }
    for (k = 0; k < 3; k++) { clear(); a_int = k * 7; guarded_exit(f_exit); t_line("exit(%d) log=%s", k * 7, lg); }

    /* sys_fatal: font on / off, quit disabled, no video, answer 0x54 (also print) */
    for (i = 0; i < 12; i++) {
        static const int fi[] = { -1, 3 }, fg[] = { 0, 0x80 }, vm[] = { 0xff, 0 }, an2[] = { 0x20, 0x54, 0x20 };
        clear(); g_ui_font_index = fi[i & 1]; g_sys_flags = (unsigned char)fg[(i >> 1) & 1]; GFX_MODE = (unsigned char)vm[(i >> 2) & 1]; GFX_DRAW = GFX_SHOW = 0; g_snd_music_ready = g_snd_sfx_ready = 0;
        memset(cfg, 0, sizeof cfg); *(short *)(cfg + 8) = 0x71; P32_SET(g_cfg, (char *)cfg); P32_SET(g_res_groups, 0); nkeys = 1; keys[0] = an2[(i / 4) % 3]; key_fallback = 0x54;
        a_str = "Fatal text"; guarded_exit(f_fatal);
        t_line("fatal.%d font=%d flags=%02x video=%02x ans=%02x exits=%d code=%d log=%s", i, g_ui_font_index, g_sys_flags, GFX_MODE, an2[(i / 4) % 3], nexit, exit_code, lg);
    }
    g_sys_flags = 0; GFX_MODE = 0;

    /* sys_init: argument block or own, sound.cfg read when byte 0x64 is clear, device word 0x71 / 0x79 / other, with and without the resource files */
    for (i = 0; i < 24; i++) {
        static const int cw[] = { 0x71, 0x79, 0x05 }, s14[] = { 0, 1 }, f64[] = { 0, 1 };
        char argbuf[16]; static char *av[2]; int myargc;
        clear(); memset(cfg, 0, sizeof cfg); *(short *)(cfg + 8) = (short)cw[i % 3]; *(short *)(cfg + 0x14) = (short)s14[(i / 3) & 1]; cfg[0x64] = (unsigned char)f64[(i / 6) & 1];
        *(short *)(cfg + 0xa) = 0x220; *(short *)(cfg + 0xc) = 7; *(short *)(cfg + 0xe) = 1; *(short *)(cfg + 0x10) = 5; *(short *)(cfg + 0) = 1; *(short *)(cfg + 2) = 2; *(short *)(cfg + 4) = 3; *(short *)(cfg + 6) = 4;
        sprintf(argbuf, "%lu", (unsigned long)cfg); av[0] = "game"; av[1] = argbuf; myargc = (i / 12) ? 2 : 1;
        { int sa = _argc; char **sv = _argv; _argc = myargc; _argv = av;
          GFX_MODE = 0; g_ui_font_index = 5; GFX_182 = 0; GFX_ROWS = 0; GFX_F68 = 0; P32_SET(g_res_groups, 0);
          a_int = (i % 4 == 3) ? (int)"RES" : 0; a_int2 = 2; guarded_exit(f_init); _argc = sa; _argv = sv; }
        t_line("init.%d argc=%d cfg=%s b64=%d flags: 182=%04x rows=%d f68=%d mode=%02x font=%d title=%s log=%s", i, myargc, P32_GET(g_cfg) == (char *)cfg ? "argument" : "own", P32_GET(g_cfg)[0x64],
               (unsigned short)GFX_182, GFX_ROWS, GFX_F68, GFX_MODE, g_ui_font_index, P32_GET(g_game_title) ? P32_GET(g_game_title) : "-", lg);
    }
    /* lane 4.X5: the mixer write of device code 0x79 seen on a device.  sys_init writes 0x83 to the port io + 4 and 0x0b to the
       port io + 5 of the sound card (io = configuration word 0x0a: the mixer's index and data ports); the cases above cannot see
       a write to 0x224 / 0x225.  Here io = 0x3c4, so the pair is the VGA palette's write index and data ports 0x3c8 / 0x3c9:
       the write selects colour 0x83 and gives its red component, 0x0b.  The palette takes a colour with its third component,
       so the test writes two more (26 27) after sys_init: with the mixer write colour 0x83 is then 0b 26 27; without it the
       two bytes are the start of the colour after the one the test set last (0x83 = 15 16 17 stays).  Colours 0x83 and
       0x84 are restored after each case. */
    for (i = 0; i < 3; i++) {
        static const int cw[] = { 0x79, 0x05, 0x71 };
        char argbuf[16]; static char *av[2]; unsigned char old[6], now[3];
        clear(); memset(cfg, 0, sizeof cfg); *(short *)(cfg + 8) = (short)cw[i]; cfg[0x64] = 1; *(short *)(cfg + 0xa) = 0x3c4;
        sprintf(argbuf, "%lu", (unsigned long)cfg); av[0] = "game"; av[1] = argbuf;
        outp(0x3c7, 0x83); for (k = 0; k < 6; k++) old[k] = (unsigned char)inp(0x3c9);
        outp(0x3c8, 0x83); outp(0x3c9, 0x15); outp(0x3c9, 0x16); outp(0x3c9, 0x17);
        { int sa = _argc; char **sv = _argv; _argc = 2; _argv = av; P32_SET(g_res_groups, 0); a_int = 0; a_int2 = 2; guarded_exit(f_init); _argc = sa; _argv = sv; }
        outp(0x3c9, 0x26); outp(0x3c9, 0x27);
        outp(0x3c7, 0x83); now[0] = (unsigned char)inp(0x3c9); now[1] = (unsigned char)inp(0x3c9); now[2] = (unsigned char)inp(0x3c9);
        outp(0x3c8, 0x83); for (k = 0; k < 6; k++) outp(0x3c9, old[k]);
        t_line("mixer.%d device=%02x colour 83 (ports io+4 / io+5): 15 16 17 -> %02x %02x %02x log=%s", i, cw[i], now[0], now[1], now[2], lg);
    }
    (void)md; (void)ds;
    return t_done();
}
