/* Unit test, CODE.1, modular-only (docs/REFACTOR.md 6.4 step 3.9z): the engine's Esc action pointer of the quit poll
   (src/engine/core/sysesc.c).  Unregistered, an Esc request is ignored: the default gives the quit prompt free again
   (sys_poll_quit marks it busy before the call); registered, the call reaches the registered action with its code.
   The application's action itself (chargen_finish_and_exit) is certified by sys1, sys2, kbdev (registered there) and
   by chars1 (main registers it).  Hand-written expectations: properties. */
/* covers: sys_set_esc_hook */
#include <stdio.h>
#include "t.h"
extern void (*g_sys_esc_hook)(int code); extern void sys_set_esc_hook(void (*)(int));
extern unsigned char g_sys_quit_prompt_busy;
static int got = -1, calls;
static void f_esc(int code) { got = code; calls++; }
int main(void)
{
    g_sys_quit_prompt_busy = 1; g_sys_esc_hook(10);
    t_check("unregistered: the quit prompt is free again", g_sys_quit_prompt_busy, 0);
    g_sys_quit_prompt_busy = 0; g_sys_esc_hook(10);
    t_check("unregistered: and stays free", g_sys_quit_prompt_busy, 0);
    sys_set_esc_hook(f_esc); g_sys_quit_prompt_busy = 1; g_sys_esc_hook(10);
    t_check("registered: the action gets the code", got, 10);
    t_check("registered: called once", calls, 1);
    t_check("registered: the busy flag is the action's business", g_sys_quit_prompt_busy, 1);
    return t_done();
}
