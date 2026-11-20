/* Test framework, see t.h.  C89. */
#include <stdio.h>
#include <stdlib.h>
#include <stdarg.h>
#include <string.h>
#include <dos.h>
#include "t.h"

int t_fails;
int t_stub_counting;

struct t_regdef { const char *name; unsigned char *lo, *hi; };
extern const struct t_regdef t_regions[];  /* generated (STUBS.C), terminated by a null name */

/* Views (step 3.10): in the modular configuration the objects of a module's region or of the data stubs need not lie
   where the reference has them (globals that became members of a state struct live in the generated state object, a
   definitions object may order its remaining objects otherwise).  The runner then describes the region as the
   reference's sequence of objects, each read where it is now (a segment with p == 0 is n zero bytes); a region handed
   out by t_region() is then a key [lo, hi) into this table, the stub region keeps its labels as the key.  t_crc,
   t_crc_except and t_fill over a key [lo, hi) go through the segments, t_crc_stubdata / t_stubdata_size too: the
   values are the reference's.  The reference configuration has no views (an empty table): the functions below take
   their original paths unchanged - also on the stack, which some tests pin for the code under test (rest1, B035). */
struct t_viewseg { const unsigned char *p; unsigned n; };
struct t_viewdef { const unsigned char *lo, *hi; const struct t_viewseg *seg; };
extern const struct t_viewdef t_views[];   /* generated (STUBS.C), terminated by lo == 0 */
static unsigned long t_crc_v(unsigned long c, const void *p, unsigned n);
static unsigned long t_crc_except_v(const void *lo, const void *hi, const t_span *ex, int nex);
static void t_fill_v(void *lo, void *hi, int marker);

/* fflush + DOS commit (int 21h 68h) of stdout: DOSBox-X keeps a file's written data in host buffers until it is
   closed or committed, so without the commit a test killed by the session time limit leaves an empty result */
void t_flush(void)
{
    union REGS r;
    fflush(stdout); r.h.ah = 0x68; r.x.ebx = 1; intdos(&r, &r);
}

void t_line(const char *fmt, ...)
{
    va_list a;
    va_start(a, fmt); vprintf(fmt, a); va_end(a);
    putchar('\n'); t_flush();
}

void t_check(const char *what, long got, long want)
{
    if (got != want) t_fails++;
    printf("%-44s %ld", what, got);
    if (got != want) printf("   <-- expected %ld", want);
    putchar('\n'); t_flush();
}

void t_range(const char *what, long got, long lo, long hi)
{
    int bad = got < lo || got > hi;
    if (bad) t_fails++;
    printf("%-44s %ld  (allowed %ld..%ld)%s\n", what, got, lo, hi, bad ? "  <-- OUT OF RANGE" : ""); t_flush();
}

void t_measure(const char *what, long got, long lo, long hi)
{
    int bad = got < lo || got > hi; FILE *f = fopen("MEASURE.LOG", "a");
    if (bad) t_fails++;
    printf("%-44s within %ld..%ld: %s\n", what, lo, hi, bad ? "NO  <-- OUT OF RANGE" : "yes"); t_flush();
    if (f) { fprintf(f, "%-44s %ld  (allowed %ld..%ld)%s\n", what, got, lo, hi, bad ? "  <-- OUT OF RANGE" : ""); fclose(f); }
}

void t_prop(const char *what, int ok)
{
    if (ok) return;
    t_fails++; printf("property failed: %s\n", what); t_flush();
}

void t_hex(const char *label, const void *p, unsigned n)
{
    const unsigned char *b = (const unsigned char *)p;
    printf("%s=", label);
    while (n--) printf("%02x", *b++);
    putchar('\n'); t_flush();
}

int t_done(void)
{
    printf("%s\n", t_fails ? "FAILED" : "PASSED"); t_flush();
    return t_fails != 0;
}

unsigned long t_crc(unsigned long c, const void *p, unsigned n)     /* table-driven; the same values as bitwise */
{
    static unsigned long tab[256]; static int ready;
    const unsigned char *b = (const unsigned char *)p; unsigned long v; int k, j;
    if (t_views[0].lo) return t_crc_v(c, p, n);
    if (!ready) {
        for (k = 0; k < 256; k++) { v = k; for (j = 0; j < 8; j++) v = (v & 1) ? (v >> 1) ^ 0xedb88320UL : v >> 1; tab[k] = v; }
        ready = 1;
    }
    c = ~c;
    while (n--) c = tab[(c ^ *b++) & 0xff] ^ (c >> 8);
    return ~c;
}

extern unsigned char t_stubdata_lo[], t_stubdata_hi[];   /* generated (STUBDATA.ASM) */
unsigned long t_crc_stubdata(void) { return t_crc(0, t_stubdata_lo, (unsigned)(t_stubdata_hi - t_stubdata_lo)); }
unsigned t_stubdata_size(void)
{
    const struct t_viewdef *v; const struct t_viewseg *g; unsigned n = 0;
    for (v = t_views; v->lo; v++) if (v->lo == t_stubdata_lo && v->hi == t_stubdata_hi) { for (g = v->seg; g->n; g++) n += g->n; return n; }
    return (unsigned)(t_stubdata_hi - t_stubdata_lo);
}

unsigned long t_crc_long(unsigned long c, long v)
{
    unsigned char b[4];
    b[0] = (unsigned char)v; b[1] = (unsigned char)(v >> 8); b[2] = (unsigned char)(v >> 16); b[3] = (unsigned char)(v >> 24);
    return t_crc(c, b, 4);
}

static unsigned long t_state = 1;
void t_seed(unsigned long s) { t_state = s; }
unsigned long t_rand(void)
{
    unsigned long hi, lo;
    t_state = t_state * 1103515245UL + 12345UL; hi = (t_state >> 16) & 0xffff;
    t_state = t_state * 1103515245UL + 12345UL; lo = (t_state >> 16) & 0xffff;
    return (hi << 16) | lo;
}
unsigned t_rand_n(unsigned n) { return (unsigned)(t_rand() % n); }

void t_fill(void *lo, void *hi, int marker)
{
    if (t_views[0].lo) { t_fill_v(lo, hi, marker); return; }
    memset(lo, marker, (unsigned)((unsigned char *)hi - (unsigned char *)lo));
}

unsigned long t_crc_except(const void *lo, const void *hi, const t_span *ex, int nex)
{
    const unsigned char *p = (const unsigned char *)lo, *e = (const unsigned char *)hi, *next, *s;
    unsigned long c = 0; int k;
    if (t_views[0].lo) return t_crc_except_v(lo, hi, ex, nex);
    while (p < e) {
        next = e;                           /* the nearest excluded span at or after p */
        for (k = 0; k < nex; k++) { s = (const unsigned char *)ex[k].p; if (s + ex[k].n > p && s < next) next = s; }
        if (next > p) { c = t_crc(c, p, (unsigned)(next - p)); p = next; }
        for (k = 0; k < nex; k++) { s = (const unsigned char *)ex[k].p; if (s <= p && s + ex[k].n > p) p = s + ex[k].n; }
    }
    return c;
}

/* the view paths (modular configuration only) */
static const struct t_viewseg *t_view(const void *lo, const void *hi)
{
    const struct t_viewdef *v;
    for (v = t_views; v->lo; v++) if (v->lo == (const unsigned char *)lo && v->hi == (const unsigned char *)hi) return v->seg;
    return 0;
}
static const unsigned char t_zeros[64];
static unsigned long t_crc_raw(unsigned long c, const unsigned char *b, unsigned n)
{
    static unsigned long tab[256]; static int ready; unsigned long v; int k, j;
    if (!ready) {
        for (k = 0; k < 256; k++) { v = k; for (j = 0; j < 8; j++) v = (v & 1) ? (v >> 1) ^ 0xedb88320UL : v >> 1; tab[k] = v; }
        ready = 1;
    }
    c = ~c;
    while (n--) c = tab[(c ^ *b++) & 0xff] ^ (c >> 8);
    return ~c;
}
static unsigned long t_crc_seg(unsigned long c, const struct t_viewseg *g)
{
    unsigned k;
    if (g->p) return t_crc_raw(c, g->p, g->n);
    for (k = 0; k < g->n; k += sizeof t_zeros) c = t_crc_raw(c, t_zeros, g->n - k < sizeof t_zeros ? g->n - k : sizeof t_zeros);
    return c;
}
static unsigned long t_crc_v(unsigned long c, const void *p, unsigned n)
{
    const struct t_viewseg *v = t_view(p, (const unsigned char *)p + n);
    if (!v) return t_crc_raw(c, (const unsigned char *)p, n);
    for (; v->n; v++) c = t_crc_seg(c, v);
    return c;
}
static unsigned long t_crc_except_raw(unsigned long c, const unsigned char *p, const unsigned char *e, const t_span *ex, int nex)
{
    const unsigned char *next, *s; int k;
    while (p < e) {
        next = e;
        for (k = 0; k < nex; k++) { s = (const unsigned char *)ex[k].p; if (s + ex[k].n > p && s < next) next = s; }
        if (next > p) { c = t_crc_raw(c, p, (unsigned)(next - p)); p = next; }
        for (k = 0; k < nex; k++) { s = (const unsigned char *)ex[k].p; if (s <= p && s + ex[k].n > p) p = s + ex[k].n; }
    }
    return c;
}
static unsigned long t_crc_except_v(const void *lo, const void *hi, const t_span *ex, int nex)
{
    const struct t_viewseg *v = t_view(lo, hi); unsigned long c = 0;
    if (!v) return t_crc_except_raw(0, (const unsigned char *)lo, (const unsigned char *)hi, ex, nex);
    for (; v->n; v++) c = v->p ? t_crc_except_raw(c, v->p, v->p + v->n, ex, nex) : t_crc_seg(c, v);
    return c;
}
static void t_fill_v(void *lo, void *hi, int marker)
{
    const struct t_viewseg *v = t_view(lo, hi);
    if (!v) { memset(lo, marker, (unsigned)((unsigned char *)hi - (unsigned char *)lo)); return; }
    for (; v->n; v++) if (v->p) memset((void *)v->p, marker, v->n);
}

int t_region(const char *name, unsigned char **lo, unsigned char **hi)
{
    const struct t_regdef *r;
    for (r = t_regions; r->name; r++)
        if (!strcmp(r->name, name)) { *lo = r->lo; *hi = r->hi; return 1; }
    *lo = *hi = 0;
    return 0;
}

void t_stub_reset(void) { int k; for (k = 0; k < t_stub_count; k++) t_stub_hits[k] = 0; }

int t_stub_report(void)
{
    int k, n = 0;
    for (k = 0; k < t_stub_count; k++) if (t_stub_hits[k]) { printf(" %s x%d", t_stub_name[k], t_stub_hits[k]); n++; }
    return n;
}

void test_unexpected(int k)
{
    if (k >= 0 && k < t_stub_count) t_stub_hits[k]++;
    if (t_stub_counting) return;
    printf("FAILED: unexpected call into stub %d %s\n", k, k >= 0 && k < t_stub_count ? t_stub_name[k] : "?");
    t_flush();
    exit(2);
}
