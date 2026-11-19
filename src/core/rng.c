/* @modular CODE1 CODE2 */
/* The game's random generator (docs/REFACTOR.md, step 3.4): the C library's rand / srand of the Watcom runtime,
   written out, so that the sequence stays the one of the original programs (tests rng1 / rng2 pin it).
   rng_seed(s) sets the state, rng_next() returns 0 .. 0x7fff.  The state is 1 until the first rng_seed.
   (One initialised long, like the library's seed: the unit tests link this object where they used to link the
   library's rand, and the 4 bytes of data keep the addresses of everything behind it the same.) */
static unsigned long rng_state = 1;
void rng_seed(unsigned seed) { rng_state = seed; }
int rng_next(void)
{
    rng_state = rng_state * 1103515245UL + 12345UL;
    return (int)((rng_state >> 16) & 0x7fff);
}
