/* tools/port/host/dosshim.c - the Watcom C library and DOS calls the sources and the test framework name, for a host
   build (tools/port/hosttest.py; declarations in tools/port/compat.h and tools/port/include/).  Not part of the game:
   a stand-in for the DOS run-time under the unit tests of the pure layers.
   - library functions a host C library lacks (itoa, ltoa, filelength, tell, one-argument mkdir, _memmax, ...): real
     implementations;
   - hardware and DOS services (int386, intdos, port I/O, _dos_*): they do nothing but count the call, and report
     failure where the caller can see one.  t.c's commit call (intdos AH=68h) is the only expected caller: a unit test
     of a pure layer that reaches any other is reported by the counter at exit (PORT_SHIM_LOG=1). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <i86.h>
#include <dos.h>
#include <conio.h>
#include <process.h>
#include <stdarg.h>
#include <sys/wait.h>

int _argc;
char **_argv;
FILE *port_stdprn;

static unsigned long shim_calls[9];
static const char *const shim_name[9] = { "int386", "intdos", "port-io", "dos-file", "dos-mem", "vectors", "irq-flag", "sound", "inline-asm" };

static void shim_report(void)
{
    int k;
    if (!getenv("PORT_SHIM_LOG")) return;
    for (k = 0; k < 9; k++) if (shim_calls[k]) fprintf(stderr, "dosshim: %s x%lu\n", shim_name[k], shim_calls[k]);
}

/* a function the host program does not define (tools/port/hostprog.py STUBS.c: the AIL run-time, ...) was called */
void port_unexpected(const char *name) { fprintf(stderr, "host: unexpected call of %s\n", name); fflush(stdout); _exit(0x7e); }

/* glibc passes argc / argv to the initialisers: the Watcom start-up globals */
__attribute__((constructor)) static void shim_init(int argc, char **argv)
{
    _argc = argc; _argv = argv;
    port_stdprn = fopen("/dev/null", "w");
    atexit(shim_report);
}

static char *radix(unsigned long v, int neg, char *buf, int r)
{
    char tmp[72]; int n = 0, k = 0;
    if (r < 2 || r > 36) r = 10;
    do { int d = (int)(v % (unsigned)r); tmp[n++] = (char)(d < 10 ? '0' + d : 'a' + d - 10); v /= (unsigned)r; } while (v);
    if (neg) buf[k++] = '-';
    while (n) buf[k++] = tmp[--n];
    buf[k] = 0;
    return buf;
}
/* Watcom: a negative value is written with a sign in radix 10 only; other radices show the two's complement */
char *itoa(int v, char *buf, int r) { return r == 10 && v < 0 ? radix(0u - (unsigned)v, 1, buf, r) : radix((unsigned)v, 0, buf, r); }
char *utoa(unsigned v, char *buf, int r) { return radix(v, 0, buf, r); }
char *ltoa(long v, char *buf, int r)
{   /* Watcom's long is 32 bits: the two's complement of other radices is that of 32 bits */
    int w = (int)v;
    return r == 10 && w < 0 ? radix(0u - (unsigned)w, 1, buf, r) : radix((unsigned)w, 0, buf, r);
}

long tell(int fd) { return (long)lseek(fd, 0, SEEK_CUR); }
long filelength(int fd) { struct stat st; return fstat(fd, &st) ? -1L : (long)st.st_size; }
int eof(int fd) { long p = tell(fd), n = filelength(fd); return p < 0 || n < 0 ? -1 : p >= n; }
/* open / creat / access / ... and the _dos_* file calls: the host backend's DOS file services, src/platform/host/dosfs.c */
/* Watcom's near heap (malloc.h _nmalloc / _nfree): the flat model's heap is the near heap */
void *_nmalloc(size_t n) { return malloc(n); }
void _nfree(void *p) { free(p); }
/* inline machine code of a test driver: t_cast.c's ecx_zero (xor ecx, ecx before returning from its res_get fake, for the
   assembler view_draw_walls, which reads ecx after the call; the C reference does not): its value */
void *ecx_zero(void *p) { return p; }
unsigned _memmax(void) { return 0x1000000u; }
unsigned _memavl(void) { return 0x1000000u; }

/* the BIOS video service of the VGA model (vga.c); weak (lane 5.T): the SDL direct program links no VGA model and calls
   no int386 (tools/port/sdlprog.py direct_check) */
extern unsigned long bios_video(unsigned long ax) __attribute__((weak));
int int386(int intno, const union REGS *in, union REGS *out)
{
    if (intno == 0x10 && bios_video) {                      /* int 10h: the VGA model's BIOS */
        unsigned long ax = in->x.eax;
        if (out != in) *out = *in;
        out->x.eax = (unsigned)bios_video(ax); out->x.cflag = 0;
        return (int)out->x.eax;
    }
    shim_calls[0]++;
    if (out != in) *out = *in;
    out->x.cflag = 1;
    return (int)out->x.eax;
}
int int386x(int intno, const union REGS *in, union REGS *out, struct SREGS *seg) { (void)seg; return int386(intno, in, out); }
int intdos(union REGS *in, union REGS *out)
{
    if (in->h.ah != 0x68) shim_calls[1]++;              /* AH=68h: commit a file (t.c's t_flush): nothing to do on the host */
    if (out != in) *out = *in;
    out->x.cflag = 0;
    if (in->h.ah == 0x68) fflush(stdout);
    return (int)out->x.eax;
}
/* Watcom <dos.h> _harderr: the host has no DOS critical errors; the handler is kept, never called */
static int (*harderr_handler)(unsigned, unsigned, unsigned *);
void _harderr(int (*handler)(unsigned deverr, unsigned errcode, unsigned *devhdr)) { harderr_handler = handler; }
/* the segment registers of a flat DOS/4GW program: selectors, never 0 (the tests' int386x fakes check that the caller
   loaded ES / DS: cursor, mou3) */
void segread(struct SREGS *seg) { seg->cs = 0x170; seg->ds = seg->es = seg->ss = seg->fs = 0x178; seg->gs = 0; }
/* the CPU's interrupt flag (EFLAGS bit 9): no interrupt exists on the host, but code that saves, clears and restores
   it (the input queue's section, pf_irq_save / pf_irq_restore of the DOS backend) and the tests that check it see it
   change as the instructions would change it */
static unsigned shim_if = 1;
static unsigned shim_eflags(void) { return 0x202u & (shim_if ? ~0u : ~0x200u); }
unsigned t_flags(void) { return shim_eflags(); }                /* pushfd / pop eax of the tests (tests/engine/input/t_queue.c) */
void _disable(void) { shim_calls[6]++; shim_if = 0; }
void _enable(void) { shim_calls[6]++; shim_if = 1; }
void delay(unsigned ms) { (void)ms; shim_calls[7]++; }
void sound(unsigned hz) { (void)hz; shim_calls[7]++; }
void nosound(void) { shim_calls[7]++; }

/* port I/O (inp / outp / inpw / outpw): the host backend's VGA model, src/platform/host/vga.c (other ports read 0) */
int getch(void) { return 0; }
int kbhit(void) { return 0; }

unsigned _dos_allocmem(unsigned paragraphs, unsigned *seg) { (void)paragraphs; shim_calls[4]++; *(unsigned short *)seg = 0; return 8; }
unsigned _dos_freemem(unsigned seg) { (void)seg; shim_calls[4]++; return 0; }
void (*_dos_getvect(unsigned intno))() { (void)intno; shim_calls[5]++; return 0; }
void _dos_setvect(unsigned intno, void (*handler)()) { (void)intno; (void)handler; shim_calls[5]++; }

/* Watcom <process.h>: spawnl(P_WAIT, ...) runs the program and returns its exit status (-1 if it could not run) */
int spawnl(int mode, const char *path, const char *arg0, ...)
{
    const char *argv[32]; va_list a; int n = 0, st; pid_t pid;
    argv[n++] = arg0; va_start(a, arg0);
    while (n < 31 && (argv[n] = va_arg(a, const char *)) != 0) n++;
    va_end(a); argv[n] = 0; fflush(stdout);
    if (mode != P_WAIT) return -1;
    pid = fork();
    if (pid == 0) { execv(path, (char *const *)argv); _exit(127); }
    if (pid < 0 || waitpid(pid, &st, 0) < 0 || !WIFEXITED(st) || WEXITSTATUS(st) == 127) return -1;
    return WEXITSTATUS(st);
}

/* functions the sources define only as inline machine code (#pragma aux NAME = bytes): their host stand-ins.  The
   ones that reach a device or DOS do nothing; the interrupt flag pair is a no-op pair; addr_out returns its first
   argument (the pragma's "value [ebx]" with the first parameter in ebx).  The mouse calls ms_* / mouse_* (int 33h; since
   lane 4.X5 they take and return values as C functions do) answer as a machine without a mouse driver: not installed,
   no buttons, position 0 0 - the zeros CODE.2's zero-initialised frame slots held here before. */
unsigned input_irq_off(void) { unsigned f = shim_eflags(); shim_calls[8]++; shim_if = 0; return f; }
void input_irq_restore(unsigned flags) { shim_calls[8]++; shim_if = (flags >> 9) & 1; }
unsigned flags_save_cli(void) { unsigned f = shim_eflags(); shim_calls[8]++; shim_if = 0; return f; }   /* 4.V2: src/platform/dos/intflag.c */
void flags_load(unsigned flags) { shim_calls[8]++; shim_if = (flags >> 9) & 1; }
unsigned motion_read(void) { shim_calls[8]++; return 0; }
unsigned char *addr_out(unsigned a, unsigned plane, unsigned row) { (void)plane; (void)row; return (unsigned char *)(unsigned long)a; }
int ms_reset(int *buttons) { shim_calls[8]++; *buttons = 0; return 0; }
void ms_setpos(int row, int col) { (void)row; (void)col; shim_calls[8]++; }
void ms_status(short *status) { shim_calls[8]++; status[0] = status[1] = status[2] = 0; }   /* struct ms_status_words: buttons, x, y */
void ms_xrange(int lo, int hi) { (void)lo; (void)hi; shim_calls[8]++; }
void ms_yrange(int lo, int hi) { (void)lo; (void)hi; shim_calls[8]++; }
void mouse_setpos(int row, int col) { (void)row; (void)col; shim_calls[8]++; }
void mouse_xrange(int lo, int hi) { (void)lo; (void)hi; shim_calls[8]++; }
void mouse_yrange(int lo, int hi) { (void)lo; (void)hi; shim_calls[8]++; }

#if defined(__LP64__)
/* compat.h renames these on a 64-bit host (the sources declare them with a 32-bit size_t) */
#undef memset
#undef memcpy
#undef memmove
#undef strlen
#undef strcmp
void *port_memset(void *d, int c, unsigned n) { return memset(d, c, n); }
void *port_memcpy(void *d, const void *s, unsigned n) { return memcpy(d, s, n); }
void *port_memmove(void *d, const void *s, unsigned n) { return memmove(d, s, n); }
unsigned port_strlen(const char *s) { return (unsigned)strlen(s); }
int port_strcmp(const char *a, const char *b) { int r = strcmp(a, b); return (r > 0) - (r < 0); }

/* lane 6.I: the formatted I/O of the units compiled with PORT_LONG32 (compat.h: `long` is int there - the game's 32-bit
   data model in the 64-bit builds, the test framework, the drivers and the fakes of the 64-bit test programs): their
   formats name a long ("%ld", "%lx") for what is an int, so the format is handed on with that one `l` taken out (not
   "ll", not a conversion other than d i o u x X n) - the conversions the 32-bit builds make */
static const char *l32_fmt(const char *f, char *buf, size_t n)
{
    size_t k = 0; const char *p = f;
    while (*p && k + 1 < n) {
        if (*p != '%') { buf[k++] = *p++; continue; }
        buf[k++] = *p++;
        if (*p == '%') { if (k + 1 < n) buf[k++] = *p++; continue; }
        while (*p && strchr("-+ #0'*.0123456789[]^", *p) && k + 1 < n) {
            if (*p == '[') { while (*p && *p != ']' && k + 1 < n) buf[k++] = *p++; if (*p && k + 1 < n) buf[k++] = *p++; goto next; }
            buf[k++] = *p++;
        }
        if (p[0] == 'l' && p[1] != 'l' && p[1] && strchr("diouxXn", p[1])) p++;    /* the long that is an int */
        next: ;
    }
    if (*p) return f;                                    /* too long to rewrite: as it is */
    buf[k] = 0; return buf;
}
#define L32_V(call) char fb[1024]; const char *ff = l32_fmt(fmt, fb, sizeof fb)
int port_l32_vprintf(const char *fmt, va_list a) { L32_V(); return vprintf(ff, a); }
int port_l32_vfprintf(FILE *f, const char *fmt, va_list a) { L32_V(); return vfprintf(f, ff, a); }
int port_l32_vsprintf(char *s, const char *fmt, va_list a) { L32_V(); return vsprintf(s, ff, a); }
int port_l32_vsnprintf(char *s, unsigned n, const char *fmt, va_list a) { L32_V(); return vsnprintf(s, n, ff, a); }
int port_l32_printf(const char *fmt, ...) { va_list a; int r; va_start(a, fmt); r = port_l32_vprintf(fmt, a); va_end(a); return r; }
int port_l32_fprintf(FILE *f, const char *fmt, ...) { va_list a; int r; va_start(a, fmt); r = port_l32_vfprintf(f, fmt, a); va_end(a); return r; }
int port_l32_sprintf(char *s, const char *fmt, ...) { va_list a; int r; va_start(a, fmt); r = port_l32_vsprintf(s, fmt, a); va_end(a); return r; }
int port_l32_snprintf(char *s, unsigned n, const char *fmt, ...) { va_list a; int r; va_start(a, fmt); r = port_l32_vsnprintf(s, n, fmt, a); va_end(a); return r; }
int port_l32_sscanf(const char *s, const char *fmt, ...) { va_list a; int r; L32_V(); va_start(a, fmt); r = vsscanf(s, ff, a); va_end(a); return r; }
int port_l32_fscanf(FILE *f, const char *fmt, ...) { va_list a; int r; L32_V(); va_start(a, fmt); r = vfscanf(f, ff, a); va_end(a); return r; }
#endif
