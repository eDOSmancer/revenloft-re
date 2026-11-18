/* TWIN TEST (testexe.py CODE.1 ... a476f0 --twin runs it on CODE.1's a1db80; the output is the same text).
   Prototype unit test (docs/REFACTOR.md, section 5.5): the LZSS unpacker of CODE.2, FUN_00047700, taken as the
   unmodified object of the byte-exact build (build/CODE2/cc/A476F0.OBJ) and linked against fakes for the three
   symbols it imports: the byte source FUN_0003f9e4, the byte sink FUN_0003fa30 and the "done" flag B0007b6c2_dS.
   Vectors are made here by a small compressor of the same format; each line of output is one test case.
   Build and run: tools/refactor/testexe.py (one DOSBox-X run: compile, link, execute). */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>

extern void FUN_00047700(void);             /* the code under test (assembler; no arguments, all registers kept) */
unsigned char B0007b6c2_dS;                 /* fake: the sink's "done" flag, which stops the unpacker */

static unsigned char in[20000], out[9000], plain[9000];
static unsigned nin, pin, nout, want, src_calls, sink_calls;

unsigned short FUN_0003f9e4(void)           /* fake byte source */
{
    src_calls++;
    if (pin >= nin) { B0007b6c2_dS = 1; return 0; }
    return in[pin++];
}
void FUN_0003fa30(int c)                    /* fake byte sink: the caller pushes 16 bits, only the low byte counts */
{
    sink_calls++;
    if (nout < sizeof out) out[nout++] = (unsigned char)c;
    if (nout >= want) B0007b6c2_dS = 1;
}

/* compressor: 4096-byte ring filled with 0xfe, write position 0xfee, flag bits LSB first (1 = literal),
   match = position low byte, (position >> 4 & 0xf0) | (length - 3), length 3..18 */
static unsigned pack(const unsigned char *p, unsigned n, int greedy)
{
    static unsigned char ring[4096], tmp[4096];
    unsigned r = 0xfee, i = 0, o = 0, flagpos = 0, bit = 8, k, pos, best, bestpos, len;
    memset(ring, 0xfe, sizeof ring);
    while (i < n) {
        if (bit == 8) { flagpos = o; in[o++] = 0; bit = 0; }
        best = 0; bestpos = 0;
        if (greedy) for (pos = 0; pos < 4096; pos++) {
            if (ring[pos] != p[i]) continue;
            memcpy(tmp, ring, sizeof ring);                 /* the unpacker reads the ring while it writes it */
            for (len = 0; len < 18 && i + len < n && tmp[(pos + len) & 0xfff] == p[i + len]; len++) tmp[(r + len) & 0xfff] = p[i + len];
            if (len > best) { best = len; bestpos = pos; }
        }
        if (best >= 3) {
            in[o++] = (unsigned char)bestpos; in[o++] = (unsigned char)(((bestpos >> 4) & 0xf0) | (best - 3));
            for (k = 0; k < best; k++) { ring[r] = p[i++]; r = (r + 1) & 0xfff; }
        } else {
            in[flagpos] |= 1 << bit; in[o++] = p[i]; ring[r] = p[i++]; r = (r + 1) & 0xfff;
        }
        bit++;
    }
    return o;
}

static unsigned long crc(const unsigned char *p, unsigned n)
{
    unsigned long c = 0xffffffffUL; unsigned k;
    while (n--) { c ^= *p++; for (k = 0; k < 8; k++) c = (c >> 1) ^ (0xedb88320UL & (0 - (c & 1))); }
    return ~c;
}

static int fails;
static void run(const char *name, unsigned n, int greedy, unsigned cut)
{
    nin = pack(plain, n, greedy); if (cut) nin = cut;
    pin = nout = src_calls = sink_calls = 0; want = n; B0007b6c2_dS = 0; memset(out, 0xaa, sizeof out);
    FUN_00047700();
    if (!cut && (nout != n || memcmp(out, plain, n))) fails++;
    printf("%-22s in %5u out %5u src %5u sink %5u crc %08lx %s\n", name, nin, nout, src_calls, sink_calls, crc(out, nout),
           cut ? "-" : (nout == n && !memcmp(out, plain, n)) ? "ok" : "FAIL");
}

int main(void)
{
    unsigned k, n; char name[32];
    for (k = 0; k < 8192; k++) plain[k] = 0xfe;                        run("fill-fe", 5000, 1, 0);   /* matches into the initial ring */
    for (k = 0; k < 8192; k++) plain[k] = (unsigned char)k;            run("ramp", 6000, 1, 0);
    for (k = 0; k < 8192; k++) plain[k] = "ravenloft"[k % 9];          run("text", 8192, 1, 0);      /* overlapping matches */
    run("text-literal-only", 4000, 0, 0);
    run("one-byte", 1, 1, 0);  run("len-17", 17, 1, 0);  run("len-18", 18, 1, 0);  run("len-19", 19, 1, 0);
    for (n = 0; n < 12; n++) {
        srand(n + 1);
        for (k = 0; k < 8192; k++) plain[k] = (unsigned char)(rand() % (2 + n * 3));       /* small alphabets: many matches */
        sprintf(name, "random-%u", n); run(name, 3000 + n * 400, 1, 0);
    }
    for (k = 0; k < 8192; k++) plain[k] = "ravenloft"[k % 9];
    run("truncated-input", 4000, 1, 5);                                                  /* the source runs dry: must stop */
    printf("%s\n", fails ? "FAILED" : "PASSED");
    return fails != 0;
}
