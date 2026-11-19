/* @modular CODE1 */
#include "c1ail.h"
#include "c1app.h"
#include "c1chgen.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1lib.h"
#include "c1pf.h"
#include "c1res.h"
#include "c1snd.h"
#include "c1text.h"
#include "vmode.h"
#include "codes.h"
#include "keys.h"
#include "pfcodes.h"
#include "rescodes.h"
#include <i86.h>
#include <stdlib.h>
/* @fragment CODE1:m184d0:8 */

/* Draws the outline of a w x h rectangle with its top-left corner at (x, y) in colour col (two vertical, two horizontal lines). */
#include "records.h"

extern void gfx_vline(int, int, int, int), gfx_hline(int, int, int, int);
void gfx_draw_frame(int x, int y, int w, int h, unsigned char col) { gfx_vline(x, y, h, col); if (w > 2) gfx_hline(x + 1, y, w - 2, col); if (w > 1) gfx_vline(x + w - 1, y, h, col); if (w > 2 && h > 1) gfx_hline(x + 1, y + h - 1, w - 2, col); }
/* @modular CODE2 */
#include "farproc.h"
#include "c2ail.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2lib.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2snd.h"
#include "c2text.h"
#include "keys.h"
#include "rescodes.h"
/* @fragment CODE2:m3e340:10 */

/* Draws the outline of a w x h rectangle with its top-left corner at (x, y) in colour col (two vertical, two horizontal lines). */
void gfx_draw_frame(int x, int y, int w, int h, unsigned char colour)
{
    gfx_vline(x, y, h, colour);
    if (w > 2) gfx_hline(x + 1, y, w - 2, colour);
    if (w > 1) gfx_vline(x + w - 1, y, h, colour);
    if (w > 2 && h > 1) gfx_hline(x + 1, y + h - 1, w - 2, colour);
}
/* @fragment CODE1:m184d0:9 */

/* Header of a picture (sprite set): total size, number of images, advance between images. */
struct picture_header { short size; unsigned short count; };
extern void gfx_mirror_sprite(int, struct picture_header *), gfx_flip_sprite(int, struct picture_header *), gfx_remap_sprite(int, int, struct picture_header *);
/* Remaps every image of the picture through remap table number `remap` (gfx_remap_sprite). */
void gfx_remap_picture(int remap, struct picture_header *picture) { int i; for (i = 0; i < picture->count; i++) gfx_remap_sprite(i, remap, picture); }
/* @fragment CODE2:m3e340:11 */

extern void gfx_remap_sprite(int, int, char *);
/* Remaps every image of the picture (sprite set) picture through remap table number remap (gfx_remap_sprite). */
void gfx_remap_picture(int remap, char *picture)
{
    int i;
    for (i = 0; i < *(unsigned short *)(picture + 2); i++) gfx_remap_sprite(i, remap, picture);
}
/* @fragment CODE1:m184d0:10 */

/* Draws images first .. first + count - 1 of the picture img with clipping (count == -1: up to the end), one after
   the other: the first coordinate advances by the picture's width field after each image. */
extern void gfx_draw_image_clipped(int, int, int, unsigned short *);
void gfx_draw_picture_part_clip(int y, int x, int first, int count, unsigned short *img)
{
    int k, advance;
    if (count == -1) count = img[1];
    else count += first;
    k = first;
    advance = img[2];
    for (; k < count; k++, y += advance) gfx_draw_image_clipped(k, y, x, img);
}
/* @fragment CODE2:m3e340:12 */

extern void gfx_draw_image_clipped(int, int, int, unsigned short *);
/* Draws strips first .. last - 1 of the picture img (last == -1: up to the end; otherwise last counts strips from first) with
   clipping, one below the other: y advances by the picture's width field after each strip. */
void gfx_draw_picture_part_clip(int y, int x, int first, int last, unsigned short *img)
{
    int strip, advance;
    if (last == -1) last = img[1];
    else last += first;
    strip = first;
    advance = img[2];
    for (; strip < last; strip++) {
        gfx_draw_image_clipped(strip, y, x, img);
        y += advance;
    }
}
/* @fragment CODE1:m184d0:11 */

/* Draws the whole picture img at (y, x) with clipping. STANDIN: img is declared int, as the original passes it. */
void gfx_draw_picture_clip(int y, int x, int img) { gfx_draw_picture_part_clip(y, x, 0, -1, img); }
/* @fragment CODE2:m3e340:13 */

extern void gfx_draw_picture_part_clip(int y, int x, int first, int last, unsigned short *img);
extern void gfx_draw_picture_part(int y, int x, int first, int last, unsigned short *img);
#define gfx_draw_picture_part_clip ((void (*)(int, int, int, int, int))gfx_draw_picture_part_clip)
 
/* Draws the whole picture img at (x, y) with clipping (STANDIN: the macro casts the callee to take an int image pointer). */
void gfx_draw_picture_clip(int y, int x, int img) { gfx_draw_picture_part_clip(y, x, 0, -1, img); }
/* @fragment CODE1:m184d0:12 */

/* Like gfx_draw_picture_part_clip, but without clipping (gfx_draw_image). */
void gfx_draw_picture_part(int y, int x, int first, int count, unsigned short *img) { int k, advance; if (count == -1) count = img[1]; else count += first; for (k = first, advance = img[2]; k < count; k++, y += advance) gfx_draw_image(k, y, x, (int)img); }
/* @fragment CODE2:m3e340:14 */

#undef gfx_draw_picture_part_clip
extern void gfx_draw_image(int, int, int, unsigned short *);
/* Like gfx_draw_picture_part_clip, but without clipping and drawing the masked images (gfx_draw_image). */
void gfx_draw_picture_part(int y, int x, int first, int last, unsigned short *img)
{
    int strip, advance;
    if (last == -1) last = img[1];
    else last += first;
    strip = first;
    advance = img[2];
    for (; strip < last; strip++) {
        gfx_draw_image(strip, y, x, img);
        y += advance;
    }
}
/* @fragment CODE1:m184d0:13 */

/* Draws the whole picture img at (y, x). STANDIN: img is declared int, as the original passes it. */
void gfx_draw_picture(int y, int x, int img) { gfx_draw_picture_part(y, x, 0, -1, img); }
/* @fragment CODE2:m3e340:15 */

extern void gfx_draw_picture_part_clip(int y, int x, int first, int last, unsigned short *img);
extern void gfx_draw_picture_part(int y, int x, int first, int last, unsigned short *img);
#define gfx_draw_picture_part ((void (*)(int, int, int, int, int))gfx_draw_picture_part)
 

/* Draws the whole picture img at (x, y) (STANDIN: the macro casts the callee to take an int image pointer). */
void gfx_draw_picture(int y, int x, int img) { gfx_draw_picture_part(y, x, 0, -1, img); }
/* @fragment CODE1:m184d0:14 */

/* Draws picture `index` of resource group `group` (made resident by res_get) at (y, x). */
void gfx_draw_resource_picture(int y, int x, int index, int group) { gfx_draw_picture_part(y, x, 0, -1, res_get(index, group)); }
/* @fragment CODE2:m3e340:16 */

#undef gfx_draw_picture_part
extern void gfx_draw_picture_part(int y, int x, int first, int last, unsigned short *img);
extern int *res_get(int a, int b);
#define gfx_draw_picture_part ((void (*)(int, int, int, int, int))gfx_draw_picture_part)
#define res_get ((int (*)(int, int))res_get)
 
/* Draws picture number index of resource group group (made resident by res_get) at (y, x).
   STANDIN: the macros cast res_get and gfx_draw_picture_part to int-typed prototypes. */
/* Returns the data of resource index of group group, loading it first if needed; 0 if its state is not 1. */
void gfx_draw_resource_picture(int y, int x, int index, int group) { int picture = res_get(index, group); gfx_draw_picture_part(y, x, 0, -1, picture); }
/* @fragment CODE1:m184d0:15 */

/* Mirrors every image of the picture horizontally in place (gfx_mirror_sprite). */
void gfx_mirror_picture(struct picture_header *picture) { int i; for (i = 0; i < picture->count; i++) gfx_mirror_sprite(i, picture); }
/* @fragment CODE2:m3e340:17 */

#undef gfx_draw_picture_part
#undef res_get
extern void gfx_mirror_sprite(int, char *);
/* Mirrors every image of the picture picture horizontally in place (gfx_mirror_sprite). */
void gfx_mirror_picture(char *picture)
{
    int i;
    for (i = 0; i < *(unsigned short *)(picture + 2); i++) gfx_mirror_sprite(i, picture);
}
/* @fragment CODE1:m184d0:16 */

/* Flips every image of the picture (gfx_flip_sprite). */
void gfx_flip_picture(struct picture_header *picture) { int i; for (i = 0; i < picture->count; i++) gfx_flip_sprite(i, picture); }
/* @fragment CODE2:m3e340:18 */

/* Flips every image of the picture img (gfx_flip_sprite). */
void gfx_flip_picture(unsigned short *img) { int k; for (k = 0; k < img[1]; k++) gfx_flip_sprite(k, img); }
