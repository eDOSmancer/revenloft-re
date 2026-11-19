/* @modular CODE1 */
#include "c1eng.h"
#include "c1gfx.h"
#include "c1pf.h"
extern void pal_copy(unsigned char *, int, unsigned char *, int, int), pal_blend_toward(unsigned char *, int, int, int, int, unsigned char *), gfx_set_palette(unsigned char *), sys_quit_disable(void); extern unsigned char g_pal_work[];
extern void pal_copy(unsigned char *, int, unsigned char *, int, int), pal_blend_toward(unsigned char *, int, int, int, int, unsigned char *), gfx_set_palette(unsigned char *), sys_quit_enable(void); extern unsigned char g_pal_work[];
void pal_copy(unsigned char *dst, int dst_first, unsigned char *src, int src_first, int count);
extern void gfx_set_palette(unsigned char *), sys_quit_disable(void); extern unsigned char g_pal_work[];
/* @fragment CODE1:m1be70:11 */

/* Working copy of the palette used by the fades. */
unsigned char g_pal_work[768] = { 0 };
/* @modular CODE2 */
#include "farproc.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2pf.h"
#include <string.h>
extern unsigned char g_pal_work[];
int pal_open_file(const char *name);
#define pal_open_file ((int (*)(int))pal_open_file)
/* @fragment CODE2:m42150:11 */

#undef pal_open_file

unsigned char g_pal_work[768] = { 0 };
