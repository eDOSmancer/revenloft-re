/* @fragment CODE2:m32e40:1 */
/* Uninitialised data of this module. */
unsigned char g_spell_list_tail[6095];
char g_spell_list[33];
/* BSS end */
#include "c2state.h"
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
int g_spellpanel_count[2] = { 0 };
