/* Class 2 unit test, CODE.2: the floor / ceiling decals of the 3D view (src/engine/view/decal.c, m44bb0),
   decal_draw_all and decal_draw_square, from the unmodified object.  Fakes: level_find_cell_object (a synthetic grid
   of 10-byte cell records: none, a record without the decal bit, a decal record of kind 3 with / without bit 3, other
   kinds; floor (back = 0) or ceiling (back = 1), texture number), view_project_point (a deterministic function of the
   cell corner: screen row and distance, distance 0 = not visible for some corners), res_get (a fake texture block per
   id) and view_draw_decal_quad (logs the four points, the clip rows and the texture offset).
   Per case: the number and a CRC of the cell lookups (their order: column by column, the window of 30 x 30 cells
   around the party clipped to the map), of the projections and of the quads drawn, the first quads in full, the
   corner caches after the run.  Cases: party in the middle, at each map corner (window clipped at 0 and at the map
   size), maps smaller than the window, dense / sparse grids, runs of decal cells broken by records without the bit
   and by kind-3 records without bit 3 (which do not end a run), corners not visible, distances beyond the tile count
   (clamped), all four combinations of the floors / ceiling options.  decal_draw_square directly: each corner
   invisible in turn (nothing drawn, the distances before it already divided), the clamp, floor and ceiling.
   covers: decal_draw_all decal_draw_square */
/* branch-review: decal_draw_square CODE2 (4.G4)
 *   source: src/engine/view/decal.c at phase3; case ids of tests/expected/code2/decal.txt
 *   loop#1  the four corners: exit at the bound square.4; early exit (a corner without distance: return) square.0 .. square.3
 *   if#1    distance > tile count (clamped): square.8; not square.9
 *   if#2    the corner has a distance: square.4; 0 (nothing drawn, the distances before it divided) square.0 square.3
 *   if#3    odd corner (the ceiling row mirrored): square.4 (corners 1, 3); even square.4 (corners 0, 2)
 *   if#4    odd corner (the ceiling column mirrored): square.4; even square.4
 *   if#5    !back (floor): square.4; ceiling square.5
 *   if#6    floors option: square.4; off square.6
 *   if#7    ceiling option: square.5; off square.7
 *   mutate-branches: 8 of 8 killed (CONFIG=reference)
 */
/* branch-review: decal_draw_all CODE2 (4.G4)
 *   source: src/engine/view/decal.c at phase3; case ids of tests/expected/code2/decal.txt
 *   if#1    x_first < 0: corner.00; not mid
 *   if#2    x_end > width: corner.w0 small; not mid
 *   if#3    y_first < 0: corner.00; not mid
 *   if#4    y_end > height: corner.0h; not mid
 *   loop#1  cell_x: exit at the bound mid; no early exit
 *   loop#2  cell_y: exit at the bound mid; no early exit (the kind-3 continue goes on with the next cell: run.broken)
 *   if#5    a cell record: mid; none (ends the run) run.broken
 *   if#6    the decal bit: mid; not (ends the run) run.broken
 *   if#7    kind 3: run.broken; other kinds run.row
 *   if#8    kind 3 without bit 3 (skipped, the run goes on): run.broken; with bit 3 run.broken
 *   if#9    !in_run (a run starts): run.row; inside a run run.row
 *   if#10   near corner k not cached: run.col; cached run.row
 *   if#11   near corner k + 1 not cached: run.row; cached run.col
 *   if#12   all four corners have a distance: mid; a hidden corner mid.hidden edge
 *   mutate-branches: 17 of 17 killed (CONFIG=reference)
 */
#include <stdio.h>
#include <string.h>
#include "world.h"
#include "t.h"

extern void decal_draw_all(void), decal_draw_square(int *, int *, void *);
extern int g_party_x, g_party_y, g_sintab_tile_count, g_view_scale_table[], g_res_base_textures, g_quad_clip_row_min, g_quad_clip_row_max;
extern P32T(char) g_quad_texture;
extern unsigned char g_opt_floors, g_opt_ceiling;
extern unsigned char g_decal_near_corner[], g_decal_far_corner[], g_decal_near_valid[], g_decal_far_valid[];

#define GW 64
static unsigned char grid[GW * GW][10]; static unsigned char used[GW * GW];
static unsigned char texbuf[4096];
static unsigned long c_look, c_proj, c_quad; static int n_look, n_proj, n_quad, n_res, shown, maxshow;
static int zero_mod;

unsigned char *level_find_cell_object(int col, int row)
{
    n_look++; c_look = t_crc_long(t_crc_long(c_look, col), row);
    if (col < 0 || row < 0 || col >= GW || row >= GW || !used[row * GW + col]) return 0;
    return grid[row * GW + col];
}
void view_project_point(int a, int b, short *y, unsigned short *d)
{
    int r = a >> 16, c = b >> 16;
    n_proj++; c_proj = t_crc_long(t_crc_long(c_proj, a), b);
    *y = (short)(r * 7 - c * 3 + 0x40);
    *d = (unsigned short)(((r * 13 + c * 29) & 0x3ff) + 8);
    if (zero_mod && (r * 5 + c) % zero_mod == 0) *d = 0;
}
char *res_get(int id, int type) { n_res++; c_quad = t_crc_long(t_crc_long(c_quad, id), type); return (char *)texbuf + (id & 0x3ff); }
void view_draw_decal_quad(int *pts)
{
    int k;
    n_quad++;
    for (k = 0; k < 8; k++) c_quad = t_crc_long(c_quad, pts[k]);
    c_quad = t_crc_long(t_crc_long(t_crc_long(c_quad, g_quad_clip_row_min), g_quad_clip_row_max), (long)(P32_GET(g_quad_texture) - (char *)texbuf));
    if (shown < maxshow) {
        shown++;
        t_line("    quad (%d,%d) (%d,%d) (%d,%d) (%d,%d) rows %d..%d tex +%ld", pts[0], pts[1], pts[2], pts[3], pts[4], pts[5], pts[6], pts[7],
               g_quad_clip_row_min, g_quad_clip_row_max, (long)(P32_GET(g_quad_texture) - (char *)texbuf));
    }
}

static void make_grid(unsigned long seed, int density)
{
    int i;
    t_seed(seed); memset(grid, 0, sizeof grid); memset(used, 0, sizeof used);
    for (i = 0; i < GW * GW; i++) {
        if ((int)t_rand_n(100) >= density) continue;
        used[i] = 1;
        grid[i][0] = (unsigned char)(t_rand_n(3) ? 3 : t_rand_n(6));               /* kind */
        grid[i][1] = (unsigned char)t_rand_n(256);                                  /* bit 3, bit 4 = decal, bit 5 = back */
        if (t_rand_n(3)) grid[i][1] |= 0x10;
        grid[i][9] = (unsigned char)t_rand_n(40);                                   /* texture */
    }
}

static void run_all(const char *label, int w, int h, int px, int py, int floors, int ceiling, int tiles, int zm, int show)
{
    unsigned long caches;
    g_level_header.width = (short)w; g_level_header.height = (short)h;
    g_party_x = (px << 16) | 0x8000; g_party_y = (py << 16) | 0x4000;
    g_opt_floors = (unsigned char)floors; g_opt_ceiling = (unsigned char)ceiling; g_sintab_tile_count = tiles; zero_mod = zm;
    n_look = n_proj = n_quad = n_res = 0; c_look = c_proj = c_quad = 0; shown = 0; maxshow = show;
    g_quad_clip_row_min = g_quad_clip_row_max = -1; P32_SET(g_quad_texture, 0);
    memset(g_decal_near_corner, 0x5a, 0x80); memset(g_decal_far_valid, 0xa5, 0x20);
    t_line("%s: map %dx%d party %d,%d floors %d ceiling %d tiles %d zero %d", label, w, h, px, py, floors, ceiling, tiles, zm);
    decal_draw_all();
    caches = t_crc(t_crc(t_crc(t_crc(0, g_decal_near_corner, 0x80), g_decal_far_corner, 0x80), g_decal_near_valid, 0x20), g_decal_far_valid, 0x20);
    t_line("  lookups %d crc %08lx  projections %d crc %08lx  quads %d res %d crc %08lx  caches %08lx", n_look, c_look, n_proj, c_proj, n_quad, n_res, c_quad, caches);
}

extern void scene_ops_register(void);   /* step 3.9z (modular build only) */
int main(void)
{
    int i, k, rows[4], dists[4]; unsigned char marker[10];
#ifdef TEST_MODULAR
    scene_ops_register();   /* step 3.9z: the game registers its hooks with the engine at start-up (the reference has them built in) */
#endif
    for (i = 0; i < 256; i++) g_view_scale_table[i] = 0x400 - i * 3;
    g_res_base_textures = 100;
    make_grid(11, 30);
    run_all("mid", 64, 64, 32, 30, 1, 1, 0x80, 0, 6);
    run_all("mid.floors", 64, 64, 32, 30, 1, 0, 0x80, 0, 3);
    run_all("mid.ceiling", 64, 64, 32, 30, 0, 1, 0x80, 0, 3);
    run_all("mid.none", 64, 64, 32, 30, 0, 0, 0x80, 0, 3);
    run_all("mid.clamp", 64, 64, 32, 30, 1, 1, 0x20, 0, 3);
    run_all("mid.hidden", 64, 64, 32, 30, 1, 1, 0x80, 7, 3);
    run_all("corner.00", 64, 64, 0, 0, 1, 1, 0x80, 0, 2);
    run_all("corner.0h", 64, 64, 0, 63, 1, 1, 0x80, 0, 2);
    run_all("corner.w0", 64, 64, 63, 0, 1, 1, 0x80, 0, 2);
    run_all("corner.wh", 64, 64, 63, 63, 1, 1, 0x80, 0, 2);
    run_all("small", 9, 7, 4, 3, 1, 1, 0x80, 0, 2);
    run_all("edge", 40, 64, 39, 14, 1, 1, 0x80, 11, 2);
    for (k = 0; k < 6; k++) {
        char lab[20];
        make_grid(100 + k, k == 0 ? 100 : k == 1 ? 3 : 15 + k * 10);
        sprintf(lab, "grid%d", k);
        run_all(lab, 64, 64, 10 + k * 9, 50 - k * 7, k & 1 ? 1 : (k & 2 ? 0 : 1), k & 2 ? 1 : 0, 0x40 + k * 0x20, k % 3 ? 5 + k : 0, 1);
    }
    /* runs: a row of decal cells (one run), broken by a record without the decal bit, by no record, by a kind-3 record
       without bit 3 (skipped, the run goes on) and with bit 3 */
    make_grid(1, 0);
    for (i = 0; i < 12; i++) { used[20 * GW + 10 + i] = 1; grid[20 * GW + 10 + i][0] = 1; grid[20 * GW + 10 + i][1] = 0x10; grid[20 * GW + 10 + i][9] = (unsigned char)i; }
    run_all("run.row", 64, 64, 15, 20, 1, 1, 0x80, 0, 4);
    for (i = 0; i < 12; i++) { used[(14 + i) * GW + 12] = 1; grid[(14 + i) * GW + 12][0] = 2; grid[(14 + i) * GW + 12][1] = (unsigned char)(0x10 | (i & 1 ? 0x20 : 0)); grid[(14 + i) * GW + 12][9] = (unsigned char)(i + 20); }
    run_all("run.col", 64, 64, 15, 20, 1, 1, 0x80, 0, 4);
    grid[17 * GW + 12][1] = 0x00;                                   /* no decal bit: ends the run */
    used[19 * GW + 12] = 0;                                         /* no record: ends the run */
    grid[21 * GW + 12][0] = 3; grid[21 * GW + 12][1] = 0x10;        /* kind 3 without bit 3: skipped */
    grid[23 * GW + 12][0] = 3; grid[23 * GW + 12][1] = 0x18;        /* kind 3 with bit 3: drawn */
    run_all("run.broken", 64, 64, 15, 20, 1, 1, 0x80, 0, 8);
    /* decal_draw_square alone */
    memset(marker, 0, sizeof marker);
    for (k = 0; k < 10; k++) {
        for (i = 0; i < 4; i++) { rows[i] = 0x30 + i * 0x11 + k; dists[i] = 0x100 + i * 0x48 + k * 0x50; }
        if (k < 4) dists[k] = 3;                                      /* < 8: becomes 0 -> nothing drawn */
        marker[1] = (unsigned char)(k & 1 ? 0x20 : 0); marker[9] = (unsigned char)k;
        g_opt_floors = (unsigned char)(k != 6); g_opt_ceiling = (unsigned char)(k != 7); g_sintab_tile_count = k == 8 ? 0x30 : 0x100;
        n_quad = 0; c_quad = 0; shown = 0; maxshow = 1; g_quad_clip_row_min = g_quad_clip_row_max = -1; P32_SET(g_quad_texture, 0);
        t_line("square.%d floors %d ceiling %d back %d", k, g_opt_floors, g_opt_ceiling, (marker[1] >> 5) & 1);
        decal_draw_square(rows, dists, marker);
        t_line("  dists %d %d %d %d  quads %d crc %08lx", dists[0], dists[1], dists[2], dists[3], n_quad, c_quad);
    }
    return t_done();
}
