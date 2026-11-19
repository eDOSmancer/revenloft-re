/* Unit test (class 1, docs/REFACTOR.md 5.5), one source for both programs as two manifest entries (strips: CODE.2
   a476f0, strips1: CODE.1 a1db80).  Not a twin test of the runner: docs/refactor/twins.csv lists the two
   res_sprite_merge_strips as unpaired (only1 / only2: the database sizes differ, 336 / 328 bytes, through the padding
   after the routine) although the code is the same instruction for instruction, so the CODE.1 build names its own
   function through names/CODE1.csv.  Unmodified objects: build/<prog>/cc/A476F0.OBJ / A1DB80.OBJ; the fixture
   fix/modend.asm puts a label behind the module's data, through which the driver reaches the LZSS ring that the
   routine uses as scratch (the 8212 bytes in front of the label).
   res_sprite_merge_strips(sprite)  in place; header word +0 = strip stride S, word +2 = strip count n, word +4 = strip
       flag, byte +6 = w (row length R = 2w bytes), byte +7 bit 7 = one key byte before the data.  Element e (0..4n-1)
       of the input is the row of R bytes at data + (e >> 2) * S + (e & 3) * R (n strips of four plane rows).
     arms: word +4 != 1 -> return, nothing changed (cases flag0 / flag2 / flag257: the compare is a word compare, so
       0x0101 is not 1); key bit 7 set / clear (data at +9 / +8); the permutation table of 4n words in the ring
       (stride 8 bytes, wrap -8n + 2: every case); repne scasw with ecx = elements left (always >= 1: the je for
       ecx == 0 is not reachable, since the loop runs 4n - 1 times with the count 4n - 1 .. 1); the swap loop and the
       copy of R bytes (every case); the header rewrite: word +4 = n, word +2 = 1, word +0 = n * w * 8 as a 16-bit
       product (case big: 300 * 40 * 8 = 96000 is stored as 96000 & 0xffff).
     not tested: n = 0 (4n = 0: the table loop runs 2^32 times), n > 1026 (the table outgrows the 8212-byte ring).
   Output per case: header after, CRC of the data area and of 64 guard bytes on each side, CRC of the ring scratch
   (prefilled with 0x5a) and how many ring bytes changed, the fixture dword behind the module.  Property: output
   row k (k >= 1, at data + k * R) is input element 4 * (k % n) + k / n (plane-major order), row 0 stays, for every
   case with S >= 4R; nothing outside the elements [data, data + max(n * S, (n - 1) * S + 4R, 4nR)) changes.
   app_exit_hook (CODE.2: the first routine of a476f0, CODE.1: the C function of m1ede0, src/app/code1/exit_hook.c)
   is a bare ret: called, nothing may change.  Its RET mutant is the routine itself (an equivalent mutant: it cannot
   be killed). */
#include <stdio.h>
#include <string.h>
#include "t.h"
/* covers: res_sprite_merge_strips app_exit_hook */
extern void res_sprite_merge_strips(unsigned char *spr);
extern void app_exit_hook(void);
extern unsigned char fix_after_mod;
unsigned char g_lzss_done;
unsigned short stream_get_byte(void) { return 0; }
void lzss_put_byte(int c) { (void)c; }

#define GUARD 64
#define MAXDATA 124000L
static unsigned char buf[GUARD + 16 + MAXDATA + GUARD], orig[GUARD + 16 + MAXDATA + GUARD];
static int bad;

static void one(const char *id, unsigned n, unsigned w, unsigned S, int key, unsigned flag, unsigned long seed)
{
    unsigned char *spr = buf + GUARD, *ring = &fix_after_mod - 8212, *data;
    unsigned R = 2 * w, k, e, hdr = key ? 9 : 8; long i, total = (long)n * S, ringch = 0, outside = 0;
    unsigned long dcrc, after = *(unsigned long *)&fix_after_mod;
    if ((long)(n - 1) * S + 4L * R > total) total = (long)(n - 1) * S + 4L * R;   
    if (4L * n * R > total) total = 4L * n * R;                                  /* S < 4R: elements and output reach further */
    t_seed(seed);
    for (i = 0; i < (long)sizeof buf; i++) buf[i] = (unsigned char)t_rand();
    spr[0] = (unsigned char)S; spr[1] = (unsigned char)(S >> 8); spr[2] = (unsigned char)n; spr[3] = (unsigned char)(n >> 8);
    spr[4] = (unsigned char)flag; spr[5] = (unsigned char)(flag >> 8); spr[6] = (unsigned char)w; spr[7] = (unsigned char)(key ? 0x80 : 0x00);
    memcpy(orig, buf, sizeof buf);
    memset(ring, 0x5a, 8212);
    res_sprite_merge_strips(spr);
    data = spr + hdr;
    for (i = 0; i < 8212; i++) if (ring[i] != 0x5a) ringch++;
    for (i = 0; i < (long)sizeof buf; i++) if (buf[i] != orig[i] && (buf + i < data || buf + i >= data + total) && (buf + i < spr || buf + i >= spr + 8)) outside++;
    if (outside) bad++;
    if (flag == 1 && S >= 4 * R) {
        for (k = 1; k < 4 * n; k++) {
            e = 4 * (k % n) + k / n;
            if (memcmp(data + (long)k * R, orig + (data - buf) + (long)(e >> 2) * S + (e & 3) * R, R)) { bad++; t_line("%s: row %u is not element %u", id, k, e); break; }
        }
    }
    dcrc = t_crc(0, data, (unsigned)total);
    t_line("%s n=%u w=%u S=%u key=%d hdr=%02x%02x.%02x%02x.%02x%02x.%02x%02x data=%08lx guards=%08lx,%08lx ring=%08lx ringchanged=%ld outside=%ld after=%s",
           id, n, w, S, key, spr[1], spr[0], spr[3], spr[2], spr[5], spr[4], spr[7], spr[6], dcrc,
           t_crc(0, spr - GUARD, GUARD), t_crc(0, data + total, GUARD), t_crc(0, ring, 8212), ringch, outside,
           *(unsigned long *)&fix_after_mod == after ? "same" : "CHANGED");
}

int main(void)
{
    static const unsigned ns[] = { 1, 2, 3, 4, 5, 7, 16, 33 }, ws[] = { 1, 2, 3, 5, 10, 40 };
    unsigned a, b, c; char id[40];
    t_line("== %s", T_PROG);
    one("flag0", 4, 3, 24, 0, 0, 1); one("flag2", 4, 3, 24, 0, 2, 2); one("flag257", 4, 3, 24, 0, 0x101, 3);
    for (a = 0; a < 8; a++) for (b = 0; b < 6; b++) for (c = 0; c < 4; c++) {
        static const unsigned extra[] = { 0, 1, 7, 0 };
        unsigned w = ws[b], S = c == 3 ? 8 * 2 * w : 4 * 2 * w + extra[c];
        if ((long)ns[a] * S > MAXDATA) continue;
        sprintf(id, "m.n%u.w%u.s%u", ns[a], w, c);
        one(id, ns[a], w, S, (int)((a + b + c) & 1), 1, 100 + a * 40 + b * 4 + c);
    }
    one("short-stride", 5, 4, 2 * 2 * 4, 0, 1, 7);     /* S < 4R: the elements overlap; result recorded */
    one("big", 300, 40, 320, 1, 1, 8);                  /* size 96000 stored as a 16-bit product */
    one("n1024", 1024, 1, 8, 0, 1, 9);                  /* the table fills 8192 of the 8212 ring bytes */
    { unsigned long c0 = t_crc(0, buf, sizeof buf), r0 = t_crc(0, &fix_after_mod - 8212, 8212);
      app_exit_hook();
      t_line("exit_hook same=%d", c0 == t_crc(0, buf, sizeof buf) && r0 == t_crc(0, &fix_after_mod - 8212, 8212)); }
    t_check("property failures", bad, 0);
    return t_done();
}
