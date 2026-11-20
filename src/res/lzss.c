/* @modular CODE1 CODE2 */
/* lzss.c - C reference implementation of src/res/x86/lzss.asm (CODE.1 a1db80, CODE.2 a476f0): the LZSS unpacker and
   the sprite strip merge.  Compiled and linked only in the IMPL=c configuration (`cref` line of
   link/modular/<PROG>/order.txt; docs/refactor/phase3-rules.md, "C references of assembler routines"), where it
   takes the place of the two assembler routines; the assembler stays the DOS default.  Both use the module's ring
   buffer s_lzss_ring, which stays defined by the assembler object.  Certified by the tests lzss, strips, strips1
   with the expected files captured from the assembler, and run by the integration tests of the IMPL=c build, which
   unpack every packed resource (docs/refactor/cref.csv). */
/* @modular CODE1 */
#include "c1xref.h"
#include "c1res.h"
/* @modular CODE2 */
#include "c2xref.h"
#include "c2res.h"
/* @modular CODE1 CODE2 */

/* lzss_unpack: 4096-byte ring, bytes 0..0xfed filled with 0xfe (0xfee..0xfff keep what the last run or the strip merge
   left there), write position 0xfee; flags LSB first, refilled with 0xff in the high byte as the "eight left" marker;
   1 = literal, 0 = match (b1 | (b2 & 0xf0) << 4, length (b2 & 0xf) + 3).  g_lzss_done == 1 is checked before every
   input byte only: a match runs to its end even when the sink sets it in the middle. */
void lzss_unpack(void)
{
    unsigned short flags = 0, r = 0xfee, pos, len, k, c;
    for (k = 0; k < 0xfee; k++) s_lzss_ring[k] = 0xfe;
    for (;;) {
        flags >>= 1;
        if (!(flags & 0x100)) {
            if (g_lzss_done == 1) return;
            flags = (unsigned short)(0xff00 | (stream_get_byte() & 0xff));
        }
        if (flags & 1) {
            if (g_lzss_done == 1) return;
            c = (unsigned short)(stream_get_byte() & 0xff);
            lzss_put_byte((unsigned char)c);
            s_lzss_ring[r] = (unsigned char)c; r = (unsigned short)((r + 1) & 0xfff);
        } else {
            if (g_lzss_done == 1) return;
            pos = stream_get_byte();
            if (g_lzss_done == 1) return;
            c = stream_get_byte();
            pos = (unsigned short)(pos | (c & 0xf0) << 4);
            len = (unsigned short)((c & 0xf) + 2);
            for (k = 0; (short)k <= (short)len; k++) {
                c = s_lzss_ring[(pos + k) & 0xfff];
                lzss_put_byte((unsigned char)c);
                s_lzss_ring[r] = (unsigned char)c; r = (unsigned short)((r + 1) & 0xfff);
            }
        }
    }
}

/* res_sprite_merge_strips: header word +0 strip stride S, +2 strip count n, +4 strip flag (only 1 acts), byte +6 w
   (row length R = 2w), byte +7 bit 7: one byte more before the data.  A permutation of the 4n plane rows is built in
   the ring area (word e at byte 8e mod 8n, wrapping by 2) and followed by pairwise row swaps; the header becomes
   n rows of one sprite, size n * w * 8 as a 16-bit product. */
void res_sprite_merge_strips(unsigned char *spr)
{
    unsigned char *ring = s_lzss_ring, *out, *base, *a, *b, t;
    unsigned short *p, *slot, v, k16;
    unsigned long S, R, n4, left, k, j, i, off, lim;
    if (*(unsigned short *)(spr + 4) != 1) return;
    out = base = spr + 8;
    if (spr[7] & 0x80) { out++; base++; }
    S = *(unsigned short *)spr;
    R = (unsigned long)spr[6] << 1;
    n4 = 4UL * *(unsigned short *)(spr + 2);
    lim = n4 * 2; off = 0; i = n4; k = 0;
    do {                                               /* the table: 4n words, stride 8 bytes, wrap -8n + 2 */
        *(unsigned short *)(ring + off) = (unsigned short)k;
        off += 8; k++;
        if (off >= lim) off = off - lim + 2;
    } while (--i);
    left = n4 - 1;
    out += R;
    k = 1;
    for (;;) {
        slot = (unsigned short *)(ring + 2 * k);
        v = *slot; k16 = (unsigned short)k; p = slot;
        if (left) {                                    /* repne scasw over `left` words from slot k for the value k */
            i = left;
            do { i--; } while (*p++ != k16 && i);
            p--;
        }
        { unsigned short w = *p; *p = v; j = (unsigned long)((unsigned char *)p - ring) >> 1; *slot = w; }
        a = base + (k >> 2) * S + (k & 3) * R;
        b = base + (j >> 2) * S + (j & 3) * R;
        for (i = 0; i < R; i++) { t = a[i]; a[i] = b[i]; b[i] = t; }
        for (i = 0; i < R; i++) out[i] = a[i];
        k++; out += R;
        if (--left == 0) break;
    }
    *(unsigned short *)(spr + 4) = *(unsigned short *)(spr + 2);
    *(unsigned short *)(spr + 2) = 1;
    *(unsigned short *)spr = (unsigned short)(*(unsigned short *)(spr + 4) * (unsigned short)((unsigned short)spr[6] << 3));
}
/* @modular CODE2 */

/* app_exit_hook (CODE.2, the first routine of a476f0): called by sys_exit and sys_fatal before exit(); does nothing
   (step 4.C1; CODE.1's is the C function of src/app/code1/exit_hook.c) */
void app_exit_hook(void)
{
}
