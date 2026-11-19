/* Unit test, both tool chains: the C library's random generator rand / srand (CODE.1: 9.5 library, CODE.2: 10.0a
   library) as the reference of step 3.4: initial values without srand, the first values after srand(seed) and a CRC
   of the first 100000 values for a set of seeds, and reseeding in the middle of a sequence.  Its modular-only
   twin t_rng2.c prints the same lines for src/core/rng.c (rng_seed / rng_next); the expected files are identical. */
#include <stdio.h>
#include <stdlib.h>
#include "t.h"
#define SEED(s) srand(s)
#define NEXT() rand()
static const unsigned seeds[] = { 0, 1, 2, 3, 7, 42, 100, 255, 256, 1000, 4660, 12345, 0x7fff, 0x8000, 0xdead, 0xffff,
                                  0x10000, 0x12345678, 0x7fffffff, 0x80000000, 0xfffffffe, 0xffffffff };
int main(void)
{
    int i, k, v, bad = 0; unsigned long crc; unsigned vals[4];
    /* the state before any srand */
    for (i = 0; i < 4; i++) vals[i] = NEXT();
    t_line("rng.init %u %u %u %u", vals[0], vals[1], vals[2], vals[3]);
    for (i = 0; i < (int)(sizeof seeds / sizeof seeds[0]); i++) {
        SEED(seeds[i]); crc = 0;
        for (k = 0; k < 4; k++) vals[k] = NEXT();
        SEED(seeds[i]);
        for (k = 0; k < 100000; k++) { v = NEXT(); if (v < 0 || v > 0x7fff) bad++; crc = t_crc_long(crc, v); }
        t_line("rng.s%08x first=%u,%u,%u,%u crc=%08lx", seeds[i], vals[0], vals[1], vals[2], vals[3], crc);
    }
    /* reseeding inside a sequence: the generator carries nothing but its seed */
    crc = 0;
    for (i = 0; i < 2000; i++) {
        SEED(seeds[i % 22] + i); for (k = 0; k < i % 5; k++) crc = t_crc_long(crc, NEXT());
        crc = t_crc_long(crc, NEXT());
    }
    t_line("rng.reseed crc=%08lx", crc);
    t_check("values out of 0..0x7fff", bad, 0);
    return t_done();
}
