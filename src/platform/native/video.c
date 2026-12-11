/* @host */
/* video.c - the video services of the platform interface (include/pf_video.h; the list in c1pf.h / c2pf.h) on the
   direct backend (lane 5.T; docs/refactor/native-inventory.md section 9, "Result (lane 5.T)"): drawing into the
   display's linear pixels (display.c, native.h struct pfn_display), with no VGA - no port, register, plane, latch
   register or window address.  tools/port/sdlprog.py (BACKEND=direct) compiles it once per program with that
   program's names, as native.c; the mode-X code src/platform/video/vga_modex.c and the VGA model
   src/platform/host/vga.c are not linked by the direct program (the machine build keeps them).
   What each service does is what the mode-X implementation does on the PC, pixel for pixel; tests/sdl/t_vidnat.c
   (make sdl-test) runs both on the same random calls and compares every pixel, the palette and what is shown.  The
   units of the interface stay the game's:
   - a picture of 320 pixels a row; the draw page's pixel (row, col) is pixel row * 320 + col of the page (a page:
     0x20000 pixels in the 400-row mode, 0x10000 in the 200-row one);
   - the services that the mode-X code does in groups of four pixels keep their group semantics, which the game sees:
     a rectangle copy moves whole groups (pf_video_copy_rect, the scrolls), pf_video_read_rect / _write_rect and the
     sprites take pixel data plane-major (the pixels 4k + p of a row together, for p = 0 .. 3: the sprite format of
     the resource files, include/pf_video.h), and a copy whose source lies outside the memory writes the pixels the
     last read of a group left (pf_video_scroll_cols' original defect, docs/refactor/original-bugs.md) - group g is
     the pixels 4g .. 4g + 3 (v_at), the latch below the last group read;
   - the raster operation byte (the mode-X module's g_vga_state, 0 after a mode set: plain stores) rotates the colour
     and combines it with the pixel (and, or, xor) in the services that read before they write (fill, line, pixel);
   - counters keep the widths the mode-X code has (16-bit rows of the clipped shaded blit, a byte count of the middle
     of a raster-op fill, ...), so that out-of-range arguments do what they do there; pixels outside the memory are
     not written.
   The module state of the mode-X code (its data block behind g_vga_state: mode, draw page, page size, split row, raster
   operation, ...) is this file's struct v_state, per program; native.c saves and restores it around a mouse event as
   the DOS callback stub saves the block.  The retrace waits are pfn_wait_retrace (timing only); the shown page's write
   is a held section of the delivery whose end is an entry point, as the cli / sti around the CRTC writes are on DOS. */
#include <string.h>
#include <stdint.h>
#include "native.h"

#if PF_PROG != 1 && PF_PROG != 2
#error PF_PROG must be 1 or 2
#endif

typedef uint32_t u32;
#define GROUPS  0x10000u                       /* groups of four pixels in the memory */
#define PX      pfn_disp.px

/* the mode-X module's state (its data block: zero until the first mode set, the draw page nowhere) */
static struct v_state {
    u32 keep;           /* bit 7 of the mode: do not clear the memory */
    u32 mode;           /* 3: 320 x 400, else 320 x 200 */
    u32 page;           /* the draw page */
    u32 sha, shb;       /* a row's first group: (row << sha) + (row << sha << shb) (80 a row after a mode set) */
    u32 split;          /* the split row */
    u32 rowb;           /* groups a row (80) */
    u32 rows;           /* rows of a page */
    u32 base;           /* the draw page's first group */
    u32 psz16;          /* a page's size in 16-group units */
    unsigned char rop;  /* the raster operation (g_vga_state) */
} st = { 0, 0, 0, 0, 0, 0, 0, 0, 0x80000000u, 0, 0 };
typedef char v_state_fits[sizeof(struct v_state) <= PFN_VIDEO_STATE ? 1 : -1];
void pfn_video_state(void *buf, int save)
{
    if (save) memcpy(buf, &st, sizeof st);
    else memcpy(&st, buf, sizeof st);
}
/* the raster operation byte (the mode-X module's g_vga_state): 0 after a mode set, and no code of the game sets it; the
   differential test tests/sdl/t_vidnat.c sets it in both implementations */
void pfn_video_set_rop(unsigned rop) { st.rop = (unsigned char)rop; }

/* group g of the draw page's pixel (row, col), as the mode-X code computes it (32-bit, unsigned); pixel col & 3 of it */
static u32 v_at(u32 row, u32 col)
{
    u32 r = row << (st.sha & 31);
    return r + (r << (st.shb & 31)) + (col >> 2) + st.base;
}
/* a read of group g: the latch gets its four pixels (outside the memory: nothing, the read gives 0) */
static unsigned char v_get(u32 g, unsigned q)
{
    if (g >= GROUPS) return 0;
    memcpy(pfn_disp.latch, PX + 4 * g, 4);
    return PX[4 * g + q];
}
static void v_load(u32 g) { if (g < GROUPS) memcpy(pfn_disp.latch, PX + 4 * g, 4); }
/* a plain store of pixel q of group g */
static void v_put(u32 g, unsigned q, unsigned char v) { if (g < GROUPS) PX[4 * g + q] = v; }
/* a store through the raster operation: the colour rotated right by its low 3 bits, then (bits 3, 4) replaced, and'ed,
   or'ed or xor'ed with the pixel as the last read of its group gave it */
static void v_rop(u32 g, unsigned q, unsigned char v)
{
    unsigned rot = st.rop & 7, fn = (st.rop >> 3) & 3; unsigned char x;
    if (g >= GROUPS) return;
    x = (unsigned char)(v >> rot | v << ((8 - rot) & 7));
    if (fn == 1) x &= pfn_disp.latch[q]; else if (fn == 2) x |= pfn_disp.latch[q]; else if (fn == 3) x ^= pfn_disp.latch[q];
    PX[4 * g + q] = x;
}
/* the pixels of group g that mask (bits 0 .. 3) names, each read-then-written through the raster operation */
static void v_rop_group(u32 g, unsigned mask, unsigned char c)
{
    unsigned q;
    v_load(g);
    for (q = 0; q < 4; q++) if (mask & (1u << q)) v_rop(g, q, c);
}
/* a group copy (the mode-X code's latch copy): the source's pixels, or the latch if the source is outside */
static void v_copy(u32 d, u32 s)
{
    v_load(s);
    if (d < GROUPS) memcpy(PX + 4 * d, pfn_disp.latch, 4);
}

/* the shown page: the first pixel shown is 4 * (hi << 8 | lo) (the CRTC start address on the PC), set in a held section,
   then the wait for the next retrace */
static void v_start(u32 hi, u32 lo)
{
    pfn_hold();
    pfn_disp.start = 4UL * (unsigned long)((hi & 0xff) << 8 | (lo & 0xff));
    pfn_release(0);
    pfn_wait_retrace();
}
/* the split row: the scan line from which pixel 0 on is shown, row * 2 (10 bits) - but with bit 8 always set: on the
   PC that bit lies in CRT controller register 7, which the BIOS's mode 13h write-protects (register 11h bit 7) and
   the mode-X code never unprotects, so its write there does nothing (as on the VGA model; a split row below 128 shows
   no split); a retrace wait first */
static void v_split(u32 row)
{
    st.split = row;
    pfn_wait_retrace();
    pfn_disp.line_cmp = ((unsigned)(row << 1) & 0x2ff) | 0x100;
}
/* the memory cleared unless the keep flag is set */
static void v_clear(void) { if (st.keep == 0) memset(PX, 0, PFN_PIXELS); }
static void v_set_page(u32 page) { st.page = page & 0xff; st.base = (st.page * st.psz16) << 4; }

int pf_video_set_mode(int mode, unsigned char *info)
{
    u32 rows;
    st.keep = (u32)mode & 0x80;
    st.mode = (u32)mode & 0x7f;
    st.split = 0xc8; st.rowb = 0x50; st.base = 0; st.page = 0;
    st.rop = 0;
    st.psz16 = 0x400; st.sha = 4; st.shb = 2;
    v_clear();
    if (st.mode == 3) st.psz16 = 0x800;
    if (!pfn_disp.graphics) {                    /* the 256-colour mode set (BIOS mode 13h): memory cleared, picture reset */
        pfn_disp.graphics = 1;
        memset(PX, 0, PFN_PIXELS);
        pfn_disp.start = 0; pfn_disp.line_cmp = 0x3ff; pfn_disp.rep = 2;
    }
    v_clear();
    pfn_disp.rep = st.mode == 3 ? 1 : 2;
    v_start(0, 0);
    v_split(0xff);
    rows = st.mode == 3 ? 400 : 200;
    st.rows = rows;
    st.keep = 0;
    info[1] = 2;
    info[3] = (unsigned char)rows; info[4] = (unsigned char)(rows >> 8);
    info[5] = 320 & 0xff; info[6] = 320 >> 8;
    return 0x0d;
}

void pf_video_set_text_mode(void)
{
    v_clear();
    pfn_disp.graphics = 0;
}

/* rows x cols pixels from (row, col) of the draw page; nothing when rows <= 0 or cols <= 0.  Raster operation 0: plain
   stores; else each pixel read and combined (the middle of a row counted in a byte, as the mode-X code does). */
void pf_video_fill_rect(int row, int col, int rows, int cols, int colour)
{
    u32 a, mid, stride, ph, e, nm, run, adv, k, r, gq; unsigned rm; int single = 0; unsigned char c = (unsigned char)colour;
    if (rows <= 0 || cols <= 0) return;
    a = v_at((u32)row, (u32)col); ph = (u32)col & 3;  /* the row's pixels: from pixel ph of group a, cols of them */
    mid = (u32)cols - 1;
    if (mid <= 3 - ph) {                         /* within one group */
        rm = 0; mid = 0; e = 0; single = 1;
    } else {
        mid = mid - (3 - ph) - 1;
        e = mid & 3; mid -= e;
        rm = ~(unsigned)(-16 >> (e ^ 3)) & 0xff;
        mid >>= 2;
    }
    stride = st.rowb - mid - 1;
    if (rm != 0) stride = (stride & 0xffff0000u) | ((stride - 1) & 0xffff);
    nm = st.rop != 0 && mid != 0 ? ((mid & 0xff) ? (mid & 0xff) : 0x100) : mid;
    run = single ? (u32)cols : (4 - ph) + 4 * nm + (rm ? e + 1 : 0);   /* pixels a row, from pixel ph of group a */
    adv = 1 + nm + (rm ? 1 : 0) + stride;                               /* groups from a row's start to the next's */
    for (r = 0; r < (u32)rows; r++) {
        for (k = 0; k < run; k++) {
            gq = ph + k;
            if (st.rop == 0) v_put(a + (gq >> 2), gq & 3, c);
            else { if (k == 0 || (gq & 3) == 0) v_load(a + (gq >> 2)); v_rop(a + (gq >> 2), gq & 3, c); }
        }
        a += adv;
    }
}

/* the palette from index first: count 6-bit components, an entry changing with its third; retrace waits between
   blocks of 0xc0 (timing) */
static void v_dac(unsigned char v)
{
    pfn_disp.dac_part[pfn_disp.dac_count] = (unsigned char)(v & 0x3f);
    if (++pfn_disp.dac_count == 3) {
        memcpy(pfn_disp.dac[pfn_disp.dac_index], pfn_disp.dac_part, 3);
        pfn_disp.dac_count = 0; pfn_disp.dac_index = (pfn_disp.dac_index + 1) & 0xff;
    }
}
void pf_video_set_palette(unsigned char *rgb, int first, int count)
{
    long left = count; u32 n;
    pfn_disp.dac_index = first & 0xff; pfn_disp.dac_count = 0;
    for (;;) {
        pfn_wait_retrace();
        if (left <= 0xc0) break;
        for (n = 0xc0; n != 0; n--) v_dac(*rgb++);
        left -= 0xc0;
    }
    if (left != 0) { n = (u32)left; do v_dac(*rgb++); while (--n); }
}

/* a line through the raster operation: vertical (top down), horizontal, else Bresenham (x-major when |dr| <= |dc|) */
void pf_video_draw_line(int row0, int col0, int row1, int col1, int colour)
{
    u32 dc, dr, step, major, minor, err, e_lt, e_ge, a, n, t; unsigned q, lm, rm; unsigned char c = (unsigned char)colour;
    step = st.rowb;
    dc = (u32)col1 - (u32)col0;
    if (dc == 0) {
        t = (u32)row0; n = (u32)row1 - (u32)row0;
        if (row1 < row0) { n = (u32)row0 - (u32)row1; t = (u32)row1; }
        n++;
        a = v_at(t, (u32)col0); q = (u32)col0 & 3;
        do { v_load(a); v_rop(a, q, c); a += step; } while (--n);
        return;
    }
    if (dc & 0x80000000u) {
        dc = 0 - dc;
        t = (u32)col1; col1 = col0; col0 = (int)t;
        t = (u32)row1; row1 = row0; row0 = (int)t;
    }
    dr = (u32)row1 - (u32)row0;
    if (dr == 0) {                               /* the pixels col0 .. col1 of the row */
        a = v_at((u32)row0, (u32)col0);
        lm = (0x0f << (col0 & 3)) & 0x0f;
        rm = ~(unsigned)(-16 >> ((col1 & 3) ^ 3)) & 0x0f;
        n = ((u32)col1 >> 2) - ((u32)col0 >> 2);
        if (n == 0) rm &= lm;
        else {
            v_rop_group(a, lm, c); a++;
            if (--n != 0) do { v_rop_group(a, 0x0f, c); a++; } while (--n);
        }
        v_rop_group(a, rm, c);
        return;
    }
    if (dr & 0x80000000u) { dr = 0 - dr; step = 0 - step; }
    if ((long)dr > (long)dc) { major = dr; minor = dc; } else { major = dc; minor = dr; }
    e_lt = minor << 1; err = e_lt - major; e_ge = err - major;
    a = v_at((u32)row0, (u32)col0); q = (u32)col0 & 3;
    n = major + 1;
    if ((long)dr <= (long)dc) {
        do {
            v_load(a); v_rop(a, q, c);
            if (++q == 4) { q = 0; a++; }
            if (err & 0x80000000u) err += e_lt; else { err += e_ge; a += step; }
        } while (--n);
    } else {
        do {
            v_load(a); v_rop(a, q, c); a += step;
            if (err & 0x80000000u) err += e_lt;
            else { if (++q == 4) { q = 0; a++; } err += e_ge; }
        } while (--n);
    }
}

/* the group copies of the scrolls and page copies, forward or backward (the order decides overlaps) */
static void v_copy_up(u32 d, u32 s, u32 n) { while (n != 0) { v_copy(d, s); d++; s++; n--; } }
static void v_copy_down(u32 d, u32 s, u32 n) { while (n != 0) { v_copy(d, s); d--; s--; n--; } }

/* v >= 0 (16-bit test): a page of groups from group v / 4 of the PC's address space - below the memory (original
   defect: every group written is the latch of the last read before the call), so the source is that address minus
   the video window's (10000h groups at A000:0000: the page's own groups are its addresses minus that); v < 0: backward
   from the page's last group to the group -v / 4 groups before it */
void pf_video_scroll_cols(int v)
{
    u32 d, s, n;
    if ((short)v >= 0) {
        d = st.base; s = ((u32)v >> 2) - (0xa000u << 4);
        v_copy_up(d, s, st.psz16 << 4);
    } else {
        n = st.psz16 << 4;
        d = st.base + n - 1; s = d - ((0 - (u32)v) >> 2);
        v_copy_down(d, s, n);
    }
}

/* off >= 0 (16-bit test): count rows from row off to row 0, forward; off < 0: backward from row -off (exclusive) to the
   page's last row (exclusive) */
void pf_video_scroll_rows(int count, int off)
{
    u32 s, d, n;
    if ((short)off >= 0) {
        s = v_at((u32)off, 0); d = st.base; n = (u32)count * st.rowb;
        v_copy_up(d, s, n);
    } else {
        s = v_at(0 - (u32)off, 0); d = v_at(st.rows, 0);
        n = (u32)count * st.rowb;
        v_copy_down(d - 1, s - 1, n);
    }
}

void pf_video_set_draw_page(int page) { v_set_page((u32)page); }

void pf_video_show_page(int page) { v_start((u32)page * (st.psz16 >> 4), 0); }

/* the draw page onto page dst (the page size with the mode-X code's 16-bit count) */
void pf_video_copy_page(int dst)
{
    u32 d = ((u32)dst * st.psz16) << 4;
    v_copy_up(d, st.base, (st.psz16 & 0xffff0000u) | ((st.psz16 << 4) & 0xffff));
}

/* whole groups: (cols + scol & 3 + 3) / 4 a row from the draw page's (srow, scol) to page dst's (drow, dcol / 4 * 4) */
void pf_video_copy_rect(int dst, int srow, int scol, int drow, int dcol, int rows, int cols)
{
    u32 s, d, old, w, dstep, sstep, r, n;
    s = v_at((u32)srow, (u32)scol);
    cols += scol & 3;
    old = st.page & 0xff;
    v_set_page((u32)dst);
    dstep = st.rowb;
    d = v_at((u32)drow, (u32)dcol);
    v_set_page(old);
    w = ((u32)cols + 3) >> 2;
    dstep -= w; sstep = st.rowb - w;
    r = (u32)rows;
    do {
        for (n = w; n != 0; n--) { v_copy(d, s); d++; s++; }
        d += dstep; s += sstep;
    } while (--r);
}

void pf_video_set_split_row(int row) { v_split((u32)row); }

/* rows x (cols + col & 3 + 3) / 4 groups from (row, col), plane-major: pixel 0 of each group, then 1, 2, 3 */
void pf_video_read_rect(unsigned char *buf, int row, int col, int rows, int cols)
{
    u32 s0 = v_at((u32)row, (u32)col), s, w, skip, r, n; unsigned q;
    w = ((u32)cols + ((u32)col & 3) + 3) >> 2;
    skip = st.rowb - w;
    for (q = 0; q < 4; q++) {
        s = s0; r = (u32)rows;
        do {
            for (n = w; n != 0; n--) { *buf++ = v_get(s, q); s++; }
            s += skip;
        } while (--r);
    }
}
/* the inverse */
void pf_video_write_rect(unsigned char *buf, int row, int col, int rows, int cols)
{
    u32 d0 = v_at((u32)row, (u32)col), d, w, skip, r, n; unsigned q;
    w = ((u32)cols + ((u32)col & 3) + 3) >> 2;
    skip = st.rowb - w;
    for (q = 0; q < 4; q++) {
        d = d0; r = (u32)rows;
        do {
            for (n = w; n != 0; n--) { v_put(d, q, *buf++); d++; }
            d += skip;
        } while (--r);
    }
}

/* the sprite data's helpers (no display access): the same arithmetic as the mode-X module's */
unsigned pf_video_sprite_data_size(unsigned a, unsigned b, unsigned c, unsigned d, unsigned e)
{
    u32 r = (u32)b * c * a << 3;
    (void)d;
    if (e != 0xff) r += a;
    return (unsigned)r;
}
void pf_video_sprite_store_chunky(unsigned blk, unsigned w, unsigned char *src, unsigned char *img, unsigned key)
{
    unsigned char *d; u32 n, k;
    d = img + 8 + (u32)*(unsigned short *)img * blk;
    if ((key & 0xff) != 0xff) *d++ = (unsigned char)key;
    n = w >> 2; k = n;
    do {
        d[0] = src[0]; d[n] = src[1]; d[2 * n] = src[2]; d[3 * n] = src[3];
        src += 4; d++;
    } while (--k);
}
static void v_mirror_pair(unsigned char *s, unsigned short off, unsigned short rows, unsigned short w)
{
    unsigned char *d, t, u; unsigned short k;
    do {
        d = s + off; k = w;
        do { t = *s; u = *d; *d = t; *s = u; d--; s++; } while (--k);
    } while (--rows);
}
void pf_video_sprite_mirror(unsigned blk, unsigned char *img)
{
    unsigned char *s; unsigned short h, w, p;
    s = img + 8 + (u32)*(unsigned short *)img * blk;
    h = *(unsigned short *)(img + 4);
    w = (unsigned char)(img[6] << 1);
    if (img[7] & 0x80) s++;
    p = (unsigned short)(h * w);
    v_mirror_pair(s, (unsigned short)(p * 3 + w - 1), h, w);
    v_mirror_pair(s + p, (unsigned short)(p + w - 1), h, w);
}
void pf_video_sprite_flip(unsigned blk, unsigned char *img)
{
    unsigned char *s, *d, *p, t, u; u32 h, w, last, n, k, planes;
    s = img + 8 + (u32)*(unsigned short *)img * blk;
    h = *(unsigned short *)(img + 4);
    w = img[6];
    if (img[7] & 0x80) s++;
    last = (h - 1) * w << 1;
    w <<= 1;
    planes = 4;
    do {
        p = s; n = h >> 1; d = s + last;
        do {
            k = w;
            do { t = *s; u = *d; *d = t; *s = u; d++; s++; } while (--k);
            d -= w; d -= w;
        } while (--n);
        s = p + last + w;
    } while (--planes);
}
void pf_video_sprite_remap(int n, unsigned char *table, unsigned char *pic)
{
    u32 cnt = *(unsigned short *)pic; unsigned char *p = pic + 8 + cnt * (u32)n, key;
    if (pic[7] & 0x80) {
        key = *p++;
        do { if (*p != key) *p = table[*p]; p++; } while (--cnt);
    } else {
        do { *p = table[*p]; p++; } while (--cnt);
    }
}

/* the unclipped blits of block n of a plane-major sprite (header: block size +0, rows +4, width / 8 +6, flag +7 bit 7:
   keyed): its pixel (r, x) - x = 4 j + i, data plane i, byte j of the row - to the draw page's (row + r, col + x);
   kind 0 plain, 1 shade subtracted, 2 through the table; keyed: the block's first byte is the key, pixels equal to it
   (before shade / table) are left */
static void v_blit(u32 n, u32 row, u32 col, unsigned char *pic, int kind, unsigned shade, unsigned char *tab)
{
    u32 d, p, h, w8, stride, r, k, planes, rows; unsigned q; unsigned char *s, key;
    d = v_at(row, col); q = col & 3;
    h = *(unsigned short *)(pic + 4); w8 = pic[6];
    s = pic + 8 + (u32)*(unsigned short *)pic * n;
    stride = st.rowb - (w8 << 1);
    if (!(pic[7] & 0x80)) {
        for (planes = 4;;) {
            p = d; r = h;
            do {
                if (kind == 0) for (k = w8 << 1; k != 0; k--) { v_put(p, q, *s++); p++; }
                else if (kind == 1) { k = w8 << 1; do { v_put(p, q, (unsigned char)(*s++ - shade)); p++; } while (--k); }
                else { k = (w8 << 1) & 0xffff; do { v_put(p, q, tab[*s++]); p++; } while (--k); }
                p += stride;
            } while (--r);
            if (--planes == 0) break;
            if (q == 3) { q = 0; d++; } else q++;
        }
        return;
    }
    key = *s++;
    rows = kind == 1 ? h : (h & 0xffff ? h & 0xffff : 0x10000u);
    for (planes = 4;;) {
        p = d; r = rows;
        do {
            k = (w8 << 1) & 0xff;
            do {
                if (*s == key) { p++; s++; }
                else if (kind == 0) { v_put(p, q, *s++); p++; }
                else if (kind == 1) { v_put(p, q, (unsigned char)(*s++ - shade)); p++; }
                else { v_put(p, q, tab[*s++]); p++; }
            } while (--k);
            p += stride;
        } while (--r);
        if (--planes == 0) break;
        if (q == 3) { q = 0; d++; } else q++;
    }
}
void pf_video_blit(int n, int row, int col, unsigned char *pic) { v_blit((u32)n, (u32)row, (u32)col, pic, 0, 0, 0); }
void pf_video_blit_shaded(int n, int row, int col, unsigned char *pic, int shade) { v_blit((u32)n, (u32)row, (u32)col, pic, 1, (unsigned)shade & 0xff, 0); }
void pf_video_blit_remap(int n, int row, int col, unsigned char *pic, unsigned char *table) { v_blit((u32)n, (u32)row, (u32)col, pic, 2, 0, table); }

/* the clipped blits (clip record: [0] / 4 and [1] / 4 bytes of each data plane skipped at the top / bottom, [2] rows,
   left bytes ([3] + 3) / 4, right bytes [4] / 4, columns per row ([5] + [4] & 3) / 4 ...): the mode-X code's walk of
   the sprite's planes, its per-plane adjustments and its defects (the shaded one steps over skipped planes once and
   counts rows in 16 bits), on pixels - data plane i lands in pixel column (col + 4 - [3] & 3 + i) & 3 of its groups */
static void v_blit_clip(u32 n, u32 row, u32 col, u32 *c, unsigned char *pic, int shaded, unsigned shade)
{
    u32 d, p, q, stride, r, k, planes, head, tail, crows, left, right, cols, phase, partial, skipped, nplanes, scratch;
    unsigned pq; unsigned char *s, key;
    partial = 0; skipped = 0;
    head = c[0] >> 2; tail = c[1] >> 2; crows = c[2];
    left = (c[3] + 3) >> 2;
    phase = c[4] & 3;
    q = c[4];
    if (q != 0) { partial = 1; q >>= 2; }
    right = q;
    q = (c[5] + phase) >> 2;
    if (q == 0) {
        q = 1;
        if (partial != 1) { skipped = 4 - c[5]; left--; q = 1; }
    }
    cols = q;
    phase = c[3] & 3;
    d = v_at(row, col);
    pq = (unsigned)((col & 3) + 4 - phase) & 3;
    q = *(unsigned short *)pic;
    s = pic + 8 + q * n;
    key = 0xff;
    if (pic[7] & 0x80) key = *s++;
    nplanes = 4;
    q >>= 2;
    k = skipped;
    if (shaded) { if (k != 0) { s += q; k--; nplanes--; pq = (pq + 1) & 3; } }
    else while (k != 0) { s += q; k--; nplanes--; pq = (pq + 1) & 3; }
    r = crows;
    stride = st.rowb - cols - right;
    scratch = r;
    planes = nplanes;
    for (;;) {
        p = d; r = shaded ? r & 0xffff : r;
        s += head;
        do {
            k = cols;
            s += left;
            do {
                if (*s == key) { p++; s++; }
                else if (shaded) { v_put(p, pq, (unsigned char)(*s++ - shade)); p++; }
                else { v_put(p, pq, *s++); p++; }
            } while (--k);
            k = right; p += k; s += k;
            p += stride;
        } while (--r);
        r = scratch;
        s += tail;
        if (--planes == 0) return;
        if (pq == 3) {
            pq = 0;
            d++;
            if (left != 0) {
                left--; stride--; d--;
                if (partial != 0) right++; else cols++;
            } else if (partial != 0) {
                right++;
                if (--cols == 0) return;
            }
        } else pq++;
    }
}
void pf_video_blit_clip(int n, int row, int col, int *clip, unsigned char *pic) { v_blit_clip((u32)n, (u32)row, (u32)col, (u32 *)clip, pic, 0, 0); }
void pf_video_blit_shaded_clip(int n, int row, int col, int *clip, unsigned char *pic, int shade) { v_blit_clip((u32)n, (u32)row, (u32)col, (u32 *)clip, pic, 1, (unsigned)shade & 0xff); }

#if PF_PROG == 2
/* the pixel (row, col) of the draw page through the raster operation (read first) */
void pf_video_put_pixel(int row, int col, int colour)
{
    u32 a = v_at((u32)row, (u32)col);
    v_load(a);
    v_rop(a, (unsigned)col & 3, (unsigned char)colour);
}
#endif

/* the linear services of include/pf_video.h (PF_VIDEO_LINEAR) */
unsigned char *pf_video_draw_pixel(int row, int col) { return PX + 4UL * v_at((u32)row, (u32)col) + ((u32)col & 3); }
unsigned char *pf_video_page_pixels(int page) { return PX + ((unsigned long)page << 17); }
#if PF_PROG == 2
/* lane 5.T: the view's page handle (include/pf_video.h): the page in the high half, byte column offsets (groups of four
   pixels, 80 a row) added below by the view code; pf_video_address_pixels gives the first pixel of the group */
unsigned long pf_video_page_base(int page) { return (unsigned long)page << 16; }
unsigned char *pf_video_address_pixels(unsigned long h) { return pf_video_page_pixels((int)(h >> 16)) + 4UL * (h & 0xffff); }
#endif

#include "fixes.h"
#if FIX_B1130 && PF_PROG == 2
/* FIX_B1130 (lane 6.G; include/pf_video.h, docs/fixes.md "B1130"): the display's frames between two world steps.  The
   game's main loop asks once per step whether frames are shown between the steps and then, until the next step is due,
   for the fraction of the interval at which the next frame is shown; it draws the view there with the camera
   interpolated between the last two steps.  Real time: on unless RAVENLOFT_PRESENT=0; a frame as often as the page
   flip's wait for the retrace lets (70 Hz, the rate the front end shows the display at), the fraction from the tick
   count and the wall time since its last change, at least one frame per step (the step's own picture, fraction 1, when
   the step is due already).  Lock step (the tests): off unless RAVENLOFT_PRESENT=N - then N frames per step at the
   fractions 1/N .. N/N, without a clock read (N/N is the step's pose: the last frame shows the step's picture).  At the
   program's end the number of frames shown goes to stderr ("presented N frames"), so that a test can see they were.
   Made in phase 6: no original. */
#include <stdio.h>
#include <stdlib.h>
#include <time.h>
extern int pfm_mode(void);
extern unsigned pf_ticks(void);
extern void pf_host_sync(void);
#define TICK_NS     54925493ULL                 /* 65536 / 1193182 s */
static int present_n = -2;                      /* -2 not read yet; -1 real time; 0 off; N lock step */
static int present_k;                           /* frames shown since the step */
static unsigned long present_frames;
static unsigned seen_tick; static unsigned long long seen_ns;
static unsigned long long now_ns(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC, &t); return (unsigned long long)t.tv_sec * 1000000000ULL + (unsigned long long)t.tv_nsec; }
static void present_report(void) { fprintf(stderr, "presented %lu frames\n", present_frames); }
static int present_next(unsigned from, unsigned to, unsigned *frac)
{
    unsigned t; unsigned long long now, sub, fine, span;
    if (present_n == -2) {
        const char *e = getenv("RAVENLOFT_PRESENT");
        if (pfm_mode() == 1) present_n = e ? atoi(e) : 0;      /* PFM_LOCKSTEP */
        else present_n = e && atoi(e) <= 0 ? 0 : -1;
        if (present_n) atexit(present_report);
    }
    if (!frac) { present_k = 0; return present_n != 0; }   /* asked at every step */
    if (present_n == 0) return 0;
    if (present_n > 0) {
        if (present_k >= present_n) return 0;
        present_k++; present_frames++;
        *frac = (unsigned)(0x10000UL * (unsigned long)present_k / (unsigned long)present_n);
        return 1;
    }
    pfn_point();                                /* the events of the wait, as the wait's clock reads take them */
    pf_host_sync();
    t = pf_ticks(); now = now_ns();
    if (t != seen_tick) { seen_tick = t; seen_ns = now; }
    if ((int)(t - to) >= 0 || to == from) {
        if (present_k) return 0;
        present_k++; present_frames++; *frac = 0x10000; return 1;
    }
    sub = now - seen_ns; if (sub > TICK_NS) sub = TICK_NS;
    fine = (int)(t - from) < 0 ? 0 : (unsigned long long)(unsigned)(t - from) * TICK_NS + sub;
    span = (unsigned long long)(to - from) * TICK_NS;
    present_k++; present_frames++;
    *frac = fine >= span ? 0x10000u : (unsigned)(fine * 0x10000ULL / span);
    return 1;
}
int (*pf_video_present_next)(unsigned from_tick, unsigned to_tick, unsigned *frac) = present_next;
#endif
