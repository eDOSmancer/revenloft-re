/* @modular CODE2 */
#include "c2state.h"
/* struct decal_corner, one projected cell corner: records.h (through c2state.h) */
extern unsigned char g_decal_far_valid[32];
extern unsigned char g_decal_near_valid[32];
/* @fragment CODE2:m44bb0:2 */
#include "c2menu.h"
#include "c2party.h"
#include "c2res.h"
#include "c2view.h"
#include "c2world.h"
/* Floor and ceiling decals of the 3D view: textured quads laid on the floor or the ceiling of map cells that carry a
   decal marker.  Entry points: decal_draw_all (called once per frame by the renderer) and decal_draw_square. */
#include "world.h"
#include "viewscn.h"   /* lane 4.G4: the game's objects through the scene description */
#include "fixes.h"

/* rows of the 3D window used as the clip range of the quad drawer */
#define DECAL_FLOOR_FIRST_ROW    0x84
#define DECAL_FLOOR_LAST_ROW     0x103
#define DECAL_CEILING_FIRST_ROW  4
#define DECAL_CEILING_LAST_ROW   0x83
#define DECAL_WINDOW_RADIUS      0xf     /* cells either side of the party that are scanned */

extern int g_sintab_tile_count, g_quad_clip_row_min, g_quad_clip_row_max; extern P32T(char) g_quad_texture;


/* Draws one decal.  corner_rows[0..3] are the screen rows and corner_dists[0..3] the projected distances (1/8 steps,
   0 = not visible) of the four corners of a map cell, in the order near-left, near-right, far-right, far-left.  The
   corner distances are converted to screen widths through the view scale table; the left/right screen columns of the
   quad follow from them.  If any corner has no distance nothing is drawn.  A marker with back = 0 is drawn as a
   floor quad (if the floors option is on), otherwise as a ceiling quad (if the ceiling option is on); the second
   point array is the mirrored polygon used for the ceiling.  Note: corner_dists is modified (divided by 8). */
void decal_draw_square(int *corner_rows, int *corner_dists, struct cell_object *marker)
{
    struct screen_point floor_quad[4], ceiling_quad[4]; int i, half_width, centre;
    for (i = 0; i < 4; i++) {
        corner_dists[i] >>= 3;
        if (corner_dists[i] > g_sintab_tile_count) corner_dists[i] = g_sintab_tile_count;
        if (corner_dists[i]) {
            half_width = gv->scale_table[corner_dists[i]];
            centre = half_width / 8 + 0x80;
            floor_quad[i].y = corner_rows[i];
            if (i & 1) ceiling_quad[i ^ 2].y = corner_rows[i];
            else ceiling_quad[i].y = corner_rows[i];
            floor_quad[i].x = centre + half_width / 2;
            if (i & 1) ceiling_quad[i ^ 2].x = centre - half_width / 2;
            else ceiling_quad[i].x = centre - half_width / 2;
        } else return;
    }
    if (!marker->back) {
        if (g_opt_floors) {
            P32_SET(g_quad_texture, res_get(marker->pic + *g_view_scene.res_base_textures, 4));
            P32_ADD(g_quad_texture, 2);
            g_quad_clip_row_min = DECAL_FLOOR_FIRST_ROW;
            g_quad_clip_row_max = DECAL_FLOOR_LAST_ROW;
            view_draw_decal_quad(floor_quad);
        }
    } else if (g_opt_ceiling) {
        P32_SET(g_quad_texture, res_get(marker->pic + *g_view_scene.res_base_textures, 4));
        P32_ADD(g_quad_texture, 2);
        g_quad_clip_row_min = DECAL_CEILING_FIRST_ROW;
        g_quad_clip_row_max = DECAL_CEILING_LAST_ROW;
        view_draw_decal_quad(ceiling_quad);
    }
}

union fixed_16_16 { int whole; struct { unsigned short frac; short integer; } part; };
extern unsigned char g_decal_near_valid[32], g_decal_far_valid[32];
#include <string.h>
/* step 3.12: the cell records are the game's (src/game/level/scene_ops.c: level_find_cell_object) */
struct view_scene_ops { unsigned char *(*cell_object)(int col, int row); int (*fixture_has_box)(int type); };
extern struct view_scene_ops g_view_scene_ops;

/* Draws the decals around the party: scans the cells in a 30 x 30 window centred on the party (clipped to the level
   size) column by column and, for every cell whose wall-object record (asked of the game: g_view_scene_ops.cell_object)
   has the decal bit, projects the four cell
   corners to the screen and calls decal_draw_square.  The projected corners of two neighbouring rows are cached in
   g_decal_near_corner / g_decal_far_corner (with valid flags) and shifted by one row after each column; the cache is
   reset first.  Kind-3 markers without their bit 3 are skipped without ending the current run of decal cells.
   Reads only; draws into the back page. */
void decal_draw_all(void)
{
    int corner_rows[4], corner_dists[4], x_first, y_first, cell_x, cell_y, k, y_end; union fixed_16_16 proj_a, proj_b; int x_end; struct cell_object *marker; char in_run;
    memset(g_decal_near_corner, 0, 0x80);
    memset(g_decal_far_corner, 0, 0x80);
    memset(g_decal_near_valid, 0, 0x20);
    memset(g_decal_far_valid, 0, 0x20);
    proj_a.part.frac = proj_b.part.frac = 0;
#if FIX_B1130 && !defined(__WATCOMC__)
    /* FIX_B1130 (docs/fixes.md): around the camera (the party but in a presentation frame); the high word, as the original */
    x_first = (short)((unsigned)CAMERA_OR(x, *g_view_scene.party_x) >> 16) - DECAL_WINDOW_RADIUS;
    x_end = (short)((unsigned)CAMERA_OR(x, *g_view_scene.party_x) >> 16) + DECAL_WINDOW_RADIUS;
    y_first = (short)((unsigned)CAMERA_OR(y, *g_view_scene.party_y) >> 16) - DECAL_WINDOW_RADIUS;
    y_end = (short)((unsigned)CAMERA_OR(y, *g_view_scene.party_y) >> 16) + DECAL_WINDOW_RADIUS;
#else
    x_first = ((short *)g_view_scene.party_x)[1] - DECAL_WINDOW_RADIUS;
    x_end = ((short *)g_view_scene.party_x)[1] + DECAL_WINDOW_RADIUS;
    y_first = ((short *)g_view_scene.party_y)[1] - DECAL_WINDOW_RADIUS;
    y_end = ((short *)g_view_scene.party_y)[1] + DECAL_WINDOW_RADIUS;
#endif
    if (x_first < 0) x_first = 0;
    if (x_end > g_view_scene.level->width) x_end = g_view_scene.level->width;
    if (y_first < 0) y_first = 0;
    if (y_end > g_view_scene.level->height) y_end = g_view_scene.level->height;
    for (cell_x = x_first; cell_x < x_end; cell_x++) {
        in_run = 0;
        for (cell_y = y_first, k = 0; cell_y < y_end; cell_y++, k++) {
            marker = (struct cell_object *)g_view_scene_ops.cell_object(cell_x, cell_y);
            if (marker) {
                if (marker->deco) {
                    if (marker->kind == 3) {
                        if (!marker->bit3) continue;
                    }
                    if (!in_run) {
                        in_run = 1;
                        if (!g_decal_near_valid[k]) {
                            proj_a.part.integer = cell_y;
                            proj_b.part.integer = cell_x;
                            view_project_point(proj_a.whole, proj_b.whole, &g_decal_near_corner[k].y, &g_decal_near_corner[k].d);
                            g_decal_near_corner[k].y += 0x20;
                            g_decal_near_valid[k] = 1;
                        }
                        proj_a.part.integer = cell_y;
                        proj_b.part.integer = cell_x + 1;
                        view_project_point(proj_a.whole, proj_b.whole, &g_decal_far_corner[k].y, &g_decal_far_corner[k].d);
                        g_decal_far_corner[k].y += 0x20;
                        g_decal_far_valid[k] = 1;
                    }
                    if (!g_decal_near_valid[k + 1]) {
                        proj_a.part.integer = cell_y + 1;
                        proj_b.part.integer = cell_x;
                        view_project_point(proj_a.whole, proj_b.whole, &g_decal_near_corner[k + 1].y, &g_decal_near_corner[k + 1].d);
                        g_decal_near_corner[k + 1].y += 0x20;
                        g_decal_near_valid[k + 1] = 1;
                    }
                    proj_a.part.integer = cell_y + 1;
                    proj_b.part.integer = cell_x + 1;
                    view_project_point(proj_a.whole, proj_b.whole, &g_decal_far_corner[k + 1].y, &g_decal_far_corner[k + 1].d);
                    g_decal_far_corner[k + 1].y += 0x20;
                    g_decal_far_valid[k + 1] = 1;
                    if (g_decal_near_corner[k].d && g_decal_near_corner[k + 1].d && g_decal_far_corner[k].d && g_decal_far_corner[k + 1].d) {
                        corner_rows[0] = g_decal_near_corner[k].y;
                        corner_dists[0] = g_decal_near_corner[k].d;
                        corner_rows[1] = g_decal_near_corner[k + 1].y;
                        corner_dists[1] = g_decal_near_corner[k + 1].d;
                        corner_rows[2] = g_decal_far_corner[k + 1].y;
                        corner_dists[2] = g_decal_far_corner[k + 1].d;
                        corner_rows[3] = g_decal_far_corner[k].y;
                        corner_dists[3] = g_decal_far_corner[k].d;
                        decal_draw_square(corner_rows, corner_dists, marker);
                    }
                } else in_run = 0;
            } else in_run = 0;
        }
        memmove(g_decal_near_corner, g_decal_far_corner, 0x80);
        memset(g_decal_far_corner, 0, 0x80);
        memmove(g_decal_near_valid, g_decal_far_valid, 0x20);
        memset(g_decal_far_valid, 0, 0x20);
    }
}
