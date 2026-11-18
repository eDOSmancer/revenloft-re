/* Prototype test (docs/REFACTOR.md, section 5.8): "no sound device keeps the sound code quiet".  The two sound
   modules of CODE.2 (digital effects m37d20, music m38210) as unmodified objects, in the state they are in when the
   system start-up has NOT called their init functions FUN_00037d20 / FUN_000382bc (it skips both when the device
   word of the configuration block is 0x71, "none": m3e340.c FUN_0003f2ec).  Every other function of the two modules
   is called once with zero arguments; every symbol outside the two modules is a generated stub that counts.
   TWIN TEST: `testexe.py CODE.1 ... m37d20 m38210 --twin --stubs` runs it on CODE.1's m1c2d0 / m1b060.
   Expected: no call reaches the sound library (the AIL thunks FUN_00045xxx / FUN_00046xxx of a45680.asm). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#define STUB_NAMES
#include "STUBS.H"
static int hits[STUB_COUNT + 1];
void test_unexpected(int k) { hits[k]++; }
typedef int (*fn5)(int, int, int, int, int);
extern int FUN_00037ecc(int, int, int, int, int);
extern int FUN_00037f24(int, int, int, int, int);
extern int FUN_00037ff0(int, int, int, int, int);
extern int FUN_00038020(int, int, int, int, int);
extern int FUN_00038078(int, int, int, int, int);
extern int FUN_00038098(int, int, int, int, int);
extern int FUN_000380dc(int, int, int, int, int);
extern int FUN_000380e8(int, int, int, int, int);
extern int FUN_00038110(int, int, int, int, int);
extern int FUN_00038164(int, int, int, int, int);
extern int FUN_00038168(int, int, int, int, int);
extern int FUN_00038210(int, int, int, int, int);
extern int FUN_000385d4(int, int, int, int, int);
extern int FUN_00038670(int, int, int, int, int);
extern int FUN_000386c4(int, int, int, int, int);
extern int FUN_0003871c(int, int, int, int, int);
extern int FUN_0003873c(int, int, int, int, int);
extern int FUN_0003878c(int, int, int, int, int);
extern int FUN_0003885c(int, int, int, int, int);
extern int FUN_00038884(int, int, int, int, int);
extern int FUN_000388e4(int, int, int, int, int);
extern int FUN_000388f0(int, int, int, int, int);
extern int FUN_000388fc(int, int, int, int, int);
extern int FUN_000389e4(int, int, int, int, int);
extern int FUN_00038ae0(int, int, int, int, int);
extern int FUN_00038c54(int, int, int, int, int);
extern int FUN_00038ce8(int, int, int, int, int);
extern int FUN_00038dcc(int, int, int, int, int);
extern int FUN_00038e30(int, int, int, int, int);
extern int FUN_00038e58(int, int, int, int, int);
extern int FUN_00038ef0(int, int, int, int, int);
extern int FUN_00038f58(int, int, int, int, int);
extern int FUN_00039008(int, int, int, int, int);
extern int FUN_00039048(int, int, int, int, int);
extern int FUN_00039050(int, int, int, int, int);
extern int FUN_00039058(int, int, int, int, int);
extern int FUN_00039098(int, int, int, int, int);
extern int FUN_000390a0(int, int, int, int, int);
extern int FUN_000390a8(int, int, int, int, int);

static const struct { const char *name; fn5 f; } T[] = {
    { "FUN_00037ecc", FUN_00037ecc },
    { "FUN_00037f24", FUN_00037f24 },
    { "FUN_00037ff0", FUN_00037ff0 },
    { "FUN_00038020", FUN_00038020 },
    { "FUN_00038078", FUN_00038078 },
    { "FUN_00038098", FUN_00038098 },
    { "FUN_000380dc", FUN_000380dc },
    { "FUN_000380e8", FUN_000380e8 },
    { "FUN_00038110", FUN_00038110 },
    { "FUN_00038164", FUN_00038164 },
    { "FUN_00038168", FUN_00038168 },
    { "FUN_00038210", FUN_00038210 },
    { "FUN_000385d4", FUN_000385d4 },
    { "FUN_00038670", FUN_00038670 },
    { "FUN_000386c4", FUN_000386c4 },
    { "FUN_0003871c", FUN_0003871c },
    { "FUN_0003873c", FUN_0003873c },
    { "FUN_0003878c", FUN_0003878c },
    { "FUN_0003885c", FUN_0003885c },
    { "FUN_00038884", FUN_00038884 },
    { "FUN_000388e4", FUN_000388e4 },
    { "FUN_000388f0", FUN_000388f0 },
    { "FUN_000388fc", FUN_000388fc },
    { "FUN_000389e4", FUN_000389e4 },
    { "FUN_00038ae0", FUN_00038ae0 },
    { "FUN_00038c54", FUN_00038c54 },
    { "FUN_00038ce8", FUN_00038ce8 },
    { "FUN_00038dcc", FUN_00038dcc },
    { "FUN_00038e30", FUN_00038e30 },
    { "FUN_00038e58", FUN_00038e58 },
    { "FUN_00038ef0", FUN_00038ef0 },
    { "FUN_00038f58", FUN_00038f58 },
    { "FUN_00039008", FUN_00039008 },
    { "FUN_00039048", FUN_00039048 },
    { "FUN_00039050", FUN_00039050 },
    { "FUN_00039058", FUN_00039058 },
    { "FUN_00039098", FUN_00039098 },
    { "FUN_000390a0", FUN_000390a0 },
    { "FUN_000390a8", FUN_000390a8 },
};
static int is_ail(const char *n)            /* the sound library: CODE.2 a45680.asm; CODE.1 a1e3b4.asm and m1f750.c */
{
    unsigned long a = strncmp(n, "FUN_", 4) ? 0 : strtoul(n + 4, 0, 16);
#ifdef TEST_CODE1
    return (a >= 0x1e3b4UL && a < 0x1ede0UL) || a >= 0x1f750UL;
#else
    return a >= 0x45680UL && a < 0x474e0UL;
#endif
}
int main(void)
{
    int i, k, ail = 0, other = 0, quiet = 0;
    for (i = 0; i < (int)(sizeof T / sizeof T[0]); i++) {
        for (k = 0; k < STUB_COUNT; k++) hits[k] = 0;
        printf("%s:", T[i].name); fflush(stdout);
        T[i].f(0, 0, 0, 0, 0);
        for (k = 0, other = 0; k < STUB_COUNT; k++) if (hits[k]) {
            printf(" %s x%d", stub_name[k], hits[k]); other++;
            if (stub_name[k][0] == '_' || is_ail(stub_name[k])) ail++;
        }
        if (!other) { printf(" quiet"); quiet++; }
        printf("\n"); fflush(stdout);
    }
    printf("%d functions called, %d reach no stub, calls into the sound library: %d\n%s\n", i, quiet, ail, ail ? "FAILED" : "PASSED");
    return ail != 0;
}
