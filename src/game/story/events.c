/* @modular CODE2 */
#include "c2state.h"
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
int rng_next(void);
int rng_next(void);
#include "chars.h"
#define M000718e0_iO ((char *)&g->party)
void hud_party_say(int member, int string_no);
#undef M000718e0_iO
#include "chars.h"
int rng_next(void);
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
/* Handles the pending story event id (g_pending_story_event): a big switch that makes the party comment on the place,
   sets quest flags and triggers visions. */
void story_event_dispatch(void)
{
    switch (g_pending_story_event) {
    case 9999:
        story_party_remark(0, 26, 0, 19, 1, 33, 2, -1, -1);
        break;
    case 1:
        story_party_remark(1, 29, 3, 0, 4, 28, 5, 33, 6);
        break;
    case 4:
        if (!quest_flag_test(0x84)) {
            story_party_remark(4, 33, 8, -1, -1, -1, -1, -1, -1);
            story_party_remark(-1, 33, 9, -1, -1, -1, -1, -1, -1);
        }
        break;
    case 5:
        story_party_remark(5, 30, 10, 33, 11, -1, -1, -1, -1);
        break;
    case 7:
        story_party_remark(-1, 8, 15, 25, 16, 33, 17, -1, -1);
        break;
    case 8:
        story_party_remark(8, 26, 18, 19, 19, -1, -1, -1, -1);
        break;
    case 9:
        story_party_remark(9, 33, 20, -1, -1, -1, -1, -1, -1);
        break;
    case 10:
        if (quest_flag_test(0x4b)) story_party_remark(10, 26, 21, -1, -1, -1, -1, -1, -1);
        quest_flag_set(0x8a);
        break;
    case 12:
        story_party_remark(12, 27, 26, 0, 26, -1, -1, -1, -1);
        break;
    case 13:
        story_party_remark(13, 29, 27, -1, -1, -1, -1, -1, -1);
        break;
    case 14:
        story_party_remark(14, 29, 28, 27, 28, 33, 29, -1, -1);
        break;
    case 15:
        story_party_remark(15, 10, 30, -1, -1, -1, -1, -1, -1);
        break;
    case 16:
        story_party_remark(16, 27, 31, 0, 31, 26, 33, 33, 32);
        story_party_remark(17, 28, 34, 19, 35, 21, 36, -1, -1);
        break;
    case 17:
    case 18:
        if (!quest_flag_test(0x92)) {
            story_party_remark(18, 33, 37, -1, -1, -1, -1, -1, -1);
            if (g_pending_story_event != 0x12) story_party_remark(-1, 33, 38, -1, -1, -1, -1, -1, -1);
        }
        break;
    case 19:
        story_party_remark(19, 21, 39, 33, 40, -1, -1, -1, -1);
        break;
    case 20:
        quest_flag_set(0x55);
        if (quest_flag_test(0x4c) == 1) {
            if (!quest_flag_test(0x30)) story_party_remark(20, 33, 41, -1, -1, -1, -1, -1, -1);
        }
        break;
    case 21:
        if (quest_flag_test(0x49)) story_party_remark(-1, 33, 43, -1, -1, -1, -1, -1, -1);
        else story_party_remark(-1, 33, 42, -1, -1, -1, -1, -1, -1);
        break;
    case 22:
        story_party_remark(-1, 33, 44, -1, -1, -1, -1, -1, -1);
        break;
    case 23:
        story_party_remark(23, 33, 45, -1, -1, -1, -1, -1, -1);
        break;
    case 24:
        story_party_remark(24, 33, 46, -1, -1, -1, -1, -1, -1);
        break;
    case 25:
        story_party_remark(-1, 33, 47, -1, -1, -1, -1, -1, -1);
        break;
    case 26:
        story_party_remark(-1, 33, 48, -1, -1, -1, -1, -1, -1);
        break;
    case 28:
        if (quest_flag_test(0x4b)) story_party_remark(28, 33, 54, -1, -1, -1, -1, -1, -1);
        quest_flag_set(0x9c);
        break;
    case 29:
        story_party_remark(29, 33, 55, -1, -1, -1, -1, -1, -1);
        break;
    case 32:
        party_elf_vision();
        break;
    case 36:
        story_party_remark(36, 25, 63, -1, -1, -1, -1, -1, -1);
        break;
    case 37:
        story_party_remark(37, 29, 64, -1, -1, -1, -1, -1, -1);
        break;
    case 38:
        story_party_remark(38, 33, 65, -1, -1, -1, -1, -1, -1);
        break;
    case 39:
        story_party_remark(39, 33, 66, -1, -1, -1, -1, -1, -1);
        break;
    case 41:
        if (quest_flag_test(0x4d) == 1) story_party_remark(41, 33, 68, -1, -1, -1, -1, -1, -1);
        else story_party_remark(41, 33, 69, -1, -1, -1, -1, -1, -1);
        break;
    case 42:
        story_party_remark(42, 33, 70, -1, -1, -1, -1, -1, -1);
        break;
    case 43:
        story_party_remark(43, 34, 71, -1, -1, -1, -1, -1, -1);
        break;
    case 44:
        if (!quest_flag_test(0xac) && (party_find_by_condition(0x1b) != -1 || party_find_by_condition(0) != -1)) {
            story_party_remark(44, 27, 72, 0, 72, -1, -1, -1, -1);
            story_party_remark(-1, 33, 73, -1, -1, -1, -1, -1, -1);
        }
        break;
    case 45:
        story_party_remark(45, 33, 74, -1, -1, -1, -1, -1, -1);
        story_party_remark(-1, 33, 75, -1, -1, -1, -1, -1, -1);
        break;
    case 46:
        if (!quest_flag_test(0x3e)) {
            if (quest_flag_test(0x4e) == 1) story_party_remark(-1, 33, 76, -1, -1, -1, -1, -1, -1);
            else story_party_remark(-1, 33, 141, -1, -1, -1, -1, -1, -1);
        }
        break;
    case 47:
        if (!quest_flag_test(0xaf)) {
            story_party_remark(47, 33, 78, -1, -1, -1, -1, -1, -1);
            if (party_has_item(0x74) && party_has_item(0x5c) && party_has_item(0x76) && party_has_item(0x8b) && party_has_item(0x77)) story_party_remark(-1, 33, 79, -1, -1, -1, -1, -1, -1);
            else story_party_remark(-1, 33, 80, -1, -1, -1, -1, -1, -1);
        }
        break;
    case 48:
        story_party_remark(48, 33, 81, -1, -1, -1, -1, -1, -1);
        break;
    case 49:
        story_party_remark(49, 33, 82, -1, -1, -1, -1, -1, -1);
        break;
    case 50:
        story_party_remark(50, 21, 83, -1, -1, -1, -1, -1, -1);
        break;
    case 51:
        hud_party_say(party_find_npc("IRMGARDE"), 0x2e6);
        break;
    case 52:
        story_party_remark(52, 10, 85, -1, -1, -1, -1, -1, -1);
        break;
    case 53:
        story_party_remark(-1, 33, 86, -1, -1, -1, -1, -1, -1);
        break;
    case 54:
        story_party_remark(54, 27, 87, 25, 87, 26, 87, -1, -1);
        break;
    case 55:
        story_party_remark(55, 19, 88, -1, -1, -1, -1, -1, -1);
        break;
    case 56:
        if (quest_flag_test(0x2b) == 1 && !quest_flag_test(0x4a)) story_party_remark(56, 33, 89, -1, -1, -1, -1, -1, -1);
        else if (quest_flag_test(0x4a) == 1) story_party_remark(56, 33, 90, -1, -1, -1, -1, -1, -1);
        quest_flag_set(0xb8);
        break;
    case 57:
        story_party_remark(57, 19, 91, -1, -1, -1, -1, -1, -1);
        break;
    case 58:
        story_party_remark(58, 33, 92, -1, -1, -1, -1, -1, -1);
        break;
    case 59:
        if (quest_flag_test(0x38)) story_party_remark(59, 33, 93, -1, -1, -1, -1, -1, -1);
        break;
    case 60:
        if (quest_flag_test(0x4a) == 1) story_party_remark(60, 33, 95, -1, -1, -1, -1, -1, -1);
        else story_party_remark(60, 30, 94, -1, -1, -1, -1, -1, -1);
        break;
    case 61:
        if (quest_flag_test(0xbd)) break;
        story_party_remark(61, 33, 96, -1, -1, -1, -1, -1, -1);
    case 104:
        story_party_remark(-1, 33, 137, -1, -1, -1, -1, -1, -1);
        break;
    case 62:
        story_party_remark(-1, 33, 97, -1, -1, -1, -1, -1, -1);
        break;
    case 63:
        story_party_remark(-1, 30, 98, 33, 98, -1, -1, -1, -1);
        break;
    case 64:
        story_party_remark(-1, 30, 99, 33, 99, -1, -1, -1, -1);
        break;
    case 65:
        story_party_remark(-1, 30, 100, 33, 100, -1, -1, -1, -1);
        break;
    case 66:
        story_party_remark(66, 33, 101, -1, -1, -1, -1, -1, -1);
        break;
    case 67:
        story_party_remark(67, 33, 102, -1, -1, -1, -1, -1, -1);
        break;
    case 68:
        story_party_remark(68, 33, 103, -1, -1, -1, -1, -1, -1);
        break;
    case 69:
        story_party_remark(69, 33, 103, -1, -1, -1, -1, -1, -1);
        break;
    case 70:
        story_party_remark(70, 33, 103, -1, -1, -1, -1, -1, -1);
        break;
    case 71:
        story_party_remark(71, 33, 103, -1, -1, -1, -1, -1, -1);
        break;
    case 72:
        story_party_remark(72, 33, 103, -1, -1, -1, -1, -1, -1);
        break;
    case 73:
        story_party_remark(-1, 33, 104, -1, -1, -1, -1, -1, -1);
        break;
    case 74:
        if (quest_flag_test(0x9) == 1) {
            quest_flag_set(0xca);
            break;
        }
        if (quest_flag_test(0x50) == 1) story_party_remark(74, 33, 107, -1, -1, -1, -1, -1, -1);
        else story_party_remark(74, 33, 106, -1, -1, -1, -1, -1, -1);
        break;
    case 75:
        story_party_remark(75, 33, 108, -1, -1, -1, -1, -1, -1);
        break;
    case 76:
        story_party_remark(76, 27, 109, 19, 110, 33, RND(2) + 0x6f, -1, -1);
        break;
    case 77:
        if (quest_flag_test(0x17) == 1) story_party_remark(77, 27, 113, 0, 113, 33, 114, -1, -1);
        break;
    case 78:
        story_party_remark(78, 33, 115, -1, -1, -1, -1, -1, -1);
        break;
    case 79:
        if (party_has_item(0x72)) {
            quest_flag_set(0xcf);
            break;
        }
        story_party_remark(79, 33, 116, -1, -1, -1, -1, -1, -1);
        break;
    case 80:
        if (party_has_item(0x72)) story_party_remark(80, 33, 117, -1, -1, -1, -1, -1, -1);
        break;
    case 81:
        if (!quest_flag_test(0xd1)) story_party_remark(-1, 33, 118, -1, -1, -1, -1, -1, -1);
        break;
    case 84:
        if (!quest_flag_test(0x28)) story_party_remark(84, 33, 124, -1, -1, -1, -1, -1, -1);
        break;
    case 85:
        story_party_remark(85, 33, 125, -1, -1, -1, -1, -1, -1);
        break;
    case 86:
        story_party_remark(86, 33, 126, -1, -1, -1, -1, -1, -1);
        break;
    case 87:
        story_party_remark(87, 33, 127, -1, -1, -1, -1, -1, -1);
        break;
    case 88:
        story_party_remark(88, 33, 128, -1, -1, -1, -1, -1, -1);
        break;
    case 89:
        story_party_remark(89, 33, 129, -1, -1, -1, -1, -1, -1);
        break;
    case 90:
        story_party_remark(90, 33, 130, -1, -1, -1, -1, -1, -1);
        break;
    case 91:
        story_party_remark(91, 33, 131, -1, -1, -1, -1, -1, -1);
        break;
    case 92:
        story_party_remark(92, 33, 132, -1, -1, -1, -1, -1, -1);
        break;
    case 93:
        story_party_remark(93, 33, 133, -1, -1, -1, -1, -1, -1);
        break;
    case 95:
        story_party_remark(-1, 33, 135, -1, -1, -1, -1, -1, -1);
        break;
    case 96:
        story_party_remark(96, 19, 110, 33, RND(2) + 0x6f, -1, -1, -1, -1);
        break;
    case 97:
        story_party_remark(97, 33, RND(2) + 0x6f, -1, -1, -1, -1, -1, -1);
        break;
    case 98:
        story_party_remark(98, 33, RND(2) + 0x6f, -1, -1, -1, -1, -1, -1);
        break;
    case 99:
        break;
    case 100:
        story_party_remark(100, 33, 22, -1, -1, -1, -1, -1, -1);
        break;
    case 101:
        story_party_remark(101, 33, 23, -1, -1, -1, -1, -1, -1);
        break;
    case 102:
        story_party_remark(102, 33, 24, -1, -1, -1, -1, -1, -1);
        break;
    case 103:
        story_party_remark(103, 33, 25, -1, -1, -1, -1, -1, -1);
        break;
    case 105:
        story_party_remark(-1, 33, 143, -1, -1, -1, -1, -1, -1);
        break;
    case 106:
        story_party_remark(-1, 33, 144, -1, -1, -1, -1, -1, -1);
        break;
    case 107:
        story_party_remark(107, 33, 145, -1, -1, -1, -1, -1, -1);
        break;
    }
    g_pending_story_event = 0;
}
