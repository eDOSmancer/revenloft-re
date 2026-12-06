/* Class 3 unit test, CODE.1 / CODE.2 twins: the memory module (m16f10 / m40d80), from the unmodified object of the exact build:
   the DPMI wrappers for DOS memory and extended memory blocks and the checked heap allocator.  Everything the module calls is a
   driver-side fake: int386 / int386x (DPMI, scripted replies; they log the request registers that matter), _dos_allocmem /
   _dos_freemem, malloc / free (a static pool; scripted success), _memmax, the resource caches that pf_mem_alloc releases step by
   step, and the game's exit and message routines.  pf_mem_fatal_error runs for real (its fakes return, so it can be observed).
   The observation per case is the return value, the memory the function wrote (through the buffers the fakes hand out) and the
   ordered log of fake calls; pointers are never printed (offsets in the pool / buffer only).
   covers: pf_dosmem_alloc pf_dosmem_free pf_dosmem_free_seg pf_selector_base pf_dosmem_alloc_hdr pf_dpmi_block_free pf_dpmi_block_alloc pf_dosmem_largest pf_dpmi_free_bytes pf_mem_fatal_error pf_mem_largest pf_mem_alloc pf_mem_free
   Arms (function: case -> arm):
     pf_dosmem_alloc      cflag clear -> sel / seg / linear address; cflag set -> 0 (nothing stored); request size rounding (size+16)/16
     pf_dosmem_free       cflag clear -> 0; set -> -1
     pf_dosmem_free_seg   forwards the segment to _dos_freemem
     pf_selector_base     (ecx << 16) + dx of the reply, only the low word of edx counts
     pf_dosmem_alloc_hdr  size > 0xffff paragraphs -> 0 without a DOS call; _dos_allocmem fails -> 0; success -> header word = segment, zero dword
     pf_dpmi_block_free   cflag clear -> 0; set -> 1; handle split into si:di
     pf_dpmi_block_alloc  cflag set -> 0; clear -> address (ebx << 16) + cx, header = zero word + handle (esi << 16) + di
     pf_dosmem_largest    cflag set -> ebx << 4; clear -> 0
     pf_dpmi_free_bytes   first dword of the 48-byte information record the reply fills in (es:edi points at it)
     pf_mem_largest        returns _memmax
     pf_mem_fatal_error      text mode, message, mouse, interrupt vectors, exit(10), in that order
     pf_mem_alloc            malloc ok at once; malloc fails and the LRU eviction helps (1 or 2 times); eviction finds nothing: stage 0 (unlock all but
                          the font), stage 1 (CODE.1: reload the UI font, CODE.2: release all resources), stage 2 (pf_mem_fatal_error, then retry)
     pf_mem_free             freed marker -> "dealloc" fatal; no marker -> "unalloc" fatal; allocated marker -> marker freed, free(); the NULL test
                          looks at ptr - 10 (see below)
   Found (both programs): pf_mem_free(0) does not reach the "Attempt to free NULL pointer" warning (the test is on ptr - 10; only ptr == 10 does,
   which is what this driver calls); the real pf_mem_free(0) would read address 0xfffffffc, not run here.  Not reached: the `size + 10` overflow
   and a malloc that fails forever (the retry loop never ends after the fatal-error stage; the driver lets the third call succeed). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dos.h>
#include <i86.h>
#include <malloc.h>
#include "tlib.h"
#include "t.h"
#include "lg.h"

extern int pf_dosmem_alloc(int, int *, unsigned short *), pf_dosmem_free(int), pf_selector_base(int), pf_dpmi_block_free(int), pf_dosmem_largest(void), pf_dpmi_free_bytes(void), pf_mem_largest(void);
extern void pf_dosmem_free_seg(unsigned short), pf_mem_fatal_error(void), pf_mem_free(void *);
extern char *pf_dosmem_alloc_hdr(int), *pf_dpmi_block_alloc(int);
extern void *pf_mem_alloc(int);

/* ---- scripted DPMI replies */
static struct { int cflag; unsigned eax, ebx, ecx, edx, esi, edi; } rep;
static unsigned char buf[64];                           /* the block the replies point at */
static int alloc_rc; static unsigned short alloc_seg;   /* _dos_allocmem */
static unsigned memmax_val;
static unsigned info_first;                              /* first dword of the 0500h record */
static int mal_n, mal_ok[8], evict_n, evict_v[8];       /* malloc success per call; eviction results per call */
static unsigned char pool[256];

int int386(int n, const union REGS *in, union REGS *out)
{
    unsigned ax = in->x.eax; int a = (int)ax & 0xffff;
    if (n != 0x31) lg("int386 other", 1, n);
    switch (a) {
    case 0x100: lg("dpmi 0100 alloc", 2, a, in->x.ebx); break;
    case 0x101: lg("dpmi 0101 free", 1, in->w.dx); break;
    case 6: lg("dpmi 0006 base", 1, in->w.bx); break;
    case 0x501: lg("dpmi 0501 alloc", 2, in->w.bx, in->w.cx); break;
    case 0x502: lg("dpmi 0502 free", 2, in->w.si, in->w.di); break;
    default: lg("dpmi other", 1, a); break;
    }
    out->x.eax = rep.eax; out->x.ebx = rep.ebx; out->x.ecx = rep.ecx; out->x.edx = rep.edx; out->x.esi = rep.esi; out->x.edi = rep.edi; out->x.cflag = rep.cflag;
    if (a == 6) { out->x.ecx = (unsigned)buf >> 16; out->x.edx = 0xabcd0000u | ((unsigned)buf & 0xffff); }       /* base = buf; the high word of edx is noise */
    if (a == 0x501 && !rep.cflag) { out->x.ebx = (unsigned)buf >> 16; out->x.ecx = 0x77770000u | ((unsigned)buf & 0xffff); }
    return 0;
}
int int386x(int n, const union REGS *in, union REGS *out, struct SREGS *sr)
{
    lg("dpmi %04x info", 2, (int)(in->x.eax & 0xffff), sr->es == FP_SEG(&info_first));
    memset((void *)in->x.edi, 0, 48); *(unsigned *)in->x.edi = info_first;
    out->x.eax = rep.eax; out->x.cflag = rep.cflag; return 0;
}
unsigned _dos_allocmem(unsigned paras, T_DOSSEG *seg) { lg("dos_allocmem", 1, paras); if (!alloc_rc) T_DOSSEG_STORE(seg, alloc_seg); return alloc_rc; }
unsigned _dos_freemem(T_DOSSEG seg) { lg("dos_freemem", 1, seg); return 0; }
unsigned _memmax(void) { lg("memmax", 0); return memmax_val; }
/* t_live: set by main.  Before it the library's own start-up asks for memory (Open Watcom 2's: the environment, argv;
   9.5b / 10.0a ask nothing before main): its own near heap answers, as without the fakes (gate e, tools/ow2.py) */
static int t_live;
void *malloc(size_t n) { int k; int ok; if (!t_live) return _nmalloc(n); k = mal_n++; ok = k < 8 ? mal_ok[k] : 1; lg("malloc", 2, n, ok); return ok ? (void *)pool : 0; }
void free(void *p) { if (!t_live) { _nfree(p); return; } lg("free", 1, p == (void *)pool ? 0 : p ? 1 : -1); }
/* the module's other imports */
int res_evict_lru(int a) { int k = evict_n++; int v = k < 8 ? evict_v[k] : 0; lg("res_evict_lru", 2, a, v); return v; }
void res_unlock_all_but_font(void) { lg("res_unlock_all_but_font", 0); }
void res_release_all(void) { lg("res_release_all", 0); }
void res_reload_ui_font(void) { lg("res_reload_ui_font", 0); }
void gfx_set_mode(int m) { lg("gfx_set_mode", 1, m); }
void pf_dos_print(const char *s) { lg_s("pf_dos_print", s); }
void pf_mouse_reset(void) { lg("mouse_reset", 0); }
void pf_irq_uninstall(void) { lg("irq_restore", 0); }
void sys_exit(int c) { lg("sys_exit", 1, c); }
void ui_msgbox(char *s, void *x) { lg_s("ui_msgbox", s); }
void sys_fatal(char *s) { lg_s("sys_fatal", s); }
#ifdef TEST_MODULAR
#include "pf_host.h"                       /* step 3.13: the engine's services registered with the platform (as sys_register_hooks does) */
static void register_host(void)
{
    struct pf_host_ops h; memset(&h, 0, sizeof h); h.set_mode = gfx_set_mode; h.exit = sys_exit; h.fatal = sys_fatal;
    h.warn = (void (*)(char *, int))ui_msgbox; pf_set_host_ops(&h);
}
#endif

static void reset(void)
{
    memset(&rep, 0, sizeof rep); memset(buf, 0xcc, sizeof buf); memset(pool, 0x55, sizeof pool);
    alloc_rc = 0; alloc_seg = 0; memmax_val = 0; info_first = 0; mal_n = evict_n = 0; memset(mal_ok, 0, sizeof mal_ok); memset(evict_v, 0, sizeof evict_v); lg_reset();
}
static void bufhex(const char *id, int n) { t_hex(id, buf, n); }

int main(void)
{
    int i, r, seg; unsigned short sel; static const int sizes[] = { 0, 1, 15, 16, 17, 0x1000, 0x7fff0 }; char *p;
    t_stub_counting = 1; t_live = 1;
#ifdef TEST_MODULAR
    register_host();
#endif
    t_line("mem1 start");                  /* the first output makes stdio ask malloc (the fake) for its buffer: do that before the cases */
    /* pf_dosmem_alloc: sizes x (success, failure) */
    for (i = 0; i < 7; i++) for (r = 0; r < 2; r++) {
        reset(); rep.cflag = r; rep.eax = 0x2345; rep.edx = 0xfeed0042u; seg = 7; sel = 9;
        { int linear = pf_dosmem_alloc(sizes[i], &seg, &sel); t_line("dosmem_alloc size=%d cflag=%d -> %x seg=%x sel=%x", sizes[i], r, linear, seg, sel); } lg_dump("   log");
    }
    for (r = 0; r < 2; r++) { reset(); rep.cflag = r; t_line("dosmem_free cflag=%d -> %d", r, pf_dosmem_free(0x1fe0042 + r)); lg_dump("   log"); }
    reset(); pf_dosmem_free_seg(0x1234); lg_dump("dosmem_free_seg");
    reset(); t_line("selector_base -> %s", pf_selector_base(0x5ff0123) == (int)buf ? "buf" : "OTHER"); lg_dump("   log");
    /* pf_dosmem_alloc_hdr */
    { static const int hs[] = { 0, 1, 16, 17, 0xffff0, 0xfffff0, 0xffff00 + 16, 0x100000, 0x7fffffff }; static const int rc[] = { 0, 0, 0, 0, 0, 0, 0, 0, 0 };
      for (i = 0; i < 9; i++) for (r = 0; r < 2; r++) { reset(); alloc_rc = r; alloc_seg = (unsigned short)(0x3000 + i); p = pf_dosmem_alloc_hdr(hs[i] + rc[i]);
        t_line("alloc_hdr size=%x rc=%d -> %s", hs[i], r, p == 0 ? "null" : p == (char *)buf ? "buf" : "OTHER"); bufhex("   buf", 8); lg_dump("   log"); } }
    for (r = 0; r < 2; r++) { reset(); rep.cflag = r; t_line("dpmi_block_free cflag=%d -> %d", r, pf_dpmi_block_free(0x12345678 + r)); lg_dump("   log"); }
    for (r = 0; r < 2; r++) { reset(); rep.cflag = r; rep.esi = 0x1234; rep.edi = 0xdead5678u; p = pf_dpmi_block_alloc(0x00123456 + r);
        t_line("dpmi_block_alloc cflag=%d -> %s", r, p == 0 ? "null" : p == (char *)buf ? "buf" : "OTHER"); bufhex("   buf", 8); lg_dump("   log"); }
    for (r = 0; r < 2; r++) { reset(); rep.cflag = r; rep.ebx = 0x0bcd; t_line("dosmem_largest cflag=%d -> %x", r, pf_dosmem_largest()); lg_dump("   log"); }
    reset(); info_first = 0x00a1b2c3; t_line("dpmi_free_bytes -> %x", pf_dpmi_free_bytes()); lg_dump("   log");
    reset(); info_first = 0xffffffffu; t_line("dpmi_free_bytes -> %x", pf_dpmi_free_bytes()); lg_dump("   log");
    reset(); memmax_val = 0x3456; t_line("mem_max_block -> %x", pf_mem_largest()); lg_dump("   log");
    reset(); pf_mem_fatal_error(); lg_dump("mem_fatal_error");
    /* pf_mem_alloc: the paths of the retry loop */
    { static const int mal[][5] = { { 1 }, { 0, 1 }, { 0, 0, 1 }, { 0, 0, 0, 1 }, { 0, 0, 0, 0, 1 } };
      static const int ev[][5] = { { 0 }, { 1 }, { 1, 1 }, { 0, 0, 0, 0 }, { 0, 1, 0, 0 }, { 1, 0, 0, 0, 0 }, { 0, 0, 1, 0 } };
      int a, b, k;
      for (a = 0; a < 5; a++) for (b = 0; b < 7; b++) {
          reset(); for (k = 0; k < 5; k++) { mal_ok[k] = mal[a][k]; evict_v[k] = ev[b][k]; }
          if (a == 4 && b == 3) mal_ok[4] = 1;
          { int size = 100 + a; p = (char *)pf_mem_alloc(size);
            t_line("mem_alloc mal=%d ev=%d -> %s magic=%08x", a, b, p == (char *)pool + 10 ? "pool+10" : "OTHER", p == (char *)pool + 10 ? *(unsigned *)(pool + 6) : 0); lg_dump("   log"); }
      } }
    /* pf_mem_free: the header checks */
    reset(); pf_mem_free((void *)10); lg_dump("mem_free(10): the NULL warning");
    reset(); *(unsigned *)(pool + 6) = 0xabcdef98u; pf_mem_free(pool + 10); t_line("mem_free freed marker: header %08x", *(unsigned *)(pool + 6)); lg_dump("   log");
    reset(); *(unsigned *)(pool + 6) = 0x0badf00du; pf_mem_free(pool + 10); t_line("mem_free no marker: header %08x", *(unsigned *)(pool + 6)); lg_dump("   log");
    reset(); *(unsigned *)(pool + 6) = 0x12345678u; pf_mem_free(pool + 10); t_line("mem_free allocated: header %08x", *(unsigned *)(pool + 6)); lg_dump("   log");
    reset(); mal_ok[0] = 1; p = pf_mem_alloc(40); pf_mem_free(p); t_line("alloc then free: header %08x", *(unsigned *)(pool + 6)); lg_dump("   log");
    return t_done();
}
