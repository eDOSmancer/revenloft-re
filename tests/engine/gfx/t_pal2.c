/* TWIN TEST: the palette functions of m42150 (CODE.1: m1be70) that call other modules, unmodified objects: the fades pal_fade_out /
   pal_fade_in (eight blend steps on the working palette g_pal_work, each shown with gfx_set_palette, the entries restored after
   every step; the quit flag is disabled / enabled at the end), pal_blackout, and the file reader pal_open_file / pal_load.
   pal_blend_toward and pal_fill, pal_apply_brightness (t_pal covers them) and the module data are real.  Fakes (they log): gfx_set_palette
   (a CRC of the palette it is given and one byte pattern per call), sys_quit_disable / sys_quit_enable, sys_fatal (logs the message and RETURNS, so that
   the error path of pal_open_file can be seen), the file calls pf_file_open_read (scripted handle, -1 for a name that is
   not "COLORS"), pf_file_seek, pf_file_read (fills the buffer with a pattern), pf_file_close. */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "p32.h"
/* branch-review: pal_fade_out CODE2 (4.S15)
 *   source: src/engine/gfx/palette.c at phase3; case ids of tests/expected/code2/pal2.txt
 *   loop#1  for (; 0 <= step; step--): exit at the bound fade_out.* (eight steps shown: shown=8); no early exit
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 */
/* branch-review: pal_fade_in CODE2 (4.S15)
 *   source: src/engine/gfx/palette.c at phase3; case ids of tests/expected/code2/pal2.txt
 *   loop#1  for (; step <= 8; step = step + 1): exit at the bound fade_in.* (eight steps shown: shown=8); no early exit
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 */
/* covers: pal_fade_out pal_fade_in pal_blackout pal_open_file pal_load FUN_0001c254 */
extern void pal_fade_out(unsigned char *pal, int from, int to, unsigned char r, unsigned char g, unsigned char b);
extern void pal_fade_in(unsigned char *pal, int first, int n, unsigned char r, unsigned char g, unsigned char b);
extern void pal_blackout(void);
extern int pal_open_file(const char *name);
#ifdef TEST_CODE1
/* twins.csv lists CODE.2's pal_load as "only2" and CODE.1's FUN_0001c254 (pal_load_colours) as "only1" (a 3860-byte size misreading); they are twins: same
   file steps, same brightness call (CODE.1 takes the name as char *) */
extern void FUN_0001c254(unsigned char *dst, int i, int k, char *name, int n);
#define pal_load(b, o, i, nm, n) FUN_0001c254((unsigned char *)(b), o, i, (char *)(nm), n)
#else
extern void pal_load(char *buf, int off, int idx, int name, int n);
#endif
extern unsigned char g_pal_work[768];
extern P32T(char) g_cfg;

static unsigned long setlog[16]; static int nset; static int ndis, nen; static char fatal_msg[80]; static int nfatal;
static char flog[300]; static int fl;
void gfx_set_palette(unsigned char *p) { if (nset < 16) setlog[nset] = t_crc(0, p, 768); nset++; }
void sys_quit_disable(void) { ndis++; }
void sys_quit_enable(void) { nen++; }
void sys_fatal(const char *m) { nfatal++; strncpy(fatal_msg, m, 79); }
int pf_file_open_read(const char *n) { fl += sprintf(flog + fl, "O(%s);", n); return strcmp(n, "COLORS") == 0 ? 7 : -1; }
void pf_file_seek(int pos, int whence, int h) { fl += sprintf(flog + fl, "S(%d,%d,%d);", pos, whence, h); }
int pf_file_read(void *p, unsigned n, int h) { unsigned i; fl += sprintf(flog + fl, "R(%u,%d);", n, h); for (i = 0; i < n; i++) ((unsigned char *)p)[i] = (unsigned char)(i * 5 + h + 3); return (int)n; }
void pf_file_close(int h) { fl += sprintf(flog + fl, "C(%d);", h); }

static unsigned char pal[768], ref[768], blk[256];
static void fill(unsigned long seed) { int k; t_seed(seed); for (k = 0; k < 768; k++) pal[k] = (unsigned char)t_rand_n(64); memcpy(ref, pal, 768); }

int main(void)
{
    static const int ranges[][2] = { { 0, 255 }, { 0, 0 }, { 5, 5 }, { 10, 40 }, { 100, 255 }, { 254, 255 }, { 7, 6 } };
    static const unsigned char cols[][3] = { { 0, 0, 0 }, { 63, 63, 63 }, { 63, 0, 32 }, { 255, 128, 1 } };
    int r, c, i, bad = 0, in; unsigned char *w; char s[200];
    t_stub_counting = 1;
    for (in = 0; in < 2; in++) for (r = 0; r < 7; r++) for (c = 0; c < 4; c++) {
        fill(r * 10 + c); memset(g_pal_work, 0x42, 768); nset = ndis = nen = 0;
        if (in) pal_fade_in(pal, ranges[r][0], ranges[r][1], cols[c][0], cols[c][1], cols[c][2]);
        else pal_fade_out(pal, ranges[r][0], ranges[r][1], cols[c][0], cols[c][1], cols[c][2]);
        if (memcmp(pal, ref, 768)) bad++;
        s[0] = 0; for (i = 0; i < 8 && i < nset; i++) if (i == 0 || i == 3 || i == 7) sprintf(s + strlen(s), " %08lx", setlog[i]);
        t_line("%s.r%d.c%d shown=%d dis=%d en=%d work=%08lx steps:%s", in ? "fade_in" : "fade_out", r, c, nset, ndis, nen, t_crc(0, g_pal_work, 768), s);
    }
    /* the working palette after pal_blackout: all black, shown once */
    memset(g_pal_work, 0x42, 768); nset = ndis = nen = 0; pal_blackout();
    for (i = 0, w = g_pal_work; i < 768; i++) if (w[i]) bad++;
    t_line("blackout shown=%d dis=%d en=%d crc=%08lx", nset, ndis, nen, nset ? setlog[0] : 0);

    nfatal = 0; fl = 0; flog[0] = 0; fatal_msg[0] = 0;
    /* lane 5.E: the fatal count read before the call, as the original compiler evaluates the arguments (right to left) */
    { int nf = nfatal, r = pal_open_file("COLORS"); t_line("open COLORS -> %d fatal=%d", r, nf); }
    { int nf = nfatal, r = pal_open_file("XYZ"); t_line("open XYZ -> %d fatal=%d msg=%s", r, nf, fatal_msg); }
    t_line("open log %s", flog);
    /* pal_load: brightness level of the configuration block 0, 20, 63 applies to the whole buffer at its start */
    P32_SET(g_cfg, (char *)blk);
    for (i = 0; i < 6; i++) {
        static const int idx[] = { 0, 1, 3, 10, 0, 2 }, off[] = { 0, 0, 5, 100, 250, 0 }, n[] = { 256, 1, 20, 100, 6, 0 }, lv[] = { 0, 0, 20, 63, 40, 70 };
        memset(pal, 0xaa, 768); blk[0x6c] = (unsigned char)lv[i]; fl = 0; flog[0] = 0; nfatal = 0;
        pal_load((char *)pal, off[i], idx[i], (int)"COLORS", n[i]);
        t_line("load.%d idx=%d off=%d n=%d lvl=%d fatal=%d crc=%08lx log=%s", i, idx[i], off[i], n[i], lv[i], nfatal, t_crc(0, pal, 768), flog);
    }
    fl = 0; flog[0] = 0; nfatal = 0; memset(pal, 0xaa, 768); blk[0x6c] = 0;
    pal_load((char *)pal, 0, 4, (int)"NOSUCH", 3);
    t_line("load missing file fatal=%d msg=%s log=%s", nfatal, fatal_msg, flog);
    t_check("property failures", bad, 0);
    return t_done();
}
