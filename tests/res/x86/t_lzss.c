/* TWIN TEST (manifest: programs 1,2; for CODE.1 the names are translated to a1db80's, FUN_0001db80; the output is
   the same text for both).  Unit test (docs/REFACTOR.md, section 5.5): the LZSS unpacker of CODE.2, lzss_unpack, taken as the
   unmodified object of the byte-exact build (build/CODE2/cc/A476F0.OBJ) and linked against fakes for the three
   symbols it imports: the byte source stream_get_byte, the byte sink lzss_put_byte and the "done" flag g_lzss_done.
   Vectors are made here by a small compressor of the same format; each line of output is one test case.
   The compressor reads the ring as the unpacker does while it writes it (a match may overlap its own output).
   Added for step 3.9 (the C reference of the unpacker): cut-1 .. cut-14, the source running dry at every kind of
   read (flag byte, literal, first and second byte of a match pair: the "done" check before each); ring-tail, matches
   into the 18 ring bytes a run does not refill. */
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include "t.h"
/* covers: lzss_unpack */

extern void lzss_unpack(void);             /* the code under test (assembler; no arguments, all registers kept) */
unsigned char g_lzss_done;                 /* fake: the sink's "done" flag, which stops the unpacker */

static unsigned char in[20000], out[9000], plain[9000];
static unsigned nin, pin, nout, want, src_calls, sink_calls;

unsigned short stream_get_byte(void)           /* fake byte source */
{
    src_calls++;
    if (pin >= nin) { g_lzss_done = 1; return 0; }
    return in[pin++];
}
void lzss_put_byte(int c)                    /* fake byte sink: the caller pushes 16 bits, only the low byte counts */
{
    sink_calls++;
    if (nout < sizeof out) out[nout++] = (unsigned char)c;
    if (nout >= want) g_lzss_done = 1;
}

/* compressor: 4096-byte ring filled with 0xfe, write position 0xfee, flag bits LSB first (1 = literal),
   match = position low byte, (position >> 4 & 0xf0) | (length - 3), length 3..18 */
static unsigned pack(const unsigned char *p, unsigned n, int greedy)
{
    static unsigned char ring[4096];
    unsigned r = 0xfee, i = 0, o = 0, flagpos = 0, bit = 8, k, pos, best, bestpos, len, j;
    memset(ring, 0xfe, sizeof ring);
    while (i < n) {
        if (bit == 8) { flagpos = o; in[o++] = 0; bit = 0; }
        best = 0; bestpos = 0;
        if (greedy) for (pos = 0; pos < 4096; pos++) {
            if (ring[pos] != p[i]) continue;
            for (len = 0; len < 18 && i + len < n; len++) {      /* byte len of the match: written by this match already? */
                j = (pos + len - r) & 0xfff;
                if ((j < len ? p[i + j] : ring[(pos + len) & 0xfff]) != p[i + len]) break;
            }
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

static int fails;
static void run(const char *name, unsigned n, int greedy, unsigned cut)
{
    nin = pack(plain, n, greedy); if (cut) nin = cut;
    pin = nout = src_calls = sink_calls = 0; want = n; g_lzss_done = 0; memset(out, 0xaa, sizeof out);
    lzss_unpack();
    if (!cut && (nout != n || memcmp(out, plain, n))) fails++;
    t_line("%-22s in=%u out=%u src=%u sink=%u crc=%08lx %s", name, nin, nout, src_calls, sink_calls, t_crc(0, out, nout),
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
    for (k = 1; k <= 14; k++) { sprintf(name, "cut-%u", k); run(name, 4000, 1, k); }   /* the source runs dry before a flag, a literal, b1, b2 */
    /* the ring bytes 0xfee..0xfff are not refilled by a run (only 0..0xfed get 0xfe): a stream that starts with
       matches into them reads what the runs before left there (step 3.9: a C version must share the ring) */
    { static const unsigned char s[] = { 0x00, 0xee, 0xff, 0xf8, 0xf5, 0xfe, 0xf2 };
      memcpy(in, s, sizeof s); nin = sizeof s; pin = nout = src_calls = sink_calls = 0; want = 18 + 8 + 5; g_lzss_done = 0; memset(out, 0xaa, sizeof out);
      lzss_unpack();
      t_line("%-22s in=%u out=%u src=%u sink=%u crc=%08lx", "ring-tail", nin, nout, src_calls, sink_calls, t_crc(0, out, nout)); }
    t_check("complete vectors not reproduced", fails, 0);
    return t_done();
}
