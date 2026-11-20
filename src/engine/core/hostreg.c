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

extern void clock_on_tick(void), kbd_on_key(int), mouse_on_event(int, int, int, int, short *);
extern void sys_poll_quit(void), input_drain(void), gfx_set_mode(int), sys_exit(int), sys_fatal(char *);
extern int ui_msgbox(char *, int);
extern void snd_sfx_shutdown(void), snd_music_shutdown(void);
extern unsigned clock_ticks(void);
extern int sys_quit_enabled(void); extern void sys_quit_disable(void), sys_quit_enable(void);
extern void *snd_music_read_block(void *, int), *snd_sfx_read_block(void *, int);
extern void snd_music_free_block(void *), snd_sfx_free_block(void *);
/* @modular CODE1 */
static void sound_res_types(struct res_host_ops *res)   /* CODE.1 sets its sound resource types in main, not through res */
{
    res->sfx_set_res_type = 0;
    res->music_set_res_type = 0;
    res->music_set_alt_offset = 0;
}
/* @modular CODE2 */
extern void snd_sfx_set_res_type(int), snd_music_set_res_type(int), snd_music_set_alt_offset(int);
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
    pf.on_tick = clock_on_tick;
    pf.on_key = kbd_on_key;
    pf.on_mouse = mouse_on_event;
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
