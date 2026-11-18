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
/* Module: pf_dosmem_alloc, pf_dosmem_free, pf_dosmem_free_seg, pf_selector_base, pf_dosmem_alloc_hdr, pf_dpmi_block_free, pf_dpmi_block_alloc, pf_dosmem_largest, pf_dpmi_free_bytes, mem_fatal_error, mem_max_block, mem_alloc, mem_free */
#include <dos.h>
#include <stdlib.h>
/* ---- from build/var/mod/parts/p40d80.c */
/* pf_dosmem_alloc @ 00040d80: DPMI 0100h, allocate DOS memory */
#include <i86.h>
int pf_dosmem_alloc(int size, int *seg, unsigned short *sel)
{
    union REGS in, out;
    in.x.ebx = (size + 16) / 16;
    in.x.eax = 0x100;
    int386(0x31, &in, &out);
    if (out.x.cflag & 1) return 0;
    *sel = out.w.dx;
    *seg = out.x.eax << 16;
    return out.x.eax << 4;
}

/* ---- from build/var/mod/parts/p40de8.c */
/* pf_dosmem_free @ 00040de8: DPMI 0101h: free the DOS memory block with selector sel; 0 on success, -1 on error */
#include <i86.h>
int pf_dosmem_free(int sel)
{
    union REGS r, o;
    r.w.dx = sel;
    r.x.eax = 0x101;
    int386(0x31, &r, &o);
    return ((o.x.cflag & 1) == 0) - 1;
}

/* ---- from build/var/mod/parts/p40e20.c */
/* pf_dosmem_free_seg @ 00040e20: free the DOS memory block of segment v */
int pf_dosmem_free_seg(unsigned short v) { return _dos_freemem(v); }

/* ---- from build/var/mod/parts/p40e30.c */
/* pf_selector_base @ 00040e30: linear base address of selector sel (DPMI 0006h) */
#include <i86.h>
int pf_selector_base(int sel)
{
    union REGS r;
    r.w.bx = sel;
    r.w.ax = 6;
    int386(0x31, &r, &r);
    return (r.x.ecx << 16) + r.w.dx;
}

/* ---- from build/var/mod/parts/p40e64.c */
/* pf_dosmem_alloc_hdr @ 00040e64: allocate n bytes of DOS memory with a 6-byte header (segment) (n is reused for the paragraph count) */
#include <i86.h>
char *pf_dosmem_alloc_hdr(int n)
{
    union REGS r; unsigned seg; char *p;
    n = (n + 15) / 16;
    if (n > 0xffff) p = 0;
    else {
        if (_dos_allocmem(n, (unsigned short *)&seg)) return 0;
        r.w.bx = seg;
        r.w.ax = 6;
        int386(0x31, &r, &r);
        p = (char *)((r.x.ecx << 16) + r.w.dx);
        *(short *)p = seg;
        *(int *)(p + 2) = 0;
    }
    return p;
}

/* ---- from build/var/mod/parts/p40ee0.c */
/* pf_dpmi_block_free, pf_dpmi_block_alloc: free / allocate a DPMI memory block with a 6-byte header (handle) */
#include <i86.h>
int pf_dpmi_block_free(int h)
{
    union REGS r;
    r.w.si = h >> 16;
    r.w.di = h;
    r.w.ax = 0x502;
    int386(0x31, &r, &r);
    return (r.x.cflag & 1) != 0;
}

/* ---- from build/var/mod/parts/p40f1c.c */
char *pf_dpmi_block_alloc(int size)
{
    union REGS r; char *p; int h;
    r.w.bx = size >> 16;
    r.w.cx = size;
    r.w.ax = 0x501;
    int386(0x31, &r, &r);
    if (r.x.cflag & 1) return 0;
    p = (char *)((r.x.ebx << 16) + r.w.cx);
    *(short *)p = 0;
    h = r.x.esi << 16;
    *(int *)(p + 2) = h + r.w.di;
    return p;
}

/* ---- from build/var/mod/parts/p40f8c.c */
/* pf_dosmem_largest @ 00040f8c: size in bytes of the largest free DOS memory block (DPMI 0100h with bx = ffffh) */
#include <i86.h>
int pf_dosmem_largest(void)
{
    union REGS r, o;
    r.x.eax = 0x100;
    r.x.ebx = 0xffff;
    int386(0x31, &r, &o);
    if (o.x.cflag & 1) return o.x.ebx << 4;
    return 0;
}

/* ---- from build/var/mod/parts/p40fcc.c */
/* pf_dpmi_free_bytes @ 00040fcc: DPMI 0500h free memory information; returns the largest free block in bytes */
#include <i86.h>
#include <string.h>
unsigned pf_dpmi_free_bytes(void)
{
    unsigned info[12]; union REGS r; struct SREGS s;
    r.x.eax = 0x500;
    memset(&s, 0, sizeof s);
    s.es = FP_SEG((void __far *)info);
    r.x.edi = (unsigned)info;
    int386x(0x31, &r, &r, &s);
    return info[0];
}

/* ---- from build/var/mod/parts/p41014.c */
/* mem_fatal_error @ 00041014 */
extern void gfx_set_mode(int); extern void pf_dos_print(const char *); extern void mouse_reset(void); extern void irq_restore(void); extern void sys_exit(int);

void mem_fatal_error(void)
{
    gfx_set_mode(0xff);
    pf_dos_print("Terminal Error: Trouble in memory management.\n\r");
    mouse_reset();
    irq_restore();
    sys_exit(10);
}

/* ---- from build/var/mod/parts/p41044.c */
/* mem_max_block: tail call to the C library routine at 0x47afc (labelled _memmax in the function list) */
extern unsigned _memmax(void);
unsigned mem_max_block(void) { return _memmax(); }

/* ---- from build/var/mod/parts/p4104c.c */
/* mem_alloc @ 0004104c: allocate n bytes behind a 10-byte header; on failure free caches step by step and retry */
extern int res_evict_lru(int); extern void res_unlock_all_but_font(void), res_release_all(void), mem_fatal_error(void);
void *mem_alloc(int n)
{
    char *p; unsigned char tries = 0;
    do {
        p = malloc(n + 10);
        if (p == 0 && res_evict_lru(1) == 0) {
            switch (tries) {
            case 0: res_unlock_all_but_font(); tries++; break;
            case 1: res_release_all(); tries++; break;
            case 2: mem_fatal_error(); break;
            }
        }
    } while (p == 0);
    *(int *)(p + 6) = 0x12345678;
    return p + 10;
}

/* ---- from build/var/mod/parts/p410b0.c */
/* mem_free @ 000410b0: checked free: the block header (10 bytes before p) carries a magic word */
extern void ui_msgbox(char *, char *), sys_fatal(char *);
void mem_free(void *p)
{
    char *q = (char *)p - 10;
    if (q == 0) { ui_msgbox("Memory Warning: Attempt to free NULL pointer", q); return; }
    if (*(int *)(q + 6) == 0xabcdef98) { sys_fatal("Attempt to free dealloc ptr."); return; }
    if (*(int *)(q + 6) != 0x12345678) { sys_fatal("Attempt to free unalloc ptr."); return; }
    *(int *)(q + 6) = 0xabcdef98;
    free(q);
}


/* ---- module data _DATA 0005f6f8-0005f6fc: the error code sys_critical_error_handler (m3e340) stores; no module reads it. It lies after rand.o's
   `next` and before __iob, where this module is loaded and has no other _DATA; the owner is inferred (round 76), as for its
   CODE.1 twin DAT_000323d0 in m164b0. */
unsigned g_dos_error_code = 0;
/* ---- end of module data _DATA */
