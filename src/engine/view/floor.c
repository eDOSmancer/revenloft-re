/* @modular CODE2 */
#include "c2state.h"
#include "fixes.h"
#if FIX_B1130 && !defined(__WATCOMC__)
#include "viewscn.h"   /* FIX_B1130: the camera (docs/fixes.md) */
#endif
/* floor.c - C reference implementation of src/engine/view/x86/floor.asm (CODE.2 a43de0): view_fill_floor,
   view_fill_ceiling, view_draw_decal_quad, view_build_plane_table, view_draw_textured_plane.  Compiled and linked
   only in the IMPL=c configuration (docs/refactor/phase3-rules.md, "C references of assembler routines"); the
   assembler stays the DOS default.  Like the assembler these write the mode-X planes directly (sequencer map mask,
   3C4h index 2, through pf_video_set_plane_mask; the video memory through g_view_page_base), byte for byte and in the
   same order.
   All state stays in the assembler object: the shade tables, the quad edge records and clip columns, the plane row
   table (built by view_build_plane_table, read by every later view_draw_textured_plane) and the plane destination /
   texture words.  The immediates the assembler patches into its own code (the four trig values of the table loop,
   the sub-cell bytes and the row shade of the drawing loops) are patched and executed within the same call, so
   here they are locals.  The divisions of the quad routine are 48 / 32-bit (the 16.16 value shifted left by 16):
   written out, as the compilers have no 64-bit type.  Certified by the test floor with the expected file captured
   from the assembler (docs/refactor/cref.csv). */
#include "c2xref.h"
#include "c2res.h"
#include "vram.h"
#if defined(PF_VIDEO_LINEAR)
/* lane 5.S (docs/refactor/native-inventory.md section 9, (b)): the linear implementations, built for the SDL direct
   build and the linear host configuration only (the original compilers and the planar configurations compile the
   planar text of each routine).  They draw into the page's pixels: g_view_page_base is the address the platform gave
   for the draw page (pf_video_page_base), and pf_video_address_pixels turns it and a byte column offset from it into
   the pixel that offset begins (4 * offset: a byte column is a group of four pixel columns, the unit of the game's
   view tables); a byte write under a plane mask is a store into the pixel columns the mask names (column_put, as in
   colscale.h).  No plane, port or window address; the plane-mask selections stay where the planar text makes them,
   so the registers are left as it leaves them while planar routines remain beside these.  The graphics controller is
   in its plain state (write mode 0, replace, all bits), as every caller leaves it.  Proof: the test floor (and decal,
   vflr) and the integration runs on the linear host configuration (make test HOST=1 VIDEO=linear), against the
   expected files the assembler gave. */
#include "pf_video.h"
/* the byte v to the pixel columns cols (bits 0 .. 3) of the group of four from p (as colscale.h's column_put) */
static void column_put(unsigned char *p, unsigned cols, unsigned char v)
{
    if (cols & 1) p[0] = v;
    if (cols & 2) p[1] = v;
    if (cols & 4) p[2] = v;
    if (cols & 8) p[3] = v;
}
#endif

/* ------------------------------------------------------------------------------------------------------------ */
/* flat fills: 128 rows of 64 bytes, all four planes; row k (k = 0 from the start row) is colour minus
   g_view_row_shade[0x80 - k] (the index runs 0x80..1: entry 0x80 is the byte behind the table) */

#if defined(PF_VIDEO_LINEAR)
void view_fill_floor(int colour)
{
    unsigned char *d, v; unsigned long i; int k;
    VPLANES(0x0f);
    d = pf_video_address_pixels((unsigned long)g_view_page_base + 0x50f8UL);
    for (i = 0x80; i != 0; i--) {
        v = (unsigned char)((unsigned char)colour - g_view_row_shade[i]);
        for (k = 0; k < 0x100; k++) d[k] = v;
        d -= 320;
    }
}

void view_fill_ceiling(int colour)
{
    unsigned char *d, v; unsigned long i; int k;
    VPLANES(0x0f);
    d = pf_video_address_pixels((unsigned long)g_view_page_base + 0x148UL);
    for (i = 0x80; i != 0; i--) {
        v = (unsigned char)((unsigned char)colour - g_view_row_shade[i]);
        for (k = 0; k < 0x100; k++) d[k] = v;
        d += 320;
    }
}
#else
void view_fill_floor(int colour)
{
    vbyte *d; unsigned long i; unsigned char v; int k;
    pf_video_set_plane_mask(0x0f);
    d = (vbyte *)((unsigned long)g_view_page_base + 0x50f8UL);
    for (i = 0x80; i != 0; i--) {
        v = (unsigned char)((unsigned char)colour - g_view_row_shade[i]);
        for (k = 0; k < 0x40; k++) VWR8(d++, v);
        d -= 0x90;
    }
}

void view_fill_ceiling(int colour)
{
    vbyte *d; unsigned long i; unsigned char v; int k;
    pf_video_set_plane_mask(0x0f);
    d = (vbyte *)((unsigned long)g_view_page_base + 0x148UL);
    for (i = 0x80; i != 0; i--) {
        v = (unsigned char)((unsigned char)colour - g_view_row_shade[i]);
        for (k = 0; k < 0x40; k++) VWR8(d++, v);
        d += 0x10;
    }
}

#endif

/* ------------------------------------------------------------------------------------------------------------ */
/* decal quads.  s_quad_vertices: four (row, column) dwords; s_quad_corner_v / _u: the texture corner of vertex i at
   [2 * i]; an edge record (s_quad_edge_a / _b) is nine dwords: direction (1 or 3), columns left, next vertex, u, v,
   du, dv, row (16.16: the row is the high word), drow */

#define QV(i)   s_quad_vertices[2 * (i)]          /* row of vertex i */
#define QC(i)   s_quad_vertices[2 * (i) + 1]      /* column of vertex i */
#define CV(i)   s_quad_corner_v[2 * (i)]
#define CU(i)   s_quad_corner_u[2 * (i)]
#define SHL16(x) ((long)((unsigned long)(x) << 16))
#define ADD(a, b) ((a) = (long)((unsigned long)(a) + (unsigned long)(b)))

/* ((x sign-extended to 64 bits) << 16) / d, truncating as idiv; the quotient must fit in 32 bits (the assembler
   faults otherwise) */
static long div48(long x, long d)
{
    unsigned long ux = x < 0 ? 0UL - (unsigned long)x : (unsigned long)x;
    unsigned long ud = d < 0 ? 0UL - (unsigned long)d : (unsigned long)d;
    unsigned long hi = ux >> 16, lo = ux << 16, r = 0, q = 0, top; int i;
    for (i = 47; i >= 0; i--) {                       /* restoring division, one quotient bit per step */
        top = r >> 31;
        r = r << 1 | ((i >= 32 ? hi >> (i - 32) : lo >> i) & 1UL);
        q <<= 1;
        if (top || r >= ud) { r -= ud; q |= 1; }
    }
    return ((x < 0) != (d < 0)) ? (long)(0UL - q) : (long)q;
}

/* sets up the segment of edge e from vertex start: skips zero-width segments; 0 (nothing changed beyond the
   skipped segments' column counts) when the walk is at the rightmost vertex, 1 when set up */
static int quad_edge_setup(long start, long *e)
{
    long cur = start, nxt, cols, d;
    for (;;) {
        if (cur == s_quad_right_vertex) return 0;
        nxt = (cur + e[0]) & 3;
        cols = QC(nxt) - QC(cur);
        e[1] = cols;
        if (cols != 0) break;
        cur = nxt;
    }
    d = SHL16(cols);
    e[2] = nxt;
    e[3] = SHL16(CU(cur));
    e[4] = SHL16(CV(cur));
    e[5] = div48((long)((unsigned long)SHL16(CU(nxt)) - (unsigned long)e[3]), d);
    e[6] = div48((long)((unsigned long)SHL16(CV(nxt)) - (unsigned long)e[4]), d);
    e[7] = SHL16(QV(cur));
    e[8] = div48(SHL16((unsigned long)QV(nxt) - (unsigned long)QV(cur)), SHL16(e[1]));
    return 1;
}

/* both edges one column on; 0 when edge A or B has reached the rightmost vertex (edge B is not stepped when A has) */
static int quad_advance(void)
{
    long *a = s_quad_edge_a, *b = s_quad_edge_b;
    if (--a[1] == 0) {
        if (!quad_edge_setup(a[2], a)) return 0;
    } else {
        ADD(a[3], a[5]); ADD(a[4], a[6]); ADD(a[7], a[8]);
    }
    if (--b[1] == 0) return quad_edge_setup(b[2], b);
    ADD(b[3], b[5]); ADD(b[4], b[6]); ADD(b[7], b[8]);
    return 1;
}

/* the span of column s_quad_col from the row of edge A to the row of edge B, clipped to the clip rows; the shade
   of row r is the byte r of the memory from s_quad_span_dv on (s_quad_span_dv is shifted left by 6 first).
   Lane 5.S: one text for both storages - planar, the byte column of the page and the plane of the column (map mask),
   80 bytes a row; linear (PF_VIDEO_LINEAR), the pixel column s_quad_col of the page, 320 bytes a row (the planar
   expansion of the macros is the text this function had) */
#if defined(PF_VIDEO_LINEAR)
#define QS_PTR          unsigned char *
#define QS_START(a)     (pf_video_address_pixels(a) + (s_quad_col & 3))
#define QS_PUT(d, v)    (*(d) = (v))
#define QS_ROW          320
#define QS_PLANES(m)    VPLANES(m)
#else
#define QS_PTR          vbyte *
#define QS_START(a)     ((vbyte *)(a))
#define QS_PUT(d, v)    VWR8(d, v)
#define QS_ROW          0x50
#define QS_PLANES(m)    pf_video_set_plane_mask(m)
#endif
static void quad_span(void)
{
    long *a = s_quad_edge_a, *b = s_quad_edge_b;
    long top, bot, n, u, v, k, idx;
    unsigned long cnt; unsigned char *tex, *shade; QS_PTR d;
    top = (short)((unsigned long)a[7] >> 16);
    if (top >= g_quad_clip_row_max) return;
    bot = (short)((unsigned long)b[7] >> 16);
    if (bot <= g_quad_clip_row_min) return;
    n = bot - top + 1;
    if (n == 0) return;
    n = SHL16(n);
    s_quad_span_du = div48((long)((unsigned long)b[3] - (unsigned long)a[3]), n);
    u = (long)((unsigned long)(s_quad_span_du >> 1) + (unsigned long)a[3]);      /* sar */
    s_quad_span_dv = div48((long)((unsigned long)b[4] - (unsigned long)a[4]), n);
    v = (long)((unsigned long)(s_quad_span_dv >> 1) + (unsigned long)a[4]);
    if (bot > g_quad_clip_row_max) bot = g_quad_clip_row_max;
    if (top < g_quad_clip_row_min) {
        k = g_quad_clip_row_min - top;
        u = (long)((unsigned long)u + (unsigned long)s_quad_span_du * (unsigned long)k);
        v = (long)((unsigned long)v + (unsigned long)s_quad_span_dv * (unsigned long)k);
        top = g_quad_clip_row_min;
    }
    v = (long)((unsigned long)v << 6);
    s_quad_span_dv = (long)((unsigned long)s_quad_span_dv << 6);
    tex = (unsigned char *)P32_GET(g_quad_texture);
    idx = (long)(((unsigned long)v & 0xffc00000UL) + (unsigned long)u) >> 16;   /* sar */
    d = QS_START(((unsigned long)s_quad_col >> 2) + (unsigned long)(top * 0x50) + (unsigned long)g_view_page_base);
    QS_PLANES(1 << (s_quad_col & 3));
    shade = (unsigned char *)&s_quad_span_dv;
    cnt = (unsigned long)(bot - top + 1);
    k = top;
    do {
        QS_PUT(d, (unsigned char)(tex[idx] - shade[k]));
        k++;
        ADD(u, s_quad_span_du);
        ADD(v, s_quad_span_dv);
        idx = (long)(((unsigned long)v & 0xffc00000UL) + (unsigned long)u) >> 16;
        d += QS_ROW;
    } while (--cnt);
}

void view_draw_decal_quad(struct screen_point *quad)
{
    int *corners = (int *)quad;                       /* the four corners as (column, row) words */
    long mincol = 0x7fffffffL, maxcol = -0x7fffffffL, minrow = 0x7fffffffL, maxrow = -0x7fffffffL, c, r;
    unsigned long n; int i;
    for (i = 0; i < 8; i++) s_quad_vertices[i] = corners[i];
    for (i = 0; i < 4; i++) {
        c = QC(i);
        if (c < mincol) { mincol = c; s_quad_left_vertex = i; }
        if (c > maxcol) { maxcol = c; s_quad_right_vertex = i; }
        r = QV(i);
        if (r < minrow) minrow = r;
        if (r > maxrow) maxrow = r;
    }
    if (maxrow <= g_quad_clip_row_min) return;
    if (minrow >= g_quad_clip_row_max) return;
    if (maxcol <= s_quad_clip_col_min) return;
    if (mincol >= s_quad_clip_col_max) return;
    if (mincol >= maxcol) return;
    s_quad_col = mincol;
    s_quad_edge_a[0] = 1;
    quad_edge_setup(s_quad_left_vertex, s_quad_edge_a);
    s_quad_edge_b[0] = 3;
    quad_edge_setup(s_quad_left_vertex, s_quad_edge_b);
    if (s_quad_clip_col_min > s_quad_col) {          /* the columns left of the window: stepped, not drawn */
        n = (unsigned long)(s_quad_clip_col_min - s_quad_col);
        do { quad_advance(); s_quad_col++; } while (--n);
    }
    n = (unsigned long)(s_quad_clip_col_max - s_quad_col);
    do {
        quad_span();
        if (!quad_advance()) return;
        s_quad_col++;
    } while (--n);
}

/* ------------------------------------------------------------------------------------------------------------ */
/* the textured floor / ceiling */

/* the trig helper: sine of the angle (degrees) from the quarter-wave table tab (word entries 4 bytes apart),
   (entry + 1) >> 2, negated in the second half turn */
static long plane_sin(long a, unsigned char *tab)
{
    long i; unsigned long r; int q = 0;
    while (a < 0) a += 0x168;
    if (a >= 0x168) a -= 0x168;
    i = a;
    if (a >= 0x10e) { q = 3; i = 0x168 - a; }
    else if (a >= 0xb4) { q = 2; i = a - 0xb4; }
    else if (a >= 0x5a) { q = 1; i = 0xb4 - a; }
    r = ((unsigned long)*(unsigned short *)(tab + i * 4) + 1UL) >> 2;
    if (q & 2) r = 0UL - r;
    return (long)r;
}

/* the low 16 bits of (c * t) >> 13, c and t signed 16-bit (imul, shld 3) */
static unsigned short plane_mul13(long c, short t)
{
    return (unsigned short)((unsigned long)((long)(short)c * (long)t) >> 13);
}

void view_build_plane_table(void)
{
    unsigned char *tab = (unsigned char *)P32_GET(g_sintab_block_a), *e;
    long a, b, c1, c2, c3, c4; int i;
#if FIX_B1130 && !defined(__WATCOMC__)
    a = 0x168 - CAMERA_OR(facing, gvr->party_facing);   /* FIX_B1130: the camera's facing */
#else
    a = 0x168 - gvr->party_facing;
#endif
    b = a - 0x20;
    if (b < 0) b += 0x168;
    c1 = plane_sin(b - 0x10e, tab);
    c2 = plane_sin(b, tab);
    a += 0x5a;
    if (a >= 0x168) a -= 0x168;
    c3 = plane_sin(a - 0x10e, tab);
    c4 = plane_sin(a, tab);
    e = s_plane_row_table;
    for (i = 0; i < 0x80; i++) {
        e[5] = (unsigned char)plane_mul13(c1, g->tiles.floor_hm[i]);
        e[4] = (unsigned char)plane_mul13(c2, g->tiles.floor_hm[i]);
        *(unsigned short *)(e + 2) = plane_mul13(c3, g->tiles.floor_dl[i]);
        *(unsigned short *)e = plane_mul13(c4, g->tiles.floor_dl[i]);
        e += 6;
    }
}

#if defined(PF_VIDEO_LINEAR)
/* 64 texels (see the planar text) into the pixel columns cols of the 64 groups of four from s_plane_dst's pixel */
static void plane_run(unsigned cols, unsigned u, unsigned v, unsigned du, unsigned dv, unsigned char shade)
{
    unsigned char *d = pf_video_address_pixels((unsigned long)s_plane_dst), *t = (unsigned char *)s_plane_texture; int k;
    for (k = 0; k < 0x40; k++) {
        u = (u + du) & 0xffffU;
        v = (v + dv) & 0xffffU;
        column_put(d, cols, (unsigned char)(t[(u >> 10) << 6 | (v >> 10)] - shade));
        d += 4;
    }
}

/* one row (see the planar text): the plane mask of each run names its pixel columns */
static void plane_row(unsigned char *e, unsigned char shade, unsigned char col, unsigned char row, int full)
{
    unsigned v = (unsigned)(unsigned char)(e[4] + col) << 8, u = (unsigned)(unsigned char)(e[5] + row) << 8;
    unsigned dv = *(unsigned short *)e, du = *(unsigned short *)(e + 2);
    if (full) {
        VPLANES(0x08); plane_run(0x08, u + 3 * du, v + 3 * dv, 4 * du, 4 * dv, shade);
        VPLANES(0x04); plane_run(0x04, u + 2 * du, v + 2 * dv, 4 * du, 4 * dv, shade);
        VPLANES(0x02); plane_run(0x02, u + du, v + dv, 4 * du, 4 * dv, shade);
        VPLANES(0x01); plane_run(0x01, u, v, 4 * du, 4 * dv, shade);
    } else {
        VPLANES(0x0c); plane_run(0x0c, u + 2 * du, v + 2 * dv, 4 * du, 4 * dv, shade);
        VPLANES(0x03); plane_run(0x03, u, v, 4 * du, 4 * dv, shade);
    }
}

#else
/* 64 texels of one plane from s_plane_dst: the coordinates (16-bit, 6.10) are stepped before each texel; texel =
   texture[(u >> 10) * 64 + (v >> 10)] - shade */
static void plane_run(unsigned u, unsigned v, unsigned du, unsigned dv, unsigned char shade)
{
    vbyte *d = (vbyte *)s_plane_dst; unsigned char *t = (unsigned char *)s_plane_texture; int k;
    for (k = 0; k < 0x40; k++) {
        u = (u + du) & 0xffffU;
        v = (v + dv) & 0xffffU;
        VWR8(d++, (unsigned char)(t[(u >> 10) << 6 | (v >> 10)] - shade));
    }
}

/* one row from the table entry e: u from byte 5 (+ the sub-cell row) and the word step at 2, v from byte 4 (+ the
   sub-cell column) and the word step at 0; full detail: plane p (mask 8, 4, 2, 1) starts p steps on; low detail:
   planes 3 and 2 start two steps on, 1 and 0 at the start */
static void plane_row(unsigned char *e, unsigned char shade, unsigned char col, unsigned char row, int full)
{
    unsigned v = (unsigned)(unsigned char)(e[4] + col) << 8, u = (unsigned)(unsigned char)(e[5] + row) << 8;
    unsigned dv = *(unsigned short *)e, du = *(unsigned short *)(e + 2);
    if (full) {
        pf_video_set_plane_mask(0x08); plane_run(u + 3 * du, v + 3 * dv, 4 * du, 4 * dv, shade);
        pf_video_set_plane_mask(0x04); plane_run(u + 2 * du, v + 2 * dv, 4 * du, 4 * dv, shade);
        pf_video_set_plane_mask(0x02); plane_run(u + du, v + dv, 4 * du, 4 * dv, shade);
        pf_video_set_plane_mask(0x01); plane_run(u, v, 4 * du, 4 * dv, shade);
    } else {
        pf_video_set_plane_mask(0x0c); plane_run(u + 2 * du, v + 2 * dv, 4 * du, 4 * dv, shade);
        pf_video_set_plane_mask(0x03); plane_run(u, v, 4 * du, 4 * dv, shade);
    }
}

#endif

void view_draw_textured_plane(void)
{
    unsigned char row = (unsigned char)g_view_subcell_row, col = (unsigned char)g_view_subcell_col, *e, *sp;
    unsigned long n; long m;
    s_plane_dst = (unsigned long)g_plane_start_offset + (unsigned long)g_view_page_base;
    s_plane_texture = (unsigned long)P32_GET(g_view_side_image) + 2UL;
    e = s_plane_row_table;
    m = g_plane_row_count;
    if (m >= 0x50) m = 0x50;
    sp = (unsigned char *)g_view_row_shade + 0x7f * g_plane_direction;
    n = (unsigned long)m;
    do {                                              /* the first 0x50 rows: full detail */
        plane_row(e, *sp, col, row, 1);
        sp -= g_plane_direction;
        e += 6;
        s_plane_dst += (unsigned long)g_plane_row_step;
    } while (--n);
    m = g_plane_row_count - 0x50;
    if (m <= 0) return;
    n = (unsigned long)m;
    do {                                              /* the rest: low detail */
        plane_row(e, *sp, col, row, 0);
        sp -= g_plane_direction;
        e += 6;
        s_plane_dst += (unsigned long)g_plane_row_step;
    } while (--n);
}
