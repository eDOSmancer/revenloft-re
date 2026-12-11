/* Unit test, CODE.2, modular-only (docs/REFACTOR.md 5.8 "What stays untestable: preemption", 6.7 "Status: 6.D"; docs/fixes.md
   FIX_B1123): the multi-step accesses of the hazard table of 5.8 with the handler fired between the two halves of the
   main side's access - at a call the access makes in between (the only place a test can put it; no test makes an
   interrupt land at a chosen instruction).  "Firing the handler" is calling what the platform's interrupt shell calls,
   through the host table: pf_host_tick (the timer), pf_host_key (the keyboard byte), pf_host_mouse (the driver's
   event) - the logic halves at once in the default build (clock_on_tick, kbd_on_key, mouse_on_event, as
   sys_register_hooks registers them); with FIX_B1123 the input ring's recorders, the logic applied by the drain
   (input_drain) at the main side's next poll.  The fakes: the raw tick count pf_ticks returns g_ticks (as the DOS
   backend) and fires the events the case scripts at its n-th call; the poll hook is what sys_poll_quit does for input
   (input_drain); the screen handler of the click dispatch (automap_click) logs its click and fires the events scripted
   for it.  The same source is a test of the manifest (isrhm: today's behaviour, pinned as characterisation) and of
   tests/fixes.txt (fx_1123m: the switch on, expected values written by hand).  CODE.2 (CODE.1's mouse callback only
   moves the cursor): the held-key list changed by the keyboard inside the mouse event, the double-click group read by
   the timer inside the mouse event, the click ring with a click arriving while the dispatch pops.  The current key:
   t_isrhaz.c. */
#include <stdio.h>
#include <string.h>
#include "fixes.h"
#include "keys.h"
#include "pf_host.h"
#include "t.h"
/* covers: mouse_on_event clock_tick_hook ui_click_dispatch pf_key_is_down input_drain */
extern void clock_on_tick(void), kbd_on_key(int), input_drain(void), clock_set_tick_hook(void (*)(void));
extern int pf_key_pending(void), pf_key_peek(void), pf_key_wait(void), pf_key_is_down(int);
extern volatile unsigned char g_kbd_key, g_kbd_held_count; extern unsigned char g_kbd_last_move_key, g_kbd_held_keys[];
#if FIX_B1123
extern void input_rec_tick(void), input_rec_key(int);
extern void input_set_appliers(void (*)(void), void (*)(int), void (*)(int, int, int, int, short *));
#endif
#ifdef TEST_CODE2
#include "c2eng.h"
#include "codes.h"
extern void mouse_on_event(int, int, int, int, short *), clock_tick_hook(void), ui_click_dispatch(void), pointer_register(void);
#if FIX_B1123
extern void mouse_on_driver(int, int, int, int, short *), mouse_on_click(int, int, int, int, short *);
#endif
extern short g_mouse_pointer_mode, g_cursor_busy;
extern unsigned char g_ui_screen, g_click_defer_pending, g_opt_double_click_speed;
extern unsigned g_click_defer_deadline; extern int g_click_defer_row, g_click_defer_col, g_clock_running, g_game_clock;
#endif

/* ---- the platform side: the tick count, the scripted firing */
volatile int g_ticks;
struct fire { char at; int n; char kind; int a, b, c, d; };   /* at: 't' n-th pf_ticks call, 'c' n-th automap_click; kind T / K / M */
static const struct fire *script; static int nscript, nticks_calls, nclicks; static char lg[300];
static short axes[6];
static void add(const char *s) { if (strlen(lg) + strlen(s) < sizeof lg - 1) strcat(lg, s); }
static void fire_at(char at, int n)
{
    int k; char b[60];
    for (k = 0; k < nscript; k++) {
        const struct fire *f = &script[k];
        if (f->at != at || f->n != n) continue;
        if (f->kind == 'T') { add(" [tick]"); pf_host_tick(); }
        else if (f->kind == 'K') { sprintf(b, " [key %02x]", f->a); add(b); pf_host_key(f->a); }
        else { sprintf(b, " [mouse %x,%d,%d,%d]", f->a, f->b, f->c, f->d); add(b); pf_host_mouse(f->a, f->b, f->c, f->d, axes); }
    }
}
int pf_ticks(void) { fire_at('t', ++nticks_calls); return g_ticks; }
void pf_ticks_set(int t) { g_ticks = t; }
int pf_mouse_is_swift(void) { return 0; }
void sys_poll_quit(void) { input_drain(); }           /* what the real one does for input (src/engine/core/sys.c) */
#ifdef TEST_CODE2
void automap_click(int x, int y, int fl) { char b[40]; sprintf(b, " pop(%d,%d,%d)", x, y, fl); add(b); fire_at('c', ++nclicks); }
void move_reset_limits(void) { }
int view_target_at_cursor(int row, int col) { (void)row; (void)col; return 0; }
#endif

static void start(const struct fire *s, int n)
{
    input_drain();
    script = s; nscript = n; nticks_calls = 0; nclicks = 0; lg[0] = 0;
    g_kbd_key = 0; g_kbd_held_count = 0; g_kbd_last_move_key = 0;
}
#define START(s) start(s, sizeof s / sizeof s[0])

static void register_host(void)       /* as sys_register_hooks (src/engine/core/hostreg.c) */
{
    struct pf_host_ops h; memset(&h, 0, sizeof h);
#if FIX_B1123
    h.on_tick = input_rec_tick; h.on_key = input_rec_key;
#ifdef TEST_CODE2
    h.on_mouse = mouse_on_driver; input_set_appliers(clock_on_tick, kbd_on_key, mouse_on_click);
#else
    input_set_appliers(clock_on_tick, kbd_on_key, 0);
#endif
#else
    h.on_tick = clock_on_tick; h.on_key = kbd_on_key;
#ifdef TEST_CODE2
    h.on_mouse = mouse_on_event;
#endif
#endif
    h.poll = sys_poll_quit; h.sync = input_drain;
    pf_set_host_ops(&h);
}

#ifdef TEST_CODE2
static void held(const char *id)
{
    int k, up; char b[80];
    up = pf_key_is_down(SCAN_UP);       /* a read of the main side (it applies what is recorded) */
    sprintf(b, " | held"); add(b);
    for (k = 0; k < g_kbd_held_count && k < 12; k++) { sprintf(b, " %02x", g_kbd_held_keys[k]); add(b); }
    t_line("%s:%s; key=%02x up_down=%d", id, lg, g_kbd_key, up);
}
static void ring(const char *id)
{
    int k; char b[40];
    (void)pf_key_peek();                /* a poll of the main side (it applies what is recorded) */
    add(" | ring");
    for (k = g_click_queue.tail; k != g_click_queue.head; k = (k + 1) % CLICK_RING_SIZE) { sprintf(b, " (%d,%d,%d)", g_click_queue.q[k].x, g_click_queue.q[k].y, g_click_queue.q[k].flags); add(b); }
    t_line("%s:%s; pending=%d deadline=%u at=%d,%d clock=%d", id, lg, g_click_defer_pending, g_click_defer_deadline, g_click_defer_row, g_click_defer_col, g_ticks);
}
static void mouse_setup(void)
{
    g_ui_screen = UI_SCREEN_VIEW; g_mouse_pointer_mode = 1; g_cursor_busy = 0; g_opt_double_click_speed = 9;
    g_click_defer_pending = 0; g_click_defer_deadline = 5; g_click_defer_row = 0x130; g_click_defer_col = 0x40;
    g_click_queue.head = g_click_queue.tail = 0; g_ticks = 100; g_clock_running = 0;
    memset(axes, 0, sizeof axes);
}
/* the keyboard (Up pressed) inside the mouse event's clock read: a right press below the view with a SWIFT y axis at
   rest (the axis event takes Up and Down out of the held list) */
static const struct fire held_up[] = { { 't', 1, 'K', SCAN_UP } };
/* the timer inside the mouse event's clock read, between the double-click group's first write and the others */
static const struct fire dbl_tick[] = { { 't', 1, 'T' } };
/* a click arriving while the dispatch pops: from the screen handler of the first click */
static const struct fire pop_click[] = { { 'c', 1, 'M', 2, 1, 0x40, 0x60 } };
static void mouse_cases(void)
{
    int k;
    printf("-- the held-key list: the keyboard handler inside the mouse event (SWIFT axis + right press)\n");
    mouse_setup(); START(held_up);
    pf_host_mouse(0x1008, 2, 0x140, 0x50, axes);
    held("held.key_inside_mouse");
    printf("-- the double-click group: the timer inside the mouse event's write of the group\n");
    mouse_setup(); START(dbl_tick);
    pf_host_mouse(8, 2, 0x140, 0x50, axes);
    ring("dbl.tick_inside_mouse");
    lg[0] = 0; script = 0; nscript = 0;
    for (k = 0; k < 10; k++) pf_host_tick();
    ring("dbl.ten_ticks_later");
    printf("-- the click ring: a click arriving while ui_click_dispatch pops (fired from the first click's handler)\n");
    mouse_setup(); g_ui_screen = UI_SCREEN_AUTOMAP; START(pop_click);
    pf_host_mouse(2, 1, 0x10, 0x20, axes); pf_host_mouse(4, 0, 0x10, 0x20, axes); pf_host_mouse(2, 1, 0x30, 0x40, axes); pf_host_mouse(4, 0, 0x30, 0x40, axes);
    ui_click_dispatch();
    ring("ring.push_during_dispatch");
}
#endif

int main(int argc, char **argv)
{
#ifdef TEST_CODE2
    pointer_register();
#endif
    register_host();
    clock_set_tick_hook(
#ifdef TEST_CODE2
        clock_tick_hook
#else
        0
#endif
    );
    t_line("switch FIX_B1123 = %d", FIX_B1123);
    (void)argc; (void)argv;
#ifdef TEST_CODE2
    mouse_cases();
#endif
    return t_done();
}
