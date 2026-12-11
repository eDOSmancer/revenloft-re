/* TWIN TEST, class 3 with the real keyboard handler (docs/REFACTOR.md 6.4, step 3.2b; 5.5, 5.8): the key readers of m40700
   (CODE.1: m17f50; src/platform/dos/irq.c: pf_key_peek, pf_key_pending, pf_key_wait, pf_key_take_space, pf_key_restore_last,
   pf_key_clear_held) and the quit poll sys_poll_quit of m3e340 (CODE.1: m184d0; src/engine/core/sys.c) while the keyboard
   handler delivers presses and releases: a scripted scan code is put into port 60h through the keyboard controller
   (tests/hw.c) and pf_irq_keyboard_handler is called through a far pointer, as the interrupt would, from the idle hook that
   sys_poll_quit runs before it looks at the quit bits (site I) and, in CODE.2, from inside the quit prompt (site B: the
   message box ui_msgbox is a fake that answers N; CODE.1's message box is in the module itself, so its cases do not open the
   prompt: the prompt is busy or the quit key disabled).  IRQ0 / IRQ1 are masked at the PIC meanwhile.
   The handler sets the key state and requests the quit bit (Alt+Q), the Esc bit (CODE.1: Esc runs chargen_finish_and_exit),
   the pause (CODE.2: P), the movement intent (CODE.2: cursor-pad keys) and the Space latch; per case: the reader's result,
   the key state, the requests as the program sees them after the call, the calls made.
   V(CODE.1, CODE.2) where the programs differ.  Not here: the main loop (t_kbdev2.c). */
#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#include "hw.h"
#include "t.h"
#include "p32.h"
/* covers: sys_poll_quit pf_key_peek pf_key_pending pf_key_wait pf_key_take_space pf_key_restore_last pf_key_clear_held pf_irq_keyboard_handler */
extern void sys_poll_quit(void), sys_set_idle_hook();
extern int pf_key_peek(void), pf_key_pending(void), pf_key_wait(void), pf_key_take_space(void);
extern void pf_key_restore_last(void), pf_key_clear_held(void);
extern void __interrupt __far pf_irq_keyboard_handler(void);
extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern P32T(char) g_game_title;
extern volatile unsigned char g_kbd_key, g_kbd_held_count; extern unsigned char g_kbd_shift, g_kbd_last_move_key;
#ifdef TEST_CODE2
#include "state.h"
T_STATEDEF4 short g_move_intent_a, g_move_intent_b;    /* the requests of CODE.2 that the program keeps in other modules */
volatile short g_pause_requested;
#endif

static char L[600];
static void R(const char *fmt, int a, int b)
{
    char t[120]; sprintf(t, fmt, a, b);
    if (strlen(L) + strlen(t) + 2 < sizeof L) { if (L[0]) strcat(L, " "); strcat(L, t); }
}
struct ev { char site; int n, scan; };
static const struct ev *script; static int nscript, ncall[128];
static void (__interrupt __far *kvec)();
static jmp_buf jb; static int armed, polls;
static void site(int s)
{
    int k;
    ncall[s]++;
    for (k = 0; k < nscript; k++)
        if (script[k].site == s && script[k].n == ncall[s]) {
            R("%c%d:", s, ncall[s]); sprintf(L + strlen(L), "%02x", script[k].scan);
            kvec = pf_irq_keyboard_handler; hw_inject(script[k].scan); (*kvec)();
        }
}
static void idle_hook(void) { site('I'); if (++polls > 60 && armed) { armed = 0; R("stuck", 0, 0); longjmp(jb, 1); } }
#ifdef TEST_CODE1
void FUN_00015014(int c) { R("finish_and_exit(%d)", c, 0); }
#else
#define FAKE_MSGBOX ui_msgbox               /* CODE.2's message box (msgbox.c, not linked); spelt through a macro so that the
                                               runner does not take it for a definition in CODE.1, whose box is in sys.c */
int FAKE_MSGBOX(char *m, int mode) { R("msgbox(%d)", mode, 0); sprintf(L + strlen(L), "[%s]", m); site('B'); return 'N'; }
#endif

static void state(const char *name, int r)
{
#ifdef TEST_CODE2
    t_line("%s -> %x | key=%02x last=%02x shift=%x held=%d sys=%02x busy=%d intent=%d,%d pause=%d | %s", name, r, g_kbd_key, g_kbd_last_move_key, g_kbd_shift, g_kbd_held_count,
           g_sys_flags, g_sys_quit_prompt_busy, g_move_intent_a, g_move_intent_b, g_pause_requested, L);
#else
    t_line("%s -> %x | key=%02x last=%02x shift=%x held=%d sys=%02x busy=%d | %s", name, r, g_kbd_key, g_kbd_last_move_key, g_kbd_shift, g_kbd_held_count, g_sys_flags, g_sys_quit_prompt_busy, L);
#endif
    L[0] = 0;
}
static void start(const struct ev *s, int n, int flags, int busy)
{
    (void)pf_key_take_space();
    g_kbd_key = 0; g_kbd_held_count = 0; g_kbd_shift = 0; g_kbd_last_move_key = 0; g_sys_flags = (unsigned char)flags; g_sys_quit_prompt_busy = (unsigned char)busy;
#ifdef TEST_CODE2
    g_move_intent_a = -1; g_move_intent_b = 0; g_pause_requested = 0;
#endif
    memset(ncall, 0, sizeof ncall); polls = 0; script = s; nscript = n; L[0] = 0;
}
#define START(s, flags, busy) start(s, sizeof s / sizeof s[0], flags, busy)
enum { PEEK, PENDING, GET, POLL, SPACE, RESTORE, CLEAR };
static int call(int f)
{
    int r = 0;
    armed = 1;
    if (!setjmp(jb)) {
        switch (f) {
        case PEEK: r = pf_key_peek(); break;
        case PENDING: r = pf_key_pending(); break;
        case GET: r = pf_key_wait(); break;
        case POLL: sys_poll_quit(); break;
        case SPACE: r = pf_key_take_space(); break;
        case RESTORE: pf_key_restore_last(); break;
        case CLEAR: pf_key_clear_held(); break;
        }
    } else r = -1;
    armed = 0;
    return r;
}

static const struct ev peek1[] = { { 'I', 1, 0x1e }, { 'I', 2, 0x9e }, { 'I', 3, 0x48 }, { 'I', 4, 0x4b }, { 'I', 5, 0xcb }, { 'I', 6, 0xc8 } };
static const struct ev peek2[] = { { 'I', 1, 0x39 }, { 'I', 2, 0xb9 }, { 'I', 3, 0x19 }, { 'I', 4, 0x99 }, { 'I', 5, 0x01 }, { 'I', 6, 0x81 } };
static const struct ev get1[] = { { 'I', 3, 0x50 }, { 'I', 4, 0xd0 }, { 'I', 6, 0x2a }, { 'I', 8, 0x1f }, { 'I', 9, 0x9f }, { 'I', 9, 0xaa } };
static const struct ev get2[] = { { 'I', 2, 0x49 }, { 'I', 2, 0x39 }, { 'I', 4, 0xc9 }, { 'I', 5, 0xb9 }, { 'I', 7, 0x43 }, { 'I', 8, 0x14 } };
static const struct ev quit1[] = { { 'I', 1, 0x38 }, { 'I', 1, 0x10 }, { 'I', 2, 0x90 }, { 'I', 3, 0xb8 } };
static const struct ev quit2[] = { { 'I', 1, 0x38 }, { 'I', 1, 0x10 }, { 'B', 1, 0x90 }, { 'B', 1, 0x10 }, { 'B', 1, 0x90 }, { 'B', 1, 0x4d }, { 'I', 2, 0xb8 }, { 'I', 3, 0xcd } };
static const struct ev esc1[] = { { 'I', 1, 0x01 }, { 'I', 2, 0x81 }, { 'I', 3, 0x39 } };
static const struct ev latch1[] = { { 'I', 1, 0x48 }, { 'I', 2, 0x39 }, { 'I', 3, 0xb9 }, { 'I', 4, 0x50 } };

extern void chargen_register_esc(void);   /* step 3.9z (modular build only) */
#ifdef TEST_MODULAR
#include "pf_host.h"
extern void kbd_on_key(int), input_drain(void);
#include "fixes.h"
#if FIX_B1123
/* FIX_B1123 (docs/fixes.md): the handlers record into the input ring; the drain applies the logic functions (as
   sys_register_hooks sets it up with the switch) */
extern void input_rec_tick(void), input_rec_key(int), mouse_on_driver(int, int, int, int, short *), mouse_on_click(int, int, int, int, short *);
extern void input_set_appliers(void (*)(void), void (*)(int), void (*)(int, int, int, int, short *));
#endif
static void register_host(void)   /* step 3.13: what sys_register_hooks gives the platform (the key byte, the readers' poll and sync) */
{
#if FIX_B1123
    struct pf_host_ops h; memset(&h, 0, sizeof h); h.on_key = input_rec_key; h.poll = sys_poll_quit; h.sync = input_drain; pf_set_host_ops(&h);
    input_set_appliers(0, kbd_on_key, 0);
#else
    struct pf_host_ops h; memset(&h, 0, sizeof h); h.on_key = kbd_on_key; h.poll = sys_poll_quit; h.sync = input_drain; pf_set_host_ops(&h);
#endif
}
#endif
int main(void)
{
    int mask, k;
#if defined(TEST_MODULAR) && defined(TEST_CODE1)
    chargen_register_esc();   /* step 3.9z: CODE.1 registers its Esc action with the engine at start-up (the reference has it built in) */
#endif
#ifdef TEST_MODULAR
    register_host();          /* step 3.13: the engine registers its services with the platform at start-up (the reference calls them by name) */
#endif
    t_stub_counting = 1; P32_SET(g_game_title, "RAVENLOFT");
    sys_set_idle_hook(idle_hook);
    mask = hw_pic_get(); hw_pic_mask(mask | 3);

    printf("-- pf_key_peek: one press or release per idle poll\n");
    START(peek1, 0, 0); for (k = 0; k < 7; k++) state("peek", call(PEEK));
    START(peek2, 0, 1); for (k = 0; k < 7; k++) { int r = call(PEEK); R("space=%d", pf_key_take_space(), 0); state("peek, then the Space latch", r); }

    printf("-- pf_key_pending until a key, pf_key_get waiting for one\n");
    START(get1, 0, 1); for (k = 0; k < 3; k++) state("pending", call(PENDING)); state("get", call(GET)); state("pending", call(PENDING)); state("get", call(GET)); state("peek", call(PEEK));
    START(get2, 0, 1); state("get", call(GET)); R("space=%d", pf_key_take_space(), 0); state("then the latch", 0); state("get", call(GET)); state("get", call(GET)); state("pending", call(PENDING));

    printf("-- sys_poll_quit: Alt+Q at the idle hook\n");
    START(quit1, 0, 1); for (k = 0; k < 4; k++) state("poll, prompt busy", call(POLL));
    START(quit1, 0x80, 0); for (k = 0; k < 4; k++) state("poll, quit disabled", call(POLL));
#ifdef TEST_CODE2
    START(quit2, 0, 0); for (k = 0; k < 4; k++) state("poll, prompt answered N (Alt+Q and 6 again inside it)", call(POLL));
#endif
    START(esc1, 0, 0); for (k = 0; k < 4; k++) state("poll, Esc", call(POLL));

    printf("-- kbd_restore_last_key / kbd_clear_held after the handler\n");
    START(latch1, 0, 1);
    state("peek", call(PEEK)); state("peek", call(PEEK)); state("restore", call(RESTORE)); R("space=%d", pf_key_take_space(), 0); state("then the latch", 0);
    state("peek", call(PEEK)); state("clear", call(CLEAR)); state("peek", call(PEEK)); state("restore", call(RESTORE)); state("pending", call(PENDING));

    hw_kbc_drain(); hw_pic_mask(mask); sys_set_idle_hook(0);
    t_stub_report(); t_check("stub report above", 1, 1);
    return t_done();
}
