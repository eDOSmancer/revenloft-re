/* Module: pf_dosmem_alloc, pf_dosmem_free, pf_dosmem_free_seg, pf_selector_base, pf_dosmem_alloc_hdr, pf_dpmi_block_free, pf_dpmi_block_alloc, pf_dosmem_largest, pf_dpmi_free_bytes, mem_fatal_error, mem_max_block, mem_alloc, mem_free */
#include "vmode.h"
#define g_vmode_cols (g_vmode.w)
#include <i86.h>
#include <dos.h>
#include <malloc.h>
#include <stdlib.h>
#include <string.h>
/* ---- from build/var/mod/parts/p16f10.c */
/* pf_dosmem_alloc */
int pf_dosmem_alloc(int n, int *seg, short *sel) { union REGS r; volatile union REGS o; r.x.eax = 0x100; r.x.ebx = (n + 0x10) / 16; int386(0x31, &r, (union REGS *)&o); if (o.x.cflag & 1) return 0; *sel = o.x.edx; *seg = o.x.eax << 16; return o.x.eax << 4; }

/* ---- from build/var/mod/parts/p16f74.c */
/* pf_dosmem_free: free DOS memory selector sel (DPMI 0101h); 0, or -1 on failure */
int pf_dosmem_free(int sel) { union REGS r; volatile union REGS o; r.x.eax = 0x101; r.w.dx = sel; int386(0x31, &r, (union REGS *)&o); return ((o.x.cflag & 1) == 0) - 1; }

/* ---- from build/var/mod/parts/p16fac.c */
extern unsigned char g_irq_installed, g_sys_flags; extern int g_res_load_hook, g_sys_idle_hook;
extern void pf_video_scroll_cols(int), sys_poll_quit(void), FUN_0001da6c(int);
/* pf_dosmem_free_seg @ 00016fac */
void pf_dosmem_free_seg(unsigned short a) { _dos_freemem(a); }

/* ---- from build/var/mod/parts/p16fc0.c */
struct RF { int fh, n, count; void *tab; };
extern int g_res_group_count; extern struct RF *g_res_groups;
extern void lib_unused_0001df13(int), sys_wait_ticks(int, int), lib_unused_0001df73(void), pf_dos_print(char *), FUN_0001cbf0(int), chargen_init(void), chargen_finish_and_exit(int);
#pragma aux FUN_0001cbf0 aborts;
extern int chargen_main_loop(void), lib_int386(int, union REGS *, union REGS *);
/* pf_selector_base @ 00016fc0: DPMI 0006h, linear base address of selector sel */
char *pf_selector_base(unsigned short sel) { union REGS r; r.w.bx = sel; r.w.ax = 6; int386(0x31, &r, &r); return (char *)((r.x.ecx << 16) + r.w.dx); }

/* ---- from build/var/mod/parts/p16ff4.c */
struct CB { char b[0x18]; };
extern struct CB g_gfx_rows[]; extern int g_gfx_cols;
extern void FUN_0001da18(void), FUN_0001da1a(void), pf_drive_set(int);
extern int gfx_draw_image_mono_clip(int, int, int, unsigned char *, int, struct CB *), FUN_0001da48(int, unsigned *), pf_drive_get(void), FUN_0001d991(int), FUN_0001d9a6(char *);
extern unsigned char *res_get(int, int); extern char *pf_selector_base(unsigned short);
/* pf_dosmem_alloc_hdr @ 00016ff4: allocate size bytes of DOS memory; returns its linear address (selector stored in the first word) or 0 */
char *pf_dosmem_alloc_hdr(int size) { unsigned sel; char *p; size = (size + 15) / 16; if (size > 0xffff) return 0; if (_dos_allocmem(size, (unsigned short *)&sel)) return 0; p = pf_selector_base(sel); *(short *)p = sel; *(int *)(p + 2) = 0; return p; }

/* ---- from build/var/mod/parts/p1705c.c */
extern int lib_int386(int, union REGS *, union REGS *);
/* pf_dpmi_block_free @ 0001705c: DPMI 0502h, free the memory block with handle h; 1 on error */
int pf_dpmi_block_free(int h) { volatile union REGS r; r.w.si = h >> 16; r.w.di = h; r.w.ax = 0x502; int386(0x31, (union REGS *)&r, (union REGS *)&r); return (r.x.cflag & 1) != 0; }

/* ---- from build/var/mod/parts/p1709c.c */
extern int lib_int386(int, union REGS *, union REGS *);
/* pf_dpmi_block_alloc @ 0001709c: DPMI 0501h, allocate size bytes; the block starts with a 0 word and the DPMI handle; 0 on error */
char *pf_dpmi_block_alloc(int size)
{
    union REGS r; char *p;
    r.w.bx = size >> 16;
    r.w.cx = size;
    r.w.ax = 0x501;
    int386(0x31, &r, &r);
    if (r.x.cflag & 1) return 0;
    p = (char *)((r.x.ebx << 16) + r.w.cx);
    *(short *)p = 0;
    *(int *)(p + 2) = (r.x.esi << 16) + r.w.di;
    return p;
}

/* ---- from build/var/mod/parts/p170fc.c */
extern int lib_int386(int, union REGS *, union REGS *);
/* pf_dosmem_largest @ 000170fc: DPMI 0100h with 0xffff paragraphs: the size of the largest DOS block in bytes */
int pf_dosmem_largest(void) { volatile union REGS in, out; in.x.eax = 0x100; in.x.ebx = 0xffff; int386(0x31, (union REGS *)&in, (union REGS *)&out); if (out.x.cflag & 1) return out.x.ebx << 4; return 0; }

/* ---- from build/var/mod/parts/p1713c.c */
extern unsigned char *res_get(int, int); extern void pf_video_blit_shaded(int, int, int, unsigned char *, int), sys_idle(void);
extern int lib_int386(int, union REGS *, union REGS *), FUN_0001cec8(int, union REGS *, union REGS *, struct SREGS *);
/* pf_dpmi_free_bytes @ 0001713c: DPMI 0500h, the largest free memory block in bytes */
int pf_dpmi_free_bytes(void) { struct SREGS s; union REGS r; int info[12]; r.x.eax = 0x500; memset(&s, 0, sizeof(s)); s.es = FP_SEG(info); r.x.edi = FP_OFF(info); int386x(0x31, &r, &r, &s); return info[0]; }

/* ---- from build/var/mod/parts/p17184.c */
/* mem_fatal_error */
extern void gfx_set_mode(int), mouse_reset(void), irq_restore(void), sys_exit(int);
void mem_fatal_error(void) { gfx_set_mode(0xff); pf_dos_print("Terminal Error: Trouble in memory management.\n\r"); mouse_reset(); irq_restore(); sys_exit(10); }

/* ---- from build/var/mod/parts/p171bc.c */
extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char B0003892f_eu[]; 
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* mem_max_block @ 000171bc */
int mem_max_block(void) { return _memmax(); }

/* ---- from build/var/mod/parts/p171c8.c */
/* mem_alloc: allocate n bytes with a 10-byte guarded header; on failure free caches step by step, then give up */
extern char *FUN_0001dac9(int); extern int res_evict_lru(int); extern void res_unlock_all_but_font(void), res_reload_ui_font(void), mem_fatal_error(void);
void *mem_alloc(int n) { unsigned char t = 0; char *p = 0; for (; !p; ) { p = malloc(n + 10); if (p) continue; if (res_evict_lru(1)) continue; switch (t) { case 0: res_unlock_all_but_font(); ++t; break; case 1: res_reload_ui_font(); ++t; break; case 2: mem_fatal_error(); break; } } *(int *)(p + 6) = 0x12345678; return p + 10; }

/* ---- from build/var/mod/parts/p17240.c */
/* mem_free */
extern void ui_msgbox(char *, int), sys_fatal(char *), FUN_0001db4b(void *);
void mem_free(int p) { char *q = (char *)p - 10; if (!q) { ui_msgbox("Memory Warning: Attempt to free NULL pointer", 0); return; } if (*(int *)(q + 6) == 0xabcdef98) sys_fatal("Attempt to free dealloc ptr."); else { if (*(int *)(q + 6) != 0x12345678) { sys_fatal("Attempt to free unalloc ptr."); return; } *(int *)(q + 6) = 0xabcdef98; free(q); } }

