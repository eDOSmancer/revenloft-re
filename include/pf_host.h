/* pf_host.h - the platform interface, upward half: what the platform asks of the program above it (docs/REFACTOR.md
   4.1 rule 1, phase 3 step 3.13).  The DOS backend (src/platform/dos) calls no engine function by name: its interrupt
   shells deliver the tick, the key byte and the mouse event to callbacks, its key readers run a poll and a sync hook,
   and its fatal paths (the divide-error handler, the allocator, the no-mouse exit of pf_mouse_reset) ask for the text
   mode, the exit, the fatal message, the warning and the sound shutdown through hooks.  The table is the platform's
   (src/platform/common/pfhost.c), initialised to defaults that need nothing above it: a tick is counted, a key or mouse
   event is ignored, the readers neither poll nor sync, no video mode is restored (the platform sets none itself), an
   exit or a fatal error ends the program with the C library's exit (code 1 for a fatal error), a warning is ignored,
   no sound is shut down.  The engine registers its functions (sys_register_hooks, src/engine/core/hostreg.c) as the
   first statement of the program, before anything is installed.  The callers call the pf_host_* functions below,
   which forward to the table: in interrupt context for pf_host_tick / pf_host_key / pf_host_mouse on the DOS
   backend. */
#ifndef PF_HOST_H
#define PF_HOST_H

struct pf_host_ops {
    void (*on_tick)(void);                  /* a timer tick (pf_irq_timer_handler) */
    void (*on_key)(int scan);               /* a keyboard byte (pf_irq_keyboard_handler) */
    void (*on_mouse)(int event, int buttons, int row, int col, short *extra);  /* a mouse event, screen coordinates */
    void (*poll)(void);                     /* the key readers' poll while they wait (the quit check) */
    void (*sync)(void);                     /* the key readers' sync after a read (the handlers' requests applied) */
    void (*set_mode)(int mode);             /* the video mode before an emergency exit (0xff: text) */
    void (*exit)(int code);                 /* leave the program */
    void (*fatal)(char *msg);               /* a fatal error with its message (does not return) */
    void (*warn)(char *msg, int arg);       /* a warning with its message */
    void (*sfx_shutdown)(void);             /* the sound effects before an exit */
    void (*music_shutdown)(void);           /* the music before an exit */
};

/* Takes the non-zero members of ops into the platform's table (a member left 0 keeps what is there; the table is
   copied, ops may go away).  Register before the interrupt handlers are installed. */
extern void pf_set_host_ops(const struct pf_host_ops *ops);

extern void pf_host_tick(void);
extern void pf_host_key(int scan);
extern void pf_host_mouse(int event, int buttons, int row, int col, short *extra);
extern void pf_host_poll(void);
extern void pf_host_sync(void);
extern void pf_host_set_mode(int mode);
extern void pf_host_exit(int code);
extern void pf_host_fatal(char *msg);
extern void pf_host_warn(char *msg, int arg);
extern void pf_host_sfx_shutdown(void);
extern void pf_host_music_shutdown(void);

#endif
