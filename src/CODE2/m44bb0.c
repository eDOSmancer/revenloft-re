#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
struct SD g_decal_far_corner[32];
struct SD g_decal_near_corner[32];
unsigned char g_decal_far_valid[32];
unsigned char g_decal_near_valid[32];
/* BSS end */
#include "c2menu.h"
#include "c2res.h"
#include "c2view.h"
#include "c2world.h"
/* Module: decal_draw_square, decal_draw_all */
/* ---- from build/var/mod/parts/p44bb0.c */
/* decal_draw_square @ 00044bb0: draw a wall decoration polygon for the four corner rows ys and distances ds (in 1/8 steps): front face, or the mirrored face when the decoration faces the other way */
#include "world.h"
struct PT { int x, y; };
struct WD { unsigned char f0; unsigned char b0 : 5, back : 1, b6 : 2; unsigned char f2[7]; unsigned char pic; };
extern int g_sintab_tile_count, g_view_scale_table[], g_res_base_textures, g_quad_clip_row_min, g_quad_clip_row_max; extern char *g_quad_texture;

extern char *res_get(int, int); extern void view_draw_decal_quad(struct PT *);
void decal_draw_square(int *ys, int *ds, struct WD *w)
{
    struct PT p1[4], p2[4]; int i, h, c;
    for (i = 0; i < 4; i++) {
        ds[i] >>= 3;
        if (ds[i] > g_sintab_tile_count) ds[i] = g_sintab_tile_count;
        if (ds[i]) {
            h = g_view_scale_table[ds[i]];
            c = h / 8 + 0x80;
            p1[i].y = ys[i];
            if (i & 1) p2[i ^ 2].y = ys[i];
            else p2[i].y = ys[i];
            p1[i].x = c + h / 2;
            if (i & 1) p2[i ^ 2].x = c - h / 2;
            else p2[i].x = c - h / 2;
        } else return;
    }
    if (!w->back) {
        if (g_opt_floors) {
            g_quad_texture = res_get(w->pic + g_res_base_textures, 4);
            g_quad_texture += 2;
            g_quad_clip_row_min = 0x84;
            g_quad_clip_row_max = 0x103;
            view_draw_decal_quad(p1);
        }
    } else if (g_opt_ceiling) {
        g_quad_texture = res_get(w->pic + g_res_base_textures, 4);
        g_quad_texture += 2;
        g_quad_clip_row_min = 4;
        g_quad_clip_row_max = 0x83;
        view_draw_decal_quad(p2);
    }
}

/* ---- from build/var/mod/parts/p44de8.c */
/* decal_draw_all @ 00044de8: draw the wall decorations around the party (30x30 squares): project the square corners row by row (two corner rows cached in g_decal_near_corner/g_decal_far_corner) and draw each decorated wall marker */
union FX { int v; struct { unsigned short f; short i; } s; };
struct SD { short y; unsigned short d; };
struct MK { unsigned char kind; unsigned char b0 : 3, b3 : 1, deco : 1, b5 : 3; };
extern struct SD g_decal_near_corner[32], g_decal_far_corner[32]; extern unsigned char g_decal_near_valid[32], g_decal_far_valid[32];
extern int g_party_x, g_party_y; 
extern void *memset(void *, int, unsigned), *memmove(void *, const void *, unsigned);
extern struct MK *level_find_cell_object(int, int); extern void view_project_point(int, int, short *, unsigned short *), decal_draw_square(int *, int *, void *);
void decal_draw_all(void)
{
    int ys[4], ds[4], x0, y0, r, c, k, y1; union FX px, py; int x1; struct MK *p; char open;
    memset(g_decal_near_corner, 0, 0x80);
    memset(g_decal_far_corner, 0, 0x80);
    memset(g_decal_near_valid, 0, 0x20);
    memset(g_decal_far_valid, 0, 0x20);
    px.s.f = py.s.f = 0;
    x0 = ((short *)&g_party_x)[1] - 0xf;
    x1 = ((short *)&g_party_x)[1] + 0xf;
    y0 = ((short *)&g_party_y)[1] - 0xf;
    y1 = ((short *)&g_party_y)[1] + 0xf;
    if (x0 < 0) x0 = 0;
    if (x1 > g_level_header.width) x1 = g_level_header.width;
    if (y0 < 0) y0 = 0;
    if (y1 > g_level_header.height) y1 = g_level_header.height;
    for (r = x0; r < x1; r++) {
        open = 0;
        for (c = y0, k = 0; c < y1; c++, k++) {
            p = level_find_cell_object(r, c);
            if (p) {
                if (p->deco) {
                    if (p->kind == 3) {
                        if (!p->b3) continue;
                    }
                    if (!open) {
                        open = 1;
                        if (!g_decal_near_valid[k]) {
                            px.s.i = c;
                            py.s.i = r;
                            view_project_point(px.v, py.v, &g_decal_near_corner[k].y, &g_decal_near_corner[k].d);
                            g_decal_near_corner[k].y += 0x20;
                            g_decal_near_valid[k] = 1;
                        }
                        px.s.i = c;
                        py.s.i = r + 1;
                        view_project_point(px.v, py.v, &g_decal_far_corner[k].y, &g_decal_far_corner[k].d);
                        g_decal_far_corner[k].y += 0x20;
                        g_decal_far_valid[k] = 1;
                    }
                    if (!g_decal_near_valid[k + 1]) {
                        px.s.i = c + 1;
                        py.s.i = r;
                        view_project_point(px.v, py.v, &g_decal_near_corner[k + 1].y, &g_decal_near_corner[k + 1].d);
                        g_decal_near_corner[k + 1].y += 0x20;
                        g_decal_near_valid[k + 1] = 1;
                    }
                    px.s.i = c + 1;
                    py.s.i = r + 1;
                    view_project_point(px.v, py.v, &g_decal_far_corner[k + 1].y, &g_decal_far_corner[k + 1].d);
                    g_decal_far_corner[k + 1].y += 0x20;
                    g_decal_far_valid[k + 1] = 1;
                    if (g_decal_near_corner[k].d && g_decal_near_corner[k + 1].d && g_decal_far_corner[k].d && g_decal_far_corner[k + 1].d) {
                        ys[0] = g_decal_near_corner[k].y;
                        ds[0] = g_decal_near_corner[k].d;
                        ys[1] = g_decal_near_corner[k + 1].y;
                        ds[1] = g_decal_near_corner[k + 1].d;
                        ys[2] = g_decal_far_corner[k + 1].y;
                        ds[2] = g_decal_far_corner[k + 1].d;
                        ys[3] = g_decal_far_corner[k].y;
                        ds[3] = g_decal_far_corner[k].d;
                        decal_draw_square(ys, ds, p);
                    }
                } else open = 0;
            } else open = 0;
        }
        memmove(g_decal_near_corner, g_decal_far_corner, 0x80);
        memset(g_decal_far_corner, 0, 0x80);
        memmove(g_decal_near_valid, g_decal_far_valid, 0x20);
        memset(g_decal_far_valid, 0, 0x20);
    }
}

