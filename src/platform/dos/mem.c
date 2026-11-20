/* @fragment CODE1:m16f10:1 */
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
/* @modular CODE2 */
#include "farproc.h"
/* @fragment CODE2:m40d80:2 */
#include "c2eng.h"
#include "c2gfx.h"
#include "c2lib.h"
#include "c2pf.h"
#include "c2res.h"
/* Memory services: DOS memory blocks and linear-address queries through DPMI (int 31h), and the game's checked
   heap (mem_alloc / mem_free: every block carries a 10-byte header with a magic word; running out of memory frees
   caches step by step before giving up).  Entry points: mem_alloc, mem_free, pf_dosmem_alloc / pf_dosmem_free,
   pf_dpmi_free_bytes, mem_max_block. */
#include <dos.h>
/* @fragment CODE1:m16f10:2 CODE2:m40d80:3 */
#include <stdlib.h>
/* @fragment CODE1:m16f10:3 */
#include <string.h>

/* Allocates `size` bytes of DOS (conventional) memory through DPMI 0100h. On success returns the linear
   address, stores the real-mode address (segment:0, as a far pointer value) in *seg and the protected-mode
   selector in *sel; returns 0 on failure. */
int pf_dosmem_alloc(int size, int *seg, short *sel) { union REGS in; volatile union REGS out; in.x.eax = 0x100; in.x.ebx = (size + 0x10) / 16; int386(0x31, &in, (union REGS *)&out); if (out.x.cflag & 1) return 0; *sel = out.x.edx; *seg = out.x.eax << 16; return out.x.eax << 4; }
/* @fragment CODE2:m40d80:4 */

/* heap block header (bytes before the pointer handed out) */
#define MEM_HEADER_SIZE      10
#define MEM_MAGIC_OFFSET     6
#define MEM_MAGIC_ALLOCATED  0x12345678
#define MEM_MAGIC_FREED      0xabcdef98

#include <i86.h>
/* Allocates size bytes of DOS (conventional) memory (DPMI 0100h, in paragraphs, rounded up with one spare).  Stores
   the block's selector in *sel and the real-mode segment in the high word of *seg; returns the linear address of the
   block, or 0 on failure. */
int pf_dosmem_alloc(int size, int *seg, unsigned short *sel)
{
    union REGS request, reply;
    request.x.ebx = (size + 16) / 16;
    request.x.eax = 0x100;
    int386(0x31, &request, &reply);
    if (reply.x.cflag & 1) return 0;
    *sel = reply.w.dx;
    *seg = reply.x.eax << 16;
    return reply.x.eax << 4;
}
/* @fragment CODE1:m16f10:4 */

/* Frees the DOS memory block with selector `sel` (DPMI 0101h). Returns 0 on success, -1 on failure. */
int pf_dosmem_free(int sel) { union REGS in; volatile union REGS out; in.x.eax = 0x101; in.w.dx = sel; int386(0x31, &in, (union REGS *)&out); return ((out.x.cflag & 1) == 0) - 1; }
/* @fragment CODE2:m40d80:5 */

/* Frees the DOS memory block with selector sel (DPMI 0101h); returns 0 on success, -1 on error. */
int pf_dosmem_free(int sel)
{
    union REGS request, reply;
    request.w.dx = sel;
    request.x.eax = 0x101;
    int386(0x31, &request, &reply);
    return ((reply.x.cflag & 1) == 0) - 1;
}
/* @fragment CODE1:m16f10:5 */

extern unsigned char g_irq_installed, g_sys_flags; extern int g_res_load_hook, g_sys_idle_hook;
extern void FUN_0001da6c(int);
/* Frees the DOS memory block with real-mode segment `seg` (_dos_freemem). */
void pf_dosmem_free_seg(unsigned short seg) { _dos_freemem(seg); }
/* @fragment CODE2:m40d80:6 */

/* Frees the DOS memory block with real-mode segment segment (DOS function 49h through the library). */
int pf_dosmem_free_seg(unsigned short segment) { return _dos_freemem(segment); }
/* @fragment CODE1:m16f10:6 */

struct res_group { int file, loaded_count, entry_count; void *entries; };
extern int g_res_group_count; extern struct res_group *g_res_groups;
extern void lib_unused_0001df13(int), sys_wait_ticks(int, int), lib_unused_0001df73(void), pf_dos_print(char *), FUN_0001cbf0(int);
#pragma aux FUN_0001cbf0 aborts;
extern int lib_int386(int, union REGS *, union REGS *);
/* Returns the linear base address of the protected-mode selector `sel` (DPMI 0006h). */
char *pf_selector_base(unsigned short sel) { union REGS regs; regs.w.bx = sel; regs.w.ax = 6; int386(0x31, &regs, &regs); return (char *)((regs.x.ecx << 16) + regs.w.dx); }
/* @fragment CODE2:m40d80:7 */

/* Returns the linear base address of selector sel (DPMI 0006h). */
int pf_selector_base(int sel)
{
    union REGS regs;
    regs.w.bx = sel;
    regs.w.ax = 6;
    int386(0x31, &regs, &regs);
    return (regs.x.ecx << 16) + regs.w.dx;
}
/* @fragment CODE1:m16f10:7 */

struct gfx_row_rec { char b[0x18]; };
extern struct gfx_row_rec g_clip_rec_stack[]; extern int g_clip_rec_depth;
extern void FUN_0001da18(void), FUN_0001da1a(void), pf_drive_set(int);
extern int gfx_draw_image_mono_clip(int, int, int, unsigned char *, int, struct gfx_row_rec *), FUN_0001da48(int, unsigned *), FUN_0001d991(int), FUN_0001d9a6(char *);
extern unsigned char *res_get(int, int); extern char *pf_selector_base(unsigned short);
/* Allocates `size` bytes of DOS memory (_dos_allocmem; 0 if size does not fit 64K paragraphs or on
   failure). Returns the linear address; the block starts with a 6-byte header: the selector (word) and
   a zero int. */
char *pf_dosmem_alloc_hdr(int size) { unsigned sel; char *blk; size = (size + 15) / 16; if (size > 0xffff) return 0; if (_dos_allocmem(size, (unsigned short *)&sel)) return 0; blk = pf_selector_base(sel); *(short *)blk = sel; *(int *)(blk + 2) = 0; return blk; }
/* @fragment CODE2:m40d80:8 */

/* Allocates bytes of DOS memory (rounded up to paragraphs; the parameter is reused for the paragraph count) and
   returns its linear address, or 0 when the size exceeds 0xffff paragraphs or DOS has no room.  The first 6 bytes
   of the block are a header: the segment (short) and a zero dword. */
char *pf_dosmem_alloc_hdr(int bytes)
{
    union REGS regs; unsigned segment; char *block;
    bytes = (bytes + 15) / 16;
    if (bytes > 0xffff) block = 0;
    else {
        if (_dos_allocmem(bytes, (unsigned short *)&segment)) return 0;
        regs.w.bx = segment;
        regs.w.ax = 6;
        int386(0x31, &regs, &regs);
        block = (char *)((regs.x.ecx << 16) + regs.w.dx);
        *(short *)block = segment;
        *(int *)(block + 2) = 0;
    }
    return block;
}
/* @fragment CODE1:m16f10:8 */

extern int lib_int386(int, union REGS *, union REGS *);
/* Frees the extended memory block with DPMI handle `handle` (DPMI 0502h). Returns 1 on error, else 0. */
int pf_dpmi_block_free(int handle) { volatile union REGS regs; regs.w.si = handle >> 16; regs.w.di = handle; regs.w.ax = 0x502; int386(0x31, (union REGS *)&regs, (union REGS *)&regs); return (regs.x.cflag & 1) != 0; }
/* @fragment CODE2:m40d80:9 */

/* Frees a DPMI memory block (function 0502h) given its 32-bit handle (high word in si, low word in di); returns
   nonzero on error. */
int pf_dpmi_block_free(int handle)
{
    union REGS regs;
    regs.w.si = handle >> 16;
    regs.w.di = handle;
    regs.w.ax = 0x502;
    int386(0x31, &regs, &regs);
    return (regs.x.cflag & 1) != 0;
}
/* @fragment CODE1:m16f10:9 */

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
/* @fragment CODE2:m40d80:10 */

/* Allocates a DPMI memory block of size bytes (function 0501h) and returns its linear address, or 0 on failure.
   The first 6 bytes of the block are a header: a zero word and the DPMI handle (dword) for pf_dpmi_block_free. */
char *pf_dpmi_block_alloc(int size)
{
    union REGS regs; char *block; int handle;
    regs.w.bx = size >> 16;
    regs.w.cx = size;
    regs.w.ax = 0x501;
    int386(0x31, &regs, &regs);
    if (regs.x.cflag & 1) return 0;
    block = (char *)((regs.x.ebx << 16) + regs.w.cx);
    *(short *)block = 0;
    handle = regs.x.esi << 16;
    *(int *)(block + 2) = handle + regs.w.di;
    return block;
}
/* @fragment CODE1:m16f10:10 */

extern int lib_int386(int, union REGS *, union REGS *);
/* Returns the size in bytes of the largest free DOS memory block: DPMI 0100h with a request of 0xffff
   paragraphs fails and reports the largest available block in BX (0 if the call unexpectedly succeeds). */
int pf_dosmem_largest(void) { volatile union REGS in, out; in.x.eax = 0x100; in.x.ebx = 0xffff; int386(0x31, (union REGS *)&in, (union REGS *)&out); if (out.x.cflag & 1) return out.x.ebx << 4; return 0; }
/* @fragment CODE2:m40d80:11 */

/* Returns the size in bytes of the largest free block of DOS memory (DPMI 0100h asked for 0xffff paragraphs fails
   and reports the largest available block in bx); 0 if the call unexpectedly succeeds. */
int pf_dosmem_largest(void)
{
    union REGS request, reply;
    request.x.eax = 0x100;
    request.x.ebx = 0xffff;
    int386(0x31, &request, &reply);
    if (reply.x.cflag & 1) return reply.x.ebx << 4;
    return 0;
}
/* @fragment CODE1:m16f10:11 */

extern unsigned char *res_get(int, int); extern void pf_video_blit_shaded(int, int, int, unsigned char *, int), sys_idle(void);
extern int lib_int386(int, union REGS *, union REGS *), FUN_0001cec8(int, union REGS *, union REGS *, struct SREGS *);
/* Returns the largest free block of extended memory in bytes (DPMI 0500h, first word of the
   free-memory information record). */
int pf_dpmi_free_bytes(void) { struct SREGS sregs; union REGS regs; int info[12]; regs.x.eax = 0x500; memset(&sregs, 0, sizeof(sregs)); sregs.es = FP_SEG(info); regs.x.edi = FP_OFF(info); int386x(0x31, &regs, &regs, &sregs); return info[0]; }
/* @fragment CODE2:m40d80:12 */

#include <string.h>
/* Returns the size in bytes of the largest free block of extended memory (DPMI 0500h, "get free memory
   information": the first dword of the 48-byte result). */
unsigned pf_dpmi_free_bytes(void)
{
    unsigned info[12]; union REGS regs; struct SREGS sregs;
    regs.x.eax = 0x500;
    memset(&sregs, 0, sizeof sregs);
    sregs.es = FP_SEG((void __far *)info);
    regs.x.edi = (unsigned)info;
    int386x(0x31, &regs, &regs, &sregs);
    return info[0];
}
/* @modular CODE1 CODE2 */
/* step 3.13: the fatal paths ask for the text mode, the exit, the fatal message and the warning through the
   platform's host table (include/pf_host.h; the engine registers gfx_set_mode, sys_exit, sys_fatal, ui_msgbox) */
extern void pf_host_set_mode(int), pf_host_exit(int), pf_host_fatal(char *), pf_host_warn(char *, int);
/* @fragment CODE1:m16f10:12 */

/* Out-of-memory abort: restores the text mode, prints "Terminal Error: Trouble in memory management.",
   resets the mouse, restores the interrupt vectors and exits with code 10. Does not return. */
extern void mouse_reset(void);
void mem_fatal_error(void) { pf_host_set_mode(0xff); pf_dos_print("Terminal Error: Trouble in memory management.\n\r"); mouse_reset(); irq_restore(); pf_host_exit(10); }
/* @fragment CODE2:m40d80:13 */

/* Fatal heap error: restores text mode, prints "Terminal Error: Trouble in memory management.", resets the mouse
   driver, restores the interrupt vectors and exits with code 10. */
extern void gfx_set_mode(int); extern void pf_dos_print(const char *); extern void mouse_reset(void); extern void irq_restore(void); extern void sys_exit(int);

void mem_fatal_error(void)
{
    pf_host_set_mode(0xff);
    pf_dos_print("Terminal Error: Trouble in memory management.\n\r");
    mouse_reset();
    irq_restore();
    pf_host_exit(10);
}
/* @fragment CODE1:m16f10:13 */

extern unsigned char g_kbd_shift, g_kbd_space_flag; extern char g_cwd[]; 
extern int FUN_0001daa6(void), pf_drive_get(void), FUN_0001d23a(int, int); extern void FUN_0001d9ca(int), pf_video_scroll_cols(int), FUN_0001d906(char *, int), FUN_0001d8d0(int *), FUN_0001d8e8(int, int *), pf_video_scroll_rows(int, int);
/* Returns the size of the largest free heap block (C runtime _memmax). */
int mem_max_block(void) { return _memmax(); }
/* @fragment CODE2:m40d80:14 */

/* Returns the size of the largest free block of the C heap (tail call into the library's _memmax). */
extern unsigned _memmax(void);
unsigned mem_max_block(void) { return _memmax(); }
/* @fragment CODE1:m16f10:14 */

/* Allocates `size` bytes from the heap behind a 10-byte header (the magic word 0x12345678 at offset 6
   marks the block as allocated; mem_free checks it). Returns the address behind the header. When malloc
   fails, memory is made available step by step and the allocation retried through the reclaim hook that the
   resource cache registers (g_mem_reclaim, src/res/reclaim.c): it evicts the least recently used resource (as
   often as that helps: it returns nonzero), else does the step of the current stage (0: unlock all resources but
   the font, 1: reload the UI font) and returns 0, which advances the stage; at stage 2 the allocation aborts
   through mem_fatal_error. Without a hook the stages advance with nothing released. */
extern char *FUN_0001dac9(int); extern int (*g_mem_reclaim)(int); extern void mem_fatal_error(void);
void *mem_alloc(int size) { unsigned char stage = 0; char *blk = 0; for (; !blk; ) { blk = malloc(size + 10); if (blk) continue; if (g_mem_reclaim && g_mem_reclaim(stage)) continue; if (stage == 2) mem_fatal_error(); else ++stage; } *(int *)(blk + 6) = 0x12345678; return blk + 10; }
/* @fragment CODE2:m40d80:15 */

/* Allocates size bytes behind a 10-byte header (the magic word MEM_MAGIC_ALLOCATED at +6) and returns the pointer
   past the header.  When malloc fails the caches are released step by step and the allocation retried, through the
   reclaim hook that the resource cache registers (g_mem_reclaim, src/res/reclaim.c): it releases the least recently
   used resource as long as that finds one (it returns nonzero); when none is left it does the step of the current
   stage (0: unlock all locked resources but the font, 1: release every resource) and returns 0, which advances the
   stage; the failure at stage 2 is fatal (mem_fatal_error).  Without a hook the stages advance with nothing released. */
extern int (*g_mem_reclaim)(int); extern void mem_fatal_error(void);
void *mem_alloc(int size)
{
    char *block; unsigned char stage = 0;
    do {
        block = malloc(size + MEM_HEADER_SIZE);
        if (block == 0 && (g_mem_reclaim == 0 || g_mem_reclaim(stage) == 0)) {
            if (stage == 2) mem_fatal_error();
            else stage++;
        }
    } while (block == 0);
    *(int *)(block + MEM_MAGIC_OFFSET) = MEM_MAGIC_ALLOCATED;
    return block + MEM_HEADER_SIZE;
}
/* @fragment CODE1:m16f10:15 */

/* Checked free for blocks from mem_alloc (`ptr` is the address behind the header). Refuses a NULL
   pointer with the message box "Memory Warning: Attempt to free NULL pointer", a block that was already
   freed (marker 0xabcdef98) with the fatal error "Attempt to free dealloc ptr." and a block without the
   allocation marker with "Attempt to free unalloc ptr."; otherwise marks the header as freed and frees it.
   NOTE (original behaviour): the NULL test looks at ptr - 10, so it can never trigger for ptr == 0
   (the header address is then non-zero). */
extern void ui_msgbox(char *, int), FUN_0001db4b(void *);
void mem_free(int ptr) { char *hdr = (char *)ptr - 10; if (!hdr) { pf_host_warn("Memory Warning: Attempt to free NULL pointer", 0); return; } if (*(int *)(hdr + 6) == 0xabcdef98) pf_host_fatal("Attempt to free dealloc ptr."); else { if (*(int *)(hdr + 6) != 0x12345678) { pf_host_fatal("Attempt to free unalloc ptr."); return; } *(int *)(hdr + 6) = 0xabcdef98; free(hdr); } }
/* @fragment CODE2:m40d80:16 */

/* Frees a block from mem_alloc, checking the header magic word: a double free ("Attempt to free dealloc ptr.") or a
   pointer that was never allocated here ("Attempt to free unalloc ptr.") is a fatal error; a freed block gets
   MEM_MAGIC_FREED.
   NOTE (original behaviour): the NULL test is made on the header address (p - 10), so mem_free(0) is not caught
   by the "Attempt to free NULL pointer" warning and goes on to read memory below address 0. */
extern void ui_msgbox(char *, char *), sys_fatal(char *);
void mem_free(void *block)
{
    char *header = (char *)block - MEM_HEADER_SIZE;
    if (header == 0) { pf_host_warn("Memory Warning: Attempt to free NULL pointer", (int)header); return; }
    if (*(int *)(header + MEM_MAGIC_OFFSET) == MEM_MAGIC_FREED) { pf_host_fatal("Attempt to free dealloc ptr."); return; }
    if (*(int *)(header + MEM_MAGIC_OFFSET) != MEM_MAGIC_ALLOCATED) { pf_host_fatal("Attempt to free unalloc ptr."); return; }
    *(int *)(header + MEM_MAGIC_OFFSET) = MEM_MAGIC_FREED;
    free(header);
}
