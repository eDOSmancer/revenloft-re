/* The whole data stub region's CRC (manifest option `stubcrc`; lane 4.X2).  C89.

   t_crc_stubdata() (t.c) covers t_stubdata_lo .. t_stubdata_hi, and in a stub region of more than 64 KB the label
   t_stubdata_hi lies at its offset modulo 64 KB (WASM writes 16-bit PUBDEF offsets), so it covers only (size mod 64 KB)
   bytes there.  For a test marked `stubcrc` the runner links this file, makes the driver's t_done t_done_stubcrc (a
   #define line ahead of its text) and generates (STUBS.C) the region's size as in the reference, t_stubdata_total, and - where
   the modular configuration reads the region through a view (state members, PERTURB's gaps) - the key of a view of
   the whole region, t_stubfull_key.  The driver's t_done() then prints one more line before PASSED / FAILED:

       stubdata.all crc=<CRC of the whole region at the end of the run> size=<its size>

   so that the expected files of such a test only gain that line.  `stubcrc=X,...` leaves the objects X out (their
   bytes do not enter the CRC; generated t_stubcrc_ex): pointers the test stores into a stub at run time (the item and
   monster type tables, g_item_types / g_monster_types) hold addresses of the heap or of the driver's data, which
   depend on the layout of the link, not on behaviour. */
#include <stdio.h>
#include "t.h"

extern unsigned char t_stubdata_lo[];                  /* generated (STUBDATA.ASM) */
extern const unsigned long t_stubdata_total;           /* generated (STUBS.C) */
extern const unsigned char *const t_stubfull_key[2];   /* generated (STUBS.C): a view key, or 0 */
extern const t_span t_stubcrc_ex[];                    /* generated (STUBS.C): the objects stubcrc=X,... leaves out */
extern const int t_stubcrc_nex;

unsigned long t_crc_stubdata_all(void);
unsigned long t_stubdata_size_all(void);
int t_done_stubcrc(void);

unsigned long t_crc_stubdata_all(void)
{
    if (t_stubfull_key[0]) return t_crc_except(t_stubfull_key[0], t_stubfull_key[1], t_stubcrc_ex, t_stubcrc_nex);
    return t_crc_except(t_stubdata_lo, t_stubdata_lo + t_stubdata_total, t_stubcrc_ex, t_stubcrc_nex);
}

unsigned long t_stubdata_size_all(void) { return t_stubdata_total; }

int t_done_stubcrc(void)
{
    t_line("stubdata.all crc=%08lx size=%lu", t_crc_stubdata_all(), t_stubdata_size_all());
    return t_done();
}
