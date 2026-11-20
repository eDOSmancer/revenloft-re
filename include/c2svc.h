/* c2svc.h: the engine and resource services the game of CODE.2 calls instead of the platform (docs/REFACTOR.md 6.4,
   step 3.14): pass-throughs of the platform functions that c2pf.h declares with one type (link/modular/callmap.txt;
   src/res/filesvc.c, src/engine/input/inputsvc.c, src/engine/gfx/gfxsvc.c, src/engine/core/syssvc.c), declared with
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
extern void eng_mouse_get_motion(int*,int*);
extern int eng_printer_ready(void);
extern void gfx_copy_rect(int,int,int,int,int,int,int);
extern void gfx_draw_line(int,int,int,int,int);
extern void gfx_fill_rect(int,int,int,int,int);
#endif
