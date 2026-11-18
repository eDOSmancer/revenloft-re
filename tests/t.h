/* Test framework (docs/REFACTOR.md, section 5.5).  Plain C89, no dependencies; compiles with Watcom 9.5b and 10.0a
   (`wcc386 -3s -s`), later with other compilers.

   A test is a `main` that prints one line per case and ends with t_done(), which prints PASSED or FAILED as the
   last line.  The printed text is the result: `make goldens` stores it (tests/expected/), `make test` compares it.
   Hand-written expectations are properties only (t_check / t_range / t_prop); everything else is a captured value.

   Conventions
   - case lines:   <case id> <key>=<value> ...        e.g.   dice.d20 crc=584824a2
   - every test source declares the functions it certifies in a comment line
         covers: FUN_0002c328 FUN_0002c124
     (tools/refactor/coverage.py reads these; twin tests name CODE.2's functions, the CODE.1 twins are derived)
   - twin tests are written with CODE.2's names and translated for CODE.1 (docs/refactor/twins.csv); where the twins
     differ the expected value is V(code1, code2) - those lines are the list of differences
   - the driver is compiled with -dTEST_CODE1 or -dTEST_CODE2
   - calls into generated stubs (STUBS.C, made by tools/refactor/testrun.py) end in test_unexpected(), defined in
     t.c: it fails the test with the stub's name, or only counts when t_stub_counting is set */
#ifndef T_H
#define T_H

#ifdef TEST_CODE1
#define V(code1, code2) (code1)
#define T_PROG "CODE.1"
#else
#define V(code1, code2) (code2)
#define T_PROG "CODE.2"
#endif

extern int t_fails;                         /* property failures so far */

/* output */
void t_line(const char *fmt, ...);          /* printf + flush (output survives a crash of the test) */
void t_check(const char *what, long got, long want);          /* property: equal; one line */
void t_range(const char *what, long got, long lo, long hi);   /* property: lo <= got <= hi; one line */
void t_measure(const char *what, long got, long lo, long hi);  /* t_range for measured values (real time): the
                                            output says only in range or not (stable goldens); the value goes to
                                            MEASURE.LOG in the test's directory, which is not compared */
void t_prop(const char *what, int ok);      /* counts a failure, prints a line only when it fails */
void t_hex(const char *label, const void *p, unsigned n);     /* label=<hex bytes> as one line */
int t_done(void);                           /* last line PASSED / FAILED; returns the exit status for main */

void t_flush(void);                         /* fflush + DOS commit of stdout (the t_ output functions do it; call it after
                                               printf lines of your own that must survive a hang) */

/* CRC-32 (IEEE); start with 0, chain by passing the previous value */
unsigned long t_crc(unsigned long crc, const void *p, unsigned n);
unsigned long t_crc_long(unsigned long crc, long v);          /* the 4 bytes of v, little endian */

/* seeded generator, independent of the C library's rand (32-bit LCG, high bits used) */
void t_seed(unsigned long seed);
unsigned long t_rand(void);                 /* 0 .. 0xffffffff */
unsigned t_rand_n(unsigned n);              /* 0 .. n - 1 (n > 0) */

/* state dumps.  A span is an object the function under test may write; t_crc_except() CRCs [lo, hi) without them. */
typedef struct { const void *p; unsigned n; } t_span;
#define T_SPAN(obj) { (const void *)&(obj), sizeof(obj) }
void t_fill(void *lo, void *hi, int marker);
unsigned long t_crc_except(const void *lo, const void *hi, const t_span *except, int nexcept);
/* the data of a linked module of the exact build, as the test runner generated it from docs/refactor/globals.csv
   (manifest option region=<module>.<data|bss>): 0 if the region is not known */
int t_region(const char *name, unsigned char **lo, unsigned char **hi);

/* all data stubs of the test (STUBDATA.ASM, generated: the imported data objects in address order with their map
   sizes), without naming the first or last one: their CRC and size */
unsigned long t_crc_stubdata(void);
unsigned t_stubdata_size(void);

/* generated stubs */
extern int t_stub_counting;                 /* 0: a stub call fails the test (default); 1: count in t_stub_hits */
extern const int t_stub_count;
extern const char *const t_stub_name[];
extern int t_stub_hits[];
void t_stub_reset(void);
int t_stub_report(void);                    /* prints " name xN" per hit stub; returns the number of distinct stubs hit */
void test_unexpected(int k);

#endif
