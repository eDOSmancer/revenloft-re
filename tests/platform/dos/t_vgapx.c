/* Mode X module a39922 (CODE.2) / a19ca0 (CODE.1): the routines whose symbols differ between the two programs.
   One source, two single-program tests (manifest vgapx1 = CODE.1, vgapx2 = CODE.2), not a twin test: the code
   bytes of the two modules are identical, but the public symbols are cut differently -
     CODE.2  pf_video_set_text_mode (+0x154, 32 bytes), pf_video_put_pixel (+0x174), pf_video_sprite_remap (+0x116c,
             460 bytes: the remap routine and, behind it, the module's internal helpers: pixel address +0x1208,
             draw base, video memory clear, retrace waits, CRTC start address, line compare);
     CODE.1  pf_video_set_text_mode (+0x154, 188 bytes: the text mode switch AND the pixel put of CODE.2 behind it,
             with no symbol of its own), pf_video_sprite_remap (+0x116c, 156 bytes), pf_video_pixel_address (+0x1208, the
             helpers).
   (docs/refactor/twins.csv pairs CODE.1 pf_video_sprite_remap with CODE.2 pf_video_put_pixel - both 156 bytes - which
   is wrong; that is why this is not a twin test.)  The pixel put of CODE.1 is called at pf_video_set_text_mode + 32,
   the pixel address helper of CODE.2 at pf_video_sprite_remap + 0x9c; the first bytes there are checked (property).
   Observation of video memory as in t_vga1.c (tests/include/vgahw.h).

   Arms:
   pixel put (row, col, colour): read map = plane, map mask 1 << plane, graphics controller 3 = g_vga_state, a
       read of the byte (latch), the store, register 3 back to 0 [put.r<rop>.p<phase>: rops 0, 8, 0x10, 0x18 and
       3 (rotate count bits)]; no clipping [put.edge*]; draw page [put.page*].
   pixel address (edx = row, ecx = col -> ebx = draw base + row * 80 + col / 4 with the row shifts 4 and 2 of
       the state block, ecx = col & 3; eax, edx, esi kept) [addr.*: rows 0..409, columns 0..323, negative values,
       both page sizes, draw pages].
   text mode switch: clears the four planes unless the keep flag of the state block is set, then int 10h AX = 3
       [text.clear / text.keep: plane 3, which the BIOS text mode set does not touch, read back through the
       graphics controller after the switch; BIOS mode byte].
   pf_video_sprite_remap (n, table, pic): every byte of block n through the table (xlatb); flag bit 7: the first byte is
       the key, bytes equal to it are skipped, and the loop runs block size times from the byte after the key, so
       it looks at the first byte after the block too (overrun) [remap.*, remap.overrun*]; block size 0 not
       reached (dec / jnz: 4 G bytes).
*/
#include <stdio.h>
#include <string.h>
#include <conio.h>
#include "t.h"
#include "vgahw.h"

/* covers: pf_video_set_text_mode pf_video_put_pixel pf_video_sprite_remap pf_video_set_text_mode pf_video_pixel_address */
extern unsigned char g_vga_state;
extern int pf_video_set_mode(int mode, unsigned char *info);
extern void pf_video_set_draw_page(int page);
extern void pf_video_sprite_remap(int n, unsigned char *table, unsigned char *pic);
/* IMPL=c (make test IMPL=c; the runner defines TEST_IMPL_C): every public routine of the module is the C reference,
   and the assembler copy of routine NAME is NAME_asm.  The routines are called by name, so the C runs where there
   is one (the pixel put of CODE.2, the pixel address of CODE.1); the code reached by an address inside an
   assembler symbol (the pixel put of CODE.1, the pixel address helper of CODE.2: no public routine of their
   program, nothing to replace) and the layout properties are those of the assembler copy. */
#ifdef TEST_IMPL_C
#define ASMV(n) n##_asm
#else
#define ASMV(n) n
#endif
#ifdef TEST_CODE1
extern void pf_video_set_text_mode(void);
extern void ASMV(pf_video_set_text_mode)(void);
extern void pf_video_pixel_address(void);
extern void ASMV(pf_video_pixel_address)(void);
#define TEXT_MODE pf_video_set_text_mode
#define PUT_AT ((unsigned char *)ASMV(pf_video_set_text_mode) + 32)
#define PUT_CODE PUT_AT
#define ADDR_AT ((unsigned char *)pf_video_pixel_address)
#define ADDR_CODE ((unsigned char *)ASMV(pf_video_pixel_address))
#else
extern void pf_video_set_text_mode(void);
extern void ASMV(pf_video_set_text_mode)(void);
extern void pf_video_put_pixel(int row, int col, int colour);
extern void ASMV(pf_video_put_pixel)(int row, int col, int colour);
extern void ASMV(pf_video_sprite_remap)(int n, unsigned char *table, unsigned char *pic);
#define TEXT_MODE pf_video_set_text_mode
#define PUT_AT ((unsigned char *)pf_video_put_pixel)
#define PUT_CODE ((unsigned char *)ASMV(pf_video_put_pixel))
#define ADDR_AT ((unsigned char *)ASMV(pf_video_sprite_remap) + 0x9c)
#define ADDR_CODE ADDR_AT
#endif
typedef void (*putfn)(int, int, int);

/* the helper: esi = entry, edx = row, ecx = col; out[0] = ecx (plane), out[1] = eax (kept?), out[2] = edx, out[3] = esi */
extern unsigned long pixcall(unsigned char *fn, long row, long col, unsigned long *out);
#pragma aux pixcall = \
    "push ebp" \
    "push edi" \
    "mov eax, 13572468h" \
    "call esi" \
    "pop edi" \
    "mov [edi], ecx" \
    "mov [edi+4], eax" \
    "mov [edi+8], edx" \
    "mov [edi+12], esi" \
    "pop ebp" \
    parm [esi] [edx] [ecx] [edi] value [ebx] modify [eax ecx edx esi edi];

static unsigned char info[8];
static void setm(int m) { pf_video_set_mode(m, info); vh_psz = (m & 0x7f) == 3 ? 0x8000L : 0x4000L; }

static void part_put(void)
{
    static const int rops[] = { 0, 8, 0x10, 0x18, 3 };
    putfn put = (putfn)PUT_AT; char id[48], ex[48]; int ro, ph, k;
    t_line("== put");
    t_prop("pixel put entry is enter 0,0", PUT_CODE[0] == 0xc8 && PUT_CODE[1] == 0 && PUT_CODE[2] == 0 && PUT_CODE[3] == 0);
#ifndef TEST_CODE1
    t_prop("pixel put is 32 bytes after the text mode switch",
           (unsigned char *)ASMV(pf_video_put_pixel) - (unsigned char *)ASMV(pf_video_set_text_mode) == 32);
#endif
    setm(3); vh_fill(7000);
    for (ro = 0; ro < 5; ro++) for (ph = 0; ph < 4; ph++) {
        g_vga_state = (unsigned char)rops[ro];
        put(17, 40 + ph, 0xa5);
        sprintf(ex, "gc3=%02x gc4=%02x mm=%02x", vh_gc(3), vh_gc(4), vh_seq(2)); g_vga_state = 0;
        sprintf(id, "put.r%x.p%d", rops[ro], ph); vh_case(id, ex);
    }
    for (k = 0; k < 4; k++) { put(5, 100 + k, 0x10 + k); put(5, 99 - k, 0x20 + k); }
    vh_case("put.row8", "");
    put(0, 0, 1); put(399, 319, 2); vh_case("put.corners", "");
    put(3, 320, 7); put(409, 191, 8); put(410, 0, 9); vh_case("put.edge", "");
    put(2, 0x100, 0x1000033); vh_case("put.colour-low-byte", "");
    pf_video_set_draw_page(1); put(1, 2, 0x44); vh_case("put.page1", ""); pf_video_set_draw_page(0);
    setm(1); vh_fill(7001); pf_video_set_draw_page(3); put(199, 318, 0x55); put(0, 1, 0x56); vh_case("put.m1.page3", "");
    pf_video_set_draw_page(0);
}

static void part_addr(void)
{
    static const long rc[][2] = { { 0, 0 }, { 0, 1 }, { 0, 2 }, { 0, 3 }, { 0, 4 }, { 1, 0 }, { 1, 319 }, { 199, 319 },
        { 399, 319 }, { 409, 191 }, { 0, 320 }, { 0, 323 }, { 3, 4000 }, { -1, 0 }, { 0, -1 }, { -1, -5 }, { 100, 157 } };
    int m, p, k; unsigned long out[4], a;
    t_line("== addr");
    t_prop("pixel address helper entry is push esi / push eax / mov ebx,0", ADDR_CODE[0] == 0x56 && ADDR_CODE[1] == 0x50 && ADDR_CODE[2] == 0xbb);
    for (m = 1; m <= 3; m += 2) for (p = 0; p < 2; p++) {
        setm(m); pf_video_set_draw_page(p);
        for (k = 0; k < (int)(sizeof rc / sizeof rc[0]); k++) {
            a = pixcall(ADDR_AT, rc[k][0], rc[k][1], out);
            t_line("addr.m%d.p%d.%ld.%ld off=%lx plane=%lx eax=%s edx=%s esi=%s", m, p, rc[k][0], rc[k][1], a - 0xa0000UL, out[0],
                   out[1] == 0x13572468UL ? "kept" : "CHANGED", out[2] == (unsigned long)rc[k][0] ? "kept" : "CHANGED",
                   out[3] == (unsigned long)ADDR_AT ? "kept" : "CHANGED");
        }
    }
    pf_video_set_draw_page(0);
}

static void part_text(void)
{
    int k; unsigned long c; long o, same;
    t_line("== text");
    for (k = 0; k < 2; k++) {
        setm(3); vh_fill(7100 + k);
        if (k) *(long *)(&g_vga_state + 1) = 0x80;    /* the keep flag of the state block */
        TEXT_MODE();
        /* plane 3 through the graphics controller: read map 3, read mode 0, memory map A0000 64 KB */
        outp(0x3ce, 6); outp(0x3cf, (inp(0x3cf) & 0xf3) | 4);
        outp(0x3ce, 5); outp(0x3cf, inp(0x3cf) & 0xe4);
        outp(0x3c4, 4); outp(0x3c5, inp(0x3c5) | 4);
        outp(0x3ce, 4); outp(0x3cf, 3);
        memcpy(vh_cur[3], (void *)VH_VRAM, 0x10000);
        for (o = 0, same = 0; o < 0x10000L; o++) if (vh_cur[3][o] == vh_pat[3][o]) same++;
        c = t_crc(0, vh_cur[3], 0x8000);
        t_line("text.%s bios=%02x plane3=%08lx same-as-before=%ld keep=%ld", k ? "keep" : "clear", *(volatile unsigned char *)0x449, c, same,
               *(long *)(&g_vga_state + 1));
        TEXT_MODE();
        t_line("text.%s.again bios=%02x crtc-start=%02x%02x", k ? "keep" : "clear", *(volatile unsigned char *)0x449, vh_crtc(0xc), vh_crtc(0xd));
    }
    *(long *)(&g_vga_state + 1) = 0;
}

static unsigned char buf[1200], orig[1200], tab[256];
static void mktab(int kind)
{
    int i; t_seed(50 + kind);
    for (i = 0; i < 256; i++) tab[i] = (unsigned char)(kind == 0 ? i : kind == 1 ? 255 - i : t_rand_n(256));
}
static unsigned char *mkspr(int n, int sz, int keyed, unsigned long seed)
{
    unsigned char *s = buf + 16; int i, tot = 8 + n * sz;
    memset(buf, 0xee, sizeof buf); t_seed(seed);
    s[0] = (unsigned char)sz; s[1] = (unsigned char)(sz >> 8); s[2] = (unsigned char)n; s[3] = 0; s[4] = 4; s[5] = 0; s[6] = 3;
    s[7] = (unsigned char)(keyed ? 0x80 : 0x7f);
    for (i = 8; i < tot; i++) s[i] = (unsigned char)t_rand_n(keyed ? 6 : 256);
    return s;
}
static void part_remap(void)
{
    static const int sizes[] = { 1, 2, 3, 5, 64, 300 };
    int kind, keyed, n, k, i, lo, hi, ch, outside, over; unsigned char *s;
    t_line("== remap");
    for (kind = 0; kind < 3; kind++) for (keyed = 0; keyed < 2; keyed++) for (n = 0; n < 6; n++) for (k = 0; k < 3; k++) {
        mktab(kind); s = mkspr(3, sizes[n], keyed, 1000 + kind * 100 + n * 10 + k); memcpy(orig, buf, sizeof buf);
        pf_video_sprite_remap(k, tab, s);
        lo = 16 + 8 + k * sizes[n]; hi = lo + sizes[n]; ch = outside = over = 0;
        for (i = 0; i < (int)sizeof buf; i++) if (buf[i] != orig[i]) { ch++; if (keyed && i == hi) over++; else if (i < lo || i >= hi) outside++; }
        t_line("remap.t%d.%s.sz%d.n%d changed=%d outside=%d overrun=%d crc=%08lx", kind, keyed ? "key" : "plain", sizes[n], k, ch, outside, over, t_crc(0, buf, sizeof buf));
    }
    for (k = 0; k < 2; k++) {                         /* the byte after the last block: the key itself or not */
        mktab(1); s = mkspr(1, 4, 1, 5); s[8] = 9; s[9] = 9; s[10] = 3; s[11] = 9; s[12] = (unsigned char)(k ? 9 : 4);
        pf_video_sprite_remap(0, tab, s);
        t_line("remap.overrun%d block=%02x%02x%02x%02x next=%02x", k, s[8], s[9], s[10], s[11], s[12]);
    }
    mktab(2); s = mkspr(2, 7, 0, 9); s[7] = 0x80 | 0x7f; memcpy(orig, buf, sizeof buf);   /* only bit 7 counts */
    pf_video_sprite_remap(1, tab, s); t_line("remap.flagff crc=%08lx", t_crc(0, buf, sizeof buf));
}

int main(void)
{
    t_stub_counting = 1;
    part_put();
    part_addr();
    part_remap();
    part_text();
    t_line("stubs hit total=%d", t_stub_report());
    return t_done();
}
