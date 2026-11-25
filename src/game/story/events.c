/* @modular CODE2 */
#include "c2state.h"
#include "c2lib.h"
#include "bssalign.h"
#include "records.h"
#include "codes.h"
#include "c2clock.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2front.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2res.h"
#include "c2save.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
#include "c2rules.h"
/* @fragment CODE2:m2c0c0:3 */

#include <stdlib.h>

/* Sets quest flag i (bit i of the 256-bit set). */
void quest_flag_set(int i) { g->quest_flags[i / 32] |= 1 << (i % 32); }

/* quest_flag_clear, quest_flag_test: bit clear / test in g_quest_flags */
/* Clears quest flag i. */
void quest_flag_clear(int i) { g->quest_flags[i / 32] &= ~(1 << (i % 32)); }

/* Toggles quest flag i. */
void quest_flag_toggle(int i) { g->quest_flags[i / 32] ^= 1 << (i % 32); }


/* Returns 1 if quest flag i is set, else 0. */
int quest_flag_test(int i) { return (g->quest_flags[i / 32] & (1 << (i % 32))) >> (i % 32); }
/* @modular CODE2 */
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
#include "chars.h"
#define M000718e0_iO ((char *)&g->party)
void hud_party_say(int member, int string_no);
#undef M000718e0_iO
#include "chars.h"
int party_random_able_member(void);
#include "records.h"
#define M000718e0_iO ((struct party_member *)&g->party)
int party_find_by_condition(int condition);
/* @fragment CODE2:m2c0c0:9 */

#undef M000718e0_iO
 
/* Unless one-shot flag f+0x80 is set: says the first of up to four (condition, string) lines whose condition
   is met (33 = any member), then sets the flag. */
void story_party_remark(int once_flag, int cond1, int line1, int cond2, int line2, int cond3, int line3, int cond4, int line4)
{
    int found, string_no;
    if (once_flag != -1) once_flag += 0x80;
    if (once_flag == -1 || !quest_flag_test(once_flag)) {
        string_no = line1 + 0x292;
        if (cond1 == 0x21) hud_party_say(party_random_able_member(), string_no);
        else if ((found = party_find_by_condition(cond1)) != -1) hud_party_say(found, string_no);
        else {
            string_no = line2 + 0x292;
            if (cond2 == 0x21) hud_party_say(party_random_able_member(), string_no);
            else if ((found = party_find_by_condition(cond2)) != -1) hud_party_say(found, string_no);
            else {
                string_no = line3 + 0x292;
                if (cond3 == 0x21) hud_party_say(party_random_able_member(), string_no);
                else if ((found = party_find_by_condition(cond3)) != -1) hud_party_say(found, string_no);
                else {
                    string_no = line4 + 0x292;
                    if (cond4 == 0x21) hud_party_say(party_random_able_member(), string_no);
                    else if ((found = party_find_by_condition(cond4)) != -1) hud_party_say(found, string_no);
                }
            }
        }
    }
    if (once_flag != -1) g->quest_flags[once_flag / 32] |= 1 << once_flag % 32;
}




#define RND(n) ((unsigned)(rng_next() * (n)) >> 15)
/* Handles the pending story event id (g_pending_story_event): the party comments on the place, quest flags are set and
   visions triggered.  Lane 4.U3: what happens is decided by the rule story_event_plan (below), which returns the steps in
   their order; this function plays them - the remarks (story_party_remark: the speaker is looked for when the remark is
   made), the line of a member, the elf vision, a one-shot flag set after its remark - and clears the event. */
void story_event_dispatch(void)
{
    struct story_step steps[STORY_STEPS];
    struct story_step *step;
    int n;
    n = story_event_plan(g_pending_story_event, steps);
    for (step = steps; step < steps + n; step++) {
        switch (step->kind) {
        case STORY_REMARK:
            story_party_remark(step->arg[0], step->arg[1], step->arg[2], step->arg[3], step->arg[4], step->arg[5], step->arg[6], step->arg[7], step->arg[8]);
            break;
        case STORY_REMARK_RELICS: story_party_remark(-1, 33, story_relics_line(), -1, -1, -1, -1, -1, -1); break;
        case STORY_SAY: hud_party_say(step->arg[0], step->arg[1]); break;
        case STORY_VISION: party_elf_vision(); break;
        case STORY_FLAG: quest_flag_set(step->arg[0]); break;
        }
    }
    g_pending_story_event = 0;
}
/* @modular CODE2 */
/* story_event_plan: the rule part of story_event_dispatch (lane 4.U3): for story event `event`, test the quest flags,
   the party's items and members and roll the random lines as the dispatch did, set the flags that are set before
   anything is said, and write the steps the caller plays in this order into steps[] (at most STORY_STEPS): a remark
   with its nine arguments, the relics remark of event 47 (its line decided when it is made), the line of a member,
   the elf vision, a flag set after a remark.  Returns the number of steps.  Draws, says and waits for nothing.
   Made in phase 4: no original, no row in the symbol database. */
static void story_step_remark(struct story_step *step, int once_flag, int cond1, int line1, int cond2, int line2, int cond3, int line3, int cond4, int line4)
{
    step->kind = STORY_REMARK;
    step->arg[0] = once_flag; step->arg[1] = cond1; step->arg[2] = line1; step->arg[3] = cond2; step->arg[4] = line2;
    step->arg[5] = cond3; step->arg[6] = line3; step->arg[7] = cond4; step->arg[8] = line4;
}
#define REMARK(f, c1, l1, c2, l2, c3, l3, c4, l4) story_step_remark(&steps[n++], f, c1, l1, c2, l2, c3, l3, c4, l4)
#define SAY(member, string_no) (steps[n].kind = STORY_SAY, steps[n].arg[0] = (member), steps[n++].arg[1] = (string_no))
#define FLAG(i) (steps[n].kind = STORY_FLAG, steps[n++].arg[0] = (i))
int story_event_plan(int event, struct story_step *steps)
{
    int n = 0;
    switch (event) {
    case 9999:
        REMARK(0, 26, 0, 19, 1, 33, 2, -1, -1);
        break;
    case 1:
        REMARK(1, 29, 3, 0, 4, 28, 5, 33, 6);
        break;
    case 4:
        if (!quest_flag_test(0x84)) {
            REMARK(4, 33, 8, -1, -1, -1, -1, -1, -1);
            REMARK(-1, 33, 9, -1, -1, -1, -1, -1, -1);
        }
        break;
    case 5:
        REMARK(5, 30, 10, 33, 11, -1, -1, -1, -1);
        break;
    case 7:
        REMARK(-1, 8, 15, 25, 16, 33, 17, -1, -1);
        break;
    case 8:
        REMARK(8, 26, 18, 19, 19, -1, -1, -1, -1);
        break;
    case 9:
        REMARK(9, 33, 20, -1, -1, -1, -1, -1, -1);
        break;
    case 10:
        if (quest_flag_test(0x4b)) REMARK(10, 26, 21, -1, -1, -1, -1, -1, -1);
        FLAG(0x8a);              /* after the remark: its one-shot flag */
        break;
    case 12:
        REMARK(12, 27, 26, 0, 26, -1, -1, -1, -1);
        break;
    case 13:
        REMARK(13, 29, 27, -1, -1, -1, -1, -1, -1);
        break;
    case 14:
        REMARK(14, 29, 28, 27, 28, 33, 29, -1, -1);
        break;
    case 15:
        REMARK(15, 10, 30, -1, -1, -1, -1, -1, -1);
        break;
    case 16:
        REMARK(16, 27, 31, 0, 31, 26, 33, 33, 32);
        REMARK(17, 28, 34, 19, 35, 21, 36, -1, -1);
        break;
    case 17:
    case 18:
        if (!quest_flag_test(0x92)) {
            REMARK(18, 33, 37, -1, -1, -1, -1, -1, -1);
            if (event != 0x12) REMARK(-1, 33, 38, -1, -1, -1, -1, -1, -1);
        }
        break;
    case 19:
        REMARK(19, 21, 39, 33, 40, -1, -1, -1, -1);
        break;
    case 20:
        quest_flag_set(0x55);
        if (quest_flag_test(0x4c) == 1) {
            if (!quest_flag_test(0x30)) REMARK(20, 33, 41, -1, -1, -1, -1, -1, -1);
        }
        break;
    case 21:
        if (quest_flag_test(0x49)) REMARK(-1, 33, 43, -1, -1, -1, -1, -1, -1);
        else REMARK(-1, 33, 42, -1, -1, -1, -1, -1, -1);
        break;
    case 22:
        REMARK(-1, 33, 44, -1, -1, -1, -1, -1, -1);
        break;
    case 23:
        REMARK(23, 33, 45, -1, -1, -1, -1, -1, -1);
        break;
    case 24:
        REMARK(24, 33, 46, -1, -1, -1, -1, -1, -1);
        break;
    case 25:
        REMARK(-1, 33, 47, -1, -1, -1, -1, -1, -1);
        break;
    case 26:
        REMARK(-1, 33, 48, -1, -1, -1, -1, -1, -1);
        break;
    case 28:
        if (quest_flag_test(0x4b)) REMARK(28, 33, 54, -1, -1, -1, -1, -1, -1);
        FLAG(0x9c);              /* after the remark: its one-shot flag */
        break;
    case 29:
        REMARK(29, 33, 55, -1, -1, -1, -1, -1, -1);
        break;
    case 32:
        steps[n++].kind = STORY_VISION;
        break;
    case 36:
        REMARK(36, 25, 63, -1, -1, -1, -1, -1, -1);
        break;
    case 37:
        REMARK(37, 29, 64, -1, -1, -1, -1, -1, -1);
        break;
    case 38:
        REMARK(38, 33, 65, -1, -1, -1, -1, -1, -1);
        break;
    case 39:
        REMARK(39, 33, 66, -1, -1, -1, -1, -1, -1);
        break;
    case 41:
        if (quest_flag_test(0x4d) == 1) REMARK(41, 33, 68, -1, -1, -1, -1, -1, -1);
        else REMARK(41, 33, 69, -1, -1, -1, -1, -1, -1);
        break;
    case 42:
        REMARK(42, 33, 70, -1, -1, -1, -1, -1, -1);
        break;
    case 43:
        REMARK(43, 34, 71, -1, -1, -1, -1, -1, -1);
        break;
    case 44:
        if (!quest_flag_test(0xac) && (party_find_by_condition(0x1b) != -1 || party_find_by_condition(0) != -1)) {
            REMARK(44, 27, 72, 0, 72, -1, -1, -1, -1);
            REMARK(-1, 33, 73, -1, -1, -1, -1, -1, -1);
        }
        break;
    case 45:
        REMARK(45, 33, 74, -1, -1, -1, -1, -1, -1);
        REMARK(-1, 33, 75, -1, -1, -1, -1, -1, -1);
        break;
    case 46:
        if (!quest_flag_test(0x3e)) {
            if (quest_flag_test(0x4e) == 1) REMARK(-1, 33, 76, -1, -1, -1, -1, -1, -1);
            else REMARK(-1, 33, 141, -1, -1, -1, -1, -1, -1);
        }
        break;
    case 47:
        if (!quest_flag_test(0xaf)) {
            REMARK(47, 33, 78, -1, -1, -1, -1, -1, -1);
            steps[n++].kind = STORY_REMARK_RELICS;   /* the relics are looked for after the first remark */
        }
        break;
    case 48:
        REMARK(48, 33, 81, -1, -1, -1, -1, -1, -1);
        break;
    case 49:
        REMARK(49, 33, 82, -1, -1, -1, -1, -1, -1);
        break;
    case 50:
        REMARK(50, 21, 83, -1, -1, -1, -1, -1, -1);
        break;
    case 51:
        SAY(party_find_npc("IRMGARDE"), 0x2e6);
        break;
    case 52:
        REMARK(52, 10, 85, -1, -1, -1, -1, -1, -1);
        break;
    case 53:
        REMARK(-1, 33, 86, -1, -1, -1, -1, -1, -1);
        break;
    case 54:
        REMARK(54, 27, 87, 25, 87, 26, 87, -1, -1);
        break;
    case 55:
        REMARK(55, 19, 88, -1, -1, -1, -1, -1, -1);
        break;
    case 56:
        if (quest_flag_test(0x2b) == 1 && !quest_flag_test(0x4a)) REMARK(56, 33, 89, -1, -1, -1, -1, -1, -1);
        else if (quest_flag_test(0x4a) == 1) REMARK(56, 33, 90, -1, -1, -1, -1, -1, -1);
        FLAG(0xb8);              /* after the remark: its one-shot flag */
        break;
    case 57:
        REMARK(57, 19, 91, -1, -1, -1, -1, -1, -1);
        break;
    case 58:
        REMARK(58, 33, 92, -1, -1, -1, -1, -1, -1);
        break;
    case 59:
        if (quest_flag_test(0x38)) REMARK(59, 33, 93, -1, -1, -1, -1, -1, -1);
        break;
    case 60:
        if (quest_flag_test(0x4a) == 1) REMARK(60, 33, 95, -1, -1, -1, -1, -1, -1);
        else REMARK(60, 30, 94, -1, -1, -1, -1, -1, -1);
        break;
    case 61:
        if (quest_flag_test(0xbd)) break;
        REMARK(61, 33, 96, -1, -1, -1, -1, -1, -1);
    case 104:
        REMARK(-1, 33, 137, -1, -1, -1, -1, -1, -1);
        break;
    case 62:
        REMARK(-1, 33, 97, -1, -1, -1, -1, -1, -1);
        break;
    case 63:
        REMARK(-1, 30, 98, 33, 98, -1, -1, -1, -1);
        break;
    case 64:
        REMARK(-1, 30, 99, 33, 99, -1, -1, -1, -1);
        break;
    case 65:
        REMARK(-1, 30, 100, 33, 100, -1, -1, -1, -1);
        break;
    case 66:
        REMARK(66, 33, 101, -1, -1, -1, -1, -1, -1);
        break;
    case 67:
        REMARK(67, 33, 102, -1, -1, -1, -1, -1, -1);
        break;
    case 68:
        REMARK(68, 33, 103, -1, -1, -1, -1, -1, -1);
        break;
    case 69:
        REMARK(69, 33, 103, -1, -1, -1, -1, -1, -1);
        break;
    case 70:
        REMARK(70, 33, 103, -1, -1, -1, -1, -1, -1);
        break;
    case 71:
        REMARK(71, 33, 103, -1, -1, -1, -1, -1, -1);
        break;
    case 72:
        REMARK(72, 33, 103, -1, -1, -1, -1, -1, -1);
        break;
    case 73:
        REMARK(-1, 33, 104, -1, -1, -1, -1, -1, -1);
        break;
    case 74:
        if (quest_flag_test(0x9) == 1) {
            quest_flag_set(0xca);
            break;
        }
        if (quest_flag_test(0x50) == 1) REMARK(74, 33, 107, -1, -1, -1, -1, -1, -1);
        else REMARK(74, 33, 106, -1, -1, -1, -1, -1, -1);
        break;
    case 75:
        REMARK(75, 33, 108, -1, -1, -1, -1, -1, -1);
        break;
    case 76:
        REMARK(76, 27, 109, 19, 110, 33, RND(2) + 0x6f, -1, -1);
        break;
    case 77:
        if (quest_flag_test(0x17) == 1) REMARK(77, 27, 113, 0, 113, 33, 114, -1, -1);
        break;
    case 78:
        REMARK(78, 33, 115, -1, -1, -1, -1, -1, -1);
        break;
    case 79:
        if (party_has_item(0x72)) {
            quest_flag_set(0xcf);
            break;
        }
        REMARK(79, 33, 116, -1, -1, -1, -1, -1, -1);
        break;
    case 80:
        if (party_has_item(0x72)) REMARK(80, 33, 117, -1, -1, -1, -1, -1, -1);
        break;
    case 81:
        if (!quest_flag_test(0xd1)) REMARK(-1, 33, 118, -1, -1, -1, -1, -1, -1);
        break;
    case 84:
        if (!quest_flag_test(0x28)) REMARK(84, 33, 124, -1, -1, -1, -1, -1, -1);
        break;
    case 85:
        REMARK(85, 33, 125, -1, -1, -1, -1, -1, -1);
        break;
    case 86:
        REMARK(86, 33, 126, -1, -1, -1, -1, -1, -1);
        break;
    case 87:
        REMARK(87, 33, 127, -1, -1, -1, -1, -1, -1);
        break;
    case 88:
        REMARK(88, 33, 128, -1, -1, -1, -1, -1, -1);
        break;
    case 89:
        REMARK(89, 33, 129, -1, -1, -1, -1, -1, -1);
        break;
    case 90:
        REMARK(90, 33, 130, -1, -1, -1, -1, -1, -1);
        break;
    case 91:
        REMARK(91, 33, 131, -1, -1, -1, -1, -1, -1);
        break;
    case 92:
        REMARK(92, 33, 132, -1, -1, -1, -1, -1, -1);
        break;
    case 93:
        REMARK(93, 33, 133, -1, -1, -1, -1, -1, -1);
        break;
    case 95:
        REMARK(-1, 33, 135, -1, -1, -1, -1, -1, -1);
        break;
    case 96:
        REMARK(96, 19, 110, 33, RND(2) + 0x6f, -1, -1, -1, -1);
        break;
    case 97:
        REMARK(97, 33, RND(2) + 0x6f, -1, -1, -1, -1, -1, -1);
        break;
    case 98:
        REMARK(98, 33, RND(2) + 0x6f, -1, -1, -1, -1, -1, -1);
        break;
    case 99:
        break;
    case 100:
        REMARK(100, 33, 22, -1, -1, -1, -1, -1, -1);
        break;
    case 101:
        REMARK(101, 33, 23, -1, -1, -1, -1, -1, -1);
        break;
    case 102:
        REMARK(102, 33, 24, -1, -1, -1, -1, -1, -1);
        break;
    case 103:
        REMARK(103, 33, 25, -1, -1, -1, -1, -1, -1);
        break;
    case 105:
        REMARK(-1, 33, 143, -1, -1, -1, -1, -1, -1);
        break;
    case 106:
        REMARK(-1, 33, 144, -1, -1, -1, -1, -1, -1);
        break;
    case 107:
        REMARK(107, 33, 145, -1, -1, -1, -1, -1, -1);
        break;
    }
    return n;
}
#undef REMARK
#undef SAY
#undef FLAG

/* story_relics_line: the line of the second remark of event 47: 79 when the party holds the five relics (0x74, 0x5c,
   0x76, 0x8b, 0x77; looked for in this order up to the first missing one), else 80 (lane 4.U3). */
int story_relics_line(void)
{
    if (party_has_item(0x74) && party_has_item(0x5c) && party_has_item(0x76) && party_has_item(0x8b) && party_has_item(0x77)) return 79;
    return 80;
}
