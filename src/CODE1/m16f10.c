#include "c1chgen.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1lib.h"
#include "c1pf.h"
#include "c1res.h"
/* Memory services of the title / character creation program: DPMI (INT 31h) wrappers for DOS memory
   blocks and extended memory blocks, and the checked heap allocator mem_alloc / mem_free that every
   other module uses. Main entry points: mem_alloc, mem_free, mem_fatal_error. */
#include "vmode.h"
#define g_vmode_rows (g_vmode.rows)
#include <i86.h>
#include <dos.h>
#include <malloc.h>
#include <stdlib.h>
#include <string.h>

/* Allocates `size` bytes of DOS (conventional) memory through DPMI 0100h. On success returns the linear
   address, stores the real-mode address (segment:0, as a far pointer value) in *seg and the protected-mode
   selector in *sel; returns 0 on failure. */
int pf_dosmem_alloc(int size, int *seg, short *sel) { union REGS in; volatile union REGS out; in.x.eax = 0x100; in.x.ebx = (size + 0x10) / 16; int386(0x31, &in, (union REGS *)&out); if (out.x.cflag & 1) return 0; *sel = out.x.edx; *seg = out.x.eax << 16; return out.x.eax << 4; }

/* Frees the DOS memory block with selector `sel` (DPMI 0101h). Returns 0 on success, -1 on failure. */
int pf_dosmem_free(int sel) { union REGS in; volatile union REGS out; in.x.eax = 0x101; in.w.dx = sel; int386(0x31, &in, (union REGS *)&out); return ((out.x.cflag & 1) == 0) - 1; }

extern unsigned char g_irq_installed, g_sys_flags; extern int g_res_load_hook, g_sys_idle_hook;
extern void FUN_0001da6c(int);
/* Frees the DOS memory block with real-mode segment `seg` (_dos_freemem). */
void pf_dosmem_free_seg(unsigned short seg) { _dos_freemem(seg); }

struct res_group { int file, loaded_count, entry_count; void *entries; };
extern int g_res_group_count; extern struct res_group *g_res_groups;
extern void lib_unused_0001df13(int), sys_wait_ticks(int, int), lib_unused_0001df73(void), pf_dos_print(char *), FUN_0001cbf0(int);
#pragma aux FUN_0001cbf0 aborts;
extern int lib_int386(int, union REGS *, union REGS *);
/* Returns the linear base address of the protected-mode selector `sel` (DPMI 0006h). */
char *pf_selector_base(unsigned short sel) { union REGS regs; regs.w.bx = sel; regs.w.ax = 6; int386(0x31, &regs, &regs); return (char *)((regs.x.ecx << 16) + regs.w.dx); }

struct gfx_row_rec { char b[0x18]; };
extern struct gfx_row_rec g_clip_rec_stack[]; extern int g_clip_rec_depth;
extern void FUN_0001da18(void), FUN_0001da1a(void), pf_drive_set(int);
extern int gfx_draw_image_mono_clip(int, int, int, unsigned char *, int, struct gfx_row_rec *), FUN_0001da48(int, unsigned *), FUN_0001d991(int), FUN_0001d9a6(char *);
extern unsigned char *res_get(int, int); extern char *pf_selector_base(unsigned short);
/* Allocates `size` bytes of DOS memory (_dos_allocmem; 0 if size does not fit 64K paragraphs or on
   failure). Returns the linear address; the block starts with a 6-byte header: the selector (word) and
   a zero int. */
char *pf_dosmem_alloc_hdr(int size) { unsigned sel; char *blk; size = (size + 15) / 16; if (size > 0xffff) return 0; if (_dos_allocmem(size, (unsigned short *)&sel)) return 0; blk = pf_selector_base(sel); *(short *)blk = sel; *(int *)(blk + 2) = 0; return blk; }

extern int lib_int386(int, union REGS *, union REGS *);
/* Frees the extended memory block with DPMI handle `handle` (DPMI 0502h). Returns 1 on error, else 0. */
int pf_dpmi_block_free(int handle) { volatile union REGS regs; regs.w.si = handle >> 16; regs.w.di = handle; regs.w.ax = 0x502; int386(0x31, (union REGS *)&regs, (union REGS *)&regs); return (regs.x.cflag & 1) != 0; }

extern int lib_int386(int, union REGS *, union REGS *);
/* Allocates `size` bytes of extended memory (DPMI 0501h). Returns the linear address, or 0 on error.
   The block starts with a 6-byte header: a zero word and the DPMI handle (int). */
char *pf_dpmi_block_alloc(int size)
{
    union REGS regs; char *blk;
    regs.w.bx = size >> 16;
    regs.w.cx = size;
    regs.w.ax = 0x501;
    int386(0x31, &regs, &regs);
    if (regs.x.cflag & 1) return 0;
    blk = (char *)((regs.x.ebx << 16) + regs.w.cx);
    *(short *)blk = 0;
    *(int *)(blk + 2) = (regs.x.esi << 16) + regs.w.di;
    return blk;
}

extern int lib_int386(int, union REGS *, union REGS *);
/* Returns the size in bytes of the largest free DOS memory block: DPMI 0100h with a request of 0xffff
   paragraphs fails and reports the largest available block in BX (0 if the call unexpectedly succeeds). */
int pf_dosmem_largest(void) { volatile union REGS in, out; in.x.eax = 0x100; in.x.ebx = 0xffff; int386(0x31, (union REGS *)&in, (union REGS *)&out); if (out.x.cflag & 1) return out.x.ebx << 4; return 0; }

extern unsigned char *res_get(int, int); extern void pf_video_blit_shaded(int, int, int, unsigned char *, int), sys_idle(void);
extern int lib_int386(int, union REGS *, union REGS *), FUN_0001cec8(int, union REGS *, union REGS *, struct SREGS *);
/* Returns the largest free block of extended memory in bytes (DPMI 0500h, first word of the
   free-memory information record). */
int pf_dpmi_free_bytes(void) { struct SREGS sregs; union REGS regs; int info[12]; regs.x.eax = 0x500; memset(&sregs, 0, sizeof(sregs)); sregs.es = FP_SEG(info); regs.x.edi = FP_OFF(info); int386x(0x31, &regs, &regs, &sregs); return info[0]; }

/* Out-of-memory abort: restores the text mode, prints "Terminal Error: Trouble in memory management.",
   resets the mouse, restores the interrupt vectors and exits with code 10. Does not return. */
extern void mouse_reset(void);
void mem_fatal_error(void) { gfx_set_mode(0xff); pf_dos_print("Terminal Error: Trouble in memory management.\n\r"); mouse_reset(); irq_restore(); sys_exit(10); }

extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[]; 
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* Returns the size of the largest free heap block (C runtime _memmax). */
int mem_max_block(void) { return _memmax(); }

/* Allocates `size` bytes from the heap behind a 10-byte header (the magic word 0x12345678 at offset 6
   marks the block as allocated; mem_free checks it). Returns the address behind the header. When malloc
   fails, memory is made available step by step and the allocation retried: first evict the least
   recently used resource (as often as that helps), then unlock all resources but the font, then reload
   the UI font, and finally abort through mem_fatal_error. */
extern char *FUN_0001dac9(int); extern int res_evict_lru(int); extern void res_unlock_all_but_font(void), res_reload_ui_font(void), mem_fatal_error(void);
void *mem_alloc(int size) { unsigned char stage = 0; char *blk = 0; for (; !blk; ) { blk = malloc(size + 10); if (blk) continue; if (res_evict_lru(1)) continue; switch (stage) { case 0: res_unlock_all_but_font(); ++stage; break; case 1: res_reload_ui_font(); ++stage; break; case 2: mem_fatal_error(); break; } } *(int *)(blk + 6) = 0x12345678; return blk + 10; }

/* Checked free for blocks from mem_alloc (`ptr` is the address behind the header). Refuses a NULL
   pointer with the message box "Memory Warning: Attempt to free NULL pointer", a block that was already
   freed (marker 0xabcdef98) with the fatal error "Attempt to free dealloc ptr." and a block without the
   allocation marker with "Attempt to free unalloc ptr."; otherwise marks the header as freed and frees it.
   NOTE (original behaviour): the NULL test looks at ptr - 10, so it can never trigger for ptr == 0
   (the header address is then non-zero). */
extern void ui_msgbox(char *, int), FUN_0001db4b(void *);
void mem_free(int ptr) { char *hdr = (char *)ptr - 10; if (!hdr) { ui_msgbox("Memory Warning: Attempt to free NULL pointer", 0); return; } if (*(int *)(hdr + 6) == 0xabcdef98) sys_fatal("Attempt to free dealloc ptr."); else { if (*(int *)(hdr + 6) != 0x12345678) { sys_fatal("Attempt to free unalloc ptr."); return; } *(int *)(hdr + 6) = 0xabcdef98; free(hdr); } }
