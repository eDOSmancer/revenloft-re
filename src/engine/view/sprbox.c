/* @modular CODE2 */
/* The screen box of a sprite of the 3D view's draw list (docs/REFACTOR.md 4.6, engine/view/sprites.c), used by the
   sprite pass and the click code.  Moved here from src/game/world/interact.c by lane 4.M1 (engine code in a game file,
   docs/refactor/reclass.csv); compiled with that module's options (m307e8, link/modular/CODE2/order.txt). */
#include "records.h"
#include "c2res.h"

struct sprite_entry { unsigned short col, dist, sprite; short index, kind, order, unk_c, top, bottom, left, right; };
/* Scales the sprite of draw list entry `entry` and stores its screen box in the entry (top, bottom, left, right).
   The scale level is derived from the stored distance (dist - 0x7d00, in eighths); sprites below min_scale are not
   drawn and the function returns 0, otherwise 1. The sprite resource header gives width, left and right offset, top
   and bottom of the image at scale 128; each is scaled and rounded, the box is centred on the entry's column and
   clipped at 0x104. */
int view_sprite_screen_box(struct draw_entry *entry_rec, int min_scale)
{
#define entry ((struct sprite_entry *)entry_rec)   /* STANDIN: the draw list entry (struct draw_entry) through this function's view of it */
    int level, sprite, col, result, scale, quarter, base, width, height, half_w, left_off, top_off;
    short *header;
    level = (entry->dist - 32000) >> 3;
    sprite = entry->sprite;
    col = entry->col;
    if (level >= min_scale) {
        result = 1;
        header = res_get(sprite, 3);    /* a word, then the image header: width, left, right, top, bottom */
        header++;
        half_w = header[0] / 2;
        width = header[2] - header[1];
        left_off = header[1];
        top_off = header[3];
        height = header[4] - header[3];
        quarter = level / 4;
        level -= level / 8;
        scale = level * 4;
        if (scale == 0) scale = 4;
        top_off = ((unsigned short)top_off * scale + 0x40) / 0x80;
        left_off = ((unsigned short)left_off * scale + 0x40) / 0x80;
        height = ((unsigned short)height * scale + 0x40) / 0x80;
        width = ((unsigned short)width * scale + 0x40) / 0x80;
        half_w = ((unsigned short)half_w * scale + 0x40) / 0x80;
        left_off = col - (half_w - left_off);
        base = quarter + 4 + (0x100 - level * 4) / 2;
        top_off += level * 4 / 8 + base;
        if (height + top_off > 0x104) height = 0x104 - top_off;
        entry->left = left_off;
        entry->bottom = height + top_off;
        entry->top = top_off;
        entry->right = left_off + width;
    } else result = 0;
    return result;
}
#undef entry
