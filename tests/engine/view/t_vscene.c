/* Class 2 unit test, CODE.2 (modular-only: view_render_scene was split out of world_step_and_render in step 3.6 of
   docs/REFACTOR.md 6.4; expected file from the build of tag phase3): the first part of the 3D view,
   view_render_scene (src/engine/view/frame.c), unmodified object.  Fakes, each logging its call and arguments:
   gfx_set_draw_page, view_cast, view_build_plane_table, pf_video_fill_rect, view_draw_sky, view_fill_ceiling,
   view_fill_floor, res_get (returns a pointer into a driver array, logged as the offset), view_draw_textured_plane
   (logs the plane parameters and the side image as that offset), decal_draw_all.  Per case: the log and every
   object the function writes - the page base (all 32 bits), the sub-cell row / column (the fractions of the party
   position, which the cases give in all 32 bits: integer halves, fractions 0, 0x00ff, 0x0100, 0x7fff, 0x8000,
   0xffff), the facing the plane table was built for, the plane row count, direction, row step, start offset.
   Cases (scene.K, K = 0 .. 191): sky set 0xff or 7 x ceiling texture 0x2c or 0x21 x the options floors, ceiling,
   sky x the facing changed or not x the maximum depth 0x800 (no wall limit: 128 ceiling and 128 floor rows), 0x230
   (49 ceiling rows, floor rows -3) or 0x7f8 (ceiling rows -159, floor rows -350).
   covers: view_render_scene */
/* branch-review: view_render_scene CODE2 (4.S17)
 *   source: src/engine/view/frame.c at phase3; case ids of tests/expected/code2/vscene.txt (scene.K: sky = K bit 0, ceiling
 *           texture 0x2c = bit 1, floors = bit 2, ceiling = bit 3, sky option = bit 4, turned = bit 5, depth K / 64)
 *   if#1    (floors || ceiling) && the facing changed: plane table floors scene.36, ceiling scene.40; not: neither option
 *           scene.32, unchanged facing scene.4
 *   if#2    g_ray_max_depth != 0x800: rows from the scale table scene.64 (49) scene.137 (-159); 0x800 scene.0 (128)
 *   if#3    sky set != 0xff: scene.0; 0xff scene.1
 *   if#4    ceiling texture 0x2c: fill by light scene.2; other scene.0
 *   if#5    sky option: view_draw_sky scene.16; off (ceiling fill) scene.0
 *   if#6    no sky, ceiling option: textured ceiling scene.9; off (ceiling fill) scene.1
 *   if#7    ceiling rows > 0: drawn scene.9 (128) scene.73 (49); not scene.137 (-159)
 *   if#8    floors option: textured floor scene.4; off (floor fill) scene.0
 *   if#9    floor rows > 0: drawn scene.4 (128); not scene.68 (-3)
 *   mutate-branches: 11 of 11 killed (CONFIG=modular)
 *   4.V3: the page base comes from the platform (pf_video_page_base, faked below with the mode X address and no log
 *           entry: the base= field of every case shows it); the branches are those above
 *   4.G4: the party position, the level header and the texture base read through the scene description (g_view_scene,
 *           registered by scene_ops_register, which the driver calls); the branches are those above
 *   mutate-branches: 11 of 11 killed (CONFIG=modular)
 */
#include <stdio.h>
#include <string.h>
#include "world.h"
#include "t.h"

extern void view_render_scene(void);
extern unsigned char g_opt_floors, g_opt_ceiling, g_opt_sky, g_sky_fill_by_light[12];
extern int g_draw_page, g_ray_max_depth, g_plane_row_count, g_plane_direction, g_plane_row_step, g_plane_start_offset, g_ambient_level,
           g_res_base_textures, g_sky_last_facing, g_party_facing, g_view_scale_table[256], g_view_page_base, g_view_subcell_row,
           g_view_subcell_col, g_party_x, g_party_y;
extern P32T(void) g_view_side_image;

static char L[600]; static int ln;
static unsigned char img[64];
static void R(const char *s) { if (strlen(L) + strlen(s) + 2 < sizeof L) { if (L[0]) strcat(L, " "); strcat(L, s); } ln++; }
void gfx_set_draw_page(unsigned char c) { char b[20]; sprintf(b, "page(%d)", c); R(b); }
void view_cast(void) { R("cast"); }
void view_build_plane_table(void) { R("planetable"); }
void pf_video_fill_rect(int a, int b, int c, int d, int e) { char t[60]; sprintf(t, "fill(%d,%d,%d,%d,%d)", a, b, c, d, e); R(t); }
void view_draw_sky(int c) { char t[20]; sprintf(t, "sky(%d)", c); R(t); }
void view_fill_ceiling(int c) { char t[20]; sprintf(t, "fillceil(%d)", c); R(t); }
void view_fill_floor(int c) { char t[20]; sprintf(t, "fillfloor(%d)", c); R(t); }
void *res_get(int a, int b) { char t[30]; sprintf(t, "get(%d,%d)", a, b); R(t); return img + (a & 31); }
void view_draw_textured_plane(void)
{
    char t[80];
    sprintf(t, "plane(dir=%d,step=%d,start=%d,rows=%d,img=%d)", g_plane_direction, g_plane_row_step, g_plane_start_offset, g_plane_row_count,
            (int)((unsigned char *)P32_GET(g_view_side_image) - img));
    R(t);
}
void decal_draw_all(void) { R("decals"); }
/* lane 4.V3: the platform's address of a video page (mode X: 0xa0000 + page * 0x8000); unused by the code of tag phase3 */
unsigned long pf_video_page_base(int page) { return 0xa0000UL + ((unsigned long)page << 15); }

extern void scene_ops_register(void);   /* step 3.9z (modular build only) */
int main(void)
{
    static const unsigned fr[6] = { 0, 0x00ff, 0x0100, 0x7fff, 0x8000, 0xffff };
    int cs, i;
    scene_ops_register();   /* the game registers its scene with the engine at start-up (lane 4.G4: also the scene description) */
    for (i = 0; i < 256; i++) g_view_scale_table[i] = i * 3;
    for (i = 0; i < 12; i++) g_sky_fill_by_light[i] = (unsigned char)(i + 100);
    g_res_base_textures = 600;
    for (cs = 0; cs < 192; cs++) {
        int sky = cs & 1 ? 0xff : 7, cex = (cs >> 1) & 1, fl = (cs >> 2) & 1, ce = (cs >> 3) & 1, so = (cs >> 4) & 1, turned = (cs >> 5) & 1, dep = cs / 64;
        g_level_header.sky_set = (unsigned char)sky; g_level_header.ceiling_tex = (unsigned char)(cex ? 0x2c : 0x21); g_level_header.floor_tex = 0x33;
        g_level_header.scenery_left = (short)(4 + cs % 5); g_level_header.scenery_right = (short)(9 + cs % 7);
        g_opt_floors = (unsigned char)fl; g_opt_ceiling = (unsigned char)ce; g_opt_sky = (unsigned char)so;
        g_ray_max_depth = dep == 0 ? 0x800 : dep == 1 ? 0x230 : 0x7f8;
        g_party_facing = 90 + cs % 4; g_sky_last_facing = turned ? g_party_facing + 1 : g_party_facing;
        g_ambient_level = cs % 12; g_draw_page = cs & 1;
        g_party_x = (int)((unsigned long)(3 + cs % 29) << 16 | fr[cs % 6]); g_party_y = (int)((unsigned long)(0x7ffe + cs) << 16 | fr[(cs / 6) % 6]);
        g_plane_row_count = 0x1234; g_plane_direction = 0x55; g_plane_row_step = 0x66; g_plane_start_offset = 0x77; P32_SET(g_view_side_image, 0);
        g_view_page_base = 0x11111111; g_view_subcell_row = g_view_subcell_col = 0x22222222;
        L[0] = 0; ln = 0;
        view_render_scene();
        t_line("scene.%d sky=%02x ceil=%02x floors=%d ceiling=%d skyopt=%d turned=%d depth=%x base=%08lx subcell=%d,%d lastfacing=%d rows=%d dir=%d step=%d start=%d calls=%d log:%s",
               cs, sky, g_level_header.ceiling_tex, fl, ce, so, turned, g_ray_max_depth, (unsigned long)g_view_page_base, g_view_subcell_row, g_view_subcell_col,
               g_sky_last_facing, g_plane_row_count, g_plane_direction, g_plane_row_step, g_plane_start_offset, ln, L);
    }
    return t_done();
}
