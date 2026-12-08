/* Fix test (phase 6, docs/fixes.md FIX_B099), CODE.1 / CODE.2 twins: the checked heap's free of a null pointer
   (src/platform/common/heap.c).  The original tests the header address ptr - 10 for null, so pf_mem_free(0) misses the
   warning and reads the magic word below address 0 (a fault); with FIX_B099 the pointer itself is tested: the warning
   "Attempt to free NULL pointer" is given and nothing else happens.  A block from pf_mem_alloc is freed as before (no
   warning, no fatal error; a second free is not probed: what it finds depends on the C library's free).  Expected values
   written by hand (tests/expected-fix/). */
#include <stdio.h>
#include <string.h>
#include "fixes.h"
#include "t.h"
extern void pf_mem_free(void *); extern void *pf_mem_alloc(int);
static int warns, fatals; static char last[64];
void pf_host_warn(char *s, int k) { warns++; strncpy(last, s, sizeof last - 1); (void)k; }
void pf_host_fatal(char *s) { fatals++; strncpy(last, s, sizeof last - 1); }

int main(void)
{
    void *p;
    t_check("fix.B099 switch on", FIX_B099, 1);
    pf_mem_free(0);
    t_check("free(0) warnings", warns, 1);
    t_check("free(0) fatal errors", fatals, 0);
    t_line("free(0) message: %s", last);
    p = pf_mem_alloc(16); warns = fatals = 0; last[0] = 0;
    pf_mem_free(p);
    t_check("free(block) warnings", warns, 0);
    t_check("free(block) fatal errors", fatals, 0);
    return t_done();
}
