/* @fragment CODE1:m16f10:1 */
#include "c1chgen.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1lib.h"
#include "c1pf.h"
#include "c1pfdos.h"
#include "c1res.h"
/* Memory services of the title / character creation program: DPMI (INT 31h) wrappers for DOS memory
   blocks and extended memory blocks, and the checked heap allocator pf_mem_alloc / pf_mem_free that every
   other module uses. Main entry points: pf_mem_alloc, pf_mem_free, pf_mem_fatal_error. */
#include "vmode.h"
#define g_vmode_rows (g_vmode.rows)
#include <i86.h>
#include <dos.h>
#include <malloc.h>
/* @modular CODE2 */
/* @fragment CODE2:m40d80:2 */
#include "c2eng.h"
#include "c2gfx.h"
#include "c2lib.h"
#include "c2pf.h"
#include "c2pfdos.h"
#include "c2res.h"
/* Memory services: DOS memory blocks and linear-address queries through DPMI (int 31h), and the game's checked
   heap (pf_mem_alloc / pf_mem_free: every block carries a 10-byte header with a magic word; running out of memory frees
   caches step by step before giving up).  Entry points: pf_mem_alloc, pf_mem_free, pf_dosmem_alloc / pf_dosmem_free,
   pf_dpmi_free_bytes, pf_mem_largest. */
#include <dos.h>
#include <malloc.h>
/* @fragment CODE1:m16f10:2 CODE2:m40d80:3 */
#include <stdlib.h>
/* @fragment CODE1:m16f10:3 */
#include <string.h>

/* Allocates `size` bytes of DOS (conventional) memory through DPMI 0100h. On success returns the linear
   address, stores the real-mode address (segment:0, as a far pointer value) in *seg and the protected-mode
   selector in *sel; returns 0 on failure. */
void *pf_dosmem_alloc(int size, int *seg, unsigned short *sel) { union REGS in, out; in.x.eax = 0x100; in.x.ebx = (size + 0x10) / 16; int386(0x31, &in, &out); if (out.x.cflag & 1) return 0; *sel = out.x.edx; *seg = out.x.eax << 16; return (void *)(out.x.eax << 4); }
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
void *pf_dosmem_alloc(int size, int *seg, unsigned short *sel)
{
    union REGS request, reply;
    request.x.ebx = (size + 16) / 16;
    request.x.eax = 0x100;
    int386(0x31, &request, &reply);
    if (reply.x.cflag & 1) return 0;
    *sel = reply.w.dx;
    *seg = reply.x.eax << 16;
    return (void *)(reply.x.eax << 4);
}
/* @fragment CODE1:m16f10:4 */

/* Frees the DOS memory block with selector `sel` (DPMI 0101h). Returns 0 on success, -1 on failure. */
int pf_dosmem_free(int sel) { union REGS in, out; in.x.eax = 0x101; in.w.dx = sel; int386(0x31, &in, &out); return ((out.x.cflag & 1) == 0) - 1; }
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

/* Frees the DOS memory block with real-mode segment `seg` (_dos_freemem). */
int pf_dosmem_free_seg(unsigned short seg) { return _dos_freemem(seg); }
/* @fragment CODE2:m40d80:6 */

/* Frees the DOS memory block with real-mode segment segment (DOS function 49h through the library). */
int pf_dosmem_free_seg(unsigned short segment) { return _dos_freemem(segment); }
/* @fragment CODE1:m16f10:6 */

extern void pf_dos_print(char *);
/* Returns the linear base address of the protected-mode selector `sel` (DPMI 0006h). */
char *pf_selector_base(unsigned short sel) { union REGS regs; regs.w.bx = sel; regs.w.ax = 6; int386(0x31, &regs, &regs); return (char *)((regs.x.ecx << 16) + regs.w.dx); }
/* @fragment CODE2:m40d80:7 */

/* Returns the linear base address of selector sel (DPMI 0006h). */
char *pf_selector_base(unsigned short sel)
{
    union REGS regs;
    regs.w.bx = sel;
    regs.w.ax = 6;
    int386(0x31, &regs, &regs);
    return (char *)((regs.x.ecx << 16) + regs.w.dx);
}
/* @fragment CODE1:m16f10:7 */

/* Allocates `size` bytes of DOS memory (_dos_allocmem; 0 if size does not fit 64K paragraphs or on
   failure). Returns the linear address; the block starts with a 6-byte header: the selector (word) and
   a zero int. */
char *pf_dosmem_alloc_hdr(int size) { unsigned sel; char *blk; size = (size + 15) / 16; if (size > 0xffff) return 0; if (_dos_allocmem(size, (void *)&sel)) return 0; blk = pf_selector_base(sel); *(short *)blk = sel; *(int *)(blk + 2) = 0; return blk; }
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
        if (_dos_allocmem(bytes, (void *)&segment)) return 0;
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

/* Frees the extended memory block with DPMI handle `handle` (DPMI 0502h). Returns 1 on error, else 0. */
int pf_dpmi_block_free(int handle) { union REGS regs; regs.w.si = handle >> 16; regs.w.di = handle; regs.w.ax = 0x502; int386(0x31, &regs, &regs); return (regs.x.cflag & 1) != 0; }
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

/* Returns the size in bytes of the largest free DOS memory block: DPMI 0100h with a request of 0xffff
   paragraphs fails and reports the largest available block in BX (0 if the call unexpectedly succeeds). */
int pf_dosmem_largest(void) { union REGS in, out; in.x.eax = 0x100; in.x.ebx = 0xffff; int386(0x31, &in, &out); if (out.x.cflag & 1) return out.x.ebx << 4; return 0; }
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

/* Returns the largest free block of extended memory in bytes (DPMI 0500h, first word of the
   free-memory information record). */
unsigned pf_dpmi_free_bytes(void) { struct SREGS sregs; union REGS regs; unsigned info[12]; regs.x.eax = 0x500; memset(&sregs, 0, sizeof(sregs)); sregs.es = FP_SEG(info); regs.x.edi = FP_OFF(info); int386x(0x31, &regs, &regs, &sregs); return info[0]; }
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
    regs.x.edi = FP_OFF((void __far *)info);
    int386x(0x31, &regs, &regs, &sregs);
    return info[0];
}
/* @modular CODE1 CODE2 */
/* lane 5.M: the checked heap (pf_mem_alloc / pf_mem_free / pf_mem_fatal_error), platform-independent, is
   src/platform/common/heap.c; here the DPMI and DOS memory services and the C library's largest block */
/* @fragment CODE1:m16f10:13 */

/* Returns the size of the largest free heap block (C runtime _memmax). */
unsigned pf_mem_largest(void) { return _memmax(); }
/* @fragment CODE2:m40d80:14 */

/* Returns the size of the largest free block of the C heap (tail call into the library's _memmax). */
unsigned pf_mem_largest(void) { return _memmax(); }
