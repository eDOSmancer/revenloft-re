/* @modular CODE2 */
/* g_automap_tables, the button rectangles, wall tiles and printer characters of the automap (include/c2state.h, struct automap_tables; lane 4.A1c): defined here and
   nowhere else (a state object's definitions file holds nothing else: the tests replace it by a generated object). */
#include "c2state.h"

struct automap_tables g_automap_tables = {
    {   /* buttons: x0, y0, x1, y1 */
        { 180, 3, 218, 12 }, { 180, 231, 218, 240 }, { 6, 110, 24, 132 }, { 375, 110, 394, 132 },
        { 168, 248, 229, 281 }, { 243, 245, 270, 286 }, { 174, 292, 187, 302 }, { 243, 292, 256, 302 },
        { 282, 256, 306, 303 }, { 310, 256, 334, 303 }, { 338, 256, 362, 303 }, { 366, 256, 390, 303 },
        { -1, -1, -1, -1 }
    },
    { 6, 15, 14, 5, 12, 4, 0, 10, 13, 1, 3, 9, 2, 7, 8, 11 },    /* wall_tiles */
    0xdb,   /* print_glyph_solid */
    {   /* print_glyphs */
        0xdf, 0xdc, 0xdd, 0xde, 0xdf, 0xdc, 0xdd, 0xde, 0xcd, 0xcd, 0xba, 0xba, 0xfa, 0xfa, 0xfa, 0xfa,
        0xe9, 0xb0, 0x09, 0xb2, 0x01, 0xf3, 0x00
    }
};
