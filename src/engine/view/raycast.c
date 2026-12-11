/* @modular CODE2 */
#include "c2state.h"
#include "fixes.h"
#if FIX_B1130 && !defined(__WATCOMC__)
#include "viewscn.h"   /* FIX_B1130: the camera (docs/fixes.md) */
#endif
/* raycast.c - C reference implementation of the ray caster and the wall column drawer of the first-person view,
   src/engine/view/x86/raycast.asm (CODE.2 a42620): view_cast, view_draw_walls, view_pick_wall_point,
   pf_video_set_plane_mask.  Compiled and linked only in the IMPL=c configuration (docs/refactor/phase3-rules.md, "C
   references of assembler routines"); the assembler stays the DOS default.  Certified by the test cast with the
   expected file captured from the assembler (docs/refactor/cref.csv).  Linked in step 3.9z (the draft of 3.9c).
   All state the assembler keeps in its _DATA (s_*, g_view_far_shade, g_see_illusions_count) stays in the assembler
   object and is read / written here through its labels; the globals the assembler writes (g_view_scratch_c6f4,
   g_ray_*, g_view_sin / cos, g_view_columns, g_ray_max_depth, g_pad_0005bf34, g_view_cast_cells) are written with
   the same values.  Widths follow the assembler: 16-bit compares and adds where it has them, signed / unsigned
   compares as its jumps, the cell index taken back from the doubled byte offset (bit 31 lost) as its shr does.
   Like the assembler, view_draw_walls draws through the column scaler code of SINTAB (esi = source strip, edi =
   destination, ecx = shade word), which the C column scaler of colscale.h reads instead of executing (step 4.C1),
   and, for the pass-1 partial strip, patches a ret (0xc3) into that code and restores the byte; the direct scaler
   for tall columns is C.
   The planes are selected through pf_video_set_plane_mask (the one port write of this file: outpw(0x3C4, mask << 8 |
   2), the assembler's out) in the order of the assembler's out instructions.
   Signed right shifts (>>) of negative values are the arithmetic shifts (sar) of the compilers. */
#include "c2xref.h"
#include "c2res.h"
#include "world.h"
#include "vram.h"
typedef unsigned long u32;

#define SCR(o)      (*(long *)(g_view_scratch_c6f4 + (o)))                  /* the dwords of the scratch block */
#define MAPW(off)   (*(unsigned short *)((unsigned char *)g->level_map + (off)))   /* cell word at a byte offset */
#define MAP_W       ((u32)(long)gd->level_header.width)                       /* movsx word header + 1 */
#define WALL_CLASS  ((long)(signed char)gd->level_header.wall_height)          /* movsx byte header + 9 */
#define HI(v)       ((long)(short)((u32)(v) >> 16))                          /* movsx word [v + 2] */
#define HIU(v)      ((u32)(v) >> 16)                                         /* the high word, unsigned */
#define SETHI(v, w) ((v) = (int)(((u32)(v) & 0xffffUL) | (((u32)(w) & 0xffffUL) << 16)))  /* mov word [v + 2] */

/* the column scaler code of SINTAB at code, run on esi = source strip, edi = destination, ecx = shade word (the
   assembler's thunk L_00042620 saves esi, edi and ecx around the call eax): colscale.h */
#include "colscale.h"

/* ---- the ray caster */

/* L_cast_mark_cell: bit s_cast_cell_index of g_view_cast_cells (bts: signed bit offset) */
static void mark_cell(void)
{
    long i = (long)s_cast_cell_index;
    g_view_cast_cells[i >> 5] |= 1UL << (i & 31);
}

static long *column_record(void) { return (long *)((unsigned char *)(*(int (*)[])&gv->columns) + (u32)SCR(8) * 0x1cUL); }

/* L_00042f4c: the "nothing hit" record */
static void column_none(void)
{
    long *r = column_record();
    r[0] = 0; r[1] = 0x93; r[2] = 0x93; r[3] = 0; r[4] = 0; r[5] = 0; r[6] = 0;
}

/* the tail of the four hit routines: the record, the depth limit (0 when the second texture is 0x93, else the
   smallest height) and the running maximum height in g_pad_0005bf34; t1 / t2: the texture tables of the level
   header (x faces wall_tex3 / wall_tex2, y faces and door leaves wall_tex1 / wall_tex0) */
static void column_fill(u32 height, u32 pos, u32 kind, u32 tex, u32 ext, const short *t1, const short *t2)
{
    long *r = column_record(), h;
    r[6] = (long)kind; r[0] = (long)height; r[4] = (long)pos;
    r[1] = (long)((u32)(unsigned short)t1[tex] + ext);
    r[2] = (long)((u32)(unsigned short)t2[tex] + ext);
    r[3] = (long)s_hit_see_through; r[5] = (long)s_cast_cell_index;
    if (r[2] == 0x93) gw->ray_max_depth = 0;
    h = r[0];
    if (h < gw->ray_max_depth) gw->ray_max_depth = (int)h;
    if (h > *(long *)g_pad_0005bf34) *(long *)g_pad_0005bf34 = h;
}

/* L_00042f8c: a wall met in the x stepping loop */
static void hit_x(void)
{
    u32 pos = ((u32)cam->ray_x >> 4) & 0xfc0UL, p = pos, h, tex, ext = 0, kind, off;
    if ((u32)cam->ray_aux_offset == 0xffff0000UL) { p = 0xfc0UL - pos; SETHI(cam->ray_y, HIU(cam->ray_y) + 1); }
    h = view_hit_column_height();
    tex = (u32)SCR(0xc);
    off = s_cast_cell_index << 1;
    mark_cell();
    kind = ((u32)MAPW(off) & 0xc000UL) >> 14;
    if (MAPW(off) & 0x100) {                       /* a frame: a door in the cell one row back */
        off -= ((u32)HI(cam->ray_aux_offset) * MAP_W) << 1;
        SETHI(gw->ray_aux_y, HIU(cam->ray_x));
        if (MAPW(off) & 0x80) { tex = (u32)MAPW(off) & 0x3fUL; p = pos; ext = 1; }
    }
    off = s_cast_cell_index << 1;
    mark_cell();
    if ((MAPW(off) & 0x1000) && ext == 0) ext = (u32)view_scene_object_facing((int)s_cast_cell_index) & 0xffffUL;
    column_fill(h, p, kind, tex, ext, gd->level_header.wall_tex3, gd->level_header.wall_tex2);
}

/* L_00043124: a wall met in the y stepping loop (the mirroring the other way round) */
static void hit_y(void)
{
    u32 pos = ((u32)cam->ray_y >> 4) & 0xfc0UL, p = pos, h, tex, ext = 0, kind, off;
    if ((u32)cam->ray_step_b == 0xffff0000UL) SETHI(cam->ray_x, HIU(cam->ray_x) + 1);
    else p = 0xfc0UL - pos;
    h = view_hit_column_height();
    tex = (u32)SCR(0xc);
    off = s_cast_cell_index << 1;
    mark_cell();
    kind = ((u32)MAPW(off) & 0xc000UL) >> 14;
    if (MAPW(off) & 0x100) {                       /* a frame: a door in the cell one column back */
        off -= (u32)HI(cam->ray_step_b) << 1;
        SETHI(gw->ray_aux_x, HIU(cam->ray_y));
        if (MAPW(off) & 0x80) { tex = (u32)MAPW(off) & 0x3fUL; p = pos; ext = 1; }
    }
    off = s_cast_cell_index << 1;
    mark_cell();
    if ((MAPW(off) & 0x1000) && ext == 0) ext = (u32)view_scene_object_facing((int)s_cast_cell_index) & 0xffffUL;
    column_fill(h, p, kind, tex, ext, gd->level_header.wall_tex1, gd->level_header.wall_tex0);
}

/* L_000432b4 / L_000433bc: the door leaf, met at the half step; v: g_ray_x (x loop) or g_ray_y (y loop); the texture
   column is shifted by the low word of s_door_edge_hi - 0x8000 towards the cell's middle; both use the y tables */
static void hit_door(u32 v)
{
    u32 e = ((u32)*(unsigned short *)&s_door_edge_hi - 0x8000UL), pos, kind;
    if ((v & 0xffffUL) >= 0x8000UL) v -= e; else v += e;
    pos = (v >> 4) & 0xfc0UL;
    mark_cell();
    kind = ((u32)MAPW(s_cast_cell_index << 1) & 0xc000UL) >> 14;
    column_fill(view_hit_column_height(), pos, kind, (u32)SCR(0xc), 0, gd->level_header.wall_tex1, gd->level_header.wall_tex0);
}

/* the door state of the cell (cached per cast in s_door_cache_cell): s_door_edge_lo = the state sign-extended from 16
   bits, s_door_edge_hi = its negation; h: the ray at the half step.  1 when the ray meets the leaf (edge_lo != 0 and
   the sign-extended fraction of h is <= edge_lo or >= edge_hi, unsigned) */
static int door_meets(u32 h)
{
    u32 f;
    if (s_cast_cell_index != s_door_cache_cell) {
        s_door_edge_lo = (u32)(long)(short)view_scene_door_state((int)s_cast_cell_index);
        s_door_edge_hi = 0UL - s_door_edge_lo;      /* x loop: 0xffffffff - lo + 1, y loop: neg lo */
        s_door_cache_cell = s_cast_cell_index;
    }
    f = (u32)(long)(short)(h & 0xffffUL);
    if (s_door_edge_lo == 0) return 0;
    return f <= s_door_edge_lo || f >= s_door_edge_hi;
}

/* L_00042954: the caster proper.  Two loops step the ray cell by cell: the x loop (register state: column cx, cell
   offset xo = 2 * index) moves g_ray_aux_x by one row and g_ray_x by g_ray_step_a, the y loop (row cy, offset yo)
   moves g_ray_aux_y by one column and g_ray_y by g_ray_step_c.  Before every step a 16-bit signed compare picks the
   loop: the x loop compares cx with the high word of g_ray_aux_y and goes on in the y loop when it holds, the y loop
   compares cy with the high word of g_ray_aux_x and goes on in the x loop when it holds; the compare is <= or >= per
   quadrant (the jle 0x8e / jge 0x8d byte the assembler patches into L_00042c1a / L_00042d04): xle, yle. */
static void cast_rays(void)
{
    long a, cx, cy, A, B, *t; u32 xo, yo, i, w; int xle, yle;
    s_door_cache_cell = 0xffffffffUL;
    s_cast_unused_b = 0xffffffffUL;
    /* B330 (original behaviour): the moving-door count is one byte, read here as a dword with the three bytes behind it */
#if FIX_B1130 && !defined(__WATCOMC__)
    /* FIX_B1130 (docs/fixes.md): the camera's pose (the party's but in a presentation frame) */
    if (*(long *)&g_doors_moving == 0 && (long)s_cast_last_facing == CAMERA_OR(facing, gvr->party_facing)
        && CAMERA_OR(x, gw->party_x) == (long)s_cast_last_x && CAMERA_OR(y, gw->party_y) == (long)s_cast_last_y) return;
#else
    if (*(long *)&g_doors_moving == 0 && (long)s_cast_last_facing == gvr->party_facing && gw->party_x == (long)s_cast_last_x
        && gw->party_y == (long)s_cast_last_y) return;
#endif
    SCR(8) = -1;
next_col:
    SCR(8)++;
    if ((u32)g_sintab_param1 <= (u32)SCR(8)) return;
    a = ((int *)g_sintab_table_400)[SCR(8)] + SCR(0x20);
    t = P32_GET(g_sintab_block_b);
    s_hit_see_through = 0;
    s_cast_unused_a = 0;
    if (a < 0) { a += 0xe10; goto q3; }
    if (a >= 0x384) {
        if (a < 0x708) goto q1;
        if (a < 0xa8c) goto q2;
        if (a < 0xe10) goto q3;
        a -= 0xe10;                                 /* once only; then the first quadrant unchecked */
    }
    cam->ray_aux_offset = 0x10000; cam->ray_step_b = (int)0xffff0000UL; xle = 1; yle = 0;
    cam->ray_step_c = (int)t[0x383 - a]; cam->ray_step_a = (int)(0UL - (u32)t[a]);
    A = SCR(0x1c); B = SCR(0x10);
    goto setup;
q1: cam->ray_aux_offset = (int)0xffff0000UL; cam->ray_step_b = (int)0xffff0000UL; xle = 1; yle = 1;
    cam->ray_step_c = (int)(0UL - (u32)t[a - 0x384]); cam->ray_step_a = (int)(0UL - (u32)t[0x707 - a]);
    A = SCR(0x18); B = SCR(0x10);
    goto setup;
q2: cam->ray_aux_offset = (int)0xffff0000UL; cam->ray_step_b = 0x10000; xle = 0; yle = 1;
    cam->ray_step_c = (int)(0UL - (u32)t[0xa8b - a]); cam->ray_step_a = (int)t[a - 0x708];
    A = SCR(0x18); B = SCR(0x14);
    goto setup;
q3: cam->ray_aux_offset = 0x10000; cam->ray_step_b = 0x10000; xle = 0; yle = 0;
    cam->ray_step_c = (int)t[a - 0xa8c]; cam->ray_step_a = (int)t[0xe0f - a];
    A = SCR(0x1c); B = SCR(0x14);
setup:                                              /* L_00042b80 */
    cam->ray_y = fixed_mul_frac(cam->ray_step_c, (int)B) + cam->ray_origin_y;
    cy = HI(cam->ray_y);
    cam->ray_x = fixed_mul_frac(cam->ray_step_a, (int)A) + cam->ray_origin_x;
    cx = HI(cam->ray_x);
    gw->ray_aux_x = (int)(((u32)SCR(0x30) << 16) + (u32)cam->ray_aux_offset);
    gw->ray_aux_y = (int)(((u32)SCR(0x2c) << 16) + (u32)cam->ray_step_b);
    xo = ((u32)HI(gw->ray_aux_x) * MAP_W + (u32)cx) << 1;
    w = (u32)cy * MAP_W;
    yo = ((w & 0xffff0000UL) | ((w + HIU(gw->ray_aux_y)) & 0xffffUL)) << 1;   /* add ax, word [g_ray_aux_y + 2] */
x_test:                                             /* L_00042c12 */
    if (xle ? (short)cx <= (short)HI(gw->ray_aux_y) : (short)cx >= (short)HI(gw->ray_aux_y)) goto y_cell;
x_cell:                                             /* L_00042c1f */
    i = xo >> 1;
    s_cast_cell_index = i;
    if (i >= s_map_cell_count) { column_none(); goto next_col; }
    xo = i << 1;
    if (!(MAPW(xo) & 0x3f)) goto x_pass;
    if (g_see_illusions_count != 0 && (MAPW(xo) & 0x800)) goto x_pass;
    mark_cell();                                    /* L_00042ca0 */
    w = MAPW(xo);
    s_hit_see_through = (w & 0x200UL) >> 9;
    SCR(0xc) = (long)(w & 0x3fUL);
    if (MAPW(xo) & 0x80) goto x_door;
    cam->ray_y = (int)((u32)gw->ray_aux_x & 0xffff0000UL);
    SETHI(gw->ray_aux_y, cx);
    hit_x();
    goto next_col;
x_pass:                                             /* L_00042c46 */
    mark_cell();
x_step:                                             /* L_00042c4f */
    gw->ray_aux_x = (int)((u32)gw->ray_aux_x + (u32)cam->ray_aux_offset);
    cam->ray_x = (int)((u32)cam->ray_x + (u32)cam->ray_step_a);
    cx = HI(cam->ray_x);
    w = (u32)HI(gw->ray_aux_x) * MAP_W + (u32)cx;
    xo = w << 1;
    s_cast_cell_index = w;
    goto x_test;
x_door:                                             /* L_00042de6: the leaf stands at the half step */
    w = (u32)((long)cam->ray_step_a >> 1) + (u32)cam->ray_x;
    if ((short)HI(w) != (short)cx) goto x_step;
    if (!door_meets(w)) goto x_step;
    cam->ray_x = (int)w;
    cam->ray_y = (int)(((u32)gw->ray_aux_x & 0xffff0000UL) | 0x8000UL);
    hit_door((u32)cam->ray_x);
    goto next_col;

y_test:                                             /* L_00042cfc */
    if (yle ? (short)cy <= (short)HI(gw->ray_aux_x) : (short)cy >= (short)HI(gw->ray_aux_x)) goto x_cell;
y_cell:                                             /* L_00042d09 */
    i = yo >> 1;
    s_cast_cell_index = i;
    if (i >= s_map_cell_count) { column_none(); goto next_col; }
    yo = i << 1;
    if (!(MAPW(yo) & 0x3f)) goto y_pass;
    if (g_see_illusions_count != 0 && (MAPW(yo) & 0x800)) goto y_pass;
    mark_cell();                                    /* L_00042d8a */
    w = MAPW(yo);
    s_hit_see_through = (w & 0x200UL) >> 9;
    SCR(0xc) = (long)(w & 0x3fUL);
    if (MAPW(yo) & 0x80) goto y_door;
    cam->ray_x = (int)((u32)gw->ray_aux_y & 0xffff0000UL);
    SETHI(gw->ray_aux_x, cy);
    hit_y();
    goto next_col;
y_pass:                                             /* L_00042d30 */
    mark_cell();
y_step:                                             /* L_00042d39 */
    gw->ray_aux_y = (int)((u32)gw->ray_aux_y + (u32)cam->ray_step_b);
    cam->ray_y = (int)((u32)cam->ray_y + (u32)cam->ray_step_c);
    cy = HI(cam->ray_y);
    w = (u32)cy * MAP_W;
    w = (w & 0xffff0000UL) | ((w + HIU(gw->ray_aux_y)) & 0xffffUL);
    yo = w << 1;
    s_cast_cell_index = w;
    goto y_test;
y_door:                                             /* L_00042e9d */
    w = (u32)((long)cam->ray_step_c >> 1) + (u32)cam->ray_y;
    if ((short)HI(w) != (short)cy) goto y_step;
    if (!door_meets(w)) goto y_step;
    cam->ray_y = (int)w;
    cam->ray_x = (int)(((u32)gw->ray_aux_y & 0xffff0000UL) | 0x8000UL);
    hit_door((u32)cam->ray_y);
    goto next_col;
}

/* the cell bits of the map cleared (exactly width * height bits, from bit 0; a cell count of 0 runs the loop 2^32
   times, as the assembler's), the view vectors, the eye g_view_scale behind the party, the origin cell and fractions
   in the scratch block, the depth limit 0x800, the cast */
void view_cast(void)
{
    u32 n, i; long d;
    s_map_cell_count = (u32)(unsigned short)gd->level_header.width * (u32)(unsigned short)gd->level_header.height;
    i = 0; n = s_map_cell_count;
    do { g_view_cast_cells[(long)i >> 5] &= ~(1UL << (i & 31)); i++; } while (--n);
#if FIX_B1130 && !defined(__WATCOMC__)
    /* FIX_B1130 (docs/fixes.md): cast from the camera (the party but in a presentation frame) */
    SCR(0x20) = (long)((u32)CAMERA_OR(facing, gvr->party_facing) * 10UL);
    cam->view_sin = (int)((long *)P32_GET(g_sintab_block_a))[CAMERA_OR(facing, gvr->party_facing)];
    cam->view_cos = (int)((long *)P32_GET(g_sintab_block_a))[CAMERA_OR(facing, gvr->party_facing) + 0x5a];
    d = fixed_mul_trig(cam->view_scale, cam->view_cos);
    cam->ray_origin_y = (int)((u32)CAMERA_OR(y, gw->party_y) - (u32)d);
    SCR(0x18) = (long)((u32)cam->ray_origin_y & 0xffffUL);
    SCR(0x1c) = (long)(0UL - (u32)SCR(0x18));
    d = fixed_mul_trig(cam->view_scale, cam->view_sin);
    cam->ray_origin_x = (int)((u32)CAMERA_OR(x, gw->party_x) + (u32)d);
    SCR(0x10) = (long)((u32)cam->ray_origin_x & 0xffffUL);
    SCR(0x14) = (long)(0UL - (u32)SCR(0x10));
    SCR(0x30) = HI(cam->ray_origin_y);
    SCR(0x2c) = HI(cam->ray_origin_x);
    SCR(0x28) = HI(CAMERA_OR(y, gw->party_y));
    SCR(0x24) = HI(CAMERA_OR(x, gw->party_x));
#else
    SCR(0x20) = (long)((u32)gvr->party_facing * 10UL);
    cam->view_sin = (int)((long *)P32_GET(g_sintab_block_a))[gvr->party_facing];
    cam->view_cos = (int)((long *)P32_GET(g_sintab_block_a))[gvr->party_facing + 0x5a];
    d = fixed_mul_trig(cam->view_scale, cam->view_cos);
    cam->ray_origin_y = (int)((u32)gw->party_y - (u32)d);
    SCR(0x18) = (long)((u32)cam->ray_origin_y & 0xffffUL);
    SCR(0x1c) = (long)(0UL - (u32)SCR(0x18));
    d = fixed_mul_trig(cam->view_scale, cam->view_sin);
    cam->ray_origin_x = (int)((u32)gw->party_x + (u32)d);
    SCR(0x10) = (long)((u32)cam->ray_origin_x & 0xffffUL);
    SCR(0x14) = (long)(0UL - (u32)SCR(0x10));
    SCR(0x30) = HI(cam->ray_origin_y);
    SCR(0x2c) = HI(cam->ray_origin_x);
    SCR(0x28) = HI(gw->party_y);
    SCR(0x24) = HI(gw->party_x);
#endif
    SCR(0x38) = -1;
    gw->ray_max_depth = 0x800;
    cast_rays();
}

/* ---- the wall drawer */

/* L_000437c8: sums the rows-per-texel words table[0x102 + 2i] (16-bit sum) from i = header + 9 (signed byte)
   downwards until the sum reaches v (signed compare) or i < 0 has been passed, then takes the code offset word one
   entry below; an index 0 or 1 byte becomes 0, but when the sum never reaches v the index runs to -2 and the word at
   table - 4 is returned (defect) */
static u32 run_lookup(u32 table, long v)
{
    u32 c = 0; long b = WALL_CLASS * 2;
    for (;;) {
        c = (c + *(unsigned short *)(table + (u32)b + 0x102UL)) & 0xffffUL;
        if ((long)c >= v) break;
        b -= 2;
        if (b < 0) break;
    }
    if ((u32)b < 2UL) b = 0; else b -= 2;
    return *(unsigned short *)(table + (u32)b);
}

/* (a * header[9] + 0x40) / 0x80 as mul (64-bit unsigned product with the byte sign-extended to 32 bits), adc and
   idiv do it; the quotient fits only for header[9] >= 0 or small a (the assembler faults otherwise) */
static u32 class_rows(u32 a)
{
    u32 b = (u32)WALL_CLASS, lo, hi, m1, m2, c;
    lo = (a & 0xffffUL) * (b & 0xffffUL);
    m1 = (a >> 16) * (b & 0xffffUL); m2 = (a & 0xffffUL) * (b >> 16);
    hi = (a >> 16) * (b >> 16) + (m1 >> 16) + (m2 >> 16);
    c = lo + (m1 << 16); hi += c < lo; lo = c;
    c = lo + (m2 << 16); hi += c < lo; lo = c;
    c = lo + 0x40UL; hi += c < lo; lo = c;
    return hi << 25 | lo >> 7;                      /* the dividend is non-negative (hi < 2^15) */
}

#if defined(PF_VIDEO_LINEAR)
/* lane 5.S (docs/refactor/native-inventory.md section 9, (b)): the wall columns on linear pixels, built for the SDL
   direct build and the linear host configuration only (the original compilers and the planar configurations compile
   the planar text below).  The draw page's pixels come from the video interface (pf_video_page_pixels: rows of 320
   bytes); a destination is a pixel offset in the page, and the run's byte columns (g_sintab_param5 and the column
   index / 4: groups of four pixel columns, the unit of the game's view tables) are pixel 4 * offset, each drawn into
   the pixel columns its mask names (column_put, colscale.h).  No plane, port or window address.  The plane-mask
   selections (VPLANES, lane 5.T: pf_video_set_plane_mask on the linear host configuration, none on the direct build) stay where the planar text makes them, so the registers are left as it leaves
   them while planar routines remain beside this one.  Proof: the
   test cast and the integration runs on the linear host configuration (make test HOST=1 VIDEO=linear), against the
   expected files the assembler gave. */
#include "pf_video.h"
#define PXO(o)  (px + 4L * (long)(int)(o))         /* the first pixel of the group of four at offset o of the page */

/* L_000438c8 (see the planar text): the strip down the pixel columns cols of the group at d */
static void scale_direct(u32 shade, long size, u32 src, unsigned char *d, unsigned cols, u32 *slot)
{
    long step, top, cnt = size; u32 pos; unsigned char n, lo, hi, x;
    step = 0x800000L / size;
    top = ((0x100L - size) >> 1) + (size >> 3);
    if (top < 0) { *slot = (u32)step * (u32)(-top); top = 0; cnt = 0x100; }
    d += 320L * top;
    if (cnt + top > 0x100) cnt -= cnt + top - 0x100;
    pos = *slot;
    n = (unsigned char)cnt;                         /* a byte counter: 0 counts 256 */
    lo = (unsigned char)shade; hi = (unsigned char)(shade >> 8);
    do {
        column_put(d, cols, (unsigned char)(*(unsigned char *)(src + (pos >> 16)) - lo));
        d += 320; pos += (u32)step;
        x = lo; lo = hi; hi = x;
    } while (--n);
}

/* L_0004263c (see the planar text) */
static void draw_run(u32 *slot)
{
    u32 dst, h, half, sh, tile, t1c, sel, l20, l24, l28, l2c, off, v; long r; unsigned char save, m, *px;
    if (SCR(0xc) == 0x93) return;
    px = pf_video_page_pixels(vid->draw_page);
    h = *(u32 *)((unsigned char *)(*(int (*)[])&gv->columns) + (u32)SCR(4) * 0x1cUL);
    half = (h & 0xfff8UL) >> 1;
    sh = P32_GET(gd->shade_table)[0];
    if (SCR(0xc) < 0x242 || SCR(0xc) > 0x24d) {
        sh = g_view_far_shade;
        if (!((long)half > g_sintab_shade_max)) {
            v = s_run_shade_val & 0xffUL;
            sh = ((u32)P32_GET(gd->shade_table)[half] - (v << 8 | v)) & 0xffffUL;   /* sub ax, bx (bh = bl) */
            if (sh & 0x8000UL) sh &= 0x00ffUL;      /* ah < 0: 0 */
            if (sh & 0x0080UL) sh &= 0xff00UL;      /* al < 0: 0 */
        }
        if (SCR(4) & 1) sh = (sh & 0xffUL) << 8 | sh >> 8;
    }
    if (sh > 0x808UL) sh = 0x808UL;
    tile = *(u32 *)((unsigned char *)(*(unsigned char *(*)[])&g->tiles.tile_data) + (half & 0xfffcUL));
    t1c = tile;
    dst = ((u32)SCR(4) >> 2) + (u32)g_sintab_param5;
    sel = (((u32)SCR(4) & 3UL) << 3) + (u32)SCR(0);
    if (s_wall_pass) {
        l28 = (half >> 3) + 0x80UL;
        if ((long)l28 - (long)(half >> 1) <= 0) return;
        l2c = class_rows(half);
        l24 = dst - l2c * 0x50UL;
        r = (long)(l28 - (half >> 1) - l2c);
        if (r < 0) l2c += (u32)r;
        t1c -= 0x204UL;
        off = *(unsigned short *)(t1c + (u32)((WALL_CLASS + 1) * 2));
        save = *(unsigned char *)(t1c + off);
        *(unsigned char *)(t1c + off) = 0xc3;
        *slot = t1c;                                /* the edi the lookup and the thunk push */
        l20 = run_lookup(t1c, (long)l2c) + t1c;
        m = g_sintab_block_a_part.run_mask_first[sel];
        VPLANES(m);
        column_scale((unsigned char *)l20, sh, (unsigned char *)cam->ray_column_base, PXO(l24), m);
        l24++;
        m = g_sintab_block_a_part.run_mask_mid[sel];
        if (m) { VPLANES(m); column_scale((unsigned char *)l20, sh, (unsigned char *)cam->ray_column_base, PXO(l24), m); }
        l24++;
        m = g_sintab_block_a_part.run_mask_last[sel];
        if (m) { VPLANES(m); column_scale((unsigned char *)l20, sh, (unsigned char *)cam->ray_column_base, PXO(l24), m); }
        off = *(unsigned short *)(t1c + (u32)((WALL_CLASS + 1) * 2));
        *(unsigned char *)(t1c + off) = save;
        return;
    }
    m = g_sintab_block_a_part.run_mask_first[sel];
    VPLANES(m);
    if ((long)half > g_sintab_shade_max) {
        scale_direct(sh, (long)half, (u32)cam->ray_column_base, PXO(dst), m, slot);
        dst++;
        m = g_sintab_block_a_part.run_mask_mid[sel];
        if (m) { VPLANES(m); scale_direct(sh, (long)half, (u32)cam->ray_column_base, PXO(dst), m, slot); }
        dst++;
        m = g_sintab_block_a_part.run_mask_last[sel];
        if (m) { VPLANES(m); scale_direct(sh, (long)half, (u32)cam->ray_column_base, PXO(dst), m, slot); }
        return;
    }
    column_scale((unsigned char *)tile, sh, (unsigned char *)cam->ray_column_base, PXO(dst), m);
    dst++;
    m = g_sintab_block_a_part.run_mask_mid[sel];
    if (m) { VPLANES(m); column_scale((unsigned char *)tile, sh, (unsigned char *)cam->ray_column_base, PXO(dst), m); }
    dst++;
    m = g_sintab_block_a_part.run_mask_last[sel];
    if (!m) return;
    VPLANES(m);
    column_scale((unsigned char *)tile, sh, (unsigned char *)cam->ray_column_base, PXO(dst), m);
}
#else
/* L_000438c8: one strip of a tall column scaled down a plane column of the page: size rows from 128 texels (step
   0x800000 / size, 16.16), top row (0x100 - size) / 2 + size / 8, clipped to the 256 window rows, the shade bytes
   subtracted alternately.  *slot models the frame slot [ebp - 8] of the assembler, which is written only when the
   strip is clipped at the top: otherwise the start position is what that stack slot held before (see view_draw_walls). */
static void scale_direct(u32 shade, long size, u32 src, u32 dst, u32 *slot)
{
    long step, top, cnt = size; u32 pos; vbyte *d; unsigned char n, lo, hi, x;
    step = 0x800000L / size;
    top = ((0x100L - size) >> 1) + (size >> 3);
    if (top < 0) { *slot = (u32)step * (u32)(-top); top = 0; cnt = 0x100; }
    d = (vbyte *)(dst + 0x50UL * (u32)top);
    if (cnt + top > 0x100) cnt -= cnt + top - 0x100;
    pos = *slot;
    n = (unsigned char)cnt;                         /* a byte counter: 0 counts 256 */
    lo = (unsigned char)shade; hi = (unsigned char)(shade >> 8);
    do {
        VWR8(d, (unsigned char)(*(unsigned char *)(src + (pos >> 16)) - lo));
        d += 0x50; pos += (u32)step;
        x = lo; lo = hi; hi = x;
    } while (--n);
}

/* L_0004263c: the run of g_view_scratch_c6f4 (+0 columns, +4 first column, +0xc texture id) at the height of its
   first record: screen address, shade pair, then the scaler per byte column (masks block_a_part + 4 / 0x24 / 0x44 at
   (first & 3) * 8 + count; the second and third only when non-zero).  Pass 1 (s_wall_pass) draws the upper part of
   the strip only, through a ret patched into the tile; pass 2 the whole strip, tall columns with the direct scaler. */
static void draw_run(u32 *slot)
{
    u32 dst, h, half, sh, tile, t1c, sel, l20, l24, l28, l2c, off, v; long r; unsigned char save, m;
    if (SCR(0xc) == 0x93) return;
    dst = VPAGE(vid->draw_page);
    h = *(u32 *)((unsigned char *)(*(int (*)[])&gv->columns) + (u32)SCR(4) * 0x1cUL);
    half = (h & 0xfff8UL) >> 1;
    sh = P32_GET(gd->shade_table)[0];
    if (SCR(0xc) < 0x242 || SCR(0xc) > 0x24d) {
        sh = g_view_far_shade;
        if (!((long)half > g_sintab_shade_max)) {
            v = s_run_shade_val & 0xffUL;
            sh = ((u32)P32_GET(gd->shade_table)[half] - (v << 8 | v)) & 0xffffUL;   /* sub ax, bx (bh = bl) */
            if (sh & 0x8000UL) sh &= 0x00ffUL;      /* ah < 0: 0 */
            if (sh & 0x0080UL) sh &= 0xff00UL;      /* al < 0: 0 */
        }
        if (SCR(4) & 1) sh = (sh & 0xffUL) << 8 | sh >> 8;
    }
    if (sh > 0x808UL) sh = 0x808UL;
    tile = *(u32 *)((unsigned char *)(*(unsigned char *(*)[])&g->tiles.tile_data) + (half & 0xfffcUL));
    t1c = tile;
    dst += ((u32)SCR(4) >> 2) + (u32)g_sintab_param5;
    sel = (((u32)SCR(4) & 3UL) << 3) + (u32)SCR(0);
    if (s_wall_pass) {
        l28 = (half >> 3) + 0x80UL;
        if ((long)l28 - (long)(half >> 1) <= 0) return;
        l2c = class_rows(half);
        l24 = dst - l2c * 0x50UL;
        r = (long)(l28 - (half >> 1) - l2c);
        if (r < 0) l2c += (u32)r;
        t1c -= 0x204UL;
        off = *(unsigned short *)(t1c + (u32)((WALL_CLASS + 1) * 2));
        save = *(unsigned char *)(t1c + off);
        *(unsigned char *)(t1c + off) = 0xc3;
        *slot = t1c;                                /* the edi the lookup and the thunk push */
        l20 = run_lookup(t1c, (long)l2c) + t1c;
        pf_video_set_plane_mask(g_sintab_block_a_part.run_mask_first[sel]);
        column_scale((unsigned char *)l20, sh, (unsigned char *)cam->ray_column_base, (vbyte *)l24);
        l24++;
        m = g_sintab_block_a_part.run_mask_mid[sel];
        if (m) { pf_video_set_plane_mask(m); column_scale((unsigned char *)l20, sh, (unsigned char *)cam->ray_column_base, (vbyte *)l24); }
        l24++;
        m = g_sintab_block_a_part.run_mask_last[sel];
        if (m) { pf_video_set_plane_mask(m); column_scale((unsigned char *)l20, sh, (unsigned char *)cam->ray_column_base, (vbyte *)l24); }
        off = *(unsigned short *)(t1c + (u32)((WALL_CLASS + 1) * 2));
        *(unsigned char *)(t1c + off) = save;
        return;
    }
    pf_video_set_plane_mask(g_sintab_block_a_part.run_mask_first[sel]);
    if ((long)half > g_sintab_shade_max) {
        scale_direct(sh, (long)half, (u32)cam->ray_column_base, dst, slot);
        dst++;
        m = g_sintab_block_a_part.run_mask_mid[sel];
        if (m) { pf_video_set_plane_mask(m); scale_direct(sh, (long)half, (u32)cam->ray_column_base, dst, slot); }
        dst++;
        m = g_sintab_block_a_part.run_mask_last[sel];
        if (m) { pf_video_set_plane_mask(m); scale_direct(sh, (long)half, (u32)cam->ray_column_base, dst, slot); }
        return;
    }
    column_scale((unsigned char *)tile, sh, (unsigned char *)cam->ray_column_base, (vbyte *)dst);
    dst++;
    m = g_sintab_block_a_part.run_mask_mid[sel];
    if (m) { pf_video_set_plane_mask(m); column_scale((unsigned char *)tile, sh, (unsigned char *)cam->ray_column_base, (vbyte *)dst); }
    dst++;
    m = g_sintab_block_a_part.run_mask_last[sel];
    if (!m) return;
    pf_video_set_plane_mask(m);
    column_scale((unsigned char *)tile, sh, (unsigned char *)cam->ray_column_base, (vbyte *)dst);
}

#endif

/* two passes over the column records: pass 1 the see-through records (+0xc == 1) with their first texture (+4), pass
   2 every record with the second (+8); a run continues while height (+0) and texture column (+0x10) equal the
   previous record's (the texture id is not compared).  B154 (original defect, pinned): slot stands for the stack slot the assembler's direct
   scaler reads uninitialised; it starts at 0 here and follows what the routines of this module leave in it (the
   direct scaler's clipped start, the pass-1 tile base); the caller's ecx that the pass-2 thunk leaves there and the
   frames of res_get and of the caller are not known to C. */
/* res_get as view_draw_walls calls it (texture kind 4), then the slot as the vectors pin it: the cast test's fake
   res_get returns with ecx = 0 and zeroes the stack below its frame, where the direct scaler's slot lies (B154), so
   after every res_get the slot is 0.  In the game it is what the real res_get left there: not modelled (cref.csv). */
static void *res_get_slot(int id, u32 *slot) { void *p = res_get(id, 4); *slot = 0; return p; }

void view_draw_walls(void)
{
    long *rec = (long *)(*(int (*)[])&gv->columns), i = 0; u32 slot = 0;
    s_wall_pass = 1;
    SCR(0) = 1;
    SCR(4) = 0;
    s_run_shade_val = 0;
find1:                                              /* L_00043613 */
    for (;;) {
        if (rec[3] == 1) break;
        rec += 7; i++;
        if (i == g_sintab_param1) break;
    }
    if (i >= g_sintab_param1) goto pass2;
    SCR(4) = i;
    s_run_shade_val = (u32)rec[6];
    SCR(0xc) = rec[1];
    cam->ray_column_base = (int)((u32)rec[4] << 1);
    cam->ray_column_base = (int)((u32)cam->ray_column_base + (u32)res_get_slot((int)SCR(0xc), &slot) + 2UL);
    goto next1;
loop1:                                              /* L_0004366c */
    if (rec[3] != 1) { draw_run(&slot); SCR(0) = 1; goto find1; }
    if (rec[0] == rec[-7] && rec[4] == rec[-3]) SCR(0)++;
    else {
        draw_run(&slot);
        SCR(0) = 1;
        SCR(4) = i;
        s_run_shade_val = (u32)rec[6];
        SCR(0xc) = rec[1];
        cam->ray_column_base = (int)((u32)res_get_slot((int)SCR(0xc), &slot) + 2UL);
        cam->ray_column_base = (int)((u32)cam->ray_column_base + ((u32)rec[4] << 1));
    }
next1:                                              /* L_000436e2 */
    i++; rec += 7;
    if (i != g_sintab_param1) goto loop1;
    draw_run(&slot);
pass2:                                              /* L_000436f7 */
    rec = (long *)(*(int (*)[])&gv->columns); i = 0;
    s_wall_pass = 0;
    SCR(0) = 1;
    SCR(4) = 0;
    SCR(0xc) = rec[2];
    s_run_shade_val = (u32)rec[6];
    cam->ray_column_base = (int)((u32)rec[4] << 1);
    cam->ray_column_base = (int)((u32)cam->ray_column_base + (u32)res_get_slot((int)SCR(0xc), &slot) + 2UL);
    for (;;) {
        i++; rec += 7;                              /* L_000437b3 */
        if (i == g_sintab_param1) break;
        if (rec[0] == rec[-7] && rec[4] == rec[-3]) { SCR(0)++; continue; }
        draw_run(&slot);
        SCR(0) = 1;
        SCR(4) = i;
        s_run_shade_val = (u32)rec[6];
        SCR(0xc) = rec[2];
        cam->ray_column_base = (int)((u32)res_get_slot((int)SCR(0xc), &slot) + 2UL);
        cam->ray_column_base = (int)((u32)cam->ray_column_base + ((u32)rec[4] << 1));
    }
    draw_run(&slot);
}

/* the wall under a click: texture id, texture column (0..63), cell column and row (the cell index divided by the
   width, unsigned) of column record col; the texture row whose cumulated rows-per-texel (from the window row
   (scale >> 3) + 0x84 - scale / 2 of the size's tile) reach the clicked row, written only when found: before that
   the low 16 bits of *vrow are set to 0xffff (the upper half keeps the caller's value) */
void view_pick_wall_point(int size, int row, int col, int *tex, int *pos, int *vrow, int *cx, int *cy)
{
    long *rec = (long *)((unsigned char *)(*(int (*)[])&gv->columns) + (u32)col * 0x1cUL), sum, base, v, k;
    u32 idx, w; unsigned short *t;
    *tex = (int)rec[2];
    *pos = (int)((u32)rec[4] >> 6);
    idx = (u32)rec[5]; w = MAP_W;
    *cx = (int)(idx % w);
    *cy = (int)(idx / w);
    *(unsigned short *)vrow = 0xffff;
    if ((u32)size >= (u32)g_sintab_tile_count) return;
    v = gv->scale_table[size];
    if (v == 0) return;
    t = (unsigned short *)((unsigned char *)P32_GET(g->tiles.tile_data[size]) - 0x102);
    base = (long)(((u32)v >> 3) + 0x84UL - ((u32)v >> 1));
    sum = 0; k = 0;
    for (;;) {
        sum += t[k];
        if (sum + base >= row) break;
        k++;
        if (k >= 0x80) break;
    }
    if (k != 0x80) *vrow = (int)k;
}

#if !defined(PF_VIDEO_NATIVE)
/* the sequencer map mask (3C4h index 2) = the low byte of mask (lane 5.T: not on the direct build, which has no
   planes: its linear routines select none, VPLANES of include/vram.h) */
void pf_video_set_plane_mask(int mask)
{
    VMAPMASK((unsigned)mask & 0xffU);
}
#endif
