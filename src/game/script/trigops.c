/* @modular CODE2 */
#include "c2state.h"
/* Trigger script operations (docs/REFACTOR.md 6.4 step 3.11): the state part of one operation of a trigger script.
   script_run_trigger (trigger.c) keeps the loop, the cell object lookup per operation and what is done for the
   player: the missile launch (it renders), the sound effect and the music, the text page with its mouse wait, the
   story events with their dialogue and the cinematics.  Made in phase 3: no original, no row in the symbol database. */
#include "c2level.h"
#include "c2script.h"
#include "c2story.h"
#include "c2world.h"
#include "world.h"
#include "story.h"
/* cell object (door or similar) as returned by level_find_cell_object, as in trigger.c: kind 1 = door, kind 6 = a
   switchable object; "open" is the open bit */
struct OBJ { unsigned char kind; unsigned char f0 : 2, open : 1, f3 : 3, b6 : 1, b7 : 1; signed char c2; unsigned char p3, p4, p5, c6; };
struct CELL { unsigned short deco : 6, rest : 10; };   /* deco: wall decoration number */
#include "c2rules.h"
#define door_try_toggle ((int (*)(int, int, struct OBJ *))door_try_toggle) /* STANDIN: cast view of the function as this module declared it (reproduces its call code) */

/* Performs the state part of trigger operation op (5 bytes: opcode, row, column, argument, second argument) on the
   cell object obj found at its cell (0: none): open / close / toggle the door or object (a cell without an object:
   "open" opens the secret door fixture there), set the wall decoration of the cell, set / clear / toggle a quest flag,
   set the pending story event, the story event "Irmgarde breaks the wall" (which closes the object when the wall
   breaks).  Returns TRIG_DONE, or the opcode when the rest is the caller's: TRIG_LAUNCH_MISSILE, TRIG_SOUND_EFFECT,
   TRIG_MUSIC, TRIG_SHOW_TEXT, TRIG_STORY (Strahd returns, the possession, or a cinematic, which ends the script), or
   an undefined opcode (nothing is done). */
int script_trigger_op(unsigned char *op, struct OBJ *obj)
{
    int door = 0, saved_open;   /* door: a door is switched through door_try_toggle (its open bit forced to 1 for the call) */
    switch (op[1]) {
    case TRIG_OPEN:
        if (!obj) script_open_door_fixture(op[3], op[2]);
        else if (obj->kind != 1) obj->open = 1;
        else door = obj->c6;
        break;
    case TRIG_CLOSE:
        if (!obj) break;
        if (obj->kind != 1) obj->open = 0;
        else door = !obj->c6;
        break;
    case TRIG_TOGGLE:
        if (!obj) break;
        if (obj->kind == 1) door = 1;
        else if (obj->kind == 6) obj->open ^= 1;
        else obj->f0 ^= 1;
        break;
    case TRIG_SET_DECORATION:
        (*(struct CELL (*)[])&g->level_map)[op[2] * g_level_header.width + op[3]].deco = op[4];
        break;
    case TRIG_STORY:
        if (op[4] != STORY_IRMGARDE_WALL) return TRIG_STORY;
        if (story_irmgarde_breaks_wall() && obj) obj->open = 0;
        break;
    case TRIG_QUEST_SET: quest_flag_set(op[4]); break;
    case TRIG_QUEST_CLEAR: quest_flag_clear(op[4]); break;
    case TRIG_QUEST_TOGGLE: quest_flag_toggle(op[4]); break;
    case TRIG_STORY_EVENT: g_pending_story_event = op[4]; break;
    default: return op[1];
    }
    if (door) {
        saved_open = obj->open;
        obj->open = 1;
        door_try_toggle(op[3], op[2], obj);
        obj->open = saved_open;
    }
    return TRIG_DONE;
}
