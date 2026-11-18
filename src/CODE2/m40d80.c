#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
char g_cwd_saved[81];
unsigned char g_dos_find_buf[43];
/* BSS end */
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
#include <stdlib.h>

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

/* Frees the DOS memory block with selector sel (DPMI 0101h); returns 0 on success, -1 on error. */
int pf_dosmem_free(int sel)
{
    union REGS request, reply;
    request.w.dx = sel;
    request.x.eax = 0x101;
    int386(0x31, &request, &reply);
    return ((reply.x.cflag & 1) == 0) - 1;
}

/* Frees the DOS memory block with real-mode segment segment (DOS function 49h through the library). */
int pf_dosmem_free_seg(unsigned short segment) { return _dos_freemem(segment); }

/* Returns the linear base address of selector sel (DPMI 0006h). */
int pf_selector_base(int sel)
{
    union REGS regs;
    regs.w.bx = sel;
    regs.w.ax = 6;
    int386(0x31, &regs, &regs);
    return (regs.x.ecx << 16) + regs.w.dx;
}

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

/* Fatal heap error: restores text mode, prints "Terminal Error: Trouble in memory management.", resets the mouse
   driver, restores the interrupt vectors and exits with code 10. */
extern void gfx_set_mode(int); extern void pf_dos_print(const char *); extern void mouse_reset(void); extern void irq_restore(void); extern void sys_exit(int);

void mem_fatal_error(void)
{
    gfx_set_mode(0xff);
    pf_dos_print("Terminal Error: Trouble in memory management.\n\r");
    mouse_reset();
    irq_restore();
    sys_exit(10);
}

/* Returns the size of the largest free block of the C heap (tail call into the library's _memmax). */
extern unsigned _memmax(void);
unsigned mem_max_block(void) { return _memmax(); }

/* Allocates size bytes behind a 10-byte header (the magic word MEM_MAGIC_ALLOCATED at +6) and returns the pointer
   past the header.  When malloc fails the caches are released step by step and the allocation retried: first the
   least recently used resource (res_evict_lru) as long as that finds one; when none is left, in turn all locked
   resources but the font are unlocked, then every resource is released, and the third failure is fatal
   (mem_fatal_error). */
extern int res_evict_lru(int); extern void res_unlock_all_but_font(void), res_release_all(void), mem_fatal_error(void);
void *mem_alloc(int size)
{
    char *block; unsigned char stage = 0;
    do {
        block = malloc(size + MEM_HEADER_SIZE);
        if (block == 0 && res_evict_lru(1) == 0) {
            switch (stage) {
            case 0: res_unlock_all_but_font(); stage++; break;
            case 1: res_release_all(); stage++; break;
            case 2: mem_fatal_error(); break;
            }
        }
    } while (block == 0);
    *(int *)(block + MEM_MAGIC_OFFSET) = MEM_MAGIC_ALLOCATED;
    return block + MEM_HEADER_SIZE;
}

/* Frees a block from mem_alloc, checking the header magic word: a double free ("Attempt to free dealloc ptr.") or a
   pointer that was never allocated here ("Attempt to free unalloc ptr.") is a fatal error; a freed block gets
   MEM_MAGIC_FREED.
   NOTE (original behaviour): the NULL test is made on the header address (p - 10), so mem_free(0) is not caught
   by the "Attempt to free NULL pointer" warning and goes on to read memory below address 0. */
extern void ui_msgbox(char *, char *), sys_fatal(char *);
void mem_free(void *block)
{
    char *header = (char *)block - MEM_HEADER_SIZE;
    if (header == 0) { ui_msgbox("Memory Warning: Attempt to free NULL pointer", header); return; }
    if (*(int *)(header + MEM_MAGIC_OFFSET) == MEM_MAGIC_FREED) { sys_fatal("Attempt to free dealloc ptr."); return; }
    if (*(int *)(header + MEM_MAGIC_OFFSET) != MEM_MAGIC_ALLOCATED) { sys_fatal("Attempt to free unalloc ptr."); return; }
    *(int *)(header + MEM_MAGIC_OFFSET) = MEM_MAGIC_FREED;
    free(header);
}

/* The error code stored by sys_critical_error_handler; no module reads it. */
unsigned g_dos_error_code = 0;
