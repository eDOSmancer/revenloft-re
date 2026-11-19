/* @modular CODE1 */
extern unsigned char g_pagestack[10];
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
#define g_vmode_draw_page (g_vmode.draw_page)
#include "codes.h"
#include "keys.h"
#include "pfcodes.h"
#include "rescodes.h"
#define PAGE_STACK_SIZE 10
#include <i86.h>
#include <stdlib.h>
#include "records.h"
/* @fragment CODE1:m184d0:17 */

/* Selects `page` as the draw page, remembering the previous one on a 10-deep stack; "Page Stack Overflow" is fatal. */
extern void sys_fatal(char *), gfx_set_draw_page(int); extern unsigned char g_pagestack_depth, g_pagestack[];
void pagestack_push(unsigned char page) { if (g_pagestack_depth == PAGE_STACK_SIZE) sys_fatal("Page Stack Overflow"); g_pagestack[g_pagestack_depth++] = g_vmode_draw_page; gfx_set_draw_page(page); }
/* @modular CODE2 */
#include "farproc.h"
extern unsigned char g_pagestack[10];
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
/* @fragment CODE2:m3e340:19 */

extern void sys_fatal(char *msg);

/* Selects page as the draw page, remembering the previous one on a 10-deep stack; "Page Stack Overflow" is fatal.
   (The post-increment form of the index compiles like the original under the module's -oa.) */
void pagestack_push(unsigned char page)
{
    if (g_pagestack_depth == 10) sys_fatal("Page Stack Overflow");
    g_pagestack[g_pagestack_depth++] = g_gfx_draw_page;
    gfx_set_draw_page(page);
}
/* @fragment CODE1:m184d0:18 */

/* Returns to the draw page that pagestack_push saved; "Page Stack Underflow" is fatal. */
void pagestack_pop(void) { if (!g_pagestack_depth) sys_fatal("Page Stack Underflow"); g_pagestack_depth--; gfx_set_draw_page(g_pagestack[g_pagestack_depth]); }
/* @fragment CODE2:m3e340:20 */

extern void sys_fatal(char *msg);

/* Returns to the draw page that pagestack_push saved; "Page Stack Underflow" is fatal. */
void pagestack_pop(void)
{
    if (g_pagestack_depth == 0) sys_fatal("Page Stack Underflow");
    g_pagestack_depth--;
    gfx_set_draw_page(g_pagestack[g_pagestack_depth]);
}
