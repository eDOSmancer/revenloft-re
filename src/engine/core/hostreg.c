/* @modular CODE1 CODE2 */
/* The engine's services for the layers below it (docs/REFACTOR.md 4.1 rule 1, 6.4 step 3.13): the platform's host table
   (include/pf_host.h) gets the engine clock's tick entry, the keyboard and mouse logic, the quit poll and the input
   queue's drain of the key readers, and the video mode, exit, fatal error, message box and sound shutdowns of the
   fatal paths; the resource layer's table (include/res_host.h) the engine clock for its use stamps, the sound
   system's block loaders and freers, the quit key switch and (CODE.2) the sound resource type setters - each the
   function the lower layer called by name before the step.  sys_register_hooks is the first statement of CODE.1
   main and CODE.2 game_init: before sys_init installs the interrupt handlers and before any resource is loaded, so
   every call reaches the function it reached by name.  Made in phase 3: no original. */
#include "pf_host.h"
#include "res_host.h"
#include "fixes.h"
#if FIX_B1123
/* FIX_B1123 (docs/fixes.md): the handlers record events into the input ring (src/engine/input/queue.c), which the drain
   applies with the logic functions */
extern void input_rec_tick(void), input_rec_key(int);
extern void input_set_appliers(void (*)(void), void (*)(int), void (*)(int, int, int, int, short *));
#endif

extern void sys_poll_quit(void), gfx_set_mode(int), sys_exit(int), sys_fatal(char *);
extern void snd_sfx_shutdown(void), snd_music_shutdown(void);
extern int sys_quit_enabled(void); extern void sys_quit_disable(void), sys_quit_enable(void);
/* @modular CODE1 */
#include "c1eng.h"
#include "c1snd.h"
#include "c1svc.h"
#if FIX_B1123
#define MOUSE_DRIVER_EVENT mouse_on_event       /* CODE.1's callback only moves the cursor: it stays as it is */
#define MOUSE_CLICK 0
#endif
static void sound_res_types(struct res_host_ops *res)   /* CODE.1 sets its sound resource types in main, not through res */
{
    res->sfx_set_res_type = 0;
    res->music_set_res_type = 0;
    res->music_set_alt_offset = 0;
}
/* @modular CODE2 */
#include "c2eng.h"
#include "c2snd.h"
#include "c2svc.h"
extern void snd_sfx_set_res_type(int), snd_music_set_res_type(int), snd_music_set_alt_offset(int);
#if FIX_B1123
extern void mouse_on_driver(int, int, int, int, short *), mouse_on_click(int, int, int, int, short *);
#define MOUSE_DRIVER_EVENT mouse_on_driver      /* the callback records the button part and draws the cursor */
#define MOUSE_CLICK mouse_on_click              /* the button part, applied by the drain */
#endif
static void sound_res_types(struct res_host_ops *res)   /* res_load_game_data passes the types read from INIT */
{
    res->sfx_set_res_type = snd_sfx_set_res_type;
    res->music_set_res_type = snd_music_set_res_type;
    res->music_set_alt_offset = snd_music_set_alt_offset;
}
/* @modular CODE1 CODE2 */

void sys_register_hooks(void)
{
    struct pf_host_ops pf; struct res_host_ops res;
#if FIX_B1123
    pf.on_tick = input_rec_tick;
    pf.on_key = input_rec_key;
    pf.on_mouse = MOUSE_DRIVER_EVENT;
    input_set_appliers(clock_on_tick, kbd_on_key, MOUSE_CLICK);
#else
    pf.on_tick = clock_on_tick;
    pf.on_key = kbd_on_key;
    pf.on_mouse = mouse_on_event;
#endif
    pf.poll = sys_poll_quit;
    pf.sync = input_drain;
    pf.set_mode = gfx_set_mode;
    pf.exit = sys_exit;
    pf.fatal = sys_fatal;
    pf.warn = (void (*)(char *, int))ui_msgbox;
    pf.sfx_shutdown = snd_sfx_shutdown;
    pf.music_shutdown = snd_music_shutdown;
    pf_set_host_ops(&pf);
    res.ticks = clock_ticks;
    res.music_load = snd_music_read_block;
    res.sfx_load = snd_sfx_read_block;
    res.music_free = snd_music_free_block;
    res.sfx_free = snd_sfx_free_block;
    res.quit_enabled = sys_quit_enabled;
    res.quit_disable = sys_quit_disable;
    res.quit_enable = sys_quit_enable;
    sound_res_types(&res);
    res_set_host_ops(&res);
}
