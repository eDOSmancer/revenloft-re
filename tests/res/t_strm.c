/* TWIN TEST: the buffered stream reader, the LZSS output callback, the sprite-set and font loaders and the screen grabbers of m3f960
   (CODE.1: m172d0), unmodified objects, with the module's own state (stream buffer, pointers, RLE state, LZSS state).
   Fakes of other modules, all logging: pf_file_seek / pf_file_read over a virtual file of seeded random bytes (the read sizes are
   logged), sys_poll_quit, pf_video_sprite_store_chunky (logs index, length, CRC of the buffer, the set pointer's offset and the key),
   pf_video_sprite_data_size (n * (w * h * 8 + 1 if keyed)), gfx_get_block, res_sprite_merge_strips, pf_mem_alloc (bump allocator over an arena
   that is cleared per case, blocks are printed as offsets) / pf_mem_free, the quit flag calls, and the unpacker lzss_unpack of the
   assembler module (it pushes a scripted number of bytes into lzss_put_byte).  sys_fatal is a fake that longjmps back to the driver
   (the real one never returns), so every fatal message of the module is reached.
   The LZSS state words are not printed (their roles differ between the twins; the effect shows in the stores and the destination).
   Known quirks recorded as found: res_font_load leaves its flag variable uninitialised when the quit flag is off (that case is not
   driven); res_sprite_load divides by the sprite count after the check that sys_fatal would stop (count 0 is driven through the longjmp). */
/* branch-review: res_font_load CODE1 (4.S18)
 *   source: src/res/font.c at phase3; case ids of tests/expected/code1/strm.txt
 *   if#1    res_host_quit_enabled(): taken fontload.* (quit flag on: quit=101, the disable then the enable); unreached: not taken - the flag variable is then read uninitialised (B017, pinned: not probed)
 *   loop#1  for (i < *trailer): exit at the bound fontload.* (2, 3, 4 width bytes copied: head= CRC); no early exit
 *   if#2    quit_was_enabled: taken fontload.* (the enable: quit=101); unreached: not taken - only on the uninitialised path of if#1 (B017)
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* branch-review: res_font_load CODE2 (4.S18)
 *   source: src/res/font.c at phase3; case ids of tests/expected/code2/strm.txt
 *   if#1    res_host_quit_enabled(): taken fontload.* (quit flag on: quit=101); unreached: not taken - quit_was_enabled is then read uninitialised (B097, pinned: not probed)
 *   loop#1  for (i < *trailer): exit at the bound fontload.* (2, 3, 4 width bytes: head= CRC); no early exit
 *   if#2    quit_was_enabled: taken fontload.* (quit=101); unreached: not taken - only on the uninitialised path of if#1 (B097)
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* branch-review: lzss_put_byte CODE2 (4.S18)
 *   source: src/res/sprite.c at phase3; case ids of tests/expected/code2/strm.txt
 *   if#1    g_lzss_sprite_mode: taken lzss.m1.* put.sprite; not taken lzss.m0.* put.plain
 *   if#2    g_lzss_done (sprite mode): taken lzss.m1.len1.cnt40 (bytes after the second sprite: two stores only) put.sprite; not taken lzss.m1.len32.cnt3
 *   if#3    next_fill >= g_lzss_row_len: taken lzss.m1.len4.cnt40 (stores S0, S1, polls=2); not taken lzss.m1.len32.cnt3 (no store)
 *   if#4    g_lzss_sprite_index < count: taken lzss.m1.len32.cnt40 (one of two sprites: done=0); not taken lzss.m1.len4.cnt40 (done=1)
 *   if#5    g_lzss_done (plain mode): taken lzss.m0.len4.cnt40 (bytes after the fourth: dst unchanged) put.plain; not taken lzss.m0.len4.cnt3
 *   if#6    next_fill < g_lzss_row_len: taken lzss.m0.len32.cnt3 (done=0, polls=0); not taken lzss.m0.len4.cnt40 (done=1, polls=1)
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 */
/* branch-review: stream_read_raw CODE2 (4.S18)
 *   source: src/res/sprite.c at phase3; case ids of tests/expected/code2/strm.txt
 *   loop#1  for (k < byte_count): exit at the bound raw.read (w3 h2: 48 bytes; across refill: 200 bytes, reads R24 then R1024); zero passes raw.read (empty: w 0); no early exit
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* branch-review: res_sprite_load CODE2 (4.S18)
 *   source: src/res/sprite.c at phase3; case ids of tests/expected/code2/strm.txt (sprload.cCOMP.nCOUNT.fKEY.frMERGE; sprload zero sprites / big frame)
 *   if#1    header->count == 0: taken sprload (zero sprites: fatal "Sprite file has no sprites in it"); not taken sprload.c0*
 *   if#2    !sprite_buf: taken sprload (big frame: fatal "Sprites in file too large to load"); not taken sprload.c0*
 *   case#1  0: sprload.c0* (raw: stores of 48 bytes, one poll per sprite)
 *   case#2  1: sprload.c1* (run-length)
 *   case#3  2: sprload.c2* (fatal "Can't read LZW, not active")
 *   case#4  3: sprload.c3* (unpack=1: the LZSS stores)
 *   case#5  default: sprload.c4* (fatal "Unknown compression in sprite file")
 *   loop#1  for (i < header->count) (raw): exit at the bound sprload.c0.n1* sprload.c0.n2* sprload.c0.n5*; no early exit
 *   loop#2  for (j < pixel_count) (raw bytes): exit at the bound sprload.c0* (48 bytes per sprite: reads and CRCs); no early exit
 *   loop#3  for (k < header->count) (run-length): exit at the bound sprload.c1.n1* sprload.c1.n2* sprload.c1.n5*; no early exit
 *   loop#4  for (j < pixel_count) (run-length bytes): exit at the bound sprload.c1*; no early exit
 *   if#3    header->merge_strips: taken sprload.c1.n2.f07.fr1 (M0; merge=1); not taken sprload.c1.n2.f07.fr0 (merge=0)
 *   mutate-branches: 12 of 13 killed (CONFIG=reference); survivors: +0x250 je (the sprite-mode test of lzss_unpack_start, expanded inline into case 3: sprite_mode is 1 there, so the plain-mode arm is unreached from this caller; the mutant leaves g_lzss_row_buf at its previous value, which is the same arena block in these cases)
 */
#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#include "t.h"
#include "p32.h"
/* covers: stream_begin stream_refill stream_get_byte stream_read stream_get_rle_byte stream_read_rle stream_read_raw lzss_put_byte lzss_unpack_start res_sprite_load res_sprite_free gfx_grab_sprite gfx_grab_sprite_into res_font_load res_font_free */
extern void stream_begin(void), stream_refill(void), stream_read(int n, char *dst), stream_read_rle(unsigned char *, int, int), stream_read_raw(unsigned char *, int, int);
extern unsigned short stream_get_byte(void);
extern unsigned char stream_get_rle_byte(void);
extern void lzss_put_byte(int), lzss_unpack_start(int, int, int, int, unsigned char);
extern void *res_sprite_load(char *res, int fd);
extern void res_sprite_free(void *), res_font_free(void **);
extern void *gfx_grab_sprite(int x, int y, int w, int h, int key);
extern void *gfx_grab_sprite_into(void *h, int n, int pg, int x, int y, int w, int key);
extern int *res_font_load(void *r, int mode);
extern int g_stream_left; extern unsigned char g_stream_buf[1024], g_rle_left; extern P32T(uchar) g_stream_ptr;
/* the other LZSS state variables are not read: CODE.1 keeps different roles in the same slots (twins.csv pairs them by position) */
extern unsigned char g_lzss_sprite_mode, g_lzss_done;
#ifdef TEST_CODE1
extern int DAT_00032904;
#define HANDLE DAT_00032904
#else
extern int g_stream_fd;
#define HANDLE g_stream_fd
#endif

/* ---- fakes */
static unsigned char arena[9000];
#define OFFS(p) ((unsigned long)(p) - (unsigned long)arena < sizeof arena ? (long)((unsigned long)(p) - (unsigned long)arena) : (long)(p))
static unsigned char vfile[6000]; static long fpos, flen; static char rlog[300]; static int rl;
static jmp_buf jb; static char fatal_msg[100]; static int nfatal;
static unsigned abump; static int nfree; static unsigned freed_off;

static char slog[3000]; static int sln; static int npoll, nmerge, nquit; static int quit_on;
static int unpack_calls, unpack_n; static unsigned char unpack_val;
static int gb_args[6]; static int gb_calls;

long pf_file_seek(long off, int whence, int fd) { (void)off; (void)whence; (void)fd; return fpos; }
int pf_file_read(void *p, unsigned n, int fd)
{
    long k = flen - fpos; if ((long)n < k) k = (long)n; if (k < 0) k = 0;
    memcpy(p, vfile + fpos, (unsigned)k); fpos += k; rl += sprintf(rlog + rl, "R%u/%ld;", n, k); (void)fd; return (int)k;
}
void sys_fatal(const char *m) { nfatal++; strncpy(fatal_msg, m, 99); longjmp(jb, 1); }
void sys_poll_quit(void) { npoll++; }
int sys_quit_enabled(void) { return quit_on; }
void sys_quit_disable(void) { nquit += 1; }
void sys_quit_enable(void) { nquit += 100; }
static int alloc_fail_at = -1, nalloc;      /* lane 5.E: the allocation number alloc_fail_at answers 0 (-1: none) */
void *pf_mem_alloc(int n) { unsigned char *p = arena + abump; if (alloc_fail_at >= 0 && nalloc++ == alloc_fail_at) return 0; if (n > 4000 || n < 0) return 0; abump += (unsigned)n + 3; if (abump > sizeof arena) return 0; memset(p, 0xcd, (unsigned)n); return p; }
static void *free_a, *free_b;
void pf_mem_free(void *p) { free_b = free_a; free_a = p; nfree++; freed_off = p ? (unsigned)((unsigned char *)p - arena) : 9999; }
int pf_video_sprite_data_size(int n, int w, int h, int e, int f) { return n * (w * h * e + (f != 0xff)); }
void pf_video_sprite_store_chunky(int i, int len, unsigned char *buf, int set, int f)
{ sln += sprintf(slog + sln, "S%d,%d,%08lx,%u,%d;", i, len, t_crc(0, buf, len), OFFS(set), f); }
void res_sprite_merge_strips(void *r) { nmerge++; sln += sprintf(slog + sln, "M%u;", (unsigned)((unsigned char *)r - arena)); }
void gfx_get_block(void *dst, int a, int b, int c, int d) { gb_calls++; gb_args[0] = (int)((unsigned char *)dst - arena); gb_args[1] = a; gb_args[2] = b; gb_args[3] = c; gb_args[4] = d; memset(dst, 0x5a, (unsigned)(c * d / 8 > 0 ? 2 : 0)); }
void lzss_unpack(void) { int i; unpack_calls++; for (i = 0; i < unpack_n; i++) lzss_put_byte((unsigned char)(unpack_val + i * 7)); }

static void newfile(unsigned long seed, long len, long pos) { long k; t_seed(seed); for (k = 0; k < (long)sizeof vfile; k++) vfile[k] = (unsigned char)t_rand_n(256); flen = len; fpos = pos; rl = 0; rlog[0] = 0; }
static void reset_arena(void) { abump = 0; nfree = 0; sln = 0; slog[0] = 0; npoll = nmerge = nquit = 0; }

#ifdef TEST_MODULAR
#include "pf_host.h"                       /* step 3.13: the engine's services registered with the platform and res (as */
#include "res_host.h"                      /* sys_register_hooks does) */
static void register_host(void)
{
    struct pf_host_ops h; struct res_host_ops r;
    memset(&h, 0, sizeof h); h.fatal = (void (*)(char *))sys_fatal; pf_set_host_ops(&h);
    memset(&r, 0, sizeof r); r.quit_enabled = sys_quit_enabled; r.quit_disable = sys_quit_disable; r.quit_enable = sys_quit_enable; res_set_host_ops(&r);
}
#endif
int main(void)
{
    static const long poss[] = { 0, 5, 0x3ff, 0x400, 0x401, 1000, 1023, 2048 + 100 };
    static unsigned char dst[3000]; static unsigned char hdr[64];
    int i, j, k, n; unsigned long crc; unsigned left0;
    t_stub_counting = 1;
#ifdef TEST_MODULAR
    register_host();
#endif

    /* stream_begin at several file positions */
    for (i = 0; i < 8; i++) {
        newfile(i, 5000, poss[i]); HANDLE = 4; g_stream_left = -7; P32_SET(g_stream_ptr, 0);
        stream_begin();
        /* lane 5.E: the byte taken first, then the stream's state printed - the order in which the original compiler evaluates
           the arguments (right to left): left and ptr are those after stream_get_byte */
        { int next = (unsigned)stream_get_byte() == g_stream_buf[0] ? 1 : 0;
        t_line("begin.%d pos=%ld left=%d ptr=%s first=%02x next=%02x read=%s fpos=%ld", i, poss[i], g_stream_left, P32_GET(g_stream_ptr) == g_stream_buf ? "buf" : "other",
               g_stream_buf[0], next, rlog, fpos); }
    }
    newfile(50, 300, 100); stream_begin(); t_line("begin short file left=%d", g_stream_left);
    newfile(51, 0, 0); stream_begin(); t_line("begin empty file left=%d", g_stream_left);

    /* stream_refill: only when empty */
    newfile(60, 5000, 0); g_stream_left = 3; P32_SET(g_stream_ptr, g_stream_buf + 9); stream_refill(); t_line("refill nonempty left=%d ptr=%d reads=%s", g_stream_left, (int)(P32_GET(g_stream_ptr) - g_stream_buf), rlog);
    g_stream_left = 0; stream_refill(); t_line("refill empty left=%d ptr=%d reads=%s", g_stream_left, (int)(P32_GET(g_stream_ptr) - g_stream_buf), rlog);
    newfile(61, 10, 0); g_stream_left = 0; stream_refill(); t_line("refill short left=%d", g_stream_left);

    /* stream_get_byte across refills: 2600 bytes */
    for (k = 0; k < 3; k++) {
        newfile(70 + k, k == 2 ? 1500 : 5000, poss[k * 2]); stream_begin(); crc = 0;
        for (i = 0; i < 2600 && (k < 2 || i < 1500 - poss[k * 2]); i++) crc = t_crc_long(crc, stream_get_byte());
        t_line("getbyte.%d n=%d crc=%08lx left=%d reads=%s", k, i, crc, g_stream_left, rlog);
    }

    /* stream_read: start states (left, ptr offset), n below / equal / above the bytes left */
    {
        static const int lefts[] = { 0, 1, 10, 100 }, ns[] = { 0, 1, 9, 10, 11, 99, 100, 101, 500, 1000, 1024 };
        for (j = 0; j < 4; j++) for (i = 0; i < 11; i++) {
            newfile(80 + j, 5000, 0); stream_begin(); left0 = (unsigned)lefts[j];
            g_stream_left = lefts[j]; P32_SET(g_stream_ptr, g_stream_buf + 20); rl = 0; rlog[0] = 0; memset(dst, 0xee, 1100);
            if (ns[i] > lefts[j] + 1024) continue;
            stream_read(ns[i], (char *)dst);
            t_line("read.l%d.n%d dst=%08lx tail=%02x left=%d ptr=%d reads=%s", lefts[j], ns[i], t_crc(0, dst, ns[i]), dst[ns[i]], g_stream_left, (int)(P32_GET(g_stream_ptr) - g_stream_buf), rlog);
        }
        (void)left0;
    }

    /* RLE: a stream of literal runs and repeat runs */
    {
        unsigned char *f = vfile; int p = 0;
        newfile(90, 5000, 0);
        for (i = 0; i < 40; i++) { /* control bytes: 0..127 literal run of c+1, 128..255 repeat -c+1 of next byte (c signed) */
            if (i % 3) { int len = 1 + (int)t_rand_n(120); f[p++] = (unsigned char)(len - 1); for (j = 0; j < len; j++) f[p++] = (unsigned char)t_rand_n(256); }
            else { int len = 2 + (int)t_rand_n(120); f[p++] = (unsigned char)(unsigned)(-(len - 1)); f[p++] = (unsigned char)t_rand_n(256); }
        }
        flen = 5000; fpos = 0; stream_begin(); g_rle_left = 0; crc = 0;
        for (i = 0; i < 700; i++) crc = t_crc_long(crc, stream_get_rle_byte());
        t_line("rle.bytes crc=%08lx left=%d runleft=%d", crc, g_stream_left, g_rle_left);
        fpos = 0; stream_begin(); g_rle_left = 0; memset(dst, 0, 600); stream_read_rle(dst, 2, 3);
        t_line("rle.read w2 h3 crc=%08lx tail=%02x", t_crc(0, dst, 48), dst[48]);
        stream_read_rle(dst, 1, 1); stream_read_rle(dst + 8, 0, 5); stream_read_rle(dst + 8, 3, 0);
        t_line("rle.read 1x1 and empty crc=%08lx", t_crc(0, dst, 16));
        newfile(91, 5000, 0); stream_begin(); memset(dst, 0, 600); stream_read_raw(dst, 3, 2);
        t_line("raw.read w3 h2 crc=%08lx tail=%02x left=%d", t_crc(0, dst, 48), dst[48], g_stream_left);
        newfile(92, 5000, 1000); stream_begin(); stream_read_raw(dst, 5, 5); t_line("raw.read across refill crc=%08lx left=%d reads=%s", t_crc(0, dst, 200), g_stream_left, rlog);
        stream_read_raw(dst, 0, 3); t_line("raw.read empty left=%d", g_stream_left);
    }

    /* lzss_put_byte / lzss_unpack_start, plain and sprite mode */
    for (k = 0; k < 2; k++) {
        static const int lens[] = { 1, 4, 7, 32 }, counts[] = { 0, 3, 40, 200 };
        for (i = 0; i < 4; i++) for (j = 0; j < 4; j++) {
            reset_arena(); memset(dst, 0xee, 400); memset(hdr, 0, sizeof hdr); *(short *)hdr = 2; hdr[5] = 9; unpack_calls = 0; unpack_n = counts[j]; unpack_val = (unsigned char)(10 + i);
            lzss_unpack_start(4000 + i, (int)hdr, (int)dst, lens[i], (unsigned char)k);
            n = (k ? lens[i] * 2 : lens[i]); if (counts[j] < n) n = counts[j];
            t_line("lzss.m%d.len%d.cnt%d calls=%d done=%d mode=%d dst=%08lx stores=%s polls=%d", k, lens[i], counts[j], unpack_calls, g_lzss_done, g_lzss_sprite_mode, t_crc(0, dst, 400), slog, npoll);
            (void)n;
        }
        /* the put callback without the unpacker: header count 3, row 4 */
    }
    reset_arena(); memset(hdr, 0, sizeof hdr); *(short *)hdr = 3; hdr[5] = 0x77; unpack_n = 0; lzss_unpack_start(0, (int)hdr, (int)dst, 4, 1);
    for (i = 0; i < 20; i++) lzss_put_byte(0x100 + i);
    t_line("put.sprite done=%d stores=%s polls=%d", g_lzss_done, slog, npoll);
    lzss_unpack_start(0, (int)hdr, (int)dst, 4, 0); memset(dst, 0, 20);
    for (i = 0; i < 9; i++) lzss_put_byte(0x1c0 + i);
    t_line("put.plain done=%d dst=%08lx", g_lzss_done, t_crc(0, dst, 20));

    /* res_sprite_load: resource record {3 bytes, 2 bytes, pointer to the SH header at +5}; header {n, w, h, f, comp, fr} */
    {
        static unsigned char res[16]; static unsigned char sh[12]; unsigned char *shp = sh;
        static const int comps[] = { 0, 1, 3, 2, 4 }, ns[] = { 1, 2, 5 }, fs[] = { 0xff, 0, 7 }, frs[] = { 0, 1 };
        int c, ni, fi, fr;
        for (c = 0; c < 5; c++) for (ni = 0; ni < 3; ni++) for (fi = 0; fi < 3; fi++) for (fr = 0; fr < 2; fr++) {
            if (c == 4 && (ni || fi || fr)) continue;
            memset(res, 0, sizeof res); memcpy(res + 5, &shp, 4);
            *(short *)(sh + 0) = (short)ns[ni]; *(short *)(sh + 2) = 3; sh[4] = 2; sh[5] = (unsigned char)fs[fi]; sh[6] = (unsigned char)comps[c]; sh[7] = (unsigned char)frs[fr];
            newfile(100 + c, 5000, 17); reset_arena(); unpack_calls = 0; unpack_n = 3 * 2 * 8 * ns[ni]; unpack_val = 3; nfatal = 0; fatal_msg[0] = 0; HANDLE = -3;
            g_rle_left = 0;
            { void *r = 0;
              if (setjmp(jb) == 0) r = res_sprite_load((char *)res, 10 + c);
              t_line("sprload.c%d.n%d.f%02x.fr%d fatal=%d msg=%s handle=%d ret=%d hdr=%s stores=%s polls=%d merge=%d freed=%d(%u) unpack=%d reads=%s", comps[c], ns[ni], fs[fi], frs[fr], nfatal, fatal_msg, HANDLE,
                     r ? (int)((unsigned char *)r - arena) : -1, r ? "set" : "none", slog, npoll, nmerge, nfree, freed_off, unpack_calls, rlog);
              if (r) { unsigned char *q = r; t_hex("  sethdr", q, 9); }
            }
        }
        /* no sprites: the count 0 is stopped by sys_fatal before the division */
        memset(res, 0, sizeof res); memcpy(res + 5, &shp, 4); memset(sh, 0, sizeof sh); *(short *)(sh + 2) = 3; sh[4] = 2; reset_arena(); nfatal = 0;
        if (setjmp(jb) == 0) res_sprite_load((char *)res, 1);
        t_line("sprload zero sprites fatal=%d msg=%s", nfatal, fatal_msg);
        /* the frame buffer refused by the allocator (lane 5.E: the second allocation fails, the set's is granted - before, a set of
           30 x 240 pixels was refused first, and res_sprite_load wrote the set header through the null pointer, to linear address
           0 under DOS/4GW, before the frame buffer was asked for; the game's pf_mem_alloc never returns 0, it ends the program) */
        *(short *)(sh + 0) = 2; *(short *)(sh + 2) = 3; sh[4] = 2; sh[5] = 0xff; sh[6] = 0; reset_arena(); nfatal = 0; alloc_fail_at = 1; nalloc = 0;
        if (setjmp(jb) == 0) res_sprite_load((char *)res, 1);
        alloc_fail_at = -1;
        t_line("sprload big frame fatal=%d msg=%s", nfatal, fatal_msg);
        nfree = 0; res_sprite_free(arena + 40); t_line("sprite free off=%u n=%d", freed_off, nfree);
    }

    /* gfx_grab_sprite / gfx_grab_sprite_into */
    {
        static const int ys[] = { 0, 4, 8, 3, 1 }, hs[] = { 8, 16, 7, 9, 24 }, keys[] = { 0xff, 0, 17 };
        for (i = 0; i < 5; i++) for (j = 0; j < 5; j++) for (k = 0; k < 3; k++) {
            unsigned char *q; reset_arena(); gb_calls = 0; nfatal = 0; fatal_msg[0] = 0; q = 0;
            if (setjmp(jb) == 0) q = gfx_grab_sprite(11 + i, ys[j], 24, hs[i], keys[k]);
            t_line("grab.%d.%d.%d fatal=%d msg=%s ret=%d hdr=%02x%02x%02x%02x%02x%02x%02x%02x%02x data0=%02x block=(%d,%d,%d,%d,%d) calls=%d", i, j, k, nfatal, fatal_msg, q ? (int)(q - arena) : -1,
                   q ? q[0] : 0, q ? q[1] : 0, q ? q[2] : 0, q ? q[3] : 0, q ? q[4] : 0, q ? q[5] : 0, q ? q[6] : 0, q ? q[7] : 0, q ? q[8] : 0, q ? q[8 + 1 * (keys[k] != 0xff) - (keys[k] != 0xff)] : 0,
                   gb_args[0], gb_args[1], gb_args[2], gb_args[3], gb_args[4], gb_calls);
        }
        for (i = 0; i < 3; i++) for (k = 0; k < 3; k++) {
            /* block=(D,...): D = the destination gfx_get_block got, as its offset inside blk (lane 5.B: no longer blk's
               distance from arena, which was the compilers' layout of this driver's statics) */
            static unsigned char blk[20]; unsigned char *q; memset(blk, 0xee, sizeof blk); gb_calls = 0; abump = 0;
            q = gfx_grab_sprite_into(blk, 5 + i, 2, 7, 30 + i, 16 + 8 * i, keys[k]);
            t_line("grabinto.%d.%d same=%d hdr=%08lx %02x%02x block=(%d,%d,%d,%d,%d)", i, k, q == blk, t_crc(0, blk, 10), blk[10], blk[11], gb_args[0] - (int)(blk - arena), gb_args[1], gb_args[2], gb_args[3], gb_args[4]);
        }
    }

    /* res_font_load / res_font_free: resource {k[3], short len, data}; the trailer (8 bytes) is the sprite header */
    {
        static unsigned char fres[16], fdata[40]; unsigned char *fp = fdata; int *out; short *tr;
        for (i = 0; i < 3; i++) {
            int cnt = i + 2;
            memset(fdata, 0, sizeof fdata); for (j = 0; j < 20; j++) fdata[j] = (unsigned char)(0x40 + j);
            memset(fres, 0, sizeof fres); fres[0] = 1; fres[1] = 2; fres[2] = 3; *(short *)(fres + 3) = 28; memcpy(fres + 5, &fp, 4);
            tr = (short *)(fdata + 28 - 8);
            tr[0] = (short)cnt; tr[1] = 3; ((unsigned char *)tr)[4] = 2; ((unsigned char *)tr)[5] = 0xff; ((unsigned char *)tr)[6] = 0; ((unsigned char *)tr)[7] = 0;
            newfile(120, 5000, 0); reset_arena(); quit_on = 1; nfatal = 0; unpack_calls = 0; g_rle_left = 0;
            out = 0; if (setjmp(jb) == 0) out = res_font_load(fres, 9 + i);
            t_line("fontload.%d fatal=%d ret=%d len=%d head=%08lx quit=%d stores=%s freed=%d", i, nfatal, out ? (int)((unsigned char *)out - arena) : -1, out ? *out != 0 : 0,
                   out ? t_crc(0, (unsigned char *)out + 4, cnt) : 0, nquit, slog, nfree);
        }
        {   void *pp[1]; static unsigned char tmp[8]; nfree = 0; pp[0] = tmp; res_font_free(pp); t_line("fontfree n=%d first=%s second=%s (the block, then the pointer cell)", nfree, free_b == (void *)tmp ? "block" : "other", free_a == (void *)pp ? "cell" : "other"); }
    }
    return t_done();
}
