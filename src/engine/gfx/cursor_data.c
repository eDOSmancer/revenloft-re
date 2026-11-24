/* @fragment CODE1:m150c0:1 */
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
struct MSAVE g_cursor_save;   /* 0x373ee: the page the cursor is drawn on and what was under it, per page */
short g_cursor_draw_depth;
short g_cursor_drawn_buttons;
short g_cursor_drawn_y;
short g_cursor_drawn_x;
struct MCUR g_cursor;
struct SREGS g_mouse_sregs;
union REGS g_mouse_regs_in;
union REGS g_mouse_regs_out;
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
