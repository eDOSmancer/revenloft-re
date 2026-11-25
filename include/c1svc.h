/* c1svc.h: the engine and resource services the game of CODE.1 calls instead of the platform (docs/REFACTOR.md 6.4,
   step 3.14): pass-throughs of the platform functions that c1pf.h declares with one type (link/modular/callmap.txt;
   src/engine/core/syssvc.c; the raw tick count is the engine clock's clock_ticks), declared with the types c1pf.h
   gives those.  Lane 4.V5 deleted the file, key and drawing pass-throughs no function called any more (filesvc.c,
   inputsvc.c, gfxsvc.c) with their declarations here.  The game files include this
   header where they included c1pf.h; the pass-throughs of the functions the game declares with several types are
   declared in the files, as the platform functions were. */
#ifndef _C1SVC_H
#define _C1SVC_H
#include "engevent.h"              /* 4.V2: the input events (eng_next_event) */
#include "engdraw.h"               /* 4.V4: the plain drawing primitives (gfx_rect_fill ...) that replaced the gfx_* pass-throughs */
extern unsigned clock_ticks(void);
/* 4.H: the services the game files declared themselves, one declaration each with the type of the definition
   (syssvc.c) */
extern void *eng_mem_alloc(int);
extern void eng_mem_free(void*);
#endif
