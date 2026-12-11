/* TWIN TEST: small functions of the menu / font record module m3e340 (CODE.1: m184d0), unmodified objects.
   Groups: current-record accessors (pf_mouse_present / e34c / e360 on the pointer g_mouse_state), per-record loops that
   call a module outside this one (gfx_mirror_picture / e564: faked by recording callees pf_video_sprite_mirror / a308), page stack
   push / pop (pagestack_push / e5d4, callee gfx_set_draw_page faked, current page byte in the video module), timer stamp
   (clock_frame_mark, fake pf_ticks), decimal strings (str_int_to_dec / e70c), sign (math_sign), hooks
   (res_set_load_hook / e74c / e758), menu entry records (res_stamp_loaded, eb28, ec74, ec84, f184, f1b4, f1e4 over the record
   table g_res_groups / count g_res_group_count / current entry g_ui_font_index) and the display flag bits (sys_quit_disable /
   f844 / f84c on g_sys_flags) and the critical-error handler pf_critical_error_handler (stores the error code; its variable
   is g_dos_error_code in CODE.2, DAT_000323d0 in CODE.1: twins.csv has no pair for it).  The error exits (page stack over / underflow -> sys_fatal) are not driven. */
/* branch-review: res_stamp_loaded CODE2 (4.S18)
 *   source: src/res/resfile.c at phase3; case ids of tests/expected/code2/mres.txt (recolour: CRC of the four groups' entry bytes after each stamp)
 *   loop#1  for (group < g_res_group_count): exit at the bound recolour (4 groups); no early exit
 *   loop#2  for (index < count): exit at the bound recolour (3, 5, 7, 9 entries per group); no early exit
 *   if#1    entry[2] (state): taken recolour (entries with state 1 get the stamp); not taken recolour (state 0 entries keep their word)
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 */
/* branch-review: res_unlock_all_but_font CODE2 (4.S18)
 *   source: src/res/resfile.c at phase3; case ids of tests/expected/code2/mres.txt (keep.N: g_ui_font_index N, all entries locked before)
 *   loop#1  for (group < g_res_group_count): exit at the bound keep.* (4 groups); no early exit
 *   loop#2  for (index < count): exit at the bound keep.*; no early exit
 *   if#1    index != g_ui_font_index: taken keep.* (every other entry unlocked); not taken keep.0 keep.1 keep.2 keep.3 keep.4 keep.5 (entry N keeps its lock: CRCs differ per N)
 *   if#2    entry[2] (state): taken keep.* (resident entries lose the lock bit); not taken keep.* (state 0 entries: lock bit kept)
 *   mutate-branches: 5 of 5 killed (CONFIG=reference)
 */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "p32.h"
/* covers: pf_mouse_present pf_mouse_is_swift pf_mouse_button_count gfx_mirror_picture gfx_flip_picture pagestack_push pagestack_pop clock_frame_mark str_int_to_dec str_long_to_dec math_sign res_set_load_hook sys_set_idle_hook sys_idle res_stamp_loaded res_loaded_count res_group_file res_group_count res_lock res_unlock res_unlock_all_but_font sys_quit_disable sys_quit_enable sys_quit_enabled pf_critical_error_handler */
extern int __far pf_critical_error_handler(unsigned deverr, unsigned errcode, unsigned __far *devhdr);
extern int pf_mouse_present(void), pf_mouse_is_swift(void), pf_mouse_button_count(void), math_sign(int), res_loaded_count(void), res_group_file(int), res_group_count(int), sys_quit_enabled(void);
extern void gfx_mirror_picture(char *), gfx_flip_picture(unsigned short *), pagestack_push(unsigned char), pagestack_pop(void), clock_frame_mark(void);
extern char *str_int_to_dec(int), *str_long_to_dec(int);
extern void res_set_load_hook(void (*)(int, int)), sys_set_idle_hook(void (*)(void)), sys_idle(void);
extern void res_stamp_loaded(unsigned), res_lock(int, int), res_unlock(int, int), res_unlock_all_but_font(void), sys_quit_disable(void), sys_quit_enable(void);
extern P32T(short) g_mouse_state; extern int g_res_group_count, g_ui_font_index; extern P32T(char) g_res_groups;
extern unsigned char g_sys_flags, g_pagestack_depth, g_pagestack[10]; extern unsigned g_frame_mark_tick;
extern P32_FN(g_res_load_hook, void, (int, int), void_int_int); extern P32_FN(g_sys_idle_hook, void, (void), void);
#ifdef TEST_CODE1
/* the current page byte: CODE.1 reaches it as byte 0x11 of the video state object VID_000323d4, CODE.2 as its own symbol */
extern unsigned char VID_000323d4[];
#define CURPAGE VID_000323d4[0x11]
extern unsigned DAT_000323d0;
#define HARDERR DAT_000323d0
#else
extern unsigned g_dos_error_code;
#define HARDERR g_dos_error_code
extern unsigned char g_gfx_draw_page;
#define CURPAGE g_gfx_draw_page
#endif

/* fakes for callees in other modules: they record their arguments */
static int log_n; static unsigned long log_crc; static int last_page, page_calls;
void pf_video_sprite_mirror(int i, char *p) { log_n++; log_crc = t_crc_long(log_crc, i); log_crc = t_crc_long(log_crc, p ? 1 : 0); }
void pf_video_sprite_flip(int i, unsigned short *p) { log_n++; log_crc = t_crc_long(log_crc, i + 1000); log_crc = t_crc_long(log_crc, p ? 1 : 0); }
void gfx_set_draw_page(unsigned char pg) { last_page = pg; page_calls++; }
static unsigned tick = 1000;
unsigned pf_ticks(void) { tick += 7; return tick; }
static int hook_calls, hook_a, hook_b;
static void hook2(int a, int b) { hook_calls++; hook_a = a; hook_b = b; }
static void hook0(void) { hook_calls++; }

int main(void)
{
    static const int sv[] = { -32768, -1000, -2, -1, 0, 1, 2, 77, 32767, 100000, -100000 };
    static short rec[3]; static unsigned short img[16]; static char hdr[8];
    static struct { int a, b, c; P32T(char) t; } tab[4]; static unsigned char ent[4][6][9];
    int i, j, k, g; char *s; unsigned long c;
    t_stub_counting = 1;
    /* current record accessors */
    P32_SET(g_mouse_state, rec);
    for (i = 0; i < 6; i++) {
        rec[0] = (short)(i == 0 ? 0 : i * 111); rec[1] = (short)(i * 7 - 3); rec[2] = (short)(i & 3);
        t_line("rec.%d e340=%d e34c=%d e360=%d", i, pf_mouse_present(), pf_mouse_is_swift(), pf_mouse_button_count());
    }
    /* loops over the rows of a picture / sprite header */
    for (i = 0; i < 4; i++) {
        log_n = 0; log_crc = 0; memset(hdr, 0, 8); *(unsigned short *)(hdr + 2) = (unsigned short)(i * 3); gfx_mirror_picture(hdr);
        t_line("rows.%d n=%d crc=%08lx", i, log_n, log_crc);
        log_n = 0; log_crc = 0; memset(img, 0, sizeof img); img[1] = (unsigned short)(i * 5); gfx_flip_picture(img);
        t_line("img.%d n=%d crc=%08lx", i, log_n, log_crc);
    }
    /* page stack */
    g_pagestack_depth = 0; memset(g_pagestack, 0xee, 10);
    for (i = 0; i < 10; i++) { CURPAGE = (unsigned char)(10 + i); pagestack_push((unsigned char)(50 + i)); t_line("push.%d depth=%d last=%d calls=%d", i, g_pagestack_depth, last_page, page_calls); }
    t_hex("pagestack", g_pagestack, 10);
    for (i = 0; i < 10; i++) { pagestack_pop(); t_line("pop.%d depth=%d page=%d", i, g_pagestack_depth, last_page); }
    /* timer stamp */
    clock_frame_mark(); t_line("stamp1=%u", g_frame_mark_tick); clock_frame_mark(); t_line("stamp2=%u", g_frame_mark_tick);
    /* decimal strings */
    for (i = 0; i < 11; i++) {
        s = str_int_to_dec(sv[i]); k = (s == str_int_to_dec(sv[i])); t_line("itoa.%d v=%d s=%s same=%d", i, sv[i], s, k);
        s = str_long_to_dec(sv[i]); t_line("ltoa.%d v=%d s=%s", i, sv[i], s);
        t_line("sign.%d v=%d s=%d", i, sv[i], math_sign(sv[i]));
    }
    /* hooks */
    P32_SET(g_sys_idle_hook, 0); sys_idle(); t_check("no hook: no call", hook_calls, 0);
    sys_set_idle_hook(hook0); t_check("hook0 installed", P32_GET(g_sys_idle_hook) == hook0, 1); sys_idle(); sys_idle(); t_check("hook0 called twice", hook_calls, 2);
    res_set_load_hook(hook2); t_check("hook2 installed", P32_GET(g_res_load_hook) == hook2, 1);
    sys_set_idle_hook(0); t_check("hook0 removed", P32_GET(g_sys_idle_hook) == 0, 1);
    /* menu entry records: 4 groups of up to 6 entries of 9 bytes {flags, ?, active, colour word, ...} */
    t_seed(99); P32_SET(g_res_groups, (char *)tab); g_res_group_count = 4;
    for (g = 0; g < 4; g++) {
        tab[g].a = 100 + g; tab[g].b = 3 + 2 * g; tab[g].c = g + 3; P32_SET(tab[g].t, (char *)ent[g]);
        for (j = 0; j < 6; j++) for (k = 0; k < 9; k++) ent[g][j][k] = (unsigned char)t_rand_n(256);
        for (j = 0; j < 6; j++) ent[g][j][2] = (unsigned char)(t_rand_n(3) ? 1 : 0);
    }
    t_line("sumcount=%d f0=%d,%d,%d,%d f8=%d,%d,%d,%d", res_loaded_count(), res_group_file(0), res_group_file(1), res_group_file(2), res_group_file(3),
           res_group_count(0), res_group_count(1), res_group_count(2), res_group_count(3));
    t_line("entries crc=%08lx", t_crc(0, ent, sizeof ent));
    res_stamp_loaded(0x1234); t_line("recolour 1234 crc=%08lx", t_crc(0, ent, sizeof ent));
    res_stamp_loaded(0xffff); t_line("recolour ffff crc=%08lx", t_crc(0, ent, sizeof ent));
    res_stamp_loaded(0x1f); t_line("recolour 1f crc=%08lx", t_crc(0, ent, sizeof ent));
    for (g = 0; g < 4; g++) for (j = 0; j < 6; j++) { res_lock(j, g); }
    t_line("highlight all crc=%08lx", t_crc(0, ent, sizeof ent));
    for (g = 0; g < 4; g++) for (j = 0; j < 6; j++) if ((j + g) & 1) res_unlock(j, g);
    t_line("clear odd crc=%08lx", t_crc(0, ent, sizeof ent));
    for (g = 0; g < 4; g++) for (j = 0; j < 6; j++) res_lock(j, g);
    for (i = 0; i < 7; i++) { g_ui_font_index = i; res_unlock_all_but_font(); t_line("keep.%d crc=%08lx cur=%d", i, t_crc(0, ent, sizeof ent), g_ui_font_index);
        for (g = 0; g < 4; g++) for (j = 0; j < 6; j++) res_lock(j, g); }
    /* display flag bits */
    for (i = 0; i < 4; i++) {
        g_sys_flags = (unsigned char)(i == 0 ? 0 : i == 1 ? 0xff : i == 2 ? 0x80 : 0x7f);
        c = g_sys_flags; t_line("flags.%d start=%02x clear=%d", i, g_sys_flags, sys_quit_enabled());
        sys_quit_disable(); c = c * 256 + g_sys_flags; sys_quit_enable(); c = c * 256 + g_sys_flags; t_line("flags.%d set,clr=%04lx clear=%d", i, c & 0xffff, sys_quit_enabled());
    }
    /* critical-error handler: stores the code, returns 0 (ignore) */
    for (i = 0; i < 6; i++) { static const unsigned codes[] = { 0, 1, 2, 12, 0xffff, 0x12345 }; HARDERR = 0xdead;
        k = pf_critical_error_handler(0x8000 + i, codes[i], (unsigned __far *)0); t_line("harderr.%d ret=%d stored=%x", i, k, HARDERR); }
    t_line("stubs hit total=%d", t_stub_report());
    return t_done();
}
