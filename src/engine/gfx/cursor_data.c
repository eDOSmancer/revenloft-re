/* @fragment CODE1:m150c0:1 */
/* Uninitialised data of this module. */
struct MSAVE g_cursor_save;   /* 0x373ee: the page the cursor is drawn on and what was under it, per page */
short g_cursor_draw_depth;
short g_cursor_drawn_buttons;
short g_cursor_drawn_y;
short g_cursor_drawn_x;
struct MCUR g_cursor;
struct CSAVE g_cursor_clip_save;
char g_chargen_msg[56];
/* BSS end */
/* @modular CODE1 */
#include "c1chgen.h"
#include "c1cursor.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
#include "pfcodes.h"
#include "vmode.h"
#include <i86.h>
/* @fragment CODE1:m150c0:7 */

/* Set while a page flip or copy redraws the cursor; the mouse handler then skips its redraw. */
int g_cursor_busy = 0;
