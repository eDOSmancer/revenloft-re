/* c2svc.h: the engine and resource services the game of CODE.2 calls instead of the platform (docs/REFACTOR.md 6.4,
   step 3.14): pass-throughs of the platform functions that c2pf.h declares with one type (link/modular/callmap.txt;
   src/engine/input/mousesvc.c, src/engine/core/syssvc.c), with the types c2pf.h gives those.  Lane 4.V5 deleted the
   file, slot directory, key and drawing pass-throughs no function called any more (filesvc.c, slotsvc.c,
   inputsvc.c, gfxsvc.c) with their declarations here.  The game files include this header where they included c2pf.h; the pass-throughs
   of the functions the game declares with several types are declared in the files, as the platform functions were. */
#ifndef _C2SVC_H
#define _C2SVC_H
extern void eng_mem_free(void*);
extern int clock_boot_ticks(void);
#include "engevent.h"              /* 4.V2: the input events (eng_next_event) */
#include "engdraw.h"               /* 4.V4: the plain drawing primitives (gfx_rect_fill ...) that replaced the gfx_* pass-throughs */
extern void eng_mouse_get_motion(int*,int*);
extern int eng_printer_ready(void);
/* 4.H: the services the game files declared themselves (with several types before), one declaration each with the
   type of the definition (syssvc.c, mousesvc.c) */
extern void *eng_mem_alloc(int);
extern void *eng_mouse_read_status(void);
extern unsigned clock_ticks(void);   /* the engine clock (engclock.c; as in c1svc.h) */
extern void clock_ticks_set(int);
#endif
