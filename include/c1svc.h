/* c1svc.h: the engine and resource services the game of CODE.1 calls instead of the platform (docs/REFACTOR.md 6.4,
   step 3.14): pass-throughs of the platform functions that c1pf.h declares with one type (link/modular/callmap.txt;
   src/res/filesvc.c, src/engine/input/inputsvc.c, src/engine/gfx/gfxsvc.c, src/engine/core/syssvc.c; the raw tick
   count is the engine clock's clock_ticks), declared with the types c1pf.h gives those.  The game files include this
   header where they included c1pf.h; the pass-throughs of the functions the game declares with several types are
   declared in the files, as the platform functions were. */
#ifndef _C1SVC_H
#define _C1SVC_H
extern void res_file_close(int);
extern int res_file_create(char*);
extern void res_file_delete(char*);
extern int res_file_open_read(char*);
extern int res_file_open_rw(char*);
extern int eng_key_peek(void);
#include "engevent.h"              /* 4.V2: the input events (eng_next_event); eng_key_peek / eng_key_get stay for the callers not on them */
#include "engdraw.h"               /* 4.V4: the plain drawing primitives (gfx_rect_fill ...) that replace the gfx_* pass-throughs below */
extern unsigned clock_ticks(void);
extern void gfx_copy_page(int);
extern void gfx_copy_rect(int,int,int,int,int,int,int);
extern void gfx_draw_line(int,int,int,int,int);
extern void gfx_fill_rect(int,int,int,int,int);
/* 4.H: the services the game files declared themselves, one declaration each with the type of the definition
   (syssvc.c, inputsvc.c, gfxsvc.c, src/res/filesvc.c) */
extern void *eng_mem_alloc(int);
extern void eng_mem_free(void*);
extern int eng_key_get(void);
extern void gfx_sprite_mirror(int,void*);
extern int res_file_read(void*,int,int);
extern int res_file_seek(int,int,int);
#endif
