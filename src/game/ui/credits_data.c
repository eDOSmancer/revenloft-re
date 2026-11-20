/* @fragment CODE2:m1ea90:1 */
#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
void *g_credits_lines[17];
/* BSS end */
/* @modular CODE2 */
#include "c2eng.h"
#include "c2front.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2svc.h"
#include "c2snd.h"
extern void *g_credits_lines[17];
extern void eng_mem_free(void *); extern void *g_credits_lines[17];
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern char *g_credits_lines[17];
extern char *g_credits_lines[17]; extern unsigned char g_credits_underline[];
#include "snd.h"
extern int g_draw_page, g_res_base_hud, g_snd_base_ui; extern unsigned char g_palette[]; extern void *g_credits_lines[17];
/* @fragment CODE2:m1ea90:3 */

/* Per credits line (192 lines): 1 = draw an underline below it (headings). */
unsigned char g_credits_underline[192] = {
    1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0,
    0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 1,
    0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 1,
    0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0,
    0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0,
    0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0,
    1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 1, 0,
    0, 0, 1, 0, 0, 0, 0, 1
};
