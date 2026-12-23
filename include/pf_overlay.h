/* pf_overlay.h - the platform interface: overlays drawn by the platform over the game's picture (phase 6, lane 6.J;
   docs/gamepad.md 1.5, 5 "Drawing", 6; the switch of register entry B1131, native builds only).

   The game describes what it wants shown - a few frames, filled rectangles and glyphs - in the coordinates of its own
   picture (column 0 .. 319, row 0 .. 399 of the 320 x 400 frame); the platform draws them at the window's resolution
   after the picture, confined to the bottom band below the 3D view (rows PF_OVERLAY_BAND_ROW .. 399): an overlay never
   covers the 3D view (lane 6.L: but for the outline of a target, PF_OVL_MARK, which is confined to the view).  The SDL
   direct program draws them (src/platform/sdl/sdl.c); every other platform has no overlay (pf_overlay_set 0, or a
   setter that keeps nothing on screen).  Nothing here is SDL, and nothing here knows what the overlay means (the game's
   portrait highlight of the pick-up chooser is the first user; lane 6.K: the wheels - pictures the game hands over as
   palette indices, and one line of text; lane 6.L: the frame of a spell's target, the one item that may lie over the
   3D view; lane 6.N: the inventory screen - a screen of its own, not the 3D view: there an overlay may lie anywhere on the
   picture, `screen` 1). */
#ifndef PF_OVERLAY_H
#define PF_OVERLAY_H

#define PF_OVERLAY_COLS     320         /* the game's picture */
#define PF_OVERLAY_ROWS     400
#define PF_OVERLAY_BAND_ROW 0x104       /* the first row below the 3D view (its click box ends at row 0x103) */
#define PF_OVERLAY_MAX      96          /* items per overlay (lane 6.N: 96 - the inventory's favourite stars) */
#define PF_OVERLAY_VIEW_ROW 4           /* lane 6.L: the 3D view (its click box: rows 4 .. 0x103, columns 0x20 .. 0x11f), */
#define PF_OVERLAY_VIEW_COL 0x20        /* where only a PF_OVL_MARK is drawn */
#define PF_OVERLAY_VIEW_COLS 0x100

enum { PF_OVL_FRAME = 1,                /* the outline of the rectangle (two window pixels per game row, at least 2) */
       PF_OVL_FILL,                     /* the rectangle filled: in PF_OVL_DIM a dark backdrop (black, two thirds opaque:
                                           what lies on it stays readable over any picture - 2026-12-23), in the other
                                           colours half transparent (the page dots) */
       PF_OVL_GLYPH,                    /* a glyph centred in the rectangle */
       PF_OVL_IMAGE,                    /* lane 6.K: the picture of image slot `glyph` (pf_overlay_image) scaled into the
                                           rectangle; colour PF_OVL_DIM draws it darkened, the others as it is */
       PF_OVL_TEXT,                     /* lane 6.K: `text` in the platform's letters (pf_overlay_font), one line, the
                                           letters as high as the rectangle, centred, cut to the letters that fit; lane
                                           6.S: centred in height too (pf_overlay_text_fit), and with glyph
                                           PF_OVL_TEXT_FRAMED a highlight frame round the letters drawn */
       PF_OVL_MARK };                   /* lane 6.L: a frame as PF_OVL_FRAME, but in the 3D view (cut to it, never below):
                                           the outline of a target there - the one kind that may lie over the view */
enum { PF_OVL_ARROW_LEFT, PF_OVL_ARROW_UP, PF_OVL_ARROW_DOWN, PF_OVL_ARROW_RIGHT,   /* the D-pad's four directions */
       PF_OVL_DIGIT_0 };                /* PF_OVL_DIGIT_0 + n: the digit n (0 .. 9) */
#define PF_OVL_STAR (PF_OVL_DIGIT_0 + 16)   /* lane 6.N: a five-pointed star (a favourite's mark) */
#define PF_OVL_TEXT_FRAMED  1           /* lane 6.S: a PF_OVL_TEXT item's glyph - the letters drawn are framed in the highlight
                                           colour, the frame as thick as a picture column and just outside the letters (their
                                           shadow included): the highlight of a cell of text whose letters are smaller than
                                           its rectangle (the letter grid, the Spells wheel's names) */
enum { PF_OVL_HIGHLIGHT, PF_OVL_WHITE, PF_OVL_DIM, PF_OVL_COLOURS };   /* the platform's colours */

#define PF_OVL_TEXT_MAX     40          /* lane 6.K: a text item's characters, its terminating 0 included */
#define PF_OVERLAY_IMAGES   16          /* lane 6.K: image slots */
#define PF_OVL_IMAGE_MAX    64          /* an image's width and height at most (pixels of the game's picture) */

struct pf_overlay_item {
    int kind, glyph, colour;            /* PF_OVL_FRAME .., PF_OVL_ARROW_LEFT .. (a glyph; an image's slot), PF_OVL_HIGHLIGHT .. */
    int col, row, w, h;                 /* the rectangle in the game's picture */
    char text[PF_OVL_TEXT_MAX];         /* lane 6.K: PF_OVL_TEXT's line (0-terminated) */
    int screen;                         /* lane 6.N: 0 - the 3D view's screen (the bottom band; a mark in the view), 1 - a
                                           screen without a 3D view (the inventory): anywhere on the picture, no mark */
};

/* the platform's setter: the overlay from now on is items[0 .. n-1] (n 0: none; more than PF_OVERLAY_MAX: the first
   ones); the platform copies them.  0 (no function) on a platform without overlays. */
extern void (*pf_overlay_set)(const struct pf_overlay_item *items, int n);
/* lane 6.K: the platform's image setter: image slot `slot` (0 .. PF_OVERLAY_IMAGES - 1) from now on is the w x h picture
   pixels[] (rows top down, w bytes a row: palette indices of the game's picture, shown in the palette the picture has;
   key 0 .. 255 the transparent index, -1 none); the platform copies it.  A slot with a bad size is emptied (an image item
   of an empty slot draws nothing).  0 (no function) on a platform without overlays. */
extern void (*pf_overlay_image)(int slot, int w, int h, int key, const unsigned char *pixels);

/* an item cut to the picture and to the bottom band (pure): returns 0 when nothing of it is left (or its kind / glyph /
   colour is none of the above), else 1 with the rectangle cut (a glyph is kept whole or dropped); lane 6.L: a mark is cut
   to the 3D view instead; lane 6.N: an item of a screen without a 3D view (`screen`) is cut to the picture alone, a mark
   there is none */
static inline int pf_overlay_clip(struct pf_overlay_item *it)
{
    int r0 = it->row, c0 = it->col, r1 = it->row + it->h, c1 = it->col + it->w;
    if (it->kind < PF_OVL_FRAME || it->kind > PF_OVL_MARK || it->colour < 0 || it->colour >= PF_OVL_COLOURS) return 0;
    if (it->kind == PF_OVL_GLYPH && (it->glyph < 0 || (it->glyph > PF_OVL_DIGIT_0 + 9 && it->glyph != PF_OVL_STAR))) return 0;
    if (it->kind == PF_OVL_IMAGE && (it->glyph < 0 || it->glyph >= PF_OVERLAY_IMAGES)) return 0;
    if (it->w <= 0 || it->h <= 0) return 0;
    if (it->screen) {                   /* lane 6.N: a screen without a 3D view - the picture alone */
        if (it->kind == PF_OVL_MARK) return 0;
        if (it->kind == PF_OVL_GLYPH || it->kind == PF_OVL_IMAGE || it->kind == PF_OVL_TEXT)
            return r0 >= 0 && r1 <= PF_OVERLAY_ROWS && c0 >= 0 && c1 <= PF_OVERLAY_COLS;
        if (r0 < 0) r0 = 0;
        if (c0 < 0) c0 = 0;
        if (r1 > PF_OVERLAY_ROWS) r1 = PF_OVERLAY_ROWS;
        if (c1 > PF_OVERLAY_COLS) c1 = PF_OVERLAY_COLS;
        if (r1 <= r0 || c1 <= c0) return 0;
        it->row = r0; it->col = c0; it->h = r1 - r0; it->w = c1 - c0;
        return 1;
    }
    if (it->kind == PF_OVL_MARK) {
        if (r0 < PF_OVERLAY_VIEW_ROW) r0 = PF_OVERLAY_VIEW_ROW;
        if (c0 < PF_OVERLAY_VIEW_COL) c0 = PF_OVERLAY_VIEW_COL;
        if (r1 > PF_OVERLAY_BAND_ROW) r1 = PF_OVERLAY_BAND_ROW;
        if (c1 > PF_OVERLAY_VIEW_COL + PF_OVERLAY_VIEW_COLS) c1 = PF_OVERLAY_VIEW_COL + PF_OVERLAY_VIEW_COLS;
        if (r1 <= r0 || c1 <= c0) return 0;
        it->row = r0; it->col = c0; it->h = r1 - r0; it->w = c1 - c0;
        return 1;
    }
    if (it->kind == PF_OVL_GLYPH || it->kind == PF_OVL_IMAGE || it->kind == PF_OVL_TEXT)   /* whole or not at all */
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

/* lane 6.K: a text item's layout (pure): the line of len letters in a rectangle of w x h window pixels - the letter's
   pixel *px (a letter is 5 x 7 pixels in a cell of 6 x 8: px = h / 8, at least 1), the first letter's x *x0 from the
   rectangle's left (the letters drawn centred), returns the number of letters that fit (the first ones; 0 when none);
   lane 6.S: *y0 the letters' top from the rectangle's top - the letters with their shadow ((px + 1) / 2 down and right)
   centred in the height as in the width (the letters' cells' spacing of the eighth row is not drawn), *lw, *lh the
   width and height of what is drawn (the letters' pixels and their shadow: n * 6 px - px + the shadow, 7 px + the shadow;
   0 x 0 when no letter fits) */
static inline int pf_overlay_text_fit(int w, int h, int len, int *px, int *x0, int *y0, int *lw, int *lh)
{
    int s = h / 8, n, sh;
    if (s < 1) s = 1;
    sh = (s + 1) / 2;
    n = w > 0 ? w / (6 * s) : 0;
    if (len < 0) len = 0;
    if (n > len) n = len;
    *px = s;
    *lw = n ? n * 6 * s - s + sh : 0;
    *lh = n ? 7 * s + sh : 0;
    *x0 = (w - *lw) / 2;
    if (*x0 < 0) *x0 = 0;
    *y0 = (h - 7 * s - sh) / 2;
    if (*y0 < 0) *y0 = 0;
    return n;
}
/* lane 6.K: the platform's letters (pure): row r (0 .. 6, top down) of the letter c as five bits, bit 4 the left column;
   A .. Z (a .. z as capitals), 0 .. 9, space and + - . , ' ( ) / ? : ! - any other character is blank */
static inline int pf_overlay_font(int c, int r)
{
    static const char chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789+-.,'()/?:!";
    static const unsigned char rows[][7] = {
        { 0x0e, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11 }, { 0x1e, 0x11, 0x11, 0x1e, 0x11, 0x11, 0x1e }, { 0x0e, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0e },
        { 0x1e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1e }, { 0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x1f }, { 0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x10 },
        { 0x0e, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0f }, { 0x11, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11 }, { 0x0e, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0e },
        { 0x07, 0x02, 0x02, 0x02, 0x02, 0x12, 0x0c }, { 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 }, { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1f },
        { 0x11, 0x1b, 0x15, 0x15, 0x11, 0x11, 0x11 }, { 0x11, 0x11, 0x19, 0x15, 0x13, 0x11, 0x11 }, { 0x0e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e },
        { 0x1e, 0x11, 0x11, 0x1e, 0x10, 0x10, 0x10 }, { 0x0e, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0d }, { 0x1e, 0x11, 0x11, 0x1e, 0x14, 0x12, 0x11 },
        { 0x0f, 0x10, 0x10, 0x0e, 0x01, 0x01, 0x1e }, { 0x1f, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 }, { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e },
        { 0x11, 0x11, 0x11, 0x11, 0x11, 0x0a, 0x04 }, { 0x11, 0x11, 0x11, 0x15, 0x15, 0x15, 0x0a }, { 0x11, 0x11, 0x0a, 0x04, 0x0a, 0x11, 0x11 },
        { 0x11, 0x11, 0x11, 0x0a, 0x04, 0x04, 0x04 }, { 0x1f, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1f },
        { 0x0e, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0e }, { 0x04, 0x0c, 0x04, 0x04, 0x04, 0x04, 0x0e }, { 0x0e, 0x11, 0x01, 0x02, 0x04, 0x08, 0x1f },
        { 0x1f, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0e }, { 0x02, 0x06, 0x0a, 0x12, 0x1f, 0x02, 0x02 }, { 0x1f, 0x10, 0x1e, 0x01, 0x01, 0x11, 0x0e },
        { 0x06, 0x08, 0x10, 0x1e, 0x11, 0x11, 0x0e }, { 0x1f, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 }, { 0x0e, 0x11, 0x11, 0x0e, 0x11, 0x11, 0x0e },
        { 0x0e, 0x11, 0x11, 0x0f, 0x01, 0x02, 0x0c },
        { 0x00, 0x04, 0x04, 0x1f, 0x04, 0x04, 0x00 }, { 0x00, 0x00, 0x00, 0x1f, 0x00, 0x00, 0x00 }, { 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x0c },
        { 0x00, 0x00, 0x00, 0x00, 0x0c, 0x04, 0x08 }, { 0x0c, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00 }, { 0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02 },
        { 0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08 }, { 0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x00 }, { 0x0e, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04 },
        { 0x00, 0x0c, 0x0c, 0x00, 0x0c, 0x0c, 0x00 }, { 0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04 } };
    int k;
    if (r < 0 || r > 6 || c <= 0) return 0;
    if (c >= 'a' && c <= 'z') c -= 'a' - 'A';
    for (k = 0; chars[k]; k++) if (chars[k] == c) return rows[k][r];
    return 0;
}

#endif
