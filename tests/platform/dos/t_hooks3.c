/* Unit test, twin, modular-only (docs/REFACTOR.md 6.4 step 3.13): the host tables of the lower layers - the platform's
   (src/platform/common/pfhost.c, include/pf_host.h) and the resource layer's (src/res/reshost.c, include/res_host.h) -
   and the engine's registration (sys_register_hooks, src/engine/core/hostreg.c).  Unregistered, every pf_host_* /
   res_host_* call does the table's default: the tick is counted in g_ticks, key and mouse events, the readers' poll
   and sync, the mode, the warning and the sound shutdowns do nothing, the use stamps come from pf_ticks, no sound
   block is loaded or freed, the quit key counts as disabled, the sound types are not recorded.  A partial
   registration replaces only its non-zero members; a full one routes every call, with its arguments and its result,
   to the registered function; the table is a copy.  sys_register_hooks registers the engine functions the lower
   layers called by name before the step (the fakes below stand for them).  Modes (manifest args=): none - the above;
   e - the default exit ends the program (atexit runs, then this test's last line); f - the default fatal error does.
   Hand-written expectations: properties. */
/* covers: pf_set_host_ops pf_host_tick pf_host_key pf_host_mouse pf_host_poll pf_host_sync pf_host_set_mode pf_host_exit pf_host_fatal pf_host_warn pf_host_sfx_shutdown pf_host_music_shutdown res_set_host_ops res_host_ticks res_host_music_load res_host_sfx_load res_host_music_free res_host_sfx_free res_host_quit_enabled res_host_quit_disable res_host_quit_enable res_host_sfx_set_res_type res_host_music_set_res_type res_host_music_set_alt_offset sys_register_hooks */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
#include "pf_host.h"
#include "res_host.h"
extern void sys_register_hooks(void);

volatile int g_ticks;                                   /* the platform's raw counter (irq_data.c in the game) */
unsigned pf_ticks(void) { return 4321; }                /* the platform's raw tick: res's default clock */
static char lg[600];
static void L(const char *s) { strcat(lg, s); }
static char b[64];
/* registered by the test */
static void f_tick(void) { L(" tick"); }
static void f_key(int s) { sprintf(b, " key(%x)", s); L(b); }
static void f_mouse(int e, int bt, int r, int c, short *x) { sprintf(b, " mouse(%d,%d,%d,%d,%d)", e, bt, r, c, x ? *x : -1); L(b); }
static void f_poll(void) { L(" poll"); }
static void f_sync(void) { L(" sync"); }
static void f_mode(int m) { sprintf(b, " mode(%x)", m); L(b); }
static void f_exit(int c) { sprintf(b, " exit(%d)", c); L(b); }
static void f_fatal(char *m) { sprintf(b, " fatal(%s)", m); L(b); }
static void f_warn(char *m, int a) { sprintf(b, " warn(%s,%d)", m, a); L(b); }
static void f_sfx(void) { L(" sfx"); }
static void f_music(void) { L(" music"); }
static unsigned f_ticks(void) { L(" ticks"); return 77; }
static void *f_mload(void *h, int fd) { sprintf(b, " mload(%d)", fd); L(b); return h; }
static void *f_sload(void *h, int fd) { sprintf(b, " sload(%d)", fd); L(b); return (char *)h + 1; }
static void f_mfree(void *p) { sprintf(b, " mfree(%d)", p != 0); L(b); }
static void f_sfree(void *p) { sprintf(b, " sfree(%d)", p != 0); L(b); }
static int f_qen(void) { L(" qen"); return 1; }
static void f_qdis(void) { L(" qdis"); }
static void f_qena(void) { L(" qena"); }
static void f_st(int t) { sprintf(b, " st(%d)", t); L(b); }
static void f_mt(int t) { sprintf(b, " mt(%d)", t); L(b); }
static void f_alt(int o) { sprintf(b, " alt(%d)", o); L(b); }
/* the engine functions sys_register_hooks names (fakes) */
void clock_on_tick(void) { L(" E.tick"); }
void kbd_on_key(int s) { sprintf(b, " E.key(%x)", s); L(b); }
void mouse_on_event(int e, int bt, int r, int c, short *x) { sprintf(b, " E.mouse(%d,%d,%d,%d)", e, bt, r, c); L(b); (void)x; }
#include "fixes.h"
#if FIX_B1123
/* FIX_B1123 (docs/fixes.md): sys_register_hooks gives the platform the input ring's recorders and the drain the logic */
void input_rec_tick(void) { L(" E.rec_tick"); }
void input_rec_key(int s) { sprintf(b, " E.rec_key(%x)", s); L(b); }
void mouse_on_driver(int e, int bt, int r, int c, short *x) { sprintf(b, " E.driver(%d,%d,%d,%d)", e, bt, r, c); L(b); (void)x; }
void mouse_on_click(int e, int bt, int r, int c, short *x) { (void)e; (void)bt; (void)r; (void)c; (void)x; }
static int appliers;
void input_set_appliers(void (*t)(void), void (*k)(int), void (*m)(int, int, int, int, short *))
{
    appliers = (t == clock_on_tick) + 2 * (k == kbd_on_key) + 4 * (m == mouse_on_click);
}
#endif
void sys_poll_quit(void) { L(" E.poll"); }
void input_drain(void) { L(" E.drain"); }
void gfx_set_mode(int m) { sprintf(b, " E.mode(%x)", m); L(b); }
void sys_exit(int c) { sprintf(b, " E.exit(%d)", c); L(b); }
void sys_fatal(char *m) { sprintf(b, " E.fatal(%s)", m); L(b); }
int ui_msgbox(char *m, int a) { sprintf(b, " E.msgbox(%s,%d)", m, a); L(b); return 0; }
void snd_sfx_shutdown(void) { L(" E.sfxoff"); }
void snd_music_shutdown(void) { L(" E.musicoff"); }
unsigned clock_ticks(void) { L(" E.ticks"); return 99; }
int sys_quit_enabled(void) { L(" E.qen"); return 1; }
void sys_quit_disable(void) { L(" E.qdis"); }
void sys_quit_enable(void) { L(" E.qena"); }
void *snd_music_read_block(void *h, int fd) { sprintf(b, " E.mread(%d)", fd); L(b); return h; }
void *snd_sfx_read_block(void *h, int fd) { sprintf(b, " E.sread(%d)", fd); L(b); return h; }
void snd_music_free_block(void *p) { sprintf(b, " E.mfree(%d)", p != 0); L(b); }
void snd_sfx_free_block(void *p) { sprintf(b, " E.sfree(%d)", p != 0); L(b); }
#ifdef TEST_CODE2
void snd_sfx_set_res_type(int t) { sprintf(b, " E.st(%d)", t); L(b); }
void snd_music_set_res_type(int t) { sprintf(b, " E.mt(%d)", t); L(b); }
void snd_music_set_alt_offset(int o) { sprintf(b, " E.alt(%d)", o); L(b); }
#endif

static void at_end(void) { t_line("the program ended through the C library's exit"); t_done(); }
static void calls(void)                                 /* every call of both tables once */
{
    char hdr[4]; short x = 9;
    lg[0] = 0;
    pf_host_tick(); pf_host_key(0x1e); pf_host_mouse(1, 2, 3, 4, &x); pf_host_poll(); pf_host_sync(); pf_host_set_mode(0xff);
    pf_host_warn("w", 5); pf_host_sfx_shutdown(); pf_host_music_shutdown();
    sprintf(b, " =%u", res_host_ticks()); L(b);
    sprintf(b, " =%d", res_host_music_load(hdr, 7) == hdr); L(b);
    sprintf(b, " =%d", res_host_sfx_load(hdr, 8) == hdr + 1); L(b);
    res_host_music_free(hdr); res_host_sfx_free(0);
    sprintf(b, " =%d", res_host_quit_enabled()); L(b);
    res_host_quit_disable(); res_host_quit_enable(); res_host_sfx_set_res_type(6); res_host_music_set_res_type(5); res_host_music_set_alt_offset(3);
}
int main(int argc, char **argv)
{
    char hdr[4]; short x = 1; struct pf_host_ops p; struct res_host_ops r;
    if (argc > 1 && argv[1][0] == 'e') { atexit(at_end); t_line("default exit(3):"); pf_host_exit(3); t_line("returned"); return t_done(); }
    if (argc > 1 && argv[1][0] == 'f') { atexit(at_end); t_line("default fatal error:"); pf_host_fatal("message"); t_line("returned"); return t_done(); }
    /* unregistered: the defaults */
    g_ticks = 10; pf_host_tick(); pf_host_tick();
    t_check("unregistered: the tick is counted", g_ticks, 12);
    pf_host_key(0x1e); pf_host_mouse(1, 2, 3, 4, &x); pf_host_poll(); pf_host_sync(); pf_host_set_mode(0xff); pf_host_set_mode(3);
    pf_host_warn("w", 0); pf_host_sfx_shutdown(); pf_host_music_shutdown();
    t_check("unregistered: key, mouse, poll, sync, mode, warning, sound shutdown return", g_ticks, 12);
    t_check("unregistered: res use stamps from pf_ticks", res_host_ticks(), 4321);
    t_check("unregistered: no music block", res_host_music_load(hdr, 5) == 0, 1);
    t_check("unregistered: no sound-effect block", res_host_sfx_load(hdr, 5) == 0, 1);
    res_host_music_free(hdr); res_host_sfx_free(hdr);
    t_check("unregistered: the quit key counts as disabled", res_host_quit_enabled(), 0);
    res_host_quit_disable(); res_host_quit_enable(); res_host_sfx_set_res_type(6); res_host_music_set_res_type(5); res_host_music_set_alt_offset(3);
    t_check("unregistered: frees, quit switch, sound types return", 1, 1);
    /* a partial registration: only the non-zero members */
    memset(&p, 0, sizeof p); p.on_key = f_key; pf_set_host_ops(&p);
    memset(&r, 0, sizeof r); r.quit_enabled = f_qen; res_set_host_ops(&r);
    lg[0] = 0; pf_host_key(0x10); pf_host_tick(); sprintf(b, " =%d =%u", res_host_quit_enabled(), res_host_ticks()); L(b);
    t_line("partial: calls%s, g_ticks %d", lg, g_ticks);
    t_check("partial: key registered, tick still counted, quit registered, ticks still pf_ticks", strcmp(lg, " key(10) qen =1 =4321") == 0 && g_ticks == 13, 1);
    /* a full registration from tables that are gone afterwards */
    p.on_tick = f_tick; p.on_key = f_key; p.on_mouse = f_mouse; p.poll = f_poll; p.sync = f_sync; p.set_mode = f_mode; p.exit = f_exit;
    p.fatal = f_fatal; p.warn = f_warn; p.sfx_shutdown = f_sfx; p.music_shutdown = f_music; pf_set_host_ops(&p);
    r.ticks = f_ticks; r.music_load = f_mload; r.sfx_load = f_sload; r.music_free = f_mfree; r.sfx_free = f_sfree; r.quit_enabled = f_qen;
    r.quit_disable = f_qdis; r.quit_enable = f_qena; r.sfx_set_res_type = f_st; r.music_set_res_type = f_mt; r.music_set_alt_offset = f_alt;
    res_set_host_ops(&r); memset(&p, 0, sizeof p); memset(&r, 0, sizeof r);
    calls(); pf_host_exit(4); pf_host_fatal("m");
    t_line("registered: calls%s", lg);
    t_check("registered: the order of the calls and their arguments", strcmp(lg, " tick key(1e) mouse(1,2,3,4,9) poll sync mode(ff) warn(w,5) sfx music ticks =77 mload(7) =1 sload(8) =1 mfree(1) sfree(0) qen =1 qdis qena st(6) mt(5) alt(3) exit(4) fatal(m)") == 0, 1);
    t_check("registered: g_ticks not counted by the table", g_ticks, 13);
    /* the engine's registration */
    sys_register_hooks();
    calls(); pf_host_exit(4); pf_host_fatal("m");
    t_line("engine: calls%s", lg);
#if FIX_B1123
    t_check("engine (FIX_B1123): the handlers' entries are the ring's recorders", strcmp(lg, V(
        " E.rec_tick E.rec_key(1e) E.mouse(1,2,3,4) E.poll E.drain E.mode(ff) E.msgbox(w,5) E.sfxoff E.musicoff E.ticks =99 E.mread(7) =1 E.sread(8) =0 E.mfree(1) E.sfree(0) E.qen =1 E.qdis E.qena st(6) mt(5) alt(3) E.exit(4) E.fatal(m)",
        " E.rec_tick E.rec_key(1e) E.driver(1,2,3,4) E.poll E.drain E.mode(ff) E.msgbox(w,5) E.sfxoff E.musicoff E.ticks =99 E.mread(7) =1 E.sread(8) =0 E.mfree(1) E.sfree(0) E.qen =1 E.qdis E.qena E.st(6) E.mt(5) E.alt(3) E.exit(4) E.fatal(m)")) == 0, 1);
    t_check("engine (FIX_B1123): the drain applies clock_on_tick, kbd_on_key and (CODE.2) mouse_on_click", appliers, V(3, 7));
#else
    t_check("engine: every call reaches the engine function the lower layer called by name before", strcmp(lg, V(
        " E.tick E.key(1e) E.mouse(1,2,3,4) E.poll E.drain E.mode(ff) E.msgbox(w,5) E.sfxoff E.musicoff E.ticks =99 E.mread(7) =1 E.sread(8) =0 E.mfree(1) E.sfree(0) E.qen =1 E.qdis E.qena st(6) mt(5) alt(3) E.exit(4) E.fatal(m)",
        " E.tick E.key(1e) E.mouse(1,2,3,4) E.poll E.drain E.mode(ff) E.msgbox(w,5) E.sfxoff E.musicoff E.ticks =99 E.mread(7) =1 E.sread(8) =0 E.mfree(1) E.sfree(0) E.qen =1 E.qdis E.qena E.st(6) E.mt(5) E.alt(3) E.exit(4) E.fatal(m)")) == 0, 1);
#endif
    return t_done();
}
