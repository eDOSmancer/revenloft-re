/* Class 3 unit test with the real keyboard handler, CODE.2 (docs/REFACTOR.md 6.4, step 3.2b; 5.5, 5.8): the main loop
   game_main_loop and the pause screen game_pause of m2c0c0 (src/app/code2/main.c) on the key functions of m40700
   (src/platform/dos/irq.c: pf_key_peek, pf_key_wait, pf_key_is_down, pf_shift_state, pf_key_take_space), with key
   presses and releases delivered by the keyboard handler itself: a scripted scan code is put into port 60h through
   the keyboard controller (tests/hw.c) and pf_irq_keyboard_handler is called through a far pointer, as the interrupt
   would, from inside the fakes the loop calls (IRQ0 / IRQ1 are masked at the PIC meanwhile).  The handler sets the
   current key, the shift bits and the held list, and requests the movement intent, the pause, the quit bit and the
   Space latch; the loop reads them where it reads them (step 3.2b: the requests are applied by the engine's drain).
   Delivery points (sites): M mouse_poll_move_input (start of an iteration, before the key peek), P the idle poll
   sys_poll_quit (inside pf_key_peek / pf_key_wait, before they read the key), R world_step_and_render, W clock_wait_ticks,
   H hud_msg_draw.  A script entry fires at the n-th call of its site since the start of the run.
   Scripted: keypad taps within one iteration (press at M, release at P: the request of the press is the only movement
   the loop sees), every key the loop handles pressed through the handler (S quick save, Shift+R quick load, T time of
   day, keypad 7 8 9 4 5 6 1 2 3 alone and the diagonals 8+7 8+9 2+7 2+9), a key held over several iterations, the pause
   (P, the pause screen's loops on release and second press), Alt+Q (the quit request bit), Space (the latch: mouse
   capture toggled), F9 (dropped).  Per iteration: the values handed to the party update (forward / turn / strafe,
   the velocities), the pause request, the quit bits, the events fired and the calls made.
   The rest of the loop is the fakes of t_main1.c (the same link).  Not here: the quit prompt itself (t_kbdev.c). */
#include <stdio.h>
#include <stdarg.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <dos.h>
#include "world.h"
#include "hw.h"
#include "t.h"
/* covers: game_main_loop game_pause pf_key_peek pf_key_wait pf_key_is_down pf_shift_state pf_key_take_space pf_irq_keyboard_handler */
extern void game_main_loop(void);
extern int pf_key_take_space(void);
extern void __interrupt __far pf_irq_keyboard_handler(void);
extern int g_draw_page, g_view_spin, g_move_forward, g_move_turn, g_move_strafe, g_msg_expire_tick, g_party_facing;
extern unsigned g_time_of_day, g_pending_story_event;
extern short g_move_intent_a, g_move_intent_b, g_menu_request, g_pause_requested, g_move_vel[6], g_move_accel[6], g_move_decel[6];
extern unsigned char g_mouse_toggle_request, g_opt_step_movement, g_msg_pending, g_sys_flags;
extern volatile unsigned char g_kbd_key, g_kbd_held_count; extern unsigned char g_kbd_shift, g_kbd_last_move_key;
extern char g_msg_text[2048]; extern P32T(char) g_cfg; extern P32T(char) g_fmt_time_of_day; extern P32T(char) g_msg_game_paused; extern unsigned char g_text_buf[177];

static char L[700];
static void R(const char *fmt, ...)
{
    char b[100]; va_list a; int n;
    va_start(a, fmt); n = vsprintf(b, fmt, a); va_end(a);
    if (strlen(L) + (unsigned)n + 2 < sizeof L) { if (L[0]) strcat(L, " "); strcat(L, b); }
}

/* ---- the keyboard handler, fired from the sites */
struct ev { char site; int n, scan; };
static const struct ev *script; static int nscript, ncall[128], polls;
static jmp_buf jb; static int armed, iterations, limit_iter;
static void (__interrupt __far *kvec)();
static void site(int s)
{
    int k;
    ncall[s]++;
    for (k = 0; k < nscript; k++)
        if (script[k].site == s && script[k].n == ncall[s]) {
            R("%c%d:%02x", s, ncall[s], script[k].scan);
            kvec = pf_irq_keyboard_handler; hw_inject(script[k].scan); (*kvec)();
        }
}

/* ---- fakes (those of t_main1.c, without the key functions: those are the real ones) */
int clock_game_ticks(void) { return 0; }
void gfx_page_show(int p) { p = p; }
void gfx_set_mode(int m) { R("mode(%x)", m); }
void sys_poll_quit(void) { site('P'); if (++polls > 400) { R("stuck"); if (armed) { armed = 0; longjmp(jb, 1); } } }
void save_quick_save(void) { R("quick_save"); }
void save_quick_load(void) { R("quick_load"); }
void mouse_poll_move_input(void) { site('M'); }
void clock_frame_mark(void) { }
void party_expire_effects(void) { }
void party_motion_update(void)
{
    R("| f=%d t=%d s=%d b=%d vel=%d,%d,%d,%d,%d,%d pause=%d sys=%x key=%02x held=%d", g_move_forward, g_move_turn, g_move_strafe, g_move_intent_b, g_move_vel[0], g_move_vel[1], g_move_vel[2],
      g_move_vel[3], g_move_vel[4], g_move_vel[5], g_pause_requested, g_sys_flags, g_kbd_key, g_kbd_held_count);
    g_sys_flags = 0;                        /* as if the quit prompt had been answered: the next request shows again */
}
void door_anim_step(void) { }
void snd_sfx_flush_queue(void) { }
void clock_wait_ticks(unsigned t, int f) { t = t; f = f; site('W'); }
void game_menu(void) { R("game_menu"); g_menu_request = 0; }
void ui_click_dispatch(void) { }
void mouse_toggle_capture(void) { R("toggle_capture"); }
void world_step_and_render(void) { site('R'); }
#ifdef TEST_MODULAR
#include "fixes.h"
#if FIX_B1125
/* FIX_B1125 (docs/fixes.md): the main loop's frame is world_step_frame (world_step_and_render is the rules' redraw):
   the fake of the loop's frame, as above, so that the keys arrive where they do without the switch (the real one would
   run the renderer on this test's empty view state) */
void world_step_frame(void) { site('R'); }
#endif
#endif
void snd_update_ambient(void)             /* once per iteration, after the render and the page flip: the iteration's line ends here */
{
    t_line("  it %d: %s", iterations, L); L[0] = 0;
    if (++iterations >= limit_iter && armed) { armed = 0; longjmp(jb, 1); }
}
void hud_draw_party_panels(int f) { f = f; }
void hud_expire_spell_panels(void) { }
void party_expire_hand_timers(void) { }
void story_event_dispatch(void) { g_pending_story_event = 0; }
void clock_advance_time(void) { }
void script_run_timed_triggers(void) { }
void hud_msg_draw(void) { site('H'); if (g_msg_pending) { R("msg[%.12s]", g_msg_text); g_msg_pending = 0; } }
void hud_msg_expire(void) { }
void clock_state_push(int a) { R("clock_push(%d)", a); }
void clock_state_pop(void) { R("clock_pop"); }
void exit(int c) { void _exit(int); _exit(c); }

static void run(const char *name, const struct ev *s, int n, int iters)
{
    int i;
    (void)pf_key_take_space();                 /* the latch of the previous run (a key read: nothing left over) */
    for (i = 0; i < 6; i++) { g_move_vel[i] = 0; g_move_accel[i] = (short)(10 + i); g_move_decel[i] = (short)(3 + i); }
    g_move_intent_a = -1; g_move_intent_b = 0; g_pause_requested = 0; g_menu_request = 0; g_mouse_toggle_request = 0; g_pending_story_event = 0; g_view_spin = 0;
    g_opt_step_movement = 0; g_sys_flags = 0; g_party_facing = 100; g_time_of_day = 0x120000; g_msg_pending = 0; g_msg_expire_tick = 0;
    g_kbd_key = 0; g_kbd_held_count = 0; g_kbd_shift = 0; g_kbd_last_move_key = 0;
    memset(ncall, 0, sizeof ncall); polls = 0; iterations = 0; limit_iter = iters; script = s; nscript = n; L[0] = 0;
    t_line("%s", name);
    armed = 1; if (!setjmp(jb)) game_main_loop(); armed = 0;
    if (L[0]) t_line("  end: %s", L);
    L[0] = 0;
}
#define RUN(name, s, iters) run(name, s, sizeof s / sizeof s[0], iters)

/* the scripts: { site, n-th call of the site, scan code }.  Iteration i (from 0) makes the calls M i+2 (M 1 is the call
   before the loop), P i+1, R i+1, W i+1, H i+1, as long as no pause screen, time message or stuck loop adds calls.  A
   printed iteration line ends after the render (W and H of iteration i are on the line of i+1). */
static const struct ev tap_up[] = { { 'M', 2, 0x48 }, { 'P', 1, 0xc8 }, { 'M', 1, 0x50 }, { 'M', 1, 0xd0 } };   /* 8 tapped inside iteration 0; 2 tapped before the loop */
static const struct ev tap_all[] = { { 'M', 2, 0x47 }, { 'P', 1, 0xc7 }, { 'M', 3, 0x49 }, { 'P', 2, 0xc9 }, { 'M', 4, 0x4b }, { 'P', 3, 0xcb }, { 'M', 5, 0x4d }, { 'P', 4, 0xcd },
                                      { 'M', 6, 0x50 }, { 'P', 5, 0xd0 }, { 'M', 7, 0x4c }, { 'P', 6, 0xcc }, { 'M', 8, 0x4f }, { 'P', 7, 0xcf }, { 'M', 9, 0x51 }, { 'P', 8, 0xd1 } };
static const struct ev tap_then_key[] = { { 'M', 2, 0x48 }, { 'M', 2, 0x1e }, { 'R', 1, 0x9e }, { 'R', 1, 0xc8 }, { 'M', 3, 0x4d }, { 'P', 2, 0x1e }, { 'W', 2, 0x9e }, { 'W', 2, 0xcd } };
static const struct ev hold_up[] = { { 'R', 1, 0x48 }, { 'R', 5, 0xc8 } };                /* held over four iterations, pressed and released mid-frame */
static const struct ev at_poll[] = { { 'P', 2, 0x48 }, { 'P', 4, 0xc8 }, { 'W', 5, 0x4b }, { 'H', 6, 0xcb }, { 'H', 7, 0x4d }, { 'M', 9, 0xcd } };
static const struct ev keys[] = { { 'M', 2, 0x1f }, { 'R', 1, 0x9f }, { 'M', 3, 0x13 }, { 'R', 2, 0x93 }, { 'M', 4, 0x2a }, { 'M', 4, 0x13 }, { 'R', 3, 0x93 }, { 'R', 3, 0xaa },
                                   { 'M', 5, 0x14 }, { 'R', 4, 0x94 }, { 'M', 6, 0x43 }, { 'R', 5, 0xc3 } };
static const struct ev pad[] = { { 'M', 2, 0x48 }, { 'R', 1, 0xc8 }, { 'M', 3, 0x50 }, { 'R', 2, 0xd0 }, { 'M', 4, 0x49 }, { 'R', 3, 0xc9 }, { 'M', 5, 0x47 }, { 'R', 4, 0xc7 },
                                  { 'M', 6, 0x4d }, { 'R', 5, 0xcd }, { 'M', 7, 0x51 }, { 'R', 6, 0xd1 }, { 'M', 8, 0x4b }, { 'R', 7, 0xcb }, { 'M', 9, 0x4f }, { 'R', 8, 0xcf },
                                  { 'M', 10, 0x4c }, { 'R', 9, 0xcc } };
static const struct ev diag[] = { { 'M', 2, 0x48 }, { 'P', 3, 0x47 }, { 'R', 3, 0xc7 }, { 'R', 3, 0xc8 }, { 'M', 5, 0x48 }, { 'M', 5, 0x49 }, { 'R', 5, 0xc9 }, { 'R', 5, 0xc8 },
                                   { 'M', 7, 0x50 }, { 'M', 7, 0x47 }, { 'R', 7, 0xc7 }, { 'R', 7, 0xd0 }, { 'M', 9, 0x50 }, { 'W', 8, 0x49 }, { 'R', 9, 0xc9 }, { 'R', 9, 0xd0 } };
static const struct ev pause1[] = { { 'R', 1, 0x19 }, { 'P', 4, 0x99 }, { 'P', 7, 0x19 }, { 'R', 2, 0x99 } };
static const struct ev pause2[] = { { 'M', 2, 0x48 }, { 'M', 2, 0x19 }, { 'P', 3, 0x99 }, { 'P', 5, 0x19 }, { 'R', 1, 0x99 }, { 'P', 6, 0xc8 }, { 'M', 4, 0x19 }, { 'P', 9, 0x99 },
                                    { 'P', 11, 0x19 }, { 'R', 3, 0x99 } };
static const struct ev quit[] = { { 'R', 1, 0x38 }, { 'R', 1, 0x10 }, { 'R', 2, 0x90 }, { 'M', 4, 0x10 }, { 'P', 4, 0x90 }, { 'W', 4, 0xb8 }, { 'M', 6, 0x10 }, { 'R', 5, 0x90 } };
static const struct ev space[] = { { 'R', 1, 0x39 }, { 'R', 1, 0xb9 }, { 'M', 3, 0x39 }, { 'P', 2, 0xb9 }, { 'W', 3, 0x39 }, { 'H', 3, 0xb9 }, { 'P', 5, 0x39 }, { 'W', 5, 0xb9 } };

#ifdef TEST_MODULAR
#include "pf_host.h"                       /* step 3.13: the engine's services registered with the platform (as sys_register_hooks does) */
extern void kbd_on_key(int), input_drain(void);
#include "fixes.h"
#if FIX_B1123
/* FIX_B1123 (docs/fixes.md): the handlers record into the input ring; the drain applies the logic functions (as
   sys_register_hooks sets it up with the switch) */
extern void input_rec_tick(void), input_rec_key(int), mouse_on_driver(int, int, int, int, short *), mouse_on_click(int, int, int, int, short *);
extern void input_set_appliers(void (*)(void), void (*)(int), void (*)(int, int, int, int, short *));
#endif
#endif
int main(void)
{
    static char cfg[256]; int mask;
#ifdef TEST_MODULAR
#if FIX_B1123
    { struct pf_host_ops h; memset(&h, 0, sizeof h); h.on_key = input_rec_key; h.poll = sys_poll_quit; h.sync = input_drain; pf_set_host_ops(&h);
      input_set_appliers(0, kbd_on_key, 0); }
#else
    { struct pf_host_ops h; memset(&h, 0, sizeof h); h.on_key = kbd_on_key; h.poll = sys_poll_quit; h.sync = input_drain; pf_set_host_ops(&h); }
#endif
#endif
    t_stub_counting = 1; P32_SET(g_cfg, cfg); P32_SET(g_msg_game_paused, "PAUSED"); P32_SET(g_fmt_time_of_day, "TIME %d-%d");
    mask = hw_pic_get(); hw_pic_mask(mask | 3);
    RUN("tap 8 inside one iteration", tap_up, 4);
    RUN("taps of 7 9 4 6 2 5 1 3", tap_all, 10);
    RUN("tap with a letter on top", tap_then_key, 4);
    RUN("8 held over four iterations", hold_up, 8);
    RUN("presses and releases at the idle poll, the wait and the message draw", at_poll, 11);
    RUN("S, R, Shift+R, T, F9", keys, 7);
    RUN("keypad 8 2 9 7 6 3 4 1 5 for one iteration each", pad, 11);
    RUN("diagonals 8+7 8+9 2+7 2+9", diag, 11);
    RUN("pause: P, release in the first loop, P again", pause1, 4);
    RUN("pause with 8 held, P twice", pause2, 6);
    RUN("Alt+Q twice, Q without Alt", quit, 7);
    RUN("Space at the render, the mouse, the wait, the idle poll", space, 6);
    hw_kbc_drain(); hw_pic_mask(mask);
    t_stub_report(); t_check("stub report above", 1, 1);
    return t_done();
}
