/* @modular CODE2 */
/* raycast.c - C reference implementation of two routines of the ray caster module src/engine/view/x86/raycast.asm
   (CODE.2 a42620): view_pick_wall_point (the wall under a click, from the column records) and
   pf_video_set_plane_mask.  Compiled and linked only in the IMPL=c configuration (docs/refactor/phase3-rules.md, "C
   references of assembler routines"); the assembler stays the DOS default.  Certified by the test cast with the
   expected file captured from the assembler (docs/refactor/cref.csv).
   Not here yet (step 3.9c, docs/REFACTOR.md 6.4 "Status: 3.9c"): view_cast and view_draw_walls.  Their C versions
   were written and view_cast passed cast, but with them the IMPL=c code object grows past 0x50000 and the linker
   moves the data object by 64 KB, which gate b's data layout check (absolute addresses) refuses; view_draw_walls
   also reads an uninitialised stack slot of the original (B154) that C cannot reproduce on every vector. */
#include <conio.h>
#include "c2xref.h"

typedef unsigned long u32;

#define MAP_W       ((u32)(long)*(short *)(g_level_header + 1))             /* movsx word header + 1 */

/* the wall under a click: texture id, texture column (0..63), cell column and row (the cell index divided by the
   width, unsigned) of column record col; the texture row whose cumulated rows-per-texel (from the window row
   (scale >> 3) + 0x84 - scale / 2 of the size's tile) reach the clicked row, written only when found: before that
   the low 16 bits of *vrow are set to 0xffff (the upper half keeps the caller's value) */
void view_pick_wall_point(int size, int row, int col, int *tex, int *pos, int *vrow, int *cx, int *cy)
{
    long *rec = (long *)((unsigned char *)g_view_columns + (u32)col * 0x1cUL), sum, base, v, k;
    u32 idx, w; unsigned short *t;
    *tex = (int)rec[2];
    *pos = (int)((u32)rec[4] >> 6);
    idx = (u32)rec[5]; w = MAP_W;
    *cx = (int)(idx % w);
    *cy = (int)(idx / w);
    *(unsigned short *)vrow = 0xffff;
    if ((u32)size >= (u32)g_sintab_tile_count) return;
    v = g_view_scale_table[size];
    if (v == 0) return;
    t = (unsigned short *)((unsigned char *)g_tile_data_ptr[size] - 0x102);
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

/* the sequencer map mask (3C4h index 2) = the low byte of mask */
void pf_video_set_plane_mask(int mask)
{
    outpw(0x3c4, (unsigned short)(((unsigned)mask & 0xffU) << 8 | 2));
}
