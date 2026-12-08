/* @fragment CODE2:m32e40:1 */
/* Uninitialised data of this module. */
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
P32T(char) g_spell_msg_casts = P32_INIT("%s CASTS ");
P32T(char) g_spell_msg_fails = P32_INIT("THE INCANTATION FAILS");
P32T(char) g_spell_msg_aborted = P32_INIT("THE SPELL IS ABORTED");
int g_spellpanel_count[2] = { 0 };
