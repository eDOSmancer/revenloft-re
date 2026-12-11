/* Input script of the fake platform modules, see script.h.  Compiled with the program's own compiler. */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <fcntl.h>
#include <io.h>
#include <dos.h>
#include <i86.h>
#include "script.h"
#include "p32.h"

#define FK_MAX 2048
static int ev_kind[FK_MAX], ev_a[FK_MAX], ev_b[FK_MAX], nev, pos = -1;
static char *ev_text[FK_MAX];               /* the line of a command event (FK_CMD, until) */
int fk_cmd_ok;
int fk_in_cmd, fk_auto_row = -1, fk_auto_col, fk_auto_key; /* inside a command; `auto R C K` (see script.h) */                              /* commands may run now (CODE.1: always; CODE.2: at the quiet point) */
static long delta[3];                       /* runtime address - map offset, per LE object (1 code, 2 data) */
static int logf = -1;
unsigned long fk_clock;
static long stall;
unsigned long fk_frames;
void fk_frame(void) { fk_frames++; }

void fk_log(const char *fmt, ...)
{
    va_list a; char buf[200]; int n, h;
    /* low-level I/O, opened and closed per line: DOSBox-X keeps written data in host buffers until the file is
       closed, and a run that is killed (a hang) would otherwise leave an empty log */
    h = open("FAKE.LOG", O_WRONLY | O_CREAT | (logf < 0 ? O_TRUNC : O_APPEND) | O_BINARY, 0666);
    if (h < 0) return;
    logf = 1;
    va_start(a, fmt); n = vsprintf(buf, fmt, a); va_end(a);
    buf[n++] = '\r'; buf[n++] = '\n'; write(h, buf, n); close(h);
}

void fk_fail(int code, const char *why)
{
    fk_log("stop %d: %s (event %d of %d, clock %lu)", code, why, pos, nev, fk_clock);
    exit(0x60 + code);
}

static char void_fn[8][48]; static int nvoid;   /* `void SYM`: functions without a result (lane 5.B) */
static int is_void(const char *tok) { int k; for (k = 0; k < nvoid; k++) if (!strcmp(tok, void_fn[k])) return 1; return 0; }

static void add(int k, int a, int b) { if (nev < FK_MAX) { ev_kind[nev] = k; ev_a[nev] = a; ev_b[nev] = b; nev++; } }

static void anchor(const char *rest)         /* "anchor @1:<offset of fk_anchor> @2:<offset of fk_clock>" (relink.py) */
{
    unsigned long c = 0, d = 0;
    sscanf(rest, "@1:%lx @2:%lx", &c, &d);
    delta[1] = (long)(unsigned long)fk_anchor - (long)c; delta[2] = (long)(unsigned long)&fk_clock - (long)d;
}
void fk_anchor(void) { }
unsigned char *fk_addr(const char *tok)     /* "@S:hex" (a symbol the host resolved in RELINK.MAP) -> address */
{
    int sg = 0; unsigned long off = 0;
    if (sscanf(tok, "@%d:%lx", &sg, &off) != 2 || sg < 1 || sg > 2) { fk_log("bad address %s", tok); return 0; }
    return (unsigned char *)(off + delta[sg]);
}
static unsigned long rd(const unsigned char *p, int w) { return w == 1 ? *p : w == 2 ? *(unsigned short *)p : *(unsigned long *)p; }
long fk_value(const char *tok)              /* number | @S:hex/W[*K]: W bytes at the address, times K */
{
    char *e; long v; int w = 4; const char *q;
    if (tok[0] != '@') return strtol(tok, 0, 0);
    q = strchr(tok, '/'); if (q) w = atoi(q + 1);
    v = (long)rd(fk_addr(tok), w);
    q = strchr(tok, '*'); if (q) v *= strtol(q + 1, &e, 0);
    return v;
}

static int named_call(const char *rest)
{
    static const char *const nm[] = { "load", "save", "savelevel", "dump", "exit", 0 }; char w[16]; int k;
    if (sscanf(rest, "%15s", w) != 1) return 0;
    for (k = 0; nm[k]; k++) if (!strcmp(w, nm[k])) return 1;
    return 0;
}

static void load(void)
{
    char line[160], w[16], rest[140]; int a, b, k; FILE *f = fopen("SCRIPT.TXT", "r");
    pos = 0;
    if (!f) { fk_log("no SCRIPT.TXT"); return; }
    while (fgets(line, sizeof line, f)) {
        rest[0] = 0; w[0] = 0;
        if (sscanf(line, "%15s %139[^\r\n]", w, rest) < 1 || w[0] == '#') continue;
        if (!strcmp(w, "anchor")) { anchor(rest); continue; }
        if (!strcmp(w, "void")) { if (nvoid < 8) sscanf(rest, "%47s", void_fn[nvoid++]); continue; }   /* not an event */
        if (!strcmp(w, "call") && named_call(rest)) ;   /* call load / save / savelevel / dump / exit: below */
        else if (!strcmp(w, "until") || fk_is_command(w)) { add(strcmp(w, "until") ? FK_CMD : -4, 0, 0); if (nev <= FK_MAX) { ev_text[nev - 1] = strdup(line); ev_text[nev - 1][strcspn(line, "\r\n")] = 0; } continue; }
        if (!strcmp(w, "click") && sscanf(rest, "%d %d", &a, &b) == 2) add(FK_CLICK, a, b);
        else if (!strcmp(w, "rclick") && sscanf(rest, "%d %d", &a, &b) == 2) add(FK_CLICK, a | FK_RIGHT, b);
        else if (!strcmp(w, "key")) { b = 0; sscanf(rest[0] == '\'' ? rest + 3 : rest, rest[0] == '\'' ? "%d" : "%*d %d", &b); add(FK_KEY, rest[0] == '\'' ? (unsigned char)rest[1] : atoi(rest), b); }
        else if (!strcmp(w, "keys")) for (k = 0; rest[k]; k++) add(FK_KEY, (unsigned char)rest[k], 0);
        else if (!strcmp(w, "enter")) add(FK_KEY, 13, 0);
        else if (!strcmp(w, "tick")) add(-1, atoi(rest), 0);
        else if (!strcmp(w, "wait")) add(-2, atoi(rest), 0);
        else if (!strcmp(w, "quit")) add(FK_QUIT, 0, 0);
        else if (!strcmp(w, "frames")) add(-3, atoi(rest), 0);
        else if (!strcmp(w, "call")) {
            static const char *const calls[] = { "", "load", "save", "savelevel", "dump", "exit" };
            char nm[16]; a = 0; nm[0] = 0; sscanf(rest, "%15s %d", nm, &a);
            for (k = 1; k < 6; k++) if (!strcmp(nm, calls[k])) add(FK_CALL, k, a);
        }
    }
    fclose(f);
    fk_log("script: %d events", nev);
}

int fk_next(void)
{
    if (pos < 0) load();
    for (;;) {
        if (pos >= nev) return FK_END;
        if (ev_kind[pos] == -1) { fk_clock = (unsigned long)ev_a[pos]; fk_log("%d tick %d", pos, ev_a[pos]); pos++; continue; }
        if (ev_kind[pos] == -2) {                   /* wait N: the event is the clock reaching its end */
            if (ev_b[pos] == 0) { ev_b[pos] = 1; ev_a[pos] += (int)fk_clock; }
            if ((long)fk_clock < ev_a[pos]) return FK_NONE;
            fk_log("%d waited to %lu", pos, fk_clock); pos++; continue;
        }
        if (ev_kind[pos] == -3) {                   /* frames N: N calls of fk_frame() */
            if (ev_b[pos] == 0) { ev_b[pos] = 1; ev_a[pos] += (int)fk_frames; }
            if ((long)fk_frames < ev_a[pos]) return FK_NONE;
            fk_log("%d frames to %lu clock %lu", pos, fk_frames, fk_clock); pos++; continue;
        }
        if (ev_kind[pos] == -4) {                   /* until @S:hex W V MAXTICKS: no event before the variable is V */
            char a[40]; int w = 4; long v = 0, mx = 0;
            sscanf(ev_text[pos], "%*s %39s %d %li %li", a, &w, &v, &mx);
            if (ev_b[pos] == 0) { ev_b[pos] = 1; ev_a[pos] = (int)(fk_clock + mx); }
            if ((long)rd(fk_addr(a), w) == v) { fk_log("%d until %s = %ld at frame %lu clock %lu", pos, a, v, fk_frames, fk_clock); pos++; continue; }
            if ((long)fk_clock > ev_a[pos]) fk_fail(4, "until: the variable did not reach its value in time");
            return FK_NONE;
        }
        if (ev_kind[pos] == FK_CMD && fk_cmd_ok) { int k = pos++; fk_log("%d %s", k, ev_text[k]); fk_cmd_ok = 0; fk_in_cmd = 1; fk_command(ev_text[k]); fk_in_cmd = 0; fk_cmd_ok = 1; continue; }
        return ev_kind[pos];
    }
}

int fk_arg(int k) { return k ? ev_b[pos] : ev_a[pos]; }

void fk_pop(void)
{
    if (ev_kind[pos] == FK_CLICK) fk_log("%d %sclick %d %d clock %lu", pos, ev_a[pos] & FK_RIGHT ? "r" : "", ev_a[pos] & ~FK_RIGHT, ev_b[pos], fk_clock);
    else if (ev_kind[pos] == FK_KEY) fk_log("%d key %d clock %lu", pos, ev_a[pos], fk_clock);
    else if (ev_kind[pos] == FK_CALL) fk_log("%d call %d %d frame %lu clock %lu", pos, ev_a[pos], ev_b[pos], fk_frames, fk_clock);
    else fk_log("%d event %d clock %lu", pos, ev_kind[pos], fk_clock);
    pos++; stall = 0;
}

void fk_stall(void)
{
    if (++stall > 300000L) fk_fail(fk_next() == FK_END ? 1 : 2, fk_next() == FK_END ? "script exhausted, the program still waits for input" : "the program does not take the next event");
}

/* ---- commands (script lines run at a quiet point, see script.h) ---------------------------------------------- */
static const char *const cmds[] = { "auto", "call", "set", "copy", "val", "crc", "crcp", "srand", "screen", "file", "note", "res", "dump", 0 };
int fk_is_command(const char *w) { int k; for (k = 0; cmds[k]; k++) if (!strcmp(w, cmds[k])) return 1; return 0; }

unsigned long fk_crc(unsigned long c, const unsigned char *p, unsigned long n)
{
    int k;
    c = ~c; while (n--) { c ^= *p++; for (k = 0; k < 8; k++) c = (c & 1) ? (c >> 1) ^ 0xedb88320UL : c >> 1; }
    return ~c;
}
void fk_out(const char *fmt, ...)           /* a result line: DUMP.TXT */
{
    va_list a; FILE *f = fopen("DUMP.TXT", "a");
    if (!f) return;
    va_start(a, fmt); vfprintf(f, fmt, a); va_end(a); fputc('\n', f); fclose(f);
}
typedef long (*fk_fn)(long, long, long, long);
void fk_command(const char *line)
{
    char w[16], a[5][48]; int n, k; unsigned char *p; long v;
    for (k = 0; k < 5; k++) a[k][0] = 0;
    n = sscanf(line, "%15s %47s %47s %47s %47s %47s", w, a[0], a[1], a[2], a[3], a[4]) - 1;
    if (!strcmp(w, "call")) {                   /* call @1:hex [args]: the game function, -3s convention */
        fk_fn f = (fk_fn)fk_addr(a[0]);
        v = f(fk_value(a[1]), fk_value(a[2]), fk_value(a[3]), fk_value(a[4]));
        if (!is_void(a[0])) fk_log("  returned %ld", v);   /* a void function's eax is whatever its code left there */
    } else if (!strcmp(w, "set")) {             /* set @2:hex W V */
        p = fk_addr(a[0]); k = atoi(a[1]); v = fk_value(a[2]);
        if (k == 1) *p = (unsigned char)v; else if (k == 2) *(short *)p = (short)v; else *(long *)p = v;
    } else if (!strcmp(w, "auto")) {            /* auto R C K: answers for waits inside later commands (R < 0: off) */
        fk_auto_row = (int)fk_value(a[0]); fk_auto_col = (int)fk_value(a[1]); fk_auto_key = (int)fk_value(a[2]);
    } else if (!strcmp(w, "copy")) {            /* copy @dst @src N */
        memcpy(fk_addr(a[0]), fk_addr(a[1]), (unsigned)fk_value(a[2]));
    } else if (!strcmp(w, "val")) {             /* val LABEL @x W: the value (signed) */
        p = fk_addr(a[1]); k = atoi(a[2]);
        fk_out("%s = %ld", a[0], k == 1 ? (long)*(signed char *)p : k == 2 ? (long)*(short *)p : *(long *)p);
    } else if (!strcmp(w, "crc")) {             /* crc LABEL @2:hex N */
        p = fk_addr(a[1]); v = fk_value(a[2]);
        fk_out("%s crc %08lx (%ld bytes)", a[0], fk_crc(0, p, (unsigned long)v), v);
    } else if (!strcmp(w, "crcp")) {            /* crcp LABEL @2:hex N: through the pointer at the address */
        p = P32_GET(*(P32T(uchar) *)fk_addr(a[1])); v = fk_value(a[2]);
        if (!p) fk_out("%s null pointer", a[0]); else fk_out("%s crc %08lx (%ld bytes)", a[0], fk_crc(0, p, (unsigned long)v), v);
    } else if (!strcmp(w, "srand")) {
        srand((unsigned)fk_value(a[0]));
    } else if (!strcmp(w, "file")) {            /* file NAME: size and CRC */
        FILE *f = fopen(a[0], "rb"); unsigned long c = 0, z = 0; unsigned char b[512]; int m;
        if (!f) fk_out("file %s missing", a[0]);
        else { while ((m = fread(b, 1, sizeof b, f)) > 0) { c = fk_crc(c, b, m); z += m; } fclose(f); fk_out("file %s bytes=%lu crc=%08lx", a[0], z, c); }
    } else if (!strcmp(w, "note")) {
        fk_out("-- %s", line + 5);
    } else if (!fk_program_command(w, n, a)) fk_log("unknown command %s", w);
}

/* ---- executed-function coverage (relink.py --cover): COVER.LST holds the map offsets of the game's C functions;
   before main (an XI entry in tests/fake/cover.asm) each one's first byte becomes INT 3; the handler records the
   function, puts the byte back and resumes it.  COVER.TXT at exit: the offsets of the functions that ran. */
static unsigned long *cov_off; static unsigned char *cov_byte, *cov_hit; static int cov_n;
extern void fk_exc3(void); extern unsigned short fk_ds;    /* tests/fake/cover.asm */
int fk_cover_hit(unsigned long eip)          /* called by fk_exc3 with the address of the INT 3 */
{
    unsigned long a = eip - (unsigned long)delta[1]; int lo = 0, hi = cov_n - 1, m;
    while (lo <= hi) {
        m = (lo + hi) / 2;
        if (cov_off[m] == a) { *(unsigned char *)eip = cov_byte[m]; cov_hit[m] = 1; return 1; }
        if (cov_off[m] < a) lo = m + 1; else hi = m - 1;
    }
    return 0;
}
static void cover_write(void)
{
    FILE *f = fopen("COVER.TXT", "w"); int k;
    if (!f) return;
    for (k = 0; k < cov_n; k++) if (cov_hit[k]) fprintf(f, "%lx\n", cov_off[k]);
    fclose(f);
}
void fk_cover_init(void)
{
    FILE *f = fopen("COVER.LST", "r"); unsigned long c, x; int k = 0;
    if (!f) return;
    if (fscanf(f, "anchor %lx %d", &c, &cov_n) != 2 || cov_n <= 0) { fclose(f); return; }
    delta[1] = (long)(unsigned long)fk_anchor - (long)c;
    cov_off = malloc(cov_n * sizeof *cov_off); cov_byte = malloc(cov_n); cov_hit = calloc(cov_n, 1);
    while (k < cov_n && fscanf(f, "%lx", &x) == 1) cov_off[k++] = x;    /* sorted by the host */
    fclose(f); cov_n = k;
    { union REGS r; struct SREGS g; segread(&g); *(unsigned short *)((unsigned char *)&fk_ds) = g.ds;
      memset(&r, 0, sizeof r); r.x.eax = 0x203; r.x.ebx = 3; r.x.ecx = g.cs; r.x.edx = (unsigned long)fk_exc3;
      int386x(0x31, &r, &r, &g); if (r.x.cflag) { fk_log("cover: DPMI 0203h refused"); return; } }
    for (k = 0; k < cov_n; k++) { unsigned char *p = (unsigned char *)(cov_off[k] + delta[1]); cov_byte[k] = *p; *p = 0xcc; }
    atexit(cover_write);
}
