#include "farproc.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2pf.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2world.h"
#include "codes.h"

/* Party combat and character advancement: attack and damage rolls for members and monsters, saving throws, damage to party
   members and monsters, hit point gain and level drain, experience awards, the game-over sequence, and the data tables of
   these rules (hit point, saving throw, THAC0 and strength tables, message formats).
   Main entry points: party_attack, combat_monster_attack, combat_damage_member, combat_damage_monster, party_award_xp,
   advance_drain_level. */
#define STRENGTH_EXCEPTIONAL 0x12   /* strength 18: has an exceptional percentile */
#include "spells.h"

#include "chars.h"
#define PARTY_HANDS ((struct member_hands *)&g_party)
/* the head of a party record as far as this function needs it (the hands are inv[SLOT_HAND0], inv[SLOT_HAND1]) */
struct member_hands { char name[0x10]; unsigned short status; char pad_12[0x4a]; short hand_item[2]; char pad_rest[MEMBER_SIZE - 0x60]; };

extern unsigned char g_portrait_dirty[];
/* Selects the next ready hand: steps g_active_hand (0..7 = member * 2 + hand) forward, wrapping, to the next hand of a
   member who can act (status below MEMBER_STATE_2000) and whose hand is usable and empty or holds a weapon or
   a throwable item. Stays on the old hand when no other qualifies. Marks both portraits dirty. */
void party_select_next_hand(void)
{
    int start_hand = g_active_hand, hand_no, member, side, item;
    do {
        g_active_hand = (g_active_hand + 1) & 7;
        hand_no = g_active_hand;
        member = hand_no / 2;
        side = hand_no % 2;
        if (PARTY_HANDS[member].status < MEMBER_STATE_2000) {
            if (member_hand_usable(member, side)) {
                item = PARTY_HANDS[member].hand_item[side];
                if (item == -1) break;
                if (item_is_weapon(item)) break;
                if (item_is_throwable(item)) break;
            }
        }
    } while (g_active_hand != start_hand);
    g_portrait_dirty[g_active_hand / 2] = 1;
    g_portrait_dirty[start_hand / 2] = 1;
}

#undef PARTY_HANDS

#include "chars.h"
extern signed char g_str_hit_adj[];
/* To-hit adjustment from the member's current strength (AD&D 2e strength table 1): the table value g_str_hit_adj[strength],
   or for a strength of 18 with an exceptional percentile +1 (01-50), +2 (51-99), +3 (00 = 100). */
int party_strength_hit_bonus(int member)
{
    int str_pct, strength;
    strength = CH_STR(member); str_pct = CH_STR_PCT(member);
    if (strength != STRENGTH_EXCEPTIONAL || (strength == STRENGTH_EXCEPTIONAL && str_pct == 0)) return g_str_hit_adj[strength];
    if (str_pct <= 0x32) return 1;
    if (str_pct <= 0x63) return 2;
    return 3;
}

#include "chars.h"
#include "dice.h"
#include "world.h"

#define g_member0_effects (*(int *)((char *)&g_party + 306)) /* STANDIN: view, g_party + 0x132 */
#define g_member0_thac0 (*(unsigned char *)((char *)&g_party + 266)) /* STANDIN: view, g_party + 0x10a */

/* Does party member `member` hit the monster (instance `monster`, type record `monster_type`) with the weapon `item`
   (-1 bare-handed)? Rolls 1d20 plus the roll bonus (Bless, effect bit 11, +3 for the item in inventory slot 20) and
   compares with the number needed: THAC0 minus the monster's armour class, adjusted by the weapon's enchantment byte,
   the strength bonus (when use_strength is set) and the encumbrance level (penalty 1/2/4 at levels 2/3/4). A natural
   20 always hits, a natural 1 always misses, a monster instance flagged 8 is always hit; flag 0x80 makes it 4 easier. */
int combat_member_attack_roll(int member, char *monster, char *monster_type, int item, int use_strength)
{
    int bonus, roll_bonus, need, result, item_off;
    if (*(int *)(monster + 8) & 8) return 1;
    bonus = 0;
    roll_bonus = 0;
    if (item != -1) { item_off = item * ITEM_TYPE_SIZE; bonus = (unsigned char)((char *)g_item_types)[item_off + ITEM_OFS_ENCHANT]; }
    if (use_strength) bonus -= party_strength_hit_bonus(member);
    result = party_encumbrance_level(member);
    if (result == 2) bonus++;
    if (result == 3) bonus += 2;
    if (result == 4) bonus += 4;
    need = g_party[member].thac0 - (signed char)monster_type[0x21] + bonus;
    if (*(int *)(monster + 8) & 0x80) need -= 4;
    if (g_party[member].effects & EFFECT_BLESS) roll_bonus++;
    if (g_party[member].effects & 0x800) roll_bonus++;
    if (g_party[member].inv[20] == 0x54) roll_bonus += 3;
    result = FUN_0002c328(1, 20, roll_bonus, 0);
    if (result >= 20) return 1;
    if (result == 1) return 0;
    return result >= need;
}

#include "world.h"
/* Applies the monster type's immunities to a damage value: a weapon of the blunt class (also bare hands) or the edged
   class does no damage (the minimum of 1 remains) when the matching immunity bit (0x8000 / 0x4000, at +0x32 of the monster
   type) is set; an enchanted weapon (enchantment byte non-zero) counts as class 0xb and is checked against the
   magic immunity bits 0x20000 / 0x40000. The result is never below 1.
   NOTE (original behaviour): the enchantment byte is read as unsigned char, so the comparisons with -2 are always
   true / always false: bit 0x20000 blocks every enchanted weapon and bit 0x40000 none. */
int combat_apply_resistance(int damage, char *monster_type, int item)
{
    int adjusted = damage;
    unsigned immunity = *(unsigned *)(monster_type + 0x31);
    unsigned weapon_kind; unsigned char *item_rec;
    if (item != -1) {
        item_rec = ((unsigned char *)g_item_types) + item * ITEM_TYPE_SIZE;
        weapon_kind = item_rec[0x2f];
        if (item_rec[0x37]) weapon_kind = 0xb;
    } else weapon_kind = ITEM_CLASS_BLUNT;
    switch (weapon_kind) {
    case ITEM_CLASS_BLUNT:  if (immunity & 0x8000) adjusted = 0; break;
    case ITEM_CLASS_EDGED: if (immunity & 0x4000) adjusted = 0; break;
    case 11:
        if ((immunity & 0x20000) && item_rec[0x37] >= -2) adjusted = 0;
        if ((immunity & 0x40000) && item_rec[0x37] < -2) adjusted = 0;
        break;
    }
    if (adjusted < 1) adjusted = 1;
    return adjusted;
}

#include "chars.h"
#include "dice.h"
extern int party_armour_class(int); extern void spell_effect_expire(int, unsigned);

/* Does the monster (instance `monster`, type record `monster_type`) hit party member `member`? Rolls 1d20 (natural 20
   hits, natural 1 misses); an active Stoneskin absorbs the blow (and is used up); Invisible lowers the roll by 2, Bless by 1,
   Blur by 2; the roll must reach the monster's to-hit value (type +0x22) minus the member's armour class (+4 when
   the monster instance has flag 0x80). */
int combat_monster_attack_roll(int member, unsigned char *monster_type, char *monster)
{
    int roll, need, ac, to_beat, effects;
    roll = FUN_0002c328(1, 20, 0, 0);
    need = roll;
    if (roll == 20) return 1;
    if (roll == 1) return 0;
    ac = party_armour_class(member);
    effects = g_party[member].effects;
    if (effects & EFFECT_STONESKIN) { spell_effect_expire(member, 6); return 0; }
    if (effects & EFFECT_INVISIBLE) need = roll - 2;
    if (effects & EFFECT_BLESS) need--;
    if (effects & EFFECT_BLUR) need -= 2;
    to_beat = monster_type[0x22] - ac;
    if (*(int *)(monster + 8) & 0x80) to_beat += 4;
    return need >= to_beat;
}

#include "world.h"
#define PARTY_RECORDS ((struct party_member *)&g_party)
void *memmove(void *, const void *, unsigned);
struct floor_item_state { unsigned short lo : 3, d3 : 3, mid : 3, rest : 7; };
extern int g_party_x;
#define g_party_col (*(short *)((char *)&g_party_x + 2)) /* STANDIN: view, g_party_x + 0x2 */
extern int g_party_y;
#define g_party_row (*(short *)((char *)&g_party_y + 2)) /* STANDIN: view, g_party_y + 0x2 */
#define g_floor_item0_col_frac (*(int *)((char *)&g_floor_items + 4)) /* STANDIN: view, g_floor_items + 0x4 */
extern int g_floor_items;
#define g_floor_item0_type (*(short *)((char *)&g_floor_items + 14)) /* STANDIN: view, g_floor_items + 0xe */
#define g_floor_item0_cell (*(short *)((char *)&g_floor_items + 12)) /* STANDIN: view, g_floor_items + 0xc */
 extern int g_party_y, g_party_x, g_floor_items;
#define g_floor_item1 ((char *)((char *)&g_floor_items + 22)) /* STANDIN: view, g_floor_items + 0x16 */
#define g_floor_item0_state (*(struct floor_item_state *)((char *)&g_floor_items + 20)) /* STANDIN: view, g_floor_items + 0x14 */
/* Drops everything member `who` carries (all 21 inventory slots) onto the floor at the party's position: each item is
   pushed onto the front of the floor-item list (the list is shifted by one record; at most 100 are kept).
   NOTE (original behaviour): the shift is done before the count is checked, so a full list (100) is moved one record
   past its end. */
void party_drop_pack_inline(int who)
{
    int slot; short cell;
    for (slot = 0; slot < INV_SLOTS; slot++) {
        if (PARTY_RECORDS[who].inv[slot] == -1) continue;
        memmove(g_floor_item1, &g_floor_items, B00075618_b1.n_floor_items * OBJECT_RECORD_SIZE);
        cell = (short)(g_party_row * B00075618_b1.width);
        g_floor_item0_type = PARTY_RECORDS[who].inv[slot];
        g_floor_items = g_party_y;
        g_floor_item0_state.d3 = 0;
        g_floor_item0_state.mid = 0;
        g_floor_item0_col_frac = g_party_x;
        g_floor_item0_cell = cell + g_party_col;
        if (B00075618_b1.n_floor_items < 100) B00075618_b1.n_floor_items++;
    }
}

#undef PARTY_RECORDS

int rand(void);
extern void *mem_alloc(int); extern void gfx_set_draw_page(unsigned char), pf_video_copy_rect(int, int, int, int, int, int, int), mem_free(void *);

/* Screen transition used by the death sequence: 400 strips (9-byte records: x position, random delay, done flag) each
   wiped from the left edge to x = 320 in steps of 4 pixels, copying from the other video page after a random delay of up to
   5 steps; returns when every strip has reached the right edge. */
#define WIPE_STRIP_COUNT 400
void gfx_wipe_random_rows(void)
{
    char *strips, *strip; int k, finished;
    strips = mem_alloc(3600);
    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < WIPE_STRIP_COUNT; k++) {
        *(int *)(strips + k * 9) = 0;
        *(int *)(strips + k * 9 + 4) = ((unsigned)(rand() * 15) >> 15) + 10;
        strips[k * 9 + 8] = 0;
    }
    finished = 0;
    do {
        k = 0; strip = strips;
        do {
            if (strip[8] == 0) {
                if (*(int *)(strip + 4) == 0) {
                    *(int *)(strip + 4) = (unsigned)(rand() * 5) >> 15;
                    gfx_set_draw_page(g_draw_page);
                    pf_video_copy_rect(g_draw_page ^ 1, k, *(int *)strip, k, *(int *)strip, 1, 4);
                    gfx_set_draw_page(g_draw_page ^ 1);
                    *(int *)strip += 4;
                    if (*(int *)strip >= 0x140) { finished++; strip[8] = 1; }
                } else (*(int *)(strip + 4))--;
            }
            k++; strip += 9;
        } while (k < WIPE_STRIP_COUNT);
    } while (finished != WIPE_STRIP_COUNT);
    mem_free(strips);
}

extern int g_res_base_hud, g_snd_base_ui;
extern void gfx_page_show_back(void);

extern void cursor_show(void), sys_wait_ticks(unsigned, int), game_exit(int); extern int mouse_poll_buttons(void);
/* The party has fallen: renders the last view, then plays the nine-step death animation (pictures g_res_base_hud + 0x5d + frame,
   frames 0 1 0 1 0 2 3 4 5, 18 ticks per step, music 0x11 at the start); at step 6 the next frame is shown at once with a
   sound and the random-strip wipe. Waits for a mouse click and leaves the game with exit code 0xc. */
void game_over_sequence(void)
{
    int frame_table[9] = { 0, 1, 0, 1, 0, 2, 3, 4, 5 };
    int step;
    view_render_frame();
    gfx_present_page();
    hud_draw_party_panels(1);
    snd_sfx_flush_queue();
    gfx_page_show_back();
    gfx_set_draw_page(g_draw_page);
    hud_draw_party_panels(0);
    for (step = 0; step < 9; step++) {
        sys_frame_mark();
        gfx_set_draw_page(g_draw_page);
        gfx_draw_resource_picture(4, 0x20, g_res_base_hud + 0x5d + frame_table[step], 0);
        hud_draw_view_frame();
        if (!step) snd_music_play(0x11, 1);
        gfx_present_page();
        if (step == 6) {
            gfx_set_draw_page(g_draw_page);
            gfx_draw_resource_picture(4, 0x20, frame_table[step + 1] + (g_res_base_hud + 0x5d), 0);
            hud_draw_view_frame();
            cursor_hide();
            snd_sfx_play(g_snd_base_ui + 1);
            step++;
            gfx_wipe_random_rows();
            cursor_show();
        } else sys_wait_ticks(0x12, 0);
    }
    while (mouse_poll_buttons()) ;
    while (!mouse_poll_buttons()) ;
    game_exit(0xc);
}

#define g_member0_flags (g_party[0].status)
#define g_member1_flags (g_party[1].status)
#define g_member2_flags (g_party[2].status)
#define g_member3_flags (g_party[3].status)

/* Starts the game over sequence when every member is out of action: gone, dead, paralysed or in state 0x40. */
#define MEMBER_DOWN_MASK 0xd040
void party_check_all_down(void)
{
    if ((g_party[0].status & MEMBER_DOWN_MASK) && (g_party[1].status & MEMBER_DOWN_MASK) && (g_party[2].status & MEMBER_DOWN_MASK) && (g_party[3].status & MEMBER_DOWN_MASK)) game_over_sequence();
}

#define PARTY_BYTES ((char *)&g_party)

extern int clock_game_ticks(void), party_find_npc(char *), quest_flag_test(int); extern void spell_dispel_magic(int);
#define g_member0_hp (*(short *)((char *)&g_party + 28)) /* STANDIN: view, g_party + 0x1c */
#define g_member0_temp_hp (*(int *)((char *)&g_party + 275)) /* STANDIN: view, g_party + 0x113 */
extern int g_party0_last_dmg_taken, g_party0_hurt_until, g_party0_armour_hp, g_pending_story_event, g_spellpanel_member[];   extern unsigned char g_spellpanel_open; extern char g_irmgarde[];
#define CH(sym, member) (*(int *)((char *)&sym + (member) * MEMBER_SIZE))
#define CH16(sym, member) (*(short *)((char *)&sym + (member) * MEMBER_SIZE))
#define CHU16(sym, member) (*(unsigned short *)((char *)&sym + (member) * MEMBER_SIZE))
/* Party member `member` takes `dmg` points of damage. Records the damage and the tick until which the member shows the hurt
   portrait (now + 54), then the damage is absorbed in turn by the armour spell pool (+0x117, ending Armour when used up), the
   second absorption pool (+0x1ea) and the temporary hit points (+0x113) before it reduces the hit points (+0x1c). At 0 or
   less hit points the member dies (status +0x10: dead set, disease/poison/paralysis cleared), its magic effects are dispelled
   and an open spell panel of that member is closed; when it is Irmgarde and quest flag 0x46 is not set the story event 0x6a
   is queued. Finally checks whether the whole party is down. */
void combat_damage_member(int member, int dmg)
{
    int panel;
    (*(int *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x1b2)) = dmg;
    (*(int *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x1a6)) = clock_game_ticks() + 0x36;
    if ((*(int *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x117)) != 0) {
        (*(int *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x117)) -= dmg;
        if ((*(int *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x117)) <= 0) {
            (*(int *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x117)) = 0;
            (*(int *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x132)) &= ~1;
        }
    }
    if ((*(int *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x1ea)) != 0) {
        if (dmg >= (*(int *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x1ea))) {
            dmg -= (*(int *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x1ea));
            (*(int *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x1ea)) = 0;
        } else {
            (*(int *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x1ea)) -= dmg;
            dmg = 0;
        }
    }
    if ((*(int *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x113)) != 0) {
        if (dmg >= (*(int *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x113))) {
            dmg -= (*(int *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x113));
            (*(int *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x113)) = 0;
        } else {
            (*(int *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x113)) -= dmg;
            dmg = 0;
        }
    }
    (*(short *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x1c)) -= dmg;
    g_portrait_dirty[member] = 1;
    if ((*(short *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x1c)) <= 0) {
        (*(short *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x1c)) = 0;
        (*(unsigned short *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x10)) |= 0x4000;
        (*(unsigned short *)(PARTY_BYTES + (member) * MEMBER_SIZE + 0x10)) &= 0xe3ff;
        spell_dispel_magic(member);
        panel = member / 2;
        if ((&g_spellpanel_open)[panel] && member == g_spellpanel_member[panel]) {
            g_portrait_dirty[panel * 2] = 1;
            (&g_spellpanel_open)[panel] = 0;
            g_portrait_dirty[panel * 2 + 1] = 1;
        }
        if (member == party_find_npc("IRMGARDE") && quest_flag_test(0x46) == 0) g_pending_story_event = 0x6a;
    }
    if (((*(unsigned short *)(PARTY_BYTES + 0 * MEMBER_SIZE + 0x10)) & MEMBER_DOWN_MASK) && ((*(unsigned short *)(PARTY_BYTES + 1 * MEMBER_SIZE + 0x10)) & MEMBER_DOWN_MASK) && ((*(unsigned short *)(PARTY_BYTES + 2 * MEMBER_SIZE + 0x10)) & MEMBER_DOWN_MASK) && ((*(unsigned short *)(PARTY_BYTES + 3 * MEMBER_SIZE + 0x10)) & MEMBER_DOWN_MASK)) game_over_sequence();
}

#undef PARTY_BYTES
#undef CH
#undef CH16
#undef CHU16

#include "chars.h"
#include "dice.h"

/* Saving throw against death/paralysis/poison of party member `member`: rolls 1d20 against the entry of the death saving
   throw table (row = class, column = level index, both of class slot 0). Succeeds when the roll reaches the entry.
   NOTE (original behaviour): multi-class members are judged by their first class only. */
int combat_saving_throw(int member)
{
    int target = *(int *)((char *)&g_save_death_table + CH_CLASS_S(member) * 0x5c + CH_LVLIDX(member) * 4);
    return FUN_0002c328(1, 0x14, 0, 0) >= target;
}

#include "chars.h"
#include "dice.h"

/* Saving throw against spells of party member `member`: like combat_saving_throw but with the spell table; `modifier` is added to
   the number to beat before the roll (first class slot only). */
int combat_saving_throw_spell(int member, int modifier)
{
    int target = *(int *)((char *)&g_save_spell_table + CH_CLASS_S(member) * 0x5c + CH_LVLIDX(member) * 4);
    target += modifier;
    return FUN_0002c328(1, 0x14, 0, 0) >= target;
}

#define CLASS_BASE ((signed char *)&g_member0_class0)
#define LEVEL_BASE ((short *)&g_member0_level)
extern signed char g_class_hit_die[], g_con_hp_bonus[];
#define g_member0_con ((unsigned char *)((char *)&g_party + 55)) /* STANDIN: view, g_party + 0x37 */

/* Largest hit point total member `member` can have: for every class slot (up to 3) the sum over its levels of the class hit die
   plus the constitution bonus (a fixed gain once past the highest die level: +3 for fighters, paladins and rangers after 9,
   +2 for clerics after 9, +1 for mages after 10, +2 for thieves after 10), divided by the number of classes (multi-class
   members split their hit points).
   NOTE (original behaviour): the switch tests the class SLOT k (0..2), not the class code, so only the first case group
   (the fighter rule, die level 10, +3) is ever used; the cases for clerics, mages and thieves cannot be reached. */
int advance_max_hp(int member)
{
    int lv, total, hit_die, class_level, con_bonus, gain, k, class_code;
    total = 0;
    for (k = 0; k != 3; k++) {
        class_code = CLASS_BASE[member * MEMBER_SIZE + k];
        class_level = *(short *)((char *)LEVEL_BASE + member * MEMBER_SIZE + k * 2);
        if (class_code == -1) break;
        hit_die = g_class_hit_die[class_code];
        con_bonus = g_con_hp_bonus[class_code / 3 * 0x13 + g_member0_con[member * MEMBER_SIZE]];
        for (lv = 1; lv <= class_level; lv++) {
            switch (k) {
            case 0: case 1: case 2: if (lv < 10) gain = hit_die + con_bonus; else gain = con_bonus + 3; break;
            case 4: if (lv < 11) gain = hit_die + con_bonus; else gain = con_bonus + 1; break;
            case 3: if (lv < 10) gain = hit_die + con_bonus; else gain = con_bonus + 2; break;
            case 5: if (lv < 11) gain = hit_die + con_bonus; else gain = con_bonus + 2; break;
            }
            total += gain;
        }
    }
    return total / k;
}

#undef CLASS_BASE
#undef LEVEL_BASE

#define HP_BASE ((short *)&g_member0_hp)

#pragma aux FUN_0002c328 modify [ebx ecx edx];
extern signed char g_class_hit_die[], g_con_hp_bonus[];
#define g_member0_maxhp ((short *)((char *)&g_party + 30)) /* STANDIN: view, g_party + 0x1e */

/* Level drain, hit point part: member `member` loses the hit points of the level `old_level` it just lost in class `class_code`
   (a roll of the class hit die plus the constitution bonus, or the fixed gain at high levels; at least 1). The maximum hit
   points drop by that amount (not below 1, not above advance_max_hp) and the current hit points are clamped to the maximum. */
void advance_drain_level_hp(int member, int class_code, int old_level)
{
    int roll, loss, con_bonus, hp_limit;
    hp_limit = advance_max_hp(member);
    roll = FUN_0002c328(1, g_class_hit_die[class_code], 0, 0);
    con_bonus = g_con_hp_bonus[class_code / 3 * 0x13 + g_member0_con[member * MEMBER_SIZE]];
    loss = 0;
    switch (class_code) {
    case 0: case 1: case 2: if (old_level < 10) loss = roll + con_bonus; else loss = con_bonus + 3; break;
    case 4: if (old_level < 11) loss = roll + con_bonus; else loss = con_bonus + 1; break;
    case 3: if (old_level < 10) loss = roll + con_bonus; else loss = con_bonus + 2; break;
    case 5: if (old_level < 11) loss = roll + con_bonus; else loss = con_bonus + 2; break;
    }
    if (loss < 1) loss = 1;
    *(short *)((char *)g_member0_maxhp + member * MEMBER_SIZE) -= loss;
    if (*(short *)((char *)g_member0_maxhp + member * MEMBER_SIZE) < 1) *(short *)((char *)g_member0_maxhp + member * MEMBER_SIZE) = 1;
    if (*(short *)((char *)g_member0_maxhp + member * MEMBER_SIZE) > hp_limit) *(short *)((char *)g_member0_maxhp + member * MEMBER_SIZE) = hp_limit;
    if (*(short *)((char *)HP_BASE + member * MEMBER_SIZE) > *(short *)((char *)g_member0_maxhp + member * MEMBER_SIZE)) *(short *)((char *)HP_BASE + member * MEMBER_SIZE) = *(short *)((char *)g_member0_maxhp + member * MEMBER_SIZE);
}

#undef HP_BASE

#define g_spellpanel_open ((unsigned char *)&g_spellpanel_open)
#define PARTY_BYTES ((char *)&g_party)
#define STATUS_BASE ((char *)&g_member0_flags)
#define HP_BASE ((char *)&g_member0_hp)
#define LEVEL_BASE ((char *)&g_member0_level)
int rand(void);
int sprintf(char *, const char *, ...);
/* the high byte of the member status word (bit 0x100 and up) */
struct status_hi { unsigned char possessed_held : 2, ailments : 3, state_2000 : 1, dead : 1, gone : 1; };
extern struct status_hi g_party0_state_hi[];
#define PARTY_S8(o, i) ((signed char)PARTY_BYTES[(i) + (o)])
extern char g_text_buf[];
#define g_member0_xp ((int *)((char *)&g_party + 38)) /* STANDIN: view, g_party + 0x26 */
extern int g_spellpanel_member[];
extern unsigned short g_xp_table_head[][20], g_xp_table[][20];
extern unsigned char g_portrait_dirty[];
extern void hud_msg_post(char *);
#define LEVEL_OF(member, class_slot) (*(short *)(PARTY_BYTES + 0x20 + (class_slot) * 2 + (member) * MEMBER_SIZE))
#define LEVEL0 (*(short *)(PARTY_BYTES + 0x20 + member * MEMBER_SIZE))
#define LEVEL1 (*(short *)(PARTY_BYTES + 0x22 + member * MEMBER_SIZE))
#define LEVEL2 (*(short *)(PARTY_BYTES + 0x24 + member * MEMBER_SIZE))
/* Level drain (undead touch) on party member `member`: picks the class to drain (the one with the highest level, a random one
   among equals), lowers its level by one, sets its experience to the middle of the new level's range (tables in thousands),
   refits the spell books of mage and priest classes, closes the member's spell panel if it needs a refresh, posts the
   message and takes the hit points of the lost level (advance_drain_level_hp). A level 1 member dies instead: hit points 0,
   class level 0, status dead with disease/poison/paralysis cleared. */
void advance_drain_level(int member)
{
    int class_slot, old_level;
    if (PARTY_S8(0x16, member * MEMBER_SIZE) == CLASS_NONE) class_slot = 0;
    else if (PARTY_S8(0x17, member * MEMBER_SIZE) == CLASS_NONE) {
        class_slot = (unsigned)rand() * 2 >> 15;
        if (LEVEL1 > LEVEL0) class_slot = 1;
        if (LEVEL0 > LEVEL1) class_slot = 0;
    } else {
        class_slot = (unsigned)rand() * 3 >> 15;
        if (LEVEL2 > LEVEL0 && LEVEL2 > LEVEL1) class_slot = 2;
        if (LEVEL1 > LEVEL0 && LEVEL1 > LEVEL2) class_slot = 1;
        if (LEVEL0 > LEVEL1 && LEVEL0 > LEVEL2) class_slot = 0;
    }
    old_level = LEVEL_OF(member, class_slot);
    if (old_level > 1) {
        LEVEL_OF(member, class_slot)--;
        *(int *)(PARTY_BYTES + 0x26 + member * MEMBER_SIZE + class_slot * 4) = g_xp_table_head[PARTY_S8(0x15, member * MEMBER_SIZE + class_slot)][LEVEL_OF(member, class_slot)] * 1000 + (g_xp_table[PARTY_S8(0x15, member * MEMBER_SIZE + class_slot)][LEVEL_OF(member, class_slot)] - g_xp_table_head[PARTY_S8(0x15, member * MEMBER_SIZE + class_slot)][LEVEL_OF(member, class_slot)]) * 1000 / 2;
        if (PARTY_S8(0x15, member * MEMBER_SIZE) == CLASS_PALADIN) spellbook_fit_priest_slots(member, LEVEL0);
        if (PARTY_S8(0x15, member * MEMBER_SIZE) == CLASS_MAGE) spellbook_fit_mage_slots(member, LEVEL0);
        if (PARTY_S8(0x16, member * MEMBER_SIZE) == CLASS_MAGE) spellbook_fit_mage_slots(member, LEVEL1);
        if (PARTY_S8(0x17, member * MEMBER_SIZE) == CLASS_MAGE) spellbook_fit_mage_slots(member, LEVEL2);
        if (PARTY_S8(0x15, member * MEMBER_SIZE) == CLASS_CLERIC) spellbook_fit_priest_slots(member, LEVEL0);
        if (PARTY_S8(0x16, member * MEMBER_SIZE) == CLASS_CLERIC) spellbook_fit_priest_slots(member, LEVEL1);
        if (PARTY_S8(0x17, member * MEMBER_SIZE) == CLASS_CLERIC) spellbook_fit_priest_slots(member, LEVEL2);
        g_portrait_dirty[member] = 1;
        if (g_spellpanel_open[member / 2] && g_spellpanel_member[member / 2] == member) g_spellpanel_open[member / 2] = 2;
        sprintf(g_text_buf, g_fmt_loses_level, PARTY_BYTES + member * MEMBER_SIZE);
        hud_msg_post(g_text_buf);
        advance_drain_level_hp(member, PARTY_S8(0x15, class_slot + member * MEMBER_SIZE), old_level);
        return;
    }
    if (old_level == 1) {
        *(short *)(PARTY_BYTES + 0x1c + member * MEMBER_SIZE) = 0;
        LEVEL_OF(member, class_slot) = 0;
        ((struct status_hi *)(PARTY_BYTES + 0x11 + member * MEMBER_SIZE))->dead = 1;
        ((struct status_hi *)(PARTY_BYTES + 0x11 + member * MEMBER_SIZE))->ailments = 0;
        if (g_spellpanel_open[member / 2] && g_spellpanel_member[member / 2] == member) {
            g_portrait_dirty[member / 2 * 2] = 1;
            g_spellpanel_open[member / 2] = 0;
            g_portrait_dirty[member / 2 * 2 + 1] = 1;
        }
    }
}

#undef g_spellpanel_open
#undef PARTY_BYTES
#undef STATUS_BASE
#undef HP_BASE
#undef LEVEL_BASE
#undef PARTY_S8
#undef LEVEL_OF
#undef LEVEL0
#undef LEVEL1
#undef LEVEL2

#define EFFECTS_OF(k) (g_party[k].effects)
/* Can the monster of type `monster_type` not attack party member `member`? True when the member is dead or gone, is
   Invisible, or is protected by Invisibility to Undead against an undead monster whose byte at +0x1d (hit dice) is 4 or less. */
int combat_member_untargetable(int member, unsigned char *monster_type)
{
    int status = *(unsigned short *)((char *)&g_member0_flags + member * MEMBER_SIZE);
    if (status >= MEMBER_DEAD) return 1;
    if (EFFECTS_OF(member) & EFFECT_INVISIBLE) return 1;
    if ((EFFECTS_OF(member) & EFFECT_INVIS_UNDEAD) && monster_type[0x1d] <= 4 && (*(int *)(monster_type + 0x3a) & MTYPE_UNDEAD)) return 1;
    return 0;
}

#undef EFFECTS_OF

extern void combat_damage_monster(struct monster_damage_view *monster, unsigned char *monster_type, int monster_index, int damage, int mode);
#include <stdlib.h>
#include "records.h"
#define PARTY_RECORDS ((struct party_member *)&g_party)
#define g_spellpanel_open ((unsigned char *)&g_spellpanel_open)
/* the monster instance (record of 0x16 bytes at g_monsters) as this function reads it */
struct monster_att_view { int row, col; short w8; unsigned short lo : 9, done : 1, m10 : 2, ai : 2, hi : 2; short wc; unsigned short type; short timer; short hp; unsigned short unk_bit0 : 1, fl : 2, dir : 3, mid : 8, st : 2; };
extern unsigned pf_ticks(void);

extern void missile_launch(int, int, int, int, int), member_add_strength(int, int), snd_sfx_queue(int, int, int, int);
extern char *g_monster_types;
extern int g_snd_base_world, g_snd_base_monster;
extern unsigned char g_monster_target_by_dir[];
/* A monster (instance `monster`, type record `monster_type`, table index `monster_index`) attacks the party. Type 0xf kills every
   member that fails a saving throw; type 8 in state 2 shoots a missile instead (angle from its facing). Otherwise the
   monster must be within 0x15000 (16.16 units, about 1.3 cells) of the party on both axes; the target member is taken from the
   monster's facing relative to the party's (g_monster_target_by_dir; codes 4..7 pick one of two members at random)
   and, when that member is out of action, the next one in line (with no sky, only the front row or the other member
   of the same column). If nobody can be attacked the miss sound plays. A hit rolls the type's damage dice (+0x1e..0x20)
   and applies the special attacks of the type's flag bits unless the target is Vladislav: level drain (+0x3a bit 2),
   strength drain (bit 4: 1 point, recovering after 2d4 hours), disease (bit 0x10, not for paladins), paralysis
   (+0x39 bit 0x20, not against elves for type 0x11, not with item 0x86 in a hand or ring 0x45, unless the member saves) and poison
   (+0x39 bit 1). A target holding effect bit 0x4000 (a ward that is spent when it triggers) is spared the undead, level drain and
   strength drain attacks of those monsters: the monster takes 2d6 instead and the effect ends. Damage is applied (Vladislav is never
   brought below 10 hit points) and the party-down check follows. A miss posts a message and plays the miss sound. */
void combat_monster_attack(struct monster_att_view *monster, unsigned char *monster_type, int monster_index)
{
    int angle, damage, k, first_target, target, panel, dy, dx, retaliate, is_vladislav;
    { extern int g_view_param_a, g_ray_column_base, g_ray_x, g_ray_origin_y; int d; d = g_view_param_a; d = g_ray_column_base; d = g_ray_x; d = g_ray_origin_y; } /* STANDIN: dead reads of scalars this function does not use - four zero-savings -oa memory nodes in the pass-1 conflict list, where the original has the four flag words of the expanded party_check_all_down (members of the record table are no nodes; docs/BSS.md) */
    if (monster->type == 0xf) {
        for (k = 0; k < 4; k++)
            if (PARTY_RECORDS[k].status < MEMBER_DEAD && !combat_saving_throw(k))
                combat_damage_member(k, PARTY_RECORDS[k].hp + PARTY_RECORDS[k].absorb_extra + PARTY_RECORDS[k].temp_hp);
        snd_sfx_queue(*(unsigned short *)(monster_type + 0x3f) + g_snd_base_monster, 0xff, 0, 1);
        return;
    }
    if (monster->type == 8 && monster->st == 2) {
        angle = (8 - monster->dir) * 45;
        { int cq; cq = angle; angle = cq; } /* STANDIN: copy out and back, +savings on angle (rough-sort order) so the frame slots come out is_vladislav [esp+8] / retaliate [esp+4] as in the original */
        if (angle >= 360) angle -= 360;
        missile_launch(0, angle, -1, monster->row, monster->col);
        return;
    }
    dx = g_party_x - monster->col;
    dy = g_party_y - monster->row;
    if (abs(dx) > 0x15000) return;
    if (abs(dy) > 0x15000) return;
    k = g_party_facing / 45 + monster->dir; /* STANDIN: index built in k */
    target = g_monster_target_by_dir[k & 7];
    srand(pf_ticks());
    switch (target) {
    case 5: case 7: target = (unsigned)rand() * 2 >> 15; break;
    case 4: case 6: target = ((unsigned)rand() * 2 >> 15) + 1; break;
    }
    first_target = target;
    if (B00075618_b1.sky_set != 0xff) {
        while (combat_member_untargetable(target, monster_type)) {
            target = (target + 3) % 4;
            if (target == first_target) {
                snd_sfx_queue(g_snd_base_world + 9, 0xff, 0, 1);
                return;
            }
        }
    } else {
        if (g_member0_flags >= 0x4000 && g_member1_flags >= 0x4000 && target < 2) target += 2;
        if (combat_member_untargetable(target, monster_type)) {
            k = target ^ 1;
            if (combat_member_untargetable(k, monster_type)) {
                snd_sfx_queue(g_snd_base_world + 9, 0xff, 0, 1);
                return;
            }
            target = k;
        }
    }
    is_vladislav = party_find_npc("VLADISLAV") == target;
    if (combat_monster_attack_roll(target, monster_type, monster)) {
        damage = FUN_0002c328(monster_type[0x1e], monster_type[0x1f], monster_type[0x20], 0);
        retaliate = 0;
        if ((*(int *)(monster_type + 0x3a) & MTYPE_UNDEAD) && (PARTY_RECORDS[target].effects & 0x4000)) retaliate = 1;
        if (!is_vladislav) {
            if (*(int *)(monster_type + 0x3a) & 2) {
                if (PARTY_RECORDS[target].effects & 0x4000) retaliate = 1;
                else if (!combat_saving_throw(target)) advance_drain_level(target);
            }
            if (*(int *)(monster_type + 0x3a) & 4) {
                if (monster->type == 8) {
                    if (monster->st == 1) {
                        if (PARTY_RECORDS[target].effects & 0x4000) retaliate = 1;
                        else if (!combat_saving_throw(target)) {
                            member_add_strength(target, -1);
                            PARTY_RECORDS[target].str_drain_tick = clock_game_ticks() + FUN_0002c328(2, 4, 0, 0) * CLOCK_TICKS_PER_TEN_HOURS;
                        }
                    }
                } else if (PARTY_RECORDS[target].effects & 0x4000) retaliate = 1;
                else if (!combat_saving_throw(target)) {
                    member_add_strength(target, -1);
                    PARTY_RECORDS[target].str_drain_tick = clock_game_ticks() + FUN_0002c328(2, 4, 0, 0) * CLOCK_TICKS_PER_TEN_HOURS;
                }
            }
            if ((*(int *)(monster_type + 0x39) & 0x20) && (monster->type != 0x11 || PARTY_RECORDS[target].race != RACE_ELF)
                && PARTY_RECORDS[target].inv[SLOT_HAND0] != 0x86 && PARTY_RECORDS[target].inv[SLOT_HAND1] != 0x86
                && !party_wears_ring(target, 0x45) && !combat_saving_throw(target)) {
                PARTY_RECORDS[target].status |= MEMBER_PARALYSED;
                panel = target / 2;
                if (g_spellpanel_open[panel] && target == g_spellpanel_member[panel]) {
                    g_portrait_dirty[panel * 2] = 1;
                    g_spellpanel_open[panel] = 0;
                    g_portrait_dirty[panel * 2 + 1] = 1;
                }
            }
            if ((*(int *)(monster_type + 0x39) & 1) && !combat_saving_throw(target)) PARTY_RECORDS[target].status |= MEMBER_POISONED;
            if ((*(int *)(monster_type + 0x3a) & 0x10) && PARTY_RECORDS[target].cls[0] != CLASS_PALADIN && !combat_saving_throw(target)) PARTY_RECORDS[target].status |= MEMBER_DISEASED;
        }
        if (!is_vladislav || PARTY_RECORDS[target].hp - damage > 10) combat_damage_member(target, damage);
        if (retaliate) {
            combat_damage_monster((struct monster_att_view *)monster, monster_type, monster_index, FUN_0002c328(2, 6, 0, 0), 0);
            PARTY_RECORDS[target].effect_timer[14] = 0;
            PARTY_RECORDS[target].effects &= ~0x4000;
        }
        g_portrait_dirty[target] = 1;
        snd_sfx_queue(*(unsigned short *)(monster_type + 0x3f) + g_snd_base_monster, 0xff, 0, 1);
        party_check_all_down();
        return;
    }
    sprintf(g_text_buf, g_fmt_monster_misses, monster->type * MONSTER_TYPE_SIZE + g_monster_types);
    hud_msg_post(g_text_buf);
    snd_sfx_queue(g_snd_base_world + 9, 0xff, 0, 1);
}

#undef PARTY_RECORDS
#undef g_spellpanel_open

/* one entry of the view draw list (0x16 bytes) as read here */
struct draw_list_entry { unsigned short x, z, a, id, hidden, key; char pad[10]; };
extern char g_view_draw_list[];
#define g_draw_list0_order (*(unsigned short *)((char *)&g_view_draw_list + 10)) /* STANDIN: a name of its own in the original image, 10 bytes into g_view_draw_list */
extern struct monster_view g_monsters[];
#define g_monster_flags (*(int *)((char *)&g_monsters + 11)) /* STANDIN: view, g_monsters + 0xb */
extern int g_draw_page; extern unsigned short g_view_draw_count[]; extern char g_view_draw_list[];   
#define MONSTER_FLAGS(i) (*(int *)((char *)&g_monster_flags + (i) * OBJECT_RECORD_SIZE))
/* Finds the monster the party can attack on one side of the view (side 0: left half, 1: right half) in the previous frame's
   draw list: entries are tried from the highest draw order down; a live monster (flags without 2) that is visible, flagged 0x10 and
   (screen column on the chosen side, depth within range) is returned as its monster index. Returns -1 when there is none. */
int combat_find_target_on_side(int side)
{
    int order, entry, offset; char *draw_rec;
    for (order = g_view_draw_count[g_draw_page ^ 1] - 1; order >= 0; order--) {
        for (entry = 0, offset = 0; entry < g_view_draw_count[g_draw_page ^ 1]; offset += 0x16, entry++) {
            if (*(unsigned short *)((char *)&g_draw_list0_order + (g_draw_page ^ 1) * 0x2260 + offset) == order) break;
        }
        draw_rec = g_view_draw_list + (g_draw_page ^ 1) * DRAW_LIST_PAGE_BYTES + entry * DRAW_ENTRY_SIZE;
        if (*(short *)(draw_rec + 8)) continue;
        if (MONSTER_FLAGS(*(unsigned short *)(draw_rec + 6)) & 2) continue;
        if (side == 0 && *(unsigned short *)draw_rec > 0x80) continue;
        if (side == 1 && *(unsigned short *)draw_rec <= 0x80) continue;
        if ((*(unsigned short *)(draw_rec + 2) - 0x7d00) >> 3 < 0x3b) continue;
        if (MONSTER_FLAGS(*(unsigned short *)(draw_rec + 6)) & 0x10) return *(unsigned short *)(draw_rec + 6);
    }
    return -1;
}

#undef MONSTER_FLAGS

/* Chooses a monster for party member `member` to attack: members of the left column (even index) look at the left side of the
   view first and then the right, members of the right column the other way round (see combat_find_target_on_side). Returns the
   monster index or -1. */
int combat_pick_target(unsigned member)
{
    int r;
    if (!(member & 1)) {
        r = combat_find_target_on_side(0); if (r == -1) r = combat_find_target_on_side(1);
    } else if ((member & 1) == 1) { /* STANDIN: redundant second test of the same bit (always true here); with the result variable it keeps eax busy so the bit goes to edx */
        r = combat_find_target_on_side(member & 1); if (r == -1) r = combat_find_target_on_side(0);
    }
    return r;
}

#include "chars.h"

#define REC_S8(member, o) (*(signed char *)(CHAR_REC(member) + (o)))
#define REC_S16(member, o) (*(short *)(CHAR_REC(member) + (o)))
/* THAC0 of member `member` from its highest class level: 20 minus (level divided by the class's levels-per-step) times the
   class's points per step (tables g_thac0_table_div0 / g_thac0_table, two bytes per class). */
int advance_thac0(int member)
{
    int class_count, k, best_level, best_slot;
    class_count = 1;
    if (REC_S8(member, 0x16) != -1) class_count = 2;
    if (REC_S8(member, 0x17) != -1) class_count++;
    best_level = 0;
    for (k = 0; k < class_count; k++) {
        if (REC_S16(member, 0x20 + k * 2) > best_level) { best_level = REC_S16(member, 0x20 + k * 2); best_slot = k; }
    }
    return 0x14 - best_level / *((unsigned char *)&g_thac0_table_div0 + REC_S8(member, 0x15 + best_slot) * 2) * *((unsigned char *)&g_thac0_table + REC_S8(member, 0x15 + best_slot) * 2);
}

#undef REC_S8
#undef REC_S16

#define CLASS_BASE ((signed char *)&g_member0_class0)
#define HP_BASE ((short *)&g_member0_hp)

#pragma aux FUN_0002c328 modify [ebx ecx edx];
#define g_member0_class1 ((signed char *)((char *)&g_party + 22)) /* STANDIN: view, g_party + 0x16 */
#define g_member0_class2 ((signed char *)((char *)&g_party + 23)) /* STANDIN: view, g_party + 0x17 */
extern signed char g_class_hit_die[], g_con_hp_bonus[];

/* Hit points for a level gained by member `member` in class slot `class_slot` (new level `new_level`): rolls the class hit die (at
   least 1) and adds the constitution bonus, or takes the fixed gain at high levels (+3 fighters, paladins, rangers after level 9;
   +2 clerics after 9; +1 mages after 10; +2 thieves after 10); at least 1; a multi-class member gets half (two classes) or a
   third (three) of it. Added to the maximum and the current hit points. */
void advance_gain_level_hp(int member, int class_slot, int new_level)
{
    int roll, hp_roll, con_bonus, gain;
    roll = FUN_0002c328(1, g_class_hit_die[CLASS_BASE[member * MEMBER_SIZE + class_slot]], 0, 0);
    hp_roll = roll;
    con_bonus = g_con_hp_bonus[CLASS_BASE[member * MEMBER_SIZE + class_slot] / 3 * 0x13 + g_member0_con[member * MEMBER_SIZE]];
    if (roll < 1) hp_roll = 1;
    switch ((unsigned char)CLASS_BASE[member * MEMBER_SIZE + class_slot]) {
    case 0: case 1: case 2: if (new_level < 10) gain = hp_roll + con_bonus; else gain = con_bonus + 3; break;
    case 4: if (new_level < 11) gain = hp_roll + con_bonus; else gain = con_bonus + 1; break;
    case 3: if (new_level < 10) gain = hp_roll + con_bonus; else gain = con_bonus + 2; break;
    case 5: if (new_level < 11) gain = hp_roll + con_bonus; else gain = con_bonus + 2; break;
    }
    if (gain < 1) gain = 1;
    if (g_member0_class1[member * MEMBER_SIZE] != -1) {
        if (g_member0_class2[member * MEMBER_SIZE] != -1) gain /= 3;
        else gain /= 2;
    }
    *(short *)((char *)g_member0_maxhp + member * MEMBER_SIZE) += gain;
    *(short *)((char *)HP_BASE + member * MEMBER_SIZE) += gain;
}

#undef CLASS_BASE
#undef HP_BASE

#define PARTY_BYTES ((char *)&g_party)
#define STATUS_BASE ((char *)&g_member0_flags)
#define CLASS_BASE ((char *)&g_member0_class0)
#define CLASS1_BASE ((char *)g_member0_class1)
#define CLASS2_BASE ((char *)g_member0_class2)
#define LEVEL_BASE ((char *)&g_member0_level)
#define XP_BASE ((char *)g_member0_xp)
#define THAC0_BASE ((unsigned char *)&g_member0_thac0)
int sprintf(char *, const char *, ...);
extern int spell_caster_slot(int, int);  extern void spellbook_init_paladin(int, int), spellbook_init_cleric(int, int), hud_msg_post(char *);
extern char g_text_buf[], *g_fmt_gains_level; extern unsigned short g_xp_table[][20];

#define BYTES_U16(a, o) (*(unsigned short *)((a) + (o)))
#define BYTES_S16(a, o) (*(short *)((a) + (o)))
#define BYTES_U32(a, o) (*(unsigned *)((a) + (o)))
#define BYTES_S8(a, o) (*(signed char *)((a) + (o)))
/* Awards `xp` experience points to the party: the amount is divided among the members who can act (rounded), and each member's
   share among its classes (rounded, at least 1 per class). The class level is the first row of g_xp_table whose threshold (in
   thousands) is above the class experience; on a level gain the spell book is initialised for paladin and cleric classes,
   the message is posted and the hit points of the level are added (advance_gain_level_hp). Finally the member's THAC0 is
   recalculated.
   NOTE (original behaviour): best_slot is never reset between members and its value is not used. */
void party_award_xp(int xp)
{
    int class_count; int best_slot; int k; int member_share; int class_share; int class_slot; int count; int member;
    count = 0;
    for (k = 0; k < 4; k++) if (!(BYTES_U16(STATUS_BASE, k * MEMBER_SIZE) & MEMBER_CANNOT_ACT)) count++;
    member_share = ((count >> 1) + xp) / count;
    if (!member_share) member_share = 1;
    best_slot = 0;
    for (member = 0; member < 4; member++) {
        if (BYTES_U16(STATUS_BASE, member * MEMBER_SIZE) & MEMBER_CANNOT_ACT) continue;
        class_count = 1;
        if (BYTES_S8(CLASS1_BASE, member * MEMBER_SIZE) != CLASS_NONE) class_count = 2;
        if (BYTES_S8(CLASS2_BASE, member * MEMBER_SIZE) != CLASS_NONE) class_count++;
        for (class_slot = 0; class_slot < class_count; class_slot++) { int new_level;
            class_share = ((class_count >> 1) + member_share) / class_count;
            count = class_share;
            if (!count) count = 1;
            BYTES_U32(XP_BASE, member * MEMBER_SIZE + class_slot * 4) += count;
            for (new_level = 0; new_level < 20; new_level++)
                if (g_xp_table[BYTES_S8(CLASS_BASE, member * MEMBER_SIZE + class_slot)][new_level] > BYTES_U32(XP_BASE, member * MEMBER_SIZE + class_slot * 4) / 1000) break;
            if (BYTES_S16(LEVEL_BASE, member * MEMBER_SIZE + class_slot * 2) != new_level) {
                BYTES_S16(LEVEL_BASE, member * MEMBER_SIZE + class_slot * 2) = new_level;
                if (spell_caster_slot(0, member) >= 0) {
                    if (BYTES_S8(CLASS_BASE, member * MEMBER_SIZE) == CLASS_PALADIN) spellbook_init_paladin(member, new_level);
                    else spellbook_init_cleric(member, new_level);
                }
                sprintf(g_text_buf, g_fmt_gains_level, PARTY_BYTES + member * MEMBER_SIZE);
                hud_msg_post(g_text_buf);
                advance_gain_level_hp(member, class_slot, new_level);
            }
            if (BYTES_S16(LEVEL_BASE, member * MEMBER_SIZE + class_slot * 2) > BYTES_S16(LEVEL_BASE, best_slot * 2 + member * MEMBER_SIZE)) best_slot = class_slot;
        }
        THAC0_BASE[member * MEMBER_SIZE] = advance_thac0(member);
    }
}

#undef PARTY_BYTES
#undef STATUS_BASE
#undef CLASS_BASE
#undef CLASS1_BASE
#undef CLASS2_BASE
#undef LEVEL_BASE
#undef XP_BASE
#undef THAC0_BASE
#undef BYTES_U16
#undef BYTES_S16
#undef BYTES_U32
#undef BYTES_S8

#include "world.h"
/* the monster record as this function reads it: position high halves at +2 / +6 */
struct monster_pos_view { short row_frac, row, col_frac, col; int ai_bytes; short cell; unsigned short type; short timer; short hp; unsigned short lo : 3, face : 3, mid : 3, busy : 1, side : 1, owner : 3, st : 2; };
extern void quest_flag_set(int);   extern unsigned short g_level_map[];
/* The Living Wall monster (type 0x21) dies: sets quest flag 0xb0 and clears the six wall bits of the map cell it faces (direction
   = the monster's facing turned by half a circle, 0..7 clockwise from north), opening the passage. */
void level_open_wall_by_monster(struct monster_pos_view *monster)
{
    int facing, col, dir, row;
    row = monster->row;
    col = monster->col;
    facing = monster->face;
    dir = 8 - facing;
    dir = (dir + 4) % 8;
    quest_flag_set(0xb0);
    switch (dir) {
    case 0: row++; break;
    case 1: row++; col--; break;
    case 2: col--; break;
    case 3: col--; row--; break;
    case 4: row--; break;
    case 5: row--; col++; break;
    case 6: col++; break;
    case 7: row++; col++; break;
    }
    *(unsigned char *)&g_level_map[B00075618_b1.width * row + col] &= 0xc0;
}

#include "world.h"

#define MONSTER_FLAGS(i) (*(int *)((char *)&g_monster_flags + (i) * OBJECT_RECORD_SIZE))
#define MONSTER_TYPE(i)  (*(unsigned short *)((char *)&g_monster_flags + (i) * OBJECT_RECORD_SIZE + 3))
/* True when more than the one live monster of type 0x18 (not flagged 2) is on the level, i.e. the monster is not the last of its kind. */
int mon_type18_has_company(void)
{
    int i = 0, count = 0;
    for (; i < B00075618_b1.n_monsters; i++)
        if (!(MONSTER_FLAGS(i) & 2) && MONSTER_TYPE(i) == 0x18) count++;
    return count != 1;
}

#undef MONSTER_FLAGS
#undef MONSTER_TYPE

#include "world.h"
#include "dice.h"
#pragma intrinsic(abs)
/* 16.16 fixed point position */
union fixed16 { int v; struct { unsigned short frac; short whole; } part; };
struct map_cell { unsigned short wall : 6, seen : 1, door : 1, rest : 8; };
struct monster_ai { unsigned char f8, f9, fa; unsigned char fb0 : 1, absent : 1, fb2 : 6; };
struct monster_view { union fixed16 row, col; struct monster_ai ai; unsigned short cell, type; short timer, hp; unsigned short b0 : 1, b1 : 2, b3 : 3, b6 : 3, rest : 7; };
extern struct monster_view g_monsters[];
#define MAP_CELLS ((struct map_cell *)g_level_map)
extern int g_party_x, g_party_y;

extern unsigned pf_ticks(void);
extern unsigned short rng_seed_from_ticks(unsigned short);

/* Moves monster `monster` that has just died to a random free cell of the level (it respawns there with a fresh
   monster type's hit dice and AI bytes). Tries up to three random cells; a cell is accepted when it is not seen by the party,
   has no wall, lies at least 15 cells away from the party on both axes and holds no live monster. Returns 1 when placed, 0
   after three failed tries. */
#define RESPAWN_TRIES 3
#define RESPAWN_MIN_DISTANCE 15
int mon_respawn_random_cell(int monster)
{
    int k, cell, row, col, tries;

    rng_seed_from_ticks(pf_ticks());
    for (tries = 0; tries < RESPAWN_TRIES; tries++) {
        col = ((unsigned)(rand() * (B00075618_b1.width - 2)) >> 15) + 1;
        row = ((unsigned)(rand() * (B00075618_b1.height - 2)) >> 15) + 1;
        cell = col + B00075618_b1.width * row;
        if (MAP_CELLS[cell].seen) continue;
        if (MAP_CELLS[cell].wall) continue;
        if (abs(col - ((short *)&g_party_x)[1]) < RESPAWN_MIN_DISTANCE) continue;
        if (abs(row - ((short *)&g_party_y)[1]) < RESPAWN_MIN_DISTANCE) continue;
        for (k = 0; k < B00075618_b1.n_monsters; k++)
            if (!g_monsters[k].ai.absent && g_monsters[k].cell == cell) break;
        if (k >= B00075618_b1.n_monsters) break;
    }
    if (tries != RESPAWN_TRIES) {
        g_monsters[monster].col.part.whole = col;
        g_monsters[monster].row.part.frac = 0x8000;
        g_monsters[monster].col.part.frac = 0x8000;
        g_monsters[monster].row.part.whole = row;
        g_monsters[monster].cell = cell;
        g_monsters[monster].hp = FUN_0002c328(((unsigned char *)g_monster_types)[g_monsters[monster].type * MONSTER_TYPE_SIZE + MTYPE_OFS_HIT_DICE], 6, 0, 0);
        g_monsters[monster].b1 = 0;
        g_monsters[monster].b6 = 0;
        g_monsters[monster].ai = *(struct monster_ai *)(g_monster_types + g_monsters[monster].type * MONSTER_TYPE_SIZE + 0x35);
        g_monsters[monster].timer = 0;
        return 1;
    }
    return 0;
}

#undef MAP_CELLS

extern void level_open_wall_by_monster(struct monster_pos_view *monster);
extern int mon_respawn_random_cell(int i);
#include "world.h"
/* the monster instance (record of 0x16 bytes at g_monsters) as this function reads it */
struct monster_damage_view { int row, col; short w8; unsigned short lo : 9, done : 1, m10 : 2, ai : 2, hi : 2; short wc; unsigned short type; short timer; short hp; unsigned short unk_bit0 : 1, fl : 2, mid : 11, st : 2; };

extern void snd_sfx_queue(int, int, int, int);
extern int g_level, g_pending_story_event, g_snd_base_world, g_snd_base_monster;

extern char *g_monster_types;

/* Applies `damage` to the monster (instance `monster`, type record `monster_type`, table index `monster_index`), mode 0 from the
   party's attack: sets the hit-reaction timer (2 / 1) and the flee state when the type has byte +0x1c; reduces hit points
   (type 0xf takes none; type 8 is kept at 10 or more hit points unless in state 3); hostile types turn aggressive. A monster
   with hit points left plays its pain sound. At 0 or less the death effects of the monster types apply: type 0x18 on level 0x19
   with quest flag 0x3b unset and no company revives with 1d3 hit points and starts encounter 1; 0x21 opens the wall
   (level_open_wall_by_monster); 0x12 sets quest flag 0x20; type 9 drops four items and queues story event 1; 0x50 sets flag
   0x43; type 8 sets flag 0x51, drops an item, runs scripts 0x1f..0x21 and changes the music. Then the death sound plays,
   the monster is marked done unless it respawns elsewhere (up to three types of the level header), and the type's
   experience (+0x23) is awarded to the party. */
void combat_damage_monster(struct monster_damage_view *monster, unsigned char *monster_type, int monster_index, int damage, int mode)
{
    int k;
    char *type_rec;
    if (!mode) {
        if (monster_type[0x1c]) monster->fl = 3;
        monster->timer = 2;
    } else {
        if (monster_type[0x1c]) monster->fl = 3;
        monster->timer = 1;
    }
    if (monster->type != 0xf) {
        if (monster->type == 8) {
            if (monster->st != 3 && monster->hp > 10) {
                monster->hp -= damage;
                if (monster->hp <= 0) monster->hp = 10;
            }
        } else monster->hp -= damage;
    }
    if (mon_type_is_hostile(monster->type)) monster->ai = 1;
    if (monster->hp > 0) goto alive;
    if (monster->type == 0x18) {
        if (!quest_flag_test(0x3b) && g_level == 0x19 && !mon_type18_has_company()) {
            monster->hp = FUN_0002c328(1, 3, 0, 0);
            quest_flag_set(0x3b);
            g_world_active = 0;
            view_render_frame();
            gfx_present_page();
            g_world_active = 1;
            dialogue_start_encounter(1);
            return;
        }
    } else if (monster->type == 0x21) level_open_wall_by_monster(monster);
    else if (monster->type == 0x12) quest_flag_set(0x20);
    else if (monster->type == 9) {
        floor_item_drop(0x6e, 0x88, 0, monster->col, monster->row, 1, 0);
        floor_item_drop(0x78, 0x87, 0, monster->col, monster->row, 1, 0);
        floor_item_drop(0x82, 0xe9, 0, monster->col, monster->row, 1, 0);
        floor_item_drop(0x8c, 0x74, 0, monster->col, monster->row, 1, 0);
        g_pending_story_event = 1;
    } else if (monster->type == 0x50) quest_flag_set(0x43);
    else if (monster->type == 8) {
        quest_flag_set(0x51);
        floor_item_drop(0x80, 0x74, 0, monster->col, monster->row, 1, 0);
        script_run_trigger(0x1f);
        script_run_trigger(0x20);
        script_run_trigger(0x21);
        snd_music_fade_out(0x9c4);
        snd_music_wait_fade();
        snd_music_play_fade(B00075618_b1.music, 1, 0x9c4);
    }
    type_rec = g_monster_types; type_rec += monster->type * MONSTER_TYPE_SIZE;
    if (*(short *)(type_rec + 0x43)) snd_sfx_queue(*(unsigned short *)(type_rec + 0x43) + g_snd_base_world, 0xff, 0, 1);
    else snd_sfx_queue(g_snd_base_world, 0xff, 0, 1);
    for (k = 0; k < 3; k++)
        if (monster->type == B00075618_b1.respawn_types[k] && mon_respawn_random_cell(monster_index)) break;
    if (k == 3) monster->done = 1;
    party_award_xp(*(unsigned short *)(monster_type + 0x23));
    return;
alive:
    snd_sfx_queue(*(unsigned short *)(monster_type + 0x41) + g_snd_base_monster, 0xff, 0, 1);
}

 extern unsigned char g_portrait_dirty[];
#define EFFECTS_OF(k) (g_party[k].effects)
/* Attacking breaks Invisibility on the whole party (effect bit 0x20, portraits refreshed), and breaks the attacking member's
   Invisibility to Undead (bit 0x200, its timer cleared). The effect words are ints tested with masks. */
void party_break_invisibility(int member)
{
    int k;
    for (k = 0; k < 4; k++) {
        if (EFFECTS_OF(k) & EFFECT_INVISIBLE) { g_portrait_dirty[k] = 1; EFFECTS_OF(k) &= ~EFFECT_INVISIBLE; }
    }
    if (EFFECTS_OF(member) & EFFECT_INVIS_UNDEAD) {
        g_party[member].effect_timer[9] = 0;
        EFFECTS_OF(member) &= ~EFFECT_INVIS_UNDEAD;
        g_portrait_dirty[member] = 1;
    }
}

#undef EFFECTS_OF

extern void combat_damage_monster(struct monster_damage_view *monster, unsigned char *monster_type, int monster_index, int damage, int mode);
#include <stdio.h>
#include "world.h"
#define MONSTERS_AS_HP ((struct monster_hp_view *)g_monsters)
#define PARTY_BYTES ((char *)&g_party)
#define STRENGTH_BASE ((unsigned char *)&g_member0_str)
#define STR_PCT_BASE ((unsigned char *)&g_member0_str_pct)
#define TEMP_HP_BASE ((int *)&g_member0_temp_hp)
#define EFFECTS_BASE ((int *)&g_member0_effects)
/* the item type record (struct item_type) as this function reads it */
struct item_view { unsigned char pad_00[0x31]; signed char sub; unsigned char pad_32[3]; unsigned short grip : 2, speed : 4, pad_bits : 10; unsigned char ac_bonus, dmg_dice, dmg_sides, dmg_add, pad_3b[6]; };
/* the monster instance record as this function reads it */
struct monster_hp_view { char pad_00[0xe]; unsigned short type; short timer, hp; char pad_14[2]; };
  extern char *g_monster_types, g_text_buf[];
extern unsigned char g_item_charges[]; extern signed char g_str_dmg_adj[];
#define g_member0_ready_time ((int *)((char *)&g_party + 414)) /* STANDIN: view, g_party + 0x19e */
#define g_member0_last_damage ((int *)((char *)&g_party + 426)) /* STANDIN: view, g_party + 0x1aa */
extern int g_snd_base_world;
extern int clock_game_ticks(void);
extern void snd_sfx_queue(int, int, int, int), hud_msg_post(char *);
/* Party member `member` attacks with the weapon `weapon` (item number, -1 bare-handed) held in hand `hand`; `target` is the monster
   index, or -1 to pick one (combat_pick_target). The attack breaks Invisibility; in a level without sky (a dungeon) members of
   the rear row (index bit 1) can only reach a monster with a two-handed weapon. Rolls to hit (combat_member_attack_roll) and
   on a hit rolls the damage: bare hands 1d2, weapons by their dice (+ the strength damage bonus: table entry, or for
   exceptional strength 18 of fighter, paladin, ranger and thief the percentile steps 75/90/99), or the dice of the spell items
   0x7e..0x86 (a few play a sound; 0x84 reduces the monster's hit points to the roll; 0x7f is Vampiric Touch: 1d6 per two mage
   levels, and the damage also becomes the member's temporary hit points); monster immunities are applied
   (combat_apply_resistance) and the damage dealt (combat_damage_monster). A miss posts a message. The hand's recovery time is
   the weapon speed times 9 ticks (18 for bare hands and spell items), halved under Haste or Speed, and is set on the
   hand cooldown display; on a hit the hand's ready time and last damage are stored in the member record. Returns the hit result.
   NOTE (original behaviour): the tests against a natural 20 for item 0x4a compare the result of combat_member_attack_roll (0 or 1)
   with 0x14, so its special effects (kill with a charge, triple damage) can never trigger; against monster types 0x17 and 0x1f
   it always deals 2d8+6. */
int party_attack(int member, int hand, unsigned weapon, int target)
{
    int hit; int bonus; int snd_base; int plain_str_adj; int str_dmg_adj; int str_pct; int target_mon; int sfx; struct monster_hp_view *mon; int strength; int damage; char *mon_type; int recovery; int hp_copy; /* STANDIN: declaration order (rough-sort ids) */
    { int cq; cq = hand; hand = cq; } /* STANDIN: copy out and back, +savings on hand */
    if (target == -1) target_mon = combat_pick_target(member);
    else target_mon = target;
    party_break_invisibility(member);
    { int cq; cq = target_mon; target_mon = cq; } /* STANDIN: copy out and back, +savings on target_mon */
    if (B00075618_b1.sky_set == SKY_NONE && target_mon != -1 && (member & 2) && (weapon == -1 || ((struct item_view *)g_item_types)[weapon].grip != ITEM_GRIP_TWO_HANDED)) target_mon = -1;
    hit = 0;
    if (target_mon != -1) {
        mon = &MONSTERS_AS_HP[target_mon];
        sfx = -1;
        mon_type = g_monster_types + mon->type * MONSTER_TYPE_SIZE;
        hit = combat_member_attack_roll(member, mon, mon_type, weapon, 1);
        if (hit) {
            strength = STRENGTH_BASE[member * MEMBER_SIZE];
            str_pct = STR_PCT_BASE[member * MEMBER_SIZE];
            if (STRENGTH_EXCEPTIONAL == strength && (member_has_class(member, CLASS_PALADIN) || member_has_class(member, CLASS_THIEF) || member_has_class(member, CLASS_FIGHTER) || member_has_class(member, CLASS_RANGER))) plain_str_adj = 0;
            else plain_str_adj = 1;
            if (plain_str_adj) str_dmg_adj = g_str_dmg_adj[strength];
            else if (0x4b >= str_pct) str_dmg_adj = 3;
            else if (str_pct <= 0x5a) str_dmg_adj = 4;
            else if (str_pct <= 0x63) str_dmg_adj = 5;
            else str_dmg_adj = 6;
            { int cq; cq = str_dmg_adj; str_dmg_adj = cq; } /* STANDIN: copy out and back, +savings on str_dmg_adj */
            bonus = 0;
            if (weapon == -1) damage = FUN_0002c328(1, 2, 0, 0);
            else if (weapon >= ITEM_SPELL_FIRST && weapon <= ITEM_SPELL_LAST) {
                switch (weapon) {
                case 0x81: damage = FUN_0002c328(1, 8, 0, 0); break;
                case 0x82: damage = FUN_0002c328(2, 8, 1, 0); sfx = 9; break;
                case 0x83: damage = FUN_0002c328(3, 8, 3, 0); sfx = 9; break;
                case 0x7e: damage = FUN_0002c328(1, 4, 0, 0); break;
                case 0x85: damage = FUN_0002c328(1, 4, 4, 2); break;
                case 0x80: sfx = 0xc; damage = FUN_0002c328(2, 6, 0, 0); break;
                case 0x84:
                    damage = FUN_0002c328(1, 4, 0, 0);
                    sfx = 0x24;
                    if (mon->hp > damage) mon->hp = damage;
                    damage = 0;
                    break;
                case 0x86: damage = FUN_0002c328(1, 10, 0, 0); break;
                case 0x7f: damage = FUN_0002c328(party_class_level(4, member) / 2 + 1, 6, 0, 0); break;
                }
            } else damage = FUN_0002c328(((struct item_view *)g_item_types)[weapon].dmg_dice, ((struct item_view *)g_item_types)[weapon].dmg_sides, bonus + ((struct item_view *)g_item_types)[weapon].dmg_add, str_dmg_adj);
            if (sfx != -1) {
                snd_base = g_snd_base_combat; /* STANDIN: sound base through a named local (rough-sort entry moved) */
                snd_sfx_queue(snd_base + sfx, 0xff, 0, 0);
            }
            if (weapon == 0x4a) {
                if (mon->type == 0x17 || mon->type == 0x1f) {
                    if (hit == 0x14) {
                        if (g_item_charges[((struct item_view *)g_item_types)[weapon].sub]) {
                            hp_copy = mon->hp; /* STANDIN: copy through a named temp (+1 in-block node) */
                            damage = hp_copy;
                            g_item_charges[((struct item_view *)g_item_types)[weapon].sub]--;
                        }
                    } else damage = FUN_0002c328(2, 8, 6, 0);
                } else if (0x14 == hit && g_item_charges[((struct item_view *)g_item_types)[weapon].sub]) {
                    g_item_charges[((struct item_view *)g_item_types)[weapon].sub]--;
                    damage *= 3;
                }
            } else damage = combat_apply_resistance(damage, mon_type, weapon);
            combat_damage_monster(mon, mon_type, target_mon, damage, 0);
            if (0x7f == weapon) TEMP_HP_BASE[member * 0x92] = damage;
            goto timing;
        }
        sprintf(g_text_buf, g_fmt_member_misses, PARTY_BYTES + member * MEMBER_SIZE, mon->type * MONSTER_TYPE_SIZE + g_monster_types);
        hud_msg_post(g_text_buf);
    }
    snd_sfx_queue(g_snd_base_world + 9, 0xff, 1, 1);
timing:
    if (weapon == -1 || (ITEM_SPELL_FIRST <= weapon && weapon <= ITEM_SPELL_LAST)) recovery = 0x12;
    else recovery = ((struct item_view *)g_item_types)[weapon].speed * 9;
    if ((EFFECT_HASTE | EFFECT_SPEED) & EFFECTS_BASE[member * 0x92]) recovery /= 2;
    if (hit) {
        *(int *)((char *)g_member0_ready_time + hand * 4 + member * MEMBER_SIZE) = clock_game_ticks() + recovery / 2;
        *(int *)((char *)g_member0_last_damage + hand * 4 + member * MEMBER_SIZE) = damage;
    }
    hud_set_hand_cooldown(member, hand, 0, recovery);
    return hit;
}

#undef MONSTERS_AS_HP
#undef PARTY_BYTES
#undef STRENGTH_BASE
#undef STR_PCT_BASE
#undef TEMP_HP_BASE
#undef EFFECTS_BASE

/* Data of these modules: message formats, charge counts and the rule tables (hit points, THAC0, strength, saving throws). */
char *g_fmt_loses_level = "%s loses a level.";
char *g_fmt_monster_misses = "%s swings and misses.";
char *g_fmt_gains_level = "%s gains a level.";
char *g_fmt_member_misses = "%s swings at %s and misses.";
/* charges left per charged item type (index = item type byte +0x31) */
unsigned char g_item_charges[14] = { 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc, 0xc };
/* hit point bonus per level by constitution score; indexed class group (class code / 3) * 19 + constitution */
signed char g_con_hp_bonus[39] = {
    0xc, -3, -2, -2, -1, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    2, 3, 4, 5, -3, -2, -2, -1, -1, -1, 0, 0, 0, 0, 0, 0,
    0, 0, 1, 2, 2, 2, 2
};
/* hit die per class code (fighter, paladin, ranger: d10; cleric: d8; mage: d4; thief: d6) */
signed char g_class_hit_die[6] = { 10, 10, 10, 8, 4, 6 };
/* THAC0 tables: two bytes per class code (levels per step, points per step), see advance_thac0 */
unsigned char g_thac0_table = 1;
unsigned char g_thac0_table_div0 = 1;
unsigned char g_thac0_table_rest[9] = { 1, 1, 1, 1, 2, 3, 1, 3, 1 };   /* no name in the sources */
/* to-hit adjustment by strength score (AD&D 2e table 1) */
signed char g_str_hit_adj[25] = { 2, -5, -3, -3, -2, -2, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 3, 3, 4, 4, 5, 6 };
/* damage adjustment by strength score (AD&D 2e table 1) */
signed char g_str_dmg_adj[51] = {
    7, -4, -2, -1, -1, -1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 1, 2, 7, 8, 9, 10, 0xb, 0xc, 0xe, -3, -2, -2, -1, -1, -1,
    0, 0, 0, 0, 0, 0, 0, 0, 1, 2, 3, 4, 5, 5, 6, 6,
    6, 7, 7
};
/* which party member (0 left front, 1 right front, 4..7: random choices, 5 = front pair) a monster attacks by relative direction */
unsigned char g_monster_target_by_dir[10] = { 5, 0, 5, 0, 5, 1, 5, 1 };
/* saving throws vs death/paralysis/poison: per class code a row of 23 entries (4 bytes) by level, see combat_saving_throw */
int g_save_death_table = 0x10;
unsigned char g_save_death_table_rest[548] = { 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 0x10, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 0x10, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 3, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
/* saving throws vs spells, same layout */
int g_save_spell_table = 0x13;
unsigned char g_save_spell_table_rest[548] = { 0x11, 0, 0, 0, 0x11, 0, 0, 0, 0x10, 0, 0, 0, 0x10, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 0x13, 0, 0, 0, 0x11, 0, 0, 0, 0x11, 0, 0, 0, 0x10, 0, 0, 0, 0x10, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 0x13, 0, 0, 0, 0x11, 0, 0, 0, 0x11, 0, 0, 0, 0x10, 0, 0, 0, 0x10, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 0xf, 0, 0, 0, 0xf, 0, 0, 0, 0xf, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xe, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xc, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 0xa, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 8, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 6, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 4, 0, 0, 0, 0xf, 0, 0, 0, 0xf, 0, 0, 0, 0xf, 0, 0, 0, 0xf, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xd, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 0xb, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 9, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 7, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0, 5, 0, 0, 0 };   /* no name in the sources */
