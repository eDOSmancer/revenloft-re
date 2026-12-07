/* @modular CODE1 CODE2 */
/* The platform's table of what it asks of the program above it (include/pf_host.h; docs/REFACTOR.md 4.1 rule 1,
   6.4 step 3.13).  Until step 3.13 the DOS backend called the engine by name: the timer shell clock_on_tick, the
   keyboard shell kbd_on_key, the mouse driver's C entry mouse_on_event, the key readers sys_poll_quit and input_drain,
   the divide-error handler and the allocator's fatal path gfx_set_mode and sys_exit, pf_mem_free sys_fatal and ui_msgbox,
   pf_mouse_reset's no-mouse exit the two sound shutdowns.  Now they call the pf_host_* functions here, which forward to
   the table.  The defaults are the defined unregistered state and need nothing above the platform: the tick is
   counted (pf_ticks works without the engine), key and mouse events are ignored, the readers neither poll nor sync,
   no video mode is restored (the platform sets none itself), exit and fatal end the program through the C library
   (a fatal error with code 1), a warning is ignored, there is no sound to shut down.  The engine registers its
   functions (sys_register_hooks, src/engine/core/hostreg.c) as the first statement of CODE.1 main / CODE.2 game_init,
   before sys_init installs the interrupt handlers: every event and every call finds the engine's function, as the
   call by name did.  On the DOS backend pf_host_tick and pf_host_key run in interrupt context and pf_host_mouse on the
   mouse callback's private stack; the table is written only by pf_set_host_ops, before the handlers are installed.
   Made in phase 3: no original.
   Lane 5.K: in src/platform/common, the platform layer's files that belong to no backend - linked by the DOS backend and
   by the direct one (src/platform/native; docs/refactor/native-inventory.md). */
#include <stdlib.h>
#include "pf_host.h"

extern volatile int g_ticks;            /* the raw tick counter of the DOS interrupt module */

static void host_count_tick(void) { g_ticks++; }
static void host_ignore_key(int scan) { (void)scan; }
static void host_ignore_mouse(int event, int buttons, int row, int col, short *extra)
{
    (void)event; (void)buttons; (void)row; (void)col; (void)extra;
}
static void host_nothing(void) { }
static void host_keep_mode(int mode) { (void)mode; }
static void host_exit(int code) { exit(code); }
static void host_fatal_exit(char *msg) { (void)msg; exit(1); }
static void host_ignore_warning(char *msg, int arg) { (void)msg; (void)arg; }

static struct pf_host_ops host_table = {
    host_count_tick, host_ignore_key, host_ignore_mouse, host_nothing, host_nothing,
    host_keep_mode, host_exit, host_fatal_exit, host_ignore_warning, host_nothing, host_nothing
};

void pf_set_host_ops(const struct pf_host_ops *ops)
{
    if (ops->on_tick) host_table.on_tick = ops->on_tick;
    if (ops->on_key) host_table.on_key = ops->on_key;
    if (ops->on_mouse) host_table.on_mouse = ops->on_mouse;
    if (ops->poll) host_table.poll = ops->poll;
    if (ops->sync) host_table.sync = ops->sync;
    if (ops->set_mode) host_table.set_mode = ops->set_mode;
    if (ops->exit) host_table.exit = ops->exit;
    if (ops->fatal) host_table.fatal = ops->fatal;
    if (ops->warn) host_table.warn = ops->warn;
    if (ops->sfx_shutdown) host_table.sfx_shutdown = ops->sfx_shutdown;
    if (ops->music_shutdown) host_table.music_shutdown = ops->music_shutdown;
}

void pf_host_tick(void) { host_table.on_tick(); }
void pf_host_key(int scan) { host_table.on_key(scan); }
void pf_host_mouse(int event, int buttons, int row, int col, short *extra) { host_table.on_mouse(event, buttons, row, col, extra); }
void pf_host_poll(void) { host_table.poll(); }
void pf_host_sync(void) { host_table.sync(); }
void pf_host_set_mode(int mode) { host_table.set_mode(mode); }
void pf_host_exit(int code) { host_table.exit(code); }
void pf_host_fatal(char *msg) { host_table.fatal(msg); }
void pf_host_warn(char *msg, int arg) { host_table.warn(msg, arg); }
void pf_host_sfx_shutdown(void) { host_table.sfx_shutdown(); }
void pf_host_music_shutdown(void) { host_table.music_shutdown(); }
