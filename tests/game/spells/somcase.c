/* Cases of the member target tests som1 (spell_cast_on_member of cast.c, class 3: the prompt, the party panels, the
   mouse wait, the sound and the spell animation) and som2 (the target and effect rules of memtgt.c alone),
   docs/REFACTOR.md 6.4 step 3.11.  Both drivers link this file: the same generator gives the same inputs, and both
   print the same result lines (som1 adds the UI calls on lines of their own, "ui...").  So som2's expected file is
   som1's without the ui lines: reference -> som1 -> som2.  The game callees that are not UI (the game clock, the dice,
   the class level) are fakes defined here; they log into the result line.
   A case: the four members' statuses (alive, gone, dead, paralysed, poisoned, diseased), the four portrait click
   boxes, the spell (an effect number 0..25 with a duration, or one of the cure spells' numbers without one; the spells
   that cure through spell_apply_cure are not cases here: spl2 has them), the effect mask (Stoneskin, bit 11, others),
   the caster, and one to four clicks (on a portrait, between them, a right click that cancels). */
#include <stdio.h>
#include <string.h>
#include "records.h"
#include "t.h"
extern struct party_member g_party[4]; extern short g_click_boxes[88];
struct som_click { short x, y, buttons; };
char som_log[200];
int som_mask, som_spell, som_anim, som_duration, som_sound, som_caster, som_unit, som_nclicks, som_clock, som_dice, som_level;
struct som_click som_click[4];
static void cl(const char *s) { if (strlen(som_log) + strlen(s) < sizeof som_log - 1) strcat(som_log, s); }
int clock_game_ticks(void) { char b[24]; sprintf(b, " clock=%d", som_clock); cl(b); return som_clock; }
int dice_roll(int n, int s, int a, int m) { char b[40]; sprintf(b, " d(%d,%d,%d,%d)=%d", n, s, a, m, som_dice); cl(b); return som_dice; }
int party_class_level(int c, int m) { char b[32]; sprintf(b, " lvl(%d,%d)=%d", c, m, som_level); cl(b); return som_level; }
void som_case(void)
{
    static const unsigned short ST[] = { 0, 0, 0, 0x8000, 0x4000, 0x1000, 0x0800, 0x0400, 0x0c00, 0x1800 };
    static const int SP[] = { 0x7b, 0x68, 0x71, 0x5d, 0x64 }, MK[] = { 0x40, 0x800, 1, 0x10, 0x200000 };
    int m, q, b;
    memset(g_party, 0, sizeof g_party); memset(g_click_boxes, 0, sizeof g_click_boxes);
    for (m = 0; m < 4; m++) { g_party[m].status = ST[t_rand_n(10)]; g_party[m].effects = (int)(t_rand() & 0xffff); g_party[m].unk_1f2 = (int)t_rand_n(9); g_party[m].absorb_extra = (int)t_rand_n(9); g_party[m].armour_absorb = (int)t_rand_n(9); }
    for (b = 4; b <= 16; b += 4) {   /* the portrait boxes: column x 0..3 apart, the rows overlapping now and then */
        g_click_boxes[b * 4] = (short)(10 + (b / 4 - 1) * 60 + (int)t_rand_n(5)); g_click_boxes[b * 4 + 1] = (short)(100 + (int)t_rand_n(5));
        g_click_boxes[b * 4 + 2] = (short)(g_click_boxes[b * 4] + 40 + (int)t_rand_n(30)); g_click_boxes[b * 4 + 3] = (short)(g_click_boxes[b * 4 + 1] + 30);
    }
    if (t_rand_n(3)) { som_spell = (int)t_rand_n(26); som_duration = (int)t_rand_n(6); } else { som_spell = SP[t_rand_n(5)]; som_duration = 0; }
    som_mask = MK[t_rand_n(5)]; som_anim = (int)t_rand_n(5);   /* the callers pass 0..4 (g_spell_fx_anims has 6 entries) */ som_sound = t_rand_n(3) ? (int)t_rand_n(20) : -1; som_caster = (int)t_rand_n(4); som_unit = 1 + (int)t_rand_n(0x438);
    som_clock = (int)t_rand_n(100000); som_dice = 1 + (int)t_rand_n(8); som_level = (int)t_rand_n(20);
    som_nclicks = 1 + (int)t_rand_n(4);
    for (q = 0; q < som_nclicks; q++) {
        int how = (int)t_rand_n(5);
        if (q == som_nclicks - 1 && t_rand_n(3) == 0 || how == 0) { som_click[q].x = (short)t_rand_n(300); som_click[q].y = (short)t_rand_n(200); som_click[q].buttons = 2; }
        else if (how <= 3) { b = 4 * (1 + (int)t_rand_n(4)); som_click[q].x = (short)(g_click_boxes[b * 4] + (int)t_rand_n(g_click_boxes[b * 4 + 2] - g_click_boxes[b * 4] + 2)); som_click[q].y = (short)(g_click_boxes[b * 4 + 1] + (int)t_rand_n(32)); som_click[q].buttons = 1; }
        else { som_click[q].x = (short)t_rand_n(300); som_click[q].y = (short)t_rand_n(200); som_click[q].buttons = 1; }
    }
    som_click[som_nclicks - 1].buttons = 2 | som_click[som_nclicks - 1].buttons;   /* the last click ends the pick: a right click */
    som_log[0] = 0;
}
unsigned long som_state(void) { return t_crc(0, g_party, sizeof g_party); }
