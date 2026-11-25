/* @modular CODE2 */
/* DOS backend: where a video page lies (lane 4.V3).  The engine's planar view code (src/engine/view: the C references
   and the assembler of the floor, ceiling, walls and compass) writes the draw page's planes directly through
   g_view_page_base; the address of a page is a fact of the display mode, so the platform gives it (include/pf_video.h).
   Made in phase 4: no original, no row in the symbol database. */
#include "pf_video.h"

/* The linear address of display page `page` of mode X: the pages lie 0x8000 bytes apart from the VGA window at
   0xa0000 (page 0 at 0xa0000, page 1 at 0xa8000). */
unsigned long pf_video_page_base(int page)
{
    return 0xa0000UL + ((unsigned long)page << 15);
}
