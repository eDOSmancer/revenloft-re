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
char *g_fmt_loses_level = "%s loses a level.";
char *g_fmt_monster_misses = "%s swings and misses.";
char *g_fmt_gains_level = "%s gains a level.";
char *g_fmt_member_misses = "%s swings at %s and misses.";
/* which party member (0 left front, 1 right front, 4..7: random choices, 5 = front pair) a monster attacks by relative direction */
unsigned char g_monster_target_by_dir[10] = { 5, 0, 5, 0, 5, 1, 5, 1 };
