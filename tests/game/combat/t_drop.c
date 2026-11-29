/* Class 2 unit test with a state fixture on CODE.2 (docs/REFACTOR.md, section 5.5 "State fixtures"): drop the
   inventory of a party member onto the floor, party_drop_pack_inline of m1c704 (combat arithmetic and advancement), from the
   unmodified object build/CODE2/cc/M1C704.OBJ.  The state it reads and writes belongs to OTHER modules: the party
   records g_party, the party position g_party_x / g_party_y, the floor-object list g_floor_items and the
   level header g_level_header (count n4, width w).  They are generated data stubs (zero, of the map's size) that the
   driver sets by name - the pattern for CODE.2, whose state is spread over many modules.
   Per case: party member, number of items, list count before; result: the count after, a CRC of the list, and the
   property "nothing else changed" - the CRC of the party records (the function copies, it does not clear the
   inventory) and of m1c704's own data (t_region) is the same before and after. */
/* branch-review: party_drop_pack_inline CODE2 (4.S9)
 *   source: src/game/combat/combat.c at phase3; case ids of tests/expected/code2/drop.txt
 *   loop#1  inventory slots 0..20: exit at the bound drop.w0.n0.s0; no early exit (continue only)
 *   if#1    slot empty: skipped drop.w0.n0.s0 (count unchanged); item dropped drop.w0.n3.s0 (count=3)
 *   if#2    list below 100: count raised drop.w0.n3.s0; full (100) kept drop.w0.n3.s99 (B059: shifted before the test)
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 *   4.G3: g_party_x and g_party_y are members of g_world (gw->party_x, gw->party_y; include/c2state.h): no -oa
 *         memory nodes, other registers and addressing; the text is otherwise as the earlier lanes left it, the
 *         branches are those above (rule 2a)
 *   mutate-branches: 3 of 3 killed (CONFIG=modular)
 */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "world.h"
#include "t.h"
/* covers: party_drop_pack_inline */
extern void party_drop_pack_inline(int who);
extern struct party_member g_party[4];
extern int g_party_x, g_party_y;
extern unsigned char g_floor_items[6600];

int main(void)
{
    int who, n, start, k, changed = 0, cases = 0; unsigned long before, after, list; unsigned char *dlo, *dhi, *blo, *bhi;
    t_check("region m1c704.data known", t_region("m1c704.data", &dlo, &dhi), 1);
    if (!t_region("m1c704.bss", &blo, &bhi)) blo = bhi = 0;
    for (who = 0; who < 4; who++) for (n = 0; n <= 21; n += 3) for (start = 0; start <= 99; start += 33) {
        t_seed(who * 1000 + n * 10 + start);
        memset(g_floor_items, 0x5a, sizeof g_floor_items); memset(g_party, 0, sizeof g_party);
        for (k = 0; k < 21; k++) g_party[who].inv[k] = k < n && t_rand_n(4) ? (short)t_rand_n(336) : -1;
        g_party_x = 0x48000 + t_rand_n(16) * 0x10000; g_party_y = 0x38000 + t_rand_n(16) * 0x10000;
        g_level_header.width = 30; g_level_header.n_floor_items = (short)start;
        before = t_crc(t_crc(0, g_party, sizeof g_party), dlo, (unsigned)(dhi - dlo));
        if (blo) before = t_crc(before, blo, (unsigned)(bhi - blo));
        party_drop_pack_inline(who);
        after = t_crc(t_crc(0, g_party, sizeof g_party), dlo, (unsigned)(dhi - dlo));
        if (blo) after = t_crc(after, blo, (unsigned)(bhi - blo));
        list = t_crc(0, g_floor_items, sizeof g_floor_items); cases++; if (before != after) changed++;
        t_line("drop.w%d.n%d.s%d count=%d list=%08lx first=%04x,%08x,%04x rest=%s", who, n, start, g_level_header.n_floor_items, list,
               *(unsigned short *)(g_floor_items + 14), *(unsigned *)(g_floor_items + 4), *(unsigned short *)(g_floor_items + 12), before == after ? "same" : "CHANGED");
    }
    t_check("cases that changed the party or the module's data", changed, 0);
    return t_done();
}
