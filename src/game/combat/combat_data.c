/* @modular CODE2 */
#include "c2state.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2world.h"
#include "codes.h"
#include "spells.h"
#include "chars.h"
#include "dice.h"
#include "world.h"
#include <stdlib.h>
#include "records.h"
#include <stdio.h>
/* @fragment CODE2:m1c704:6 */

/* Data of these modules: the message formats (the charge counts and the rule tables are g_combat_tables: cmbtable.c). */
P32T(char) g_fmt_loses_level = P32_INIT("%s loses a level.");
P32T(char) g_fmt_monster_misses = P32_INIT("%s swings and misses.");
P32T(char) g_fmt_gains_level = P32_INIT("%s gains a level.");
P32T(char) g_fmt_member_misses = P32_INIT("%s swings at %s and misses.");
