/* @fragment CODE2:m32e40:1 */
#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
unsigned char g_spell_list_tail[6095];
char g_spell_list[33];
/* BSS end */
/* @modular CODE2 */
#include "codes.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2party.h"
#include "c2spbook.h"
#include "c2world.h"
#define SPELLPANEL_LINES      90
#include "spells.h"
#include "chars.h"
#include "world.h"
#include "chars.h"
 extern unsigned char g_status_tint_0_2[]; extern int g_res_base_hud, g_palette_set;
extern int g_res_base_hud;
#define g_spellpanel_busy_until ((int *)&g_spellpanel_busy_until) /* STANDIN: view, the busy ticks of the two spell panels (g_spellpanel_busy_until_1 follows) as an int array */
#define g_spellpanel_member ((int *)&g_spellpanel_member) /* STANDIN: view, the members of the two spell panels (g_spellpanel_member_1 follows) as an array */
extern unsigned char g_status_tint_0_2[], g_status_tint_3[], g_spell_list_tail[6095]; extern char g_spell_list[33];
#define g_spellpanel_open ((unsigned char *)&g_spellpanel_open) /* STANDIN: view, the open flags of the two spell panels as an array (g_spellpanel_open_1 follows) */
#define g_spell_list ((struct spell_line_view (*)[SPELLPANEL_LINES])g_spell_list)
struct spell_line_view { char name[0x1e]; unsigned char level, slot, member, kind; };
#undef g_spell_list
#include "chars.h"
#define g_portrait_dirty ((unsigned char *)&g_portrait_dirty) /* STANDIN: view, the four portrait-redraw flags (g_portrait_dirty_1.._3 follow) as an array */
#define g_portrait_dirty_1 ((unsigned char *)&g_portrait_dirty_1) /* STANDIN: view, the redraw flags of portraits 1..3 as an array */
#include <string.h>
#include <stdio.h>
#include "records.h"
#define g_spell_list ((struct spellpanel_line (*)[SPELLPANEL_LINES])g_spell_list)
#undef g_spell_list
#include "chars.h"
#include "world.h"
#include "world.h"
/* @fragment CODE2:m32e40:3 */

/* Module data (spell panel state and messages). */
char *g_spell_msg_casts = "%s CASTS ";
char *g_spell_msg_fails = "THE INCANTATION FAILS";
char *g_spell_msg_aborted = "THE SPELL IS ABORTED";
#undef g_spellpanel_member
#undef g_spellpanel_busy_until
int g_spellpanel_member = 0;
int g_spellpanel_member_1 = 0;   /* type from another module's declaration */
int g_spellpanel_count[2] = { 0 };
unsigned g_spellpanel_busy_until = 0;
unsigned g_spellpanel_busy_until_1 = 0;   /* type from another module's declaration */
