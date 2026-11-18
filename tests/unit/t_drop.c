/* Class 2 unit test with a state fixture on CODE.2 (docs/REFACTOR.md, section 5.5 "State fixtures"): drop the
   inventory of a party member onto the floor, FUN_0001ca38 of m1c704 (combat arithmetic and advancement), from the
   unmodified object build/CODE2/cc/M1C704.OBJ.  The state it reads and writes belongs to OTHER modules: the party
   records B000718e0_iO, the party position B000755d0_ao / B000755d4_ak, the floor-object list B00067618_e7 and the
   level header B00075618_b1 (count n4, width w).  They are generated data stubs (zero, of the map's size) that the
   driver sets by name - the pattern for CODE.2, whose state is spread over many modules.
   Per case: party member, number of items, list count before; result: the count after, a CRC of the list, and the
   property "nothing else changed" - the CRC of the party records (the function copies, it does not clear the
   inventory) and of m1c704's own data (t_region) is the same before and after. */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "world.h"
#include "t.h"
/* covers: FUN_0001ca38 */
extern void FUN_0001ca38(int who);
extern struct PC B000718e0_iO[4];
extern int B000755d0_ao, B000755d4_ak;
extern unsigned char B00067618_e7[6600];

int main(void)
{
    int who, n, start, k, changed = 0, cases = 0; unsigned long before, after, list; unsigned char *dlo, *dhi, *blo, *bhi;
    t_check("region m1c704.data known", t_region("m1c704.data", &dlo, &dhi), 1);
    if (!t_region("m1c704.bss", &blo, &bhi)) blo = bhi = 0;
    for (who = 0; who < 4; who++) for (n = 0; n <= 21; n += 3) for (start = 0; start <= 99; start += 33) {
        t_seed(who * 1000 + n * 10 + start);
        memset(B00067618_e7, 0x5a, sizeof B00067618_e7); memset(B000718e0_iO, 0, sizeof B000718e0_iO);
        for (k = 0; k < 21; k++) B000718e0_iO[who].inv[k] = k < n && t_rand_n(4) ? (short)t_rand_n(336) : -1;
        B000755d0_ao = 0x48000 + t_rand_n(16) * 0x10000; B000755d4_ak = 0x38000 + t_rand_n(16) * 0x10000;
        B00075618_b1.w = 30; B00075618_b1.n4 = (short)start;
        before = t_crc(t_crc(0, B000718e0_iO, sizeof B000718e0_iO), dlo, (unsigned)(dhi - dlo));
        if (blo) before = t_crc(before, blo, (unsigned)(bhi - blo));
        FUN_0001ca38(who);
        after = t_crc(t_crc(0, B000718e0_iO, sizeof B000718e0_iO), dlo, (unsigned)(dhi - dlo));
        if (blo) after = t_crc(after, blo, (unsigned)(bhi - blo));
        list = t_crc(0, B00067618_e7, sizeof B00067618_e7); cases++; if (before != after) changed++;
        t_line("drop.w%d.n%d.s%d count=%d list=%08lx first=%04x,%08x,%04x rest=%s", who, n, start, B00075618_b1.n4, list,
               *(unsigned short *)(B00067618_e7 + 14), *(unsigned *)(B00067618_e7 + 4), *(unsigned short *)(B00067618_e7 + 12), before == after ? "same" : "CHANGED");
    }
    t_check("cases that changed the party or the module's data", changed, 0);
    return t_done();
}
