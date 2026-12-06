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
int port_mkdir(const char *p) { return mkdir(p, 0777); }
int port_creat(const char *p, int mode) { (void)mode; return open(p, O_CREAT | O_TRUNC | O_RDWR, 0666); }   /* DOS 3Ch: a read/write handle */
/* the game's sources pass Watcom's open() flag values (include/pfcodes.h: 0x200 = O_RDONLY | O_BINARY, which is O_TRUNC
   on Linux); tools/port/hosttest.py compiles them with -Dopen=port_open */
int port_open(const char *p, int wflags, ...)
{
    int f = (wflags & 3) == 1 ? O_WRONLY : (wflags & 3) == 2 ? O_RDWR : O_RDONLY;
    if (wflags & 0x10) f |= O_APPEND;
    if (wflags & 0x20) f |= O_CREAT;
    if (wflags & 0x40) f |= O_TRUNC;
    if (wflags & 0x400) f |= O_EXCL;
    return open(p, f, 0666);
}
unsigned _memmax(void) { return 0x1000000u; }
unsigned _memavl(void) { return 0x1000000u; }

extern unsigned long bios_video(unsigned long ax);         /* the BIOS video service of the VGA model (vga.c) */
int int386(int intno, const union REGS *in, union REGS *out)
{
    if (intno == 0x10) {                                    /* int 10h: the VGA model's BIOS */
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
void segread(struct SREGS *seg) { memset(seg, 0, sizeof *seg); }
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

unsigned _dos_findfirst(const char *path, unsigned attr, struct find_t *buf) { (void)path; (void)attr; (void)buf; shim_calls[3]++; return 18; }
unsigned _dos_findnext(struct find_t *buf) { (void)buf; shim_calls[3]++; return 18; }
unsigned _dos_findclose(struct find_t *buf) { (void)buf; return 0; }
void _dos_getdrive(unsigned *drive) { shim_calls[3]++; *drive = 3; }
void _dos_setdrive(unsigned drive, unsigned *total) { (void)drive; shim_calls[3]++; if (total) *total = 26; }
unsigned _dos_getdiskfree(unsigned drive, struct diskfree_t *df) { (void)drive; shim_calls[3]++; memset(df, 0, sizeof *df); return 15; }
unsigned _dos_allocmem(unsigned paragraphs, unsigned *seg) { (void)paragraphs; shim_calls[4]++; *(unsigned short *)seg = 0; return 8; }
unsigned _dos_freemem(unsigned seg) { (void)seg; shim_calls[4]++; return 0; }
void (*_dos_getvect(unsigned intno))() { (void)intno; shim_calls[5]++; return 0; }
void _dos_setvect(unsigned intno, void (*handler)()) { (void)intno; (void)handler; shim_calls[5]++; }
unsigned _dos_getfileattr(const char *path, unsigned *attr) { (void)path; shim_calls[3]++; *attr = 0; return 2; }
unsigned _dos_setfileattr(const char *path, unsigned attr) { (void)path; (void)attr; shim_calls[3]++; return 2; }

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
void fcb_delete(const char *fcb) { (void)fcb; shim_calls[8]++; }
unsigned char *addr_out(unsigned a, unsigned plane, unsigned row) { (void)plane; (void)row; return (unsigned char *)(unsigned long)a; }
void dos_print(void) { shim_calls[8]++; }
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
#undef read
#undef write
void *port_memset(void *d, int c, unsigned n) { return memset(d, c, n); }
void *port_memcpy(void *d, const void *s, unsigned n) { return memcpy(d, s, n); }
void *port_memmove(void *d, const void *s, unsigned n) { return memmove(d, s, n); }
unsigned port_strlen(const char *s) { return (unsigned)strlen(s); }
int port_read(int fd, void *b, unsigned n) { return (int)read(fd, b, n); }
int port_write(int fd, const void *b, unsigned n) { return (int)write(fd, b, n); }
#endif
