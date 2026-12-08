/* @modular CODE1 */
/* The checked heap of both programs (phase 5, lane 5.M; docs/refactor/native-inventory.md section 7 item 2):
   pf_mem_alloc / pf_mem_free put a 10-byte header with a magic word in front of every block and check it on the way
   back; pf_mem_fatal_error ends the program when memory stays short.  The lower service is the C library's heap
   (malloc / free: Watcom's on DOS, the host's elsewhere - the SDL program gives each program run its own,
   src/platform/sdl/prog.c) and the interface functions the fatal path calls (include/pf_mem.h).  Platform-independent:
   linked by the DOS backend and by the direct one (src/platform/native).  The functions are fragments of the original
   module of the DOS backend's mem.c (CODE.1 m16f10, CODE.2 m40d80), moved here unchanged (gate b4: equivalent). */
#include "c1pf.h"
#include <stdlib.h>
extern void pf_dos_print(char *);
/* @modular CODE2 */
#include "c2pf.h"
#include <stdlib.h>
/* heap block header (bytes before the pointer handed out) */
#define MEM_HEADER_SIZE      10
#define MEM_MAGIC_OFFSET     6
#define MEM_MAGIC_ALLOCATED  0x12345678
#define MEM_MAGIC_FREED      0xabcdef98
/* @modular CODE1 CODE2 */
#include "fixes.h"
/* step 3.13: the fatal paths ask for the text mode, the exit, the fatal message and the warning through the
   platform's host table (include/pf_host.h; the engine registers gfx_set_mode, sys_exit, sys_fatal, ui_msgbox) */
extern void pf_host_set_mode(int), pf_host_exit(int), pf_host_fatal(char *), pf_host_warn(char *, int);
/* @fragment CODE1:m16f10:12 */

/* Out-of-memory abort: restores the text mode, prints "Terminal Error: Trouble in memory management.",
   resets the mouse, restores the interrupt vectors and exits with code 10. Does not return. */
void pf_mem_fatal_error(void) { pf_host_set_mode(0xff); pf_dos_print("Terminal Error: Trouble in memory management.\n\r"); pf_mouse_reset(); pf_irq_uninstall(); pf_host_exit(10); }
/* @fragment CODE2:m40d80:13 */

/* Fatal heap error: restores text mode, prints "Terminal Error: Trouble in memory management.", resets the mouse
   driver, restores the interrupt vectors and exits with code 10. */
void pf_mem_fatal_error(void)
{
    pf_host_set_mode(0xff);
    pf_dos_print("Terminal Error: Trouble in memory management.\n\r");
    pf_mouse_reset();
    pf_irq_uninstall();
    pf_host_exit(10);
}
/* @fragment CODE1:m16f10:14 */

/* Allocates `size` bytes from the heap behind a 10-byte header (the magic word 0x12345678 at offset 6
   marks the block as allocated; pf_mem_free checks it). Returns the address behind the header. When malloc
   fails, memory is made available step by step and the allocation retried through the reclaim hook that the
   resource cache registers (g_mem_reclaim, src/res/reclaim.c): it evicts the least recently used resource (as
   often as that helps: it returns nonzero), else does the step of the current stage (0: unlock all resources but
   the font, 1: reload the UI font) and returns 0, which advances the stage; at stage 2 the allocation aborts
   through pf_mem_fatal_error. Without a hook the stages advance with nothing released. */
extern int (*g_mem_reclaim)(int);
void *pf_mem_alloc(int size) { unsigned char stage = 0; char *blk = 0; for (; !blk; ) { blk = malloc(size + 10); if (blk) continue; if (g_mem_reclaim && g_mem_reclaim(stage)) continue; if (stage == 2) pf_mem_fatal_error(); else ++stage; } *(int *)(blk + 6) = 0x12345678; return blk + 10; }
/* @fragment CODE2:m40d80:15 */

/* Allocates size bytes behind a 10-byte header (the magic word MEM_MAGIC_ALLOCATED at +6) and returns the pointer
   past the header.  When malloc fails the caches are released step by step and the allocation retried, through the
   reclaim hook that the resource cache registers (g_mem_reclaim, src/res/reclaim.c): it releases the least recently
   used resource as long as that finds one (it returns nonzero); when none is left it does the step of the current
   stage (0: unlock all locked resources but the font, 1: release every resource) and returns 0, which advances the
   stage; the failure at stage 2 is fatal (pf_mem_fatal_error).  Without a hook the stages advance with nothing released. */
extern int (*g_mem_reclaim)(int);
void *pf_mem_alloc(int size)
{
    char *block; unsigned char stage = 0;
    do {
        block = malloc(size + MEM_HEADER_SIZE);
        if (block == 0 && (g_mem_reclaim == 0 || g_mem_reclaim(stage) == 0)) {
            if (stage == 2) pf_mem_fatal_error();
            else stage++;
        }
    } while (block == 0);
    *(int *)(block + MEM_MAGIC_OFFSET) = MEM_MAGIC_ALLOCATED;
    return block + MEM_HEADER_SIZE;
}
/* @fragment CODE1:m16f10:15 */

/* Checked free for blocks from pf_mem_alloc (`ptr` is the address behind the header). Refuses a NULL
   pointer with the message box "Memory Warning: Attempt to free NULL pointer", a block that was already
   freed (marker 0xabcdef98) with the fatal error "Attempt to free dealloc ptr." and a block without the
   allocation marker with "Attempt to free unalloc ptr."; otherwise marks the header as freed and frees it.
   NOTE (original behaviour): the NULL test looks at ptr - 10, so it can never trigger for ptr == 0
   (the header address is then non-zero). */
#if FIX_B099
/* FIX_B099 (docs/fixes.md): the NULL test on the pointer itself */
void pf_mem_free(void *ptr) { char *hdr = (char *)ptr - 10; if (!ptr) { pf_host_warn("Memory Warning: Attempt to free NULL pointer", 0); return; } if (*(int *)(hdr + 6) == 0xabcdef98) pf_host_fatal("Attempt to free dealloc ptr."); else { if (*(int *)(hdr + 6) != 0x12345678) { pf_host_fatal("Attempt to free unalloc ptr."); return; } *(int *)(hdr + 6) = 0xabcdef98; free(hdr); } }
#else
void pf_mem_free(void *ptr) { char *hdr = (char *)ptr - 10; if (!hdr) { pf_host_warn("Memory Warning: Attempt to free NULL pointer", 0); return; } if (*(int *)(hdr + 6) == 0xabcdef98) pf_host_fatal("Attempt to free dealloc ptr."); else { if (*(int *)(hdr + 6) != 0x12345678) { pf_host_fatal("Attempt to free unalloc ptr."); return; } *(int *)(hdr + 6) = 0xabcdef98; free(hdr); } }
#endif
/* @fragment CODE2:m40d80:16 */

/* Frees a block from pf_mem_alloc, checking the header magic word: a double free ("Attempt to free dealloc ptr.") or a
   pointer that was never allocated here ("Attempt to free unalloc ptr.") is a fatal error; a freed block gets
   MEM_MAGIC_FREED.
   NOTE (original behaviour): the NULL test is made on the header address (p - 10), so pf_mem_free(0) is not caught
   by the "Attempt to free NULL pointer" warning and goes on to read memory below address 0. */
void pf_mem_free(void *block)
{
    char *header = (char *)block - MEM_HEADER_SIZE;
#if FIX_B099
    if (block == 0) { pf_host_warn("Memory Warning: Attempt to free NULL pointer", 0); return; }   /* FIX_B099 (docs/fixes.md) */
#else
    if (header == 0) { pf_host_warn("Memory Warning: Attempt to free NULL pointer", 0); return; }
#endif
    if (*(int *)(header + MEM_MAGIC_OFFSET) == MEM_MAGIC_FREED) { pf_host_fatal("Attempt to free dealloc ptr."); return; }
    if (*(int *)(header + MEM_MAGIC_OFFSET) != MEM_MAGIC_ALLOCATED) { pf_host_fatal("Attempt to free unalloc ptr."); return; }
    *(int *)(header + MEM_MAGIC_OFFSET) = MEM_MAGIC_FREED;
    free(header);
}
