/* Unit test, CODE.2: the floor / ceiling module a43de0 (src/engine/view/x86/floor.asm), unmodified object, alone.
   All five routines write through g_view_page_base with the VGA map mask (port 3C4h index 2) selecting planes, so the
   test switches to the game's unchained 256-colour mode (mode 13h, chain 4 off), points g_view_page_base at page 0
   or 1 (0xA0000 + page * 0x8000), clears the page, runs the routine and reads the four planes back (GC read map):
   the result of a case is the CRC of each plane, the number of non-zero bytes per plane and, where it helps, a few
   pixel values.  Inputs are synthetic and defined by the driver: the 64x64 textures (a 2-byte header for the plane
   texture g_view_side_image, none for the quad texture g_quad_texture), the sine table in the game's format (sign
   bit 31, magnitude in the low 16 bits; the plane table reads the low word only), the two 128-word per-row scale
   tables g_sintab_table_hm / _dl, the facing and the sub-cell position.  The module's own tables (g_view_row_shade,
   the reverse table in front of it, the clip rows) are used as the image has them; one case per fill routine also
   runs with a modified shade table.
   view_fill_floor / view_fill_ceiling: colours 0, 3, 0x80, 0xff (wrap below 0 when the shade is larger), both pages.
   view_draw_decal_quad: quads inside the window, clipped at each side (left: the columns before 0x20 are stepped
     without drawing; right: loop bound; top / bottom: span clip), entirely outside on each side (early return),
     zero width (left = right column), vertical edges (zero-width segments skipped), each starting vertex of a
     clockwise quad (the walk starts at the leftmost vertex in both directions), spans of one row, clip rows
     4..0x104 / 0x84..0x103 / 4..0x83, random convex quads.  Contract: the corners go clockwise on the screen (row
     down, column right), so that edge A (+1 from the leftmost corner) is the upper one; a counter-clockwise quad gives
     a negative span count and the span loop runs about 2^32 times (tried: the test crashes), so none is passed.
   view_build_plane_table + view_draw_textured_plane: ceiling (direction 1, step 0x50, offset 0x148) and floor
     (direction -1, step -0x50, offset 0x50f8), row counts 1, 2, 0x50 (full-detail rows only), 0x51 and
     0x80 (the low-detail rows after 0x50), facings 0, 45, 90, 137, 200, 359 (all quadrants of the trig helper),
     sub-cell positions; build without draw is observed through the next draw.
   Not passed: row count 0 (both callers test > 0 first; the row loop would then run 2^32 times).  Not reached: nothing a caller can reach; the plane table and the patched immediates are internal and are
   observed only through the pixels (no layout of the module's data is assumed).
   covers: view_fill_floor view_fill_ceiling view_draw_decal_quad view_build_plane_table view_draw_textured_plane */
#include <stdio.h>
#include <string.h>
#include <conio.h>
#include <i86.h>
#include "t.h"
#include "vram.h"
#include "p32.h"

extern void view_fill_floor(int), view_fill_ceiling(int), view_draw_decal_quad(int *), view_build_plane_table(void), view_draw_textured_plane(void);
extern int g_view_page_base; extern P32T(uchar) g_quad_texture;
extern int g_quad_clip_row_min, g_quad_clip_row_max;
extern int g_plane_row_step, g_plane_start_offset, g_plane_direction, g_plane_row_count;
extern signed char g_view_row_shade[];

/* fixtures of other modules */
P32T(uchar) g_view_side_image;
int g_view_subcell_row, g_view_subcell_col;
P32T(int) g_sintab_block_a;
#ifdef TEST_IMPL_C
/* the C reference (src/engine/view/floor.c) selects the planes through the platform's pf_video_set_plane_mask (in the
   game raycast.asm, or raycast.c with IMPL=c; the assembler of floor.asm writes the port itself): the same port write */
void pf_video_set_plane_mask(int m) { outpw(0x3c4, (unsigned short)((m & 0xff) << 8 | 2)); }
#endif
#include "state.h"
T_STATEDEF short g_sintab_table_hm[128];
T_STATEDEF short g_sintab_table_dl[128];
T_STATEDEF4 int g_party_facing;   /* lane 4.A1d: a member of g_vars in the product */

static int sintab[460];
static unsigned char quadtex[64 * 64], planetex[2 + 64 * 64];

static unsigned isin10(int i)                 /* sine in 16.16 per tenth of a degree (Bhaskara), 0..900 */
{
    unsigned long n = 4UL * (unsigned long)i * (unsigned long)(1800 - i), d = 4050000UL - (unsigned long)i * (unsigned long)(1800 - i);
    return (unsigned)((n << 8) / (d >> 8));
}
static int sgame(int a)
{
    int neg = 0; unsigned long v; a %= 360; if (a < 0) a += 360; if (a >= 180) { a -= 180; neg = 1; }
    if (a > 90) a = 180 - a;
    v = isin10(a * 10); if (v > 0xffff) v = 0xffff;
    return neg ? (int)(0x80000000UL | v) : (int)v;
}

static void vga_mode(int m)
{
    union REGS r; memset(&r, 0, sizeof r); r.w.ax = (unsigned short)m; int386(0x10, &r, &r);
    if (m == 0x13) { outpw(0x3c4, 0x0604); outpw(0x3d4, 0x0014); outpw(0x3d4, 0xe317); }
}
static void clear(void) { outpw(0x3c4, 0x0f02); VMEMSET((void *)0xa0000, 0, 0x10000); }
static int page;
static void result(const char *id, const char *extra)
{
    int p, k, n[4]; unsigned long c[4]; unsigned char *b = (unsigned char *)0xa0000 + page * 0x8000; unsigned long other;
    for (p = 0; p < 4; p++) {
        outp(0x3ce, 4); outp(0x3cf, p); { unsigned char *v = VBLOCK(b, 0x8000); c[p] = t_crc(0, v, 0x8000);
        for (n[p] = 0, k = 0; k < 0x8000; k++) if (v[k]) n[p]++; }
    }
    other = t_crc(0, VBLOCK((unsigned char *)0xa0000 + (page ^ 1) * 0x8000, 0x8000), 0x8000); outp(0x3cf, 0);
    t_line("%s page%d %08lx/%d %08lx/%d %08lx/%d %08lx/%d other=%08lx%s", id, page, c[0], n[0], c[1], n[1], c[2], n[2], c[3], n[3], other, extra);
}
static int px(int row, int colpix)           /* one pixel of the current page */
{
    outp(0x3ce, 4); outp(0x3cf, colpix & 3);
    return VRD8((unsigned char *)0xa0000 + (page * 0x8000 + row * 80 + colpix / 4));
}
static void setpage(int p) { page = p; g_view_page_base = (int)((unsigned char *)0xa0000 + p * 0x8000); }

static void quad(const char *id, int r0, int c0, int r1, int c1, int r2, int c2, int r3, int c3)
{
    int v[8]; char w[80];
    v[0] = r0; v[1] = c0; v[2] = r1; v[3] = c1; v[4] = r2; v[5] = c2; v[6] = r3; v[7] = c3;
    clear(); view_draw_decal_quad(v);
    sprintf(w, " px(132,160)=%d px(100,100)=%d", px(132, 160), px(100, 100));
    result(id, w);
}

int main(void)
{
    int k, a, f; char w[100];
    static const int colours[] = { 0, 3, 0x80, 0xff };
    for (a = 0; a < 460; a++) sintab[a] = sgame(a - 4);
    P32_SET(g_sintab_block_a, sintab + 4);
    for (k = 0; k < 64 * 64; k++) { quadtex[k] = (unsigned char)(0x20 + ((k & 63) * 3 ^ (k >> 6) * 5) % 0xd0); planetex[2 + k] = (unsigned char)(0x30 + ((k & 63) * 7 ^ (k >> 6) * 2) % 0xc0); }
    planetex[0] = 0x40; planetex[1] = 0x40;
    for (k = 0; k < 128; k++) { g_sintab_table_hm[k] = (short)(0x6000 / (k + 2) + k * 3); g_sintab_table_dl[k] = (short)(0x1800 / (k + 1) + 7); }
    P32_SET(g_quad_texture, quadtex); P32_SET(g_view_side_image, planetex);
    vga_mode(0x13);
    setpage(0); clear(); result("blank", "");

    /* flat fills */
    for (k = 0; k < 4; k++) {
        setpage(k & 1);
        clear(); view_fill_floor(colours[k]); sprintf(w, " row259=%d row132=%d row131=%d", px(259, 32), px(132, 40), px(131, 40)); sprintf(w + strlen(w), " edge=%d,%d", px(259, 31), px(259, 288)); { char id[20]; sprintf(id, "floor.c%x", colours[k]); result(id, w); }
        clear(); view_fill_ceiling(colours[k]); sprintf(w, " row4=%d row131=%d row132=%d", px(4, 32), px(131, 40), px(132, 40)); { char id[20]; sprintf(id, "ceiling.c%x", colours[k]); result(id, w); }
    }
    { signed char saved[129]; memcpy(saved, g_view_row_shade, 129);
      for (k = 0; k <= 128; k++) g_view_row_shade[k] = (signed char)(k & 15);
      setpage(0); clear(); view_fill_floor(0x40); result("floor.shade", "");
      clear(); view_fill_ceiling(0x40); result("ceiling.shade", "");
      memcpy(g_view_row_shade, saved, 129); }

    /* decal quads: (row, col) corners */
    setpage(0);
    t_line("clip rows %x..%x", g_quad_clip_row_min, g_quad_clip_row_max);
    quad("quad.inside", 100, 100, 100, 200, 180, 200, 180, 100);
    quad("quad.inside.rot", 100, 200, 180, 200, 180, 100, 100, 100);
    quad("quad.inside.rot2", 180, 200, 180, 100, 100, 100, 100, 200);
    quad("quad.trapez", 120, 60, 90, 250, 200, 250, 150, 60);
    quad("quad.diamond", 60, 160, 132, 260, 220, 160, 132, 60);
    quad("quad.left", 100, 0, 100, 120, 180, 120, 180, 0);
    quad("quad.right", 100, 250, 100, 400, 180, 400, 180, 250);
    quad("quad.top", -50, 100, -50, 200, 60, 200, 60, 100);
    quad("quad.bottom", 200, 100, 200, 200, 400, 200, 400, 100);
    quad("quad.allclip", -100, -100, -100, 500, 500, 500, 500, -100);
    quad("quad.out.left", 100, 0, 100, 0x20, 180, 0x20, 180, 0);
    quad("quad.out.right", 100, 0x120, 100, 0x200, 180, 0x200, 180, 0x120);
    quad("quad.out.top", 0, 100, 0, 200, 4, 200, 4, 100);
    quad("quad.out.bottom", 0x104, 100, 0x104, 200, 0x150, 200, 0x150, 100);
    quad("quad.zero", 100, 150, 120, 150, 140, 150, 160, 150);
    quad("quad.onerow", 120, 100, 120, 200, 121, 200, 121, 100);
    quad("quad.flatrow", 120, 100, 120, 200, 120, 200, 120, 100);
    quad("quad.narrow", 100, 150, 100, 151, 180, 151, 180, 150);
    quad("quad.tri", 100, 100, 100, 200, 180, 150, 180, 150);
    g_quad_clip_row_min = 0x84; g_quad_clip_row_max = 0x103;
    quad("quad.floorhalf", 60, 100, 60, 200, 220, 200, 220, 100);
    g_quad_clip_row_min = 4; g_quad_clip_row_max = 0x83;
    quad("quad.ceilhalf", 60, 100, 60, 200, 220, 200, 220, 100);
    g_quad_clip_row_min = 4; g_quad_clip_row_max = 0x104;
    { unsigned long cr = 0; int s;            /* random convex quads (clockwise on the screen) around the window, both pages */
      static const int dc[16] = { 100, 92, 71, 38, 0, -38, -71, -92, -100, -92, -71, -38, 0, 38, 71, 92 };
      for (s = 0; s < 200; s++) {
          int v[8], j, cy, cx, r, d[4]; t_seed(500 + s);
          cy = (int)t_rand_n(360) - 50; cx = (int)t_rand_n(420) - 50; r = 2 + (int)t_rand_n(150);
          d[0] = (int)t_rand_n(4); d[1] = 4 + (int)t_rand_n(4); d[2] = 8 + (int)t_rand_n(4); d[3] = 12 + (int)t_rand_n(4);
          for (j = 0; j < 4; j++) { v[2 * j] = cy + r * dc[(d[j] + 12) & 15] / 100; v[2 * j + 1] = cx + r * dc[d[j]] / 100; }
          setpage(s & 1); clear(); view_draw_decal_quad(v);
          for (j = 0; j < 4; j++) { outp(0x3ce, 4); outp(0x3cf, j); cr = t_crc(cr, VBLOCK((unsigned char *)0xa0000 + page * 0x8000, 0x8000), 0x8000); }
          if (s < 3) { char id[20]; sprintf(id, "quad.rand%d", s); result(id, ""); }
      }
      t_line("quad.random crc=%08lx", cr); }

    /* textured floor and ceiling */
    { static const int fs[] = { 0, 45, 90, 137, 200, 359 }; static const int rc[] = { 2, 1, 0x50, 0x51, 0x80 };
      setpage(0);
      for (k = 0; k < 6; k++) {
          g_party_facing = fs[k]; view_build_plane_table();
          for (a = 0; a < 5; a++) for (f = 0; f < 2; f++) {
              char id[40];
              g_plane_direction = f ? -1 : 1; g_plane_row_step = f ? -0x50 : 0x50; g_plane_start_offset = f ? 0x50f8 : 0x148; g_plane_row_count = rc[a];
              g_view_subcell_row = (k * 37) & 0xff; g_view_subcell_col = (k * 91 + a * 13) & 0xff;
              if (k != 0 && k != 3 && a != 4) continue;
              clear(); view_draw_textured_plane();
              sprintf(id, "plane.f%d.n%x.%s", fs[k], rc[a], f ? "floor" : "ceiling");
              sprintf(w, " px=%d,%d,%d", px(4, 32), px(70, 150), px(259, 287));
              result(id, w);
          }
      }
      /* the sub-cell position, page 1 */
      setpage(1); g_party_facing = 30; view_build_plane_table(); g_plane_row_count = 0x80;
      for (a = 0; a < 4; a++) {
          char id[40]; g_view_subcell_row = a * 0x40; g_view_subcell_col = 0xff - a * 0x30;
          g_plane_direction = -1; g_plane_row_step = -0x50; g_plane_start_offset = 0x50f8;
          clear(); view_draw_textured_plane(); sprintf(id, "plane.sub%d.floor", a); result(id, "");
      }
      /* a facing sweep: build then draw both halves */
      { unsigned long cr = 0; int j;
        for (f = 0; f < 360; f += 7) {
            g_party_facing = f; view_build_plane_table(); g_plane_row_count = 0x80; g_view_subcell_row = f; g_view_subcell_col = 2 * f;
            g_plane_direction = 1; g_plane_row_step = 0x50; g_plane_start_offset = 0x148; clear(); view_draw_textured_plane();
            g_plane_direction = -1; g_plane_row_step = -0x50; g_plane_start_offset = 0x50f8; view_draw_textured_plane();
            for (j = 0; j < 4; j++) { outp(0x3ce, 4); outp(0x3cf, j); cr = t_crc(cr, VBLOCK((unsigned char *)0xa0000 + page * 0x8000, 0x8000), 0x8000); }
        }
        t_line("plane.sweep crc=%08lx", cr); }
      setpage(0); }

    vga_mode(3);
    return t_done();
}
