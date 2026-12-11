/* TWIN TEST: the DOS critical-error handler as sys_init installs it - with the C library's real _harderr, not a fake.
   sys2 fakes _harderr and logs that sys_init hands it the module's handler; nothing so far saw the handler installed.
   Here sys_init (module m3e340, CODE.1: m184d0; unmodified objects) runs with the library's _harderr linked, and the test
   then looks at what the system has:
     - the protected-mode vector of interrupt 24h (int 21h function 3524h) before and after sys_init: it has changed
       (addresses are not printed);
     - an interrupt 24h raised by the test (`int 24h` with ax = device word, di = error code, as DOS raises it) reaches
       the library's stub at that vector, which calls the installed handler: pf_critical_error_handler stores the error
       code (the object g_dos_error_code, CODE.1: DAT_000323d0) and returns 0 = "ignore", which the stub hands back in al.
       One raise per error code; the code object is set to a marker before each.
   Without the install the vector is the DOS extender's own and the raise does not come back with the code stored (the
   run ends or differs): a build whose sys_init does not install the handler cannot pass.
   The other callees of sys_init are driver-side fakes that log (as in sys2): the configuration block is the test's own
   (device word 0x71: no sound initialisation), no resource files.
   Since lane 4.X5 the install is the platform service pf_critical_error_install (src/platform/dos/criterr.c, linked here
   with the handler), which sys_init calls: the same lines.
   covers: sys_init pf_critical_error_handler pf_critical_error_install */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <i86.h>
#include "t.h"
#include "p32.h"

extern void sys_init(char *res_name, int res_count);
extern P32T(char) g_cfg;
extern int _argc; extern char **_argv;
#ifdef TEST_CODE1
extern unsigned DAT_000323d0;
#define HARDERR DAT_000323d0
#else
extern unsigned g_dos_error_code;
#define HARDERR g_dos_error_code
#endif

/* ---- fakes of sys_init's callees (the log is printed with the case) */
static char lg[600]; static int ln;
static short mrec[3];
void pf_irq_install(void) { ln += sprintf(lg + ln, "II;"); }
unsigned short rng_seed_from_ticks(unsigned short a) { ln += sprintf(lg + ln, "RNG%d;", a); return a; }
void *pf_mem_alloc(int n) { static unsigned char arena[0x200]; ln += sprintf(lg + ln, "A%d;", n); return arena; }
int pf_file_open_read(char *n) { ln += sprintf(lg + ln, "O(%s);", n); return 55; }
int pf_file_read(void *p, unsigned n, int h) { ln += sprintf(lg + ln, "R%u@%d;", n, h); memset(p, 0, n); return (int)n; }
void pf_file_close(int h) { ln += sprintf(lg + ln, "C%d;", h); }
short *pf_mouse_reset(void) { ln += sprintf(lg + ln, "MR;"); return mrec; }
void pf_mouse_set_range_x(int a, int b) { ln += sprintf(lg + ln, "MX%d,%d;", a, b); }
void pf_mouse_set_range_y(int a, int b) { ln += sprintf(lg + ln, "MY%d,%d;", a, b); }
void snd_sfx_init(char *p, int a, int b, int c, int d) { (void)p; (void)a; (void)b; (void)c; (void)d; ln += sprintf(lg + ln, "SFX;"); }
void snd_music_init(char *p, int a, int b, int c, int d) { (void)p; (void)a; (void)b; (void)c; (void)d; ln += sprintf(lg + ln, "MUS;"); }

/* the protected-mode vector of interrupt 24h: selector and offset (int 21h function 3524h: es:ebx) */
static void vector24(unsigned *sel, unsigned *off)
{
    union REGS r; struct SREGS s;
    segread(&s); r.x.eax = 0x3524; int386x(0x21, &r, &r, &s); *sel = s.es; *off = r.x.ebx;
}
/* raises interrupt 24h as DOS does on a critical error: ax = device error word, di = error code; al on return is the
   handler's answer (0 ignore, 1 retry, 2 abort, 3 fail) */
unsigned raise24(unsigned devword, unsigned errcode);
#pragma aux raise24 = "push ebp" "xor ebp, ebp" "xor esi, esi" "int 24h" "pop ebp" "and eax, 0ffh" parm [eax] [edi] value [eax] modify [ebx ecx edx esi edi];

int main(void)
{
    static unsigned char cfg[0x100]; static char *av[2]; char argbuf[16];
    static const unsigned codes[] = { 0x0c, 0x02, 0x00, 0xff, 0x1234 };
    unsigned sel0, off0, sel1, off1, r; int k, sa; char **sv;
    t_stub_counting = 1;
    vector24(&sel0, &off0);
    memset(cfg, 0, sizeof cfg); *(short *)(cfg + 8) = 0x71; cfg[0x64] = 1;
    sprintf(argbuf, "%lu", (unsigned long)cfg); av[0] = "game"; av[1] = argbuf;
    sa = _argc; sv = _argv; _argc = 2; _argv = av;
    HARDERR = 0xdead;
    sys_init(0, 0);
    _argc = sa; _argv = sv;
    vector24(&sel1, &off1);
    t_line("init: cfg=%s log=%s", P32_GET(g_cfg) == (char *)cfg ? "argument" : "own", lg);
    t_line("vector24: %s by sys_init; error code object after sys_init=%x", sel0 != sel1 || off0 != off1 ? "changed" : "UNCHANGED", HARDERR);
    for (k = 0; k < 5; k++) {
        HARDERR = 0xbeef0000u + k;
        r = raise24(0x8000u + k, codes[k]);
        t_line("raise.%d code=%04x -> al=%u stored=%x", k, codes[k], r, HARDERR);
    }
    t_line("stubs hit total=%d", t_stub_report());
    return t_done();
}
