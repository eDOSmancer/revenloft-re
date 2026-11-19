/* @modular CODE2 */
#include "farproc.h"
#include "c2amap.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2items.h"
#include "c2mon.h"
#include "c2pf.h"
#include "c2spell.h"
#include "c2text.h"
#include "c2world.h"
#include "codes.h"
#include "keys.h"
#include "world.h"
#include "world.h"
#include "world.h"
#include "world.h"
#include "world.h"
int abs(int);
#pragma intrinsic(abs)
#include "world.h"
#include "world.h"
#include "world.h"
  extern int g_res_base_hud;
extern int g_res_base_hud;
#include "world.h"
extern void gfx_draw_res(int, int, int, int, int); extern int g_res_base_hud;
extern void gfx_set_clip(int, int, int, int); extern void gfx_set_draw_page(unsigned char); extern void gfx_draw_res_clip(int, int, int, int, int);
extern int g_res_base_hud;
extern char *res_get(int, int); extern void gfx_set_clip(int, int, int, int), gfx_draw_image_clipped(int, int, int, int); extern int text_width_n(char *, int, int);
#include "world.h"
#include "world.h"
extern unsigned short rng_seed_from_ticks(unsigned short); extern void gfx_set_draw_page(unsigned char), gfx_draw_res(int, int, int, int, int), text_draw_at(int, int, char *, int);
extern int g_res_base_hud;
#include <ctype.h>
#include "world.h"
#include "world.h"
extern unsigned short rng_seed_from_ticks(unsigned short); extern void gfx_set_draw_page(unsigned char), gfx_draw_res(int, int, int, int, int), gfx_page_show(int);
extern int g_res_base_hud;
#include "world.h"
#define text_width_n ((int (*)(short *, int, int))text_width_n)
extern void gfx_page_show(int);
/* @fragment CODE2:m106c0:3 */

#undef text_width_n
/* True when the first printer is ready: BIOS INT 17h function 2 (printer status) reports not busy, not out of
   paper, selected and no I/O error. */
#include <i86.h>
int pf_printer_ready(void)
{
    union REGS regs;
    regs.w.ax = 0x200;
    regs.w.dx = 0;
    int386(0x17, &regs, &regs);
    if ((regs.h.ah & 0x80) && !(regs.h.ah & 0x20) && (regs.h.ah & 0x10) && !(regs.h.ah & 8)) return 1;
    return 0;
}
