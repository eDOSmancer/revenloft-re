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
extern int g_spellpanel_member[], g_spellpanel_count[], g_spellpanel_busy_until[], g_res_base_hud;
extern unsigned char g_status_tint_0_2[], g_status_tint_3[], g_spell_list_tail[6095]; extern char g_spell_list[33];
#define g_spellpanel_open ((unsigned char *)&g_spellpanel_open) /* STANDIN: view, the open flags of the two spell panels as an array (g_spellpanel_open_1 follows) */
#define g_spell_list ((struct spell_line_view (*)[SPELLPANEL_LINES])g_spell_list)
extern int g_spellpanel_count[];
struct spell_line_view { char name[0x1e]; unsigned char level, slot, member, kind; };
#undef g_spell_list
#include "chars.h"
extern unsigned char g_portrait_dirty[], g_portrait_dirty_1[]; extern int g_spellpanel_member[], g_spellpanel_busy_until[];
#include <string.h>
#include <stdio.h>
#include "records.h"
#define g_spell_list ((struct spellpanel_line (*)[SPELLPANEL_LINES])g_spell_list)
extern int g_spellpanel_member[], g_spellpanel_count[], g_spellpanel_busy_until[];
#undef g_spell_list
#include "chars.h"
#include "world.h"
extern unsigned char g_portrait_dirty[];
#include "world.h"
/* @fragment CODE2:m32e40:3 */

/* Module data (spell panel state and messages). */
char *g_spell_msg_casts = "%s CASTS ";
char *g_spell_msg_fails = "THE INCANTATION FAILS";
char *g_spell_msg_aborted = "THE SPELL IS ABORTED";
int g_spellpanel_member[1] = { 0 };
int g_spellpanel_member_1 = 0;   /* type from another module's declaration */
int g_spellpanel_count[2] = { 0 };
int g_spellpanel_busy_until[1] = { 0 };
unsigned g_spellpanel_busy_until_1 = 0;   /* type from another module's declaration */
