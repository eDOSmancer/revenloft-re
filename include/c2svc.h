/* c2svc.h: the engine and resource services the game of CODE.2 calls instead of the platform (docs/REFACTOR.md 6.4,
   step 3.14): pass-throughs of the platform functions that c2pf.h declares with one type (link/modular/callmap.txt;
   src/res/filesvc.c, slotsvc.c, src/engine/input/inputsvc.c, mousesvc.c, gfxsvc.c, src/engine/core/syssvc.c), with
   the types c2pf.h gives those.  The game files include this header where they included c2pf.h; the pass-throughs
   of the functions the game declares with several types are declared in the files, as the platform functions were. */
#ifndef _C2SVC_H
#define _C2SVC_H
extern void eng_mem_free(void*);
extern int clock_boot_ticks(void);
extern int res_dir_make(char*);
extern void res_file_close(int);
extern void res_file_seek_entry(int,int);
extern int eng_key_peek(void);
#include "engevent.h"              /* 4.V2: the input events (eng_next_event); eng_key_peek / eng_key_get stay for the callers not on them */
#include "engdraw.h"               /* 4.V4: the plain drawing primitives (gfx_rect_fill ...) that replace the gfx_* pass-throughs below */
extern void eng_mouse_get_motion(int*,int*);
extern int eng_printer_ready(void);
extern void gfx_copy_rect(int,int,int,int,int,int,int);
extern void gfx_draw_line(int,int,int,int,int);
extern void gfx_fill_rect(int,int,int,int,int);
/* 4.H: the services the game files declared themselves (with several types before), one declaration each with the
   type of the definition (syssvc.c, inputsvc.c, mousesvc.c, gfxsvc.c, src/res/filesvc.c) */
extern void *eng_mem_alloc(int);
extern int eng_key_get(void);
extern void *eng_mouse_read_status(void);
extern void gfx_blit(int,int,int,void*);
extern void gfx_sprite_remap(int,void*,void*);
extern void gfx_sprite_mirror(int,void*);
extern void gfx_copy_page(int);
extern int res_file_open_read(void*);
extern int res_file_open_rw(void*);
extern int res_file_create(void*);
extern void res_file_delete(void*);
extern int res_file_read(void*,int,int);
extern int res_file_seek(int,int,int);
extern int res_file_write(void*,int,int);
extern int res_file_size(void*);
extern unsigned clock_ticks(void);   /* the engine clock (engclock.c; as in c1svc.h) */
extern void clock_ticks_set(int);
#endif
