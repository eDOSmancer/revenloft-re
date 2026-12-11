/* pf_overlay.h - the platform interface: overlays drawn by the platform over the game's picture (phase 6, lane 6.J;
   docs/gamepad.md 1.5, 5 "Drawing", 6; the switch of register entry B1131, native builds only).

   The game describes what it wants shown - a few frames, filled rectangles and glyphs - in the coordinates of its own
   picture (column 0 .. 319, row 0 .. 399 of the 320 x 400 frame); the platform draws them at the window's resolution
   after the picture, confined to the bottom band below the 3D view (rows PF_OVERLAY_BAND_ROW .. 399): an overlay never
   covers the 3D view.  The SDL direct program draws them (src/platform/sdl/sdl.c); every other platform has no
   overlay (pf_overlay_set 0, or a setter that keeps nothing on screen).  Nothing here is SDL, and nothing here knows
   what the overlay means (the game's portrait highlight of the pick-up chooser is the first user). */
#ifndef PF_OVERLAY_H
#define PF_OVERLAY_H

#define PF_OVERLAY_COLS     320         /* the game's picture */
#define PF_OVERLAY_ROWS     400
#define PF_OVERLAY_BAND_ROW 0x104       /* the first row below the 3D view (its click box ends at row 0x103) */
#define PF_OVERLAY_MAX      32          /* items per overlay */

enum { PF_OVL_FRAME = 1,                /* the outline of the rectangle (two window pixels per game row, at least 2) */
       PF_OVL_FILL,                     /* the rectangle filled (half transparent) */
       PF_OVL_GLYPH };                  /* a glyph centred in the rectangle */
enum { PF_OVL_ARROW_LEFT, PF_OVL_ARROW_UP, PF_OVL_ARROW_DOWN, PF_OVL_ARROW_RIGHT,   /* the D-pad's four directions */
       PF_OVL_DIGIT_0 };                /* PF_OVL_DIGIT_0 + n: the digit n (0 .. 9) */
enum { PF_OVL_HIGHLIGHT, PF_OVL_WHITE, PF_OVL_DIM, PF_OVL_COLOURS };   /* the platform's colours */

struct pf_overlay_item {
    int kind, glyph, colour;            /* PF_OVL_FRAME .., PF_OVL_ARROW_LEFT .. (a glyph), PF_OVL_HIGHLIGHT .. */
    int col, row, w, h;                 /* the rectangle in the game's picture */
};

/* the platform's setter: the overlay from now on is items[0 .. n-1] (n 0: none; more than PF_OVERLAY_MAX: the first
   ones); the platform copies them.  0 (no function) on a platform without overlays. */
extern void (*pf_overlay_set)(const struct pf_overlay_item *items, int n);

/* an item cut to the picture and to the bottom band (pure): returns 0 when nothing of it is left (or its kind / glyph /
   colour is none of the above), else 1 with the rectangle cut (a glyph is kept whole or dropped) */
static inline int pf_overlay_clip(struct pf_overlay_item *it)
{
    int r0 = it->row, c0 = it->col, r1 = it->row + it->h, c1 = it->col + it->w;
    if (it->kind < PF_OVL_FRAME || it->kind > PF_OVL_GLYPH || it->colour < 0 || it->colour >= PF_OVL_COLOURS) return 0;
    if (it->kind == PF_OVL_GLYPH && (it->glyph < 0 || it->glyph > PF_OVL_DIGIT_0 + 9)) return 0;
    if (it->w <= 0 || it->h <= 0) return 0;
    if (it->kind == PF_OVL_GLYPH)
        return r0 >= PF_OVERLAY_BAND_ROW && r1 <= PF_OVERLAY_ROWS && c0 >= 0 && c1 <= PF_OVERLAY_COLS;
    if (r0 < PF_OVERLAY_BAND_ROW) r0 = PF_OVERLAY_BAND_ROW;
    if (c0 < 0) c0 = 0;
    if (r1 > PF_OVERLAY_ROWS) r1 = PF_OVERLAY_ROWS;
    if (c1 > PF_OVERLAY_COLS) c1 = PF_OVERLAY_COLS;
    if (r1 <= r0 || c1 <= c0) return 0;
    it->row = r0; it->col = c0; it->h = r1 - r0; it->w = c1 - c0;
    return 1;
}

/* a point of the picture (col, row) in window pixels, for the picture shown at (vx, vy) with the size vw x vh (pure;
   x rounded down, columns and rows scaled separately: the picture's pixels are not square) */
static inline void pf_overlay_to_window(int col, int row, int vx, int vy, int vw, int vh, int *x, int *y)
{
    *x = vx + col * vw / PF_OVERLAY_COLS;     /* at most 400 * a window's size: an int (no long: PORT_LONG32) */
    *y = vy + row * vh / PF_OVERLAY_ROWS;
}

#endif
