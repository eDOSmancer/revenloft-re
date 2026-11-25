/* @modular CODE2 */
/* Both display pages cleared (engine/gfx).  Moved here from src/app/code2/main.c by lane 4.M1 (engine code in an app
   file, docs/refactor/reclass.csv); compiled with that module's options (m2c0c0, link/modular/CODE2/order.txt). */
#include "c2eng.h"
#include "c2gfx.h"
#include "c2pf.h"
#define g_gfx_rows (*(short *)g_gfx_rows)   /* STANDIN: the short in the unaligned 2-byte object (c2gfx.h) */
/* Fills both display pages with colour 0. */
void gfx_clear_both_pages(void)
{
    pagestack_push(0);
    gfx_set_draw_page(0);
    pf_video_fill_rect(0, 0, g_gfx_rows, 0x140, 0);
    gfx_set_draw_page(1);
    pf_video_fill_rect(0, 0, g_gfx_rows, 0x140, 0);
    pagestack_pop();
}
#undef g_gfx_rows
