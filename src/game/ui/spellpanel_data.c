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
#include "spells.h"
#include "chars.h"
#include "world.h"
#include <string.h>
#include <stdio.h>
#include "records.h"
/* @fragment CODE2:m32e40:3 */

/* Module data (spell panel state and messages). */
char *g_spell_msg_casts = "%s CASTS ";
char *g_spell_msg_fails = "THE INCANTATION FAILS";
char *g_spell_msg_aborted = "THE SPELL IS ABORTED";
int g_spellpanel_member = 0;
int g_spellpanel_member_1 = 0;   /* type from another module's declaration */
int g_spellpanel_count[2] = { 0 };
unsigned g_spellpanel_busy_until = 0;
unsigned g_spellpanel_busy_until_1 = 0;   /* type from another module's declaration */
