/* @modular CODE2 */
#include "c2state.h"
#include "c2res.h"
#include "bssalign.h"
extern int g_ui_saved_panel_right;
extern int g_ui_saved_panel_left;
/* @fragment CODE2:m186c4:2 */
#include "codes.h"
#include "keys.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spell.h"
#include "c2view.h"
#include "c2world.h"

/* Spells and missiles: timed effect expiry for party members, projectiles (launch, flight checks against monsters and the party, sounds),
   target picking with the mouse, and the spell effect functions with their dispatcher spell_cast.
   Main entry points: spell_cast, spell_effect_expire, party_expire_effects, missile_launch, missile_hit_monsters, missile_hit_party. */
#include "chars.h"
#include "spells.h"
#define SPELL_EFFECT_COUNT      0x1a    /* timed effect bits 0..25 of struct party_member.effects */
#define ITEM_EFFECT_COUNT       9       /* spell item effects 0..8 (g_spell_item_ids) */
#define DOOR_LOCKED             0x40    /* flag bit of a door object (type 1) */
#define CLICK_AREA_X0                 4       /* mouse area of the 3D view: x 4 .. 0x103, y 0x20 .. 0x11f */
#define CLICK_AREA_X1                 0x104
#define CLICK_AREA_Y0                 0x20
#define CLICK_AREA_Y1                 0x120
#define CLICK_AREA_MID_Y              0xa0
#define PARTY_HIT_RADIUS        0x8fa0  /* 16.16: distance within which a missile can hurt the party */
#define TEN_CELLS               0xa0000 /* 16.16 */
#define RAY_STEP                0xa000  /* 16.16: step of a spell ray */
#define WIZARD_EYE_STEP         0x5000  /* 16.16: step of the Wizard Eye view */
/* spell numbers (see MAGE_SPELL / PRIEST_SPELL in codes.h) of the spells this module handles by number */

/* The timed spell item effect `effect` (0..8, see g_spell_item_ids) of party member `member` has run out: takes the matching item
   out of whichever hand holds it (hud_clear_hand). */
void spell_item_expire(int member, int effect)
{
    if (g->party[member].inv[SLOT_HAND0] == g_spell_item_ids[effect]) hud_clear_hand(member, 0);
    if (g->party[member].inv[SLOT_HAND1] == g_spell_item_ids[effect]) hud_clear_hand(member, 1);
}

#include <string.h>
#include <stdio.h>
 extern char *g_effect_possessive_fmt, *g_effect_wears_off; /* STANDIN: g_portrait_dirty (the four portrait-redraw flags) is declared as a scalar byte and indexed as (&g_portrait_dirty)[k]: under -oa a function that stores it only as a scalar (ui_hide_side_panels, ui_restore_side_panels, ...) gets its zero-savings memory node, one that takes its address gets none - as with the old per-file array / scalar declarations */
extern int g_light_boost, g_see_illusions_count; extern short g_detect_undead_count, g_detect_enemies_count;
/* Timed effect bit `effect` (EFFECT_* bit number) of party member `member` ends: toggles the bit off, posts "<name>'s <effect>
   wears off.", clears its timer and undoes what it did: Light effects (1, 10) restore the lighting boost; 6 lowers the counter at
   +0x1f2; 11 clears the second absorption pool; 12 and 13 take back the strength and dexterity boosts; 17, 18, 20 and 25 lower
   the party-wide counters for see illusions, detect undead, detect magic and detect enemies (20 also refreshes the portraits);
   21 clears the party-wide effect bit 0x200000 on all four members; 23 takes back the giant strength bonus. */
void spell_effect_expire(int member, unsigned effect)
{
    g->party[member].effects ^= 1 << effect;
    sprintf(g_text_buf, g_effect_possessive_fmt, g->party[member].name);
    res_string_get(g_text_buf + strlen(g_text_buf), effect + 0x24c);
    strcat(g_text_buf, g_effect_wears_off);
    hud_msg_post(g_text_buf);
    (&g_portrait_dirty)[member] = 1;
    g->party[member].effect_timer[effect] = 0;
    switch (effect) {
    case 1:
    case 10:
        shade_set_boost(g_light_boost);
        break;
    case 6:
        g->party[member].unk_1f2--;
        break;
    case 11:
        g->party[member].absorb_extra = 0;
        break;
    case 12:
        member_add_strength(member, -g->party[member].strength_boost);
        break;
    case 13:
        g->party[member].ability[ABIL_DEX][1] -= g->party[member].dex_boost;
        break;
    case 17:
        g_see_illusions_count--;
        break;
    case 18:
        g_detect_undead_count--;
        break;
    case 20:
        (&g_portrait_dirty)[0] = 1;
        (&g_portrait_dirty)[1] = 1;
        (&g_portrait_dirty)[2] = 1;
        (&g_portrait_dirty)[3] = 1;
        g_detect_magic_count--;
        break;
    case 21:
        (&g_portrait_dirty)[0] = 1;
        (&g_portrait_dirty)[1] = 1;
        (&g_portrait_dirty)[2] = 1;
        (&g_portrait_dirty)[3] = 1;
        g->party[0].effects &= ~0x200000;
        g->party[1].effects &= ~0x200000;
        g->party[2].effects &= ~0x200000;
        g->party[3].effects &= ~0x200000;
        break;
    case 23:
        member_add_strength(member, -g->party[member].giant_strength_saved);
        break;
    case 25:
        g_detect_enemies_count--;
        break;
    }
}

#include "dice.h"
extern int member_base_strength(int);
/* Called as game time passes: for every member who is not dead or gone, ends the spell item effects whose timers have run
   out (spell_item_expire), restores one point of drained strength when the strength drain timer has passed (and schedules the
   next recovery 2d4 x 10 hours later while the strength is still below the base value), and ends every timed effect whose end
   tick has passed (spell_effect_expire). */
void party_expire_effects(void)
{
    int now, member, effect, delay;
    now = clock_game_ticks();
    for (member = 0; member < 4; member++) {
        if (g->party[member].status >= MEMBER_DEAD) continue;
        if (g->party[member].item_effects) {
            for (effect = 0; effect < ITEM_EFFECT_COUNT; effect++) {
                if (g->party[member].item_timer[effect] && g->party[member].item_timer[effect] <= now) {
                    g->party[member].item_effects ^= 1 << effect;
                    (&g_portrait_dirty)[member] = 1;
                    g->party[member].item_timer[effect] = 0;
                    spell_item_expire(member, effect);
                }
            }
        }
        if (g->party[member].str_drain_tick && g->party[member].str_drain_tick <= now) {
            member_add_strength(member, 1);
            g->party[member].str_drain_tick = 0;
            if (member_base_strength(member) != g->party[member].ability[ABIL_STR][0]) {
                delay = dice_roll(2, 4, 0, 0) * CLOCK_TICKS_PER_TEN_HOURS;
                g->party[member].str_drain_tick = clock_game_ticks() + delay;
            }
        }
        if (g->party[member].effects) {
            for (effect = 0; effect < SPELL_EFFECT_COUNT; effect++) {
                if (g->party[member].effect_timer[effect] > 0 && g->party[member].effect_timer[effect] <= now) spell_effect_expire(member, effect);
            }
        }
    }
}
/* @modular CODE2 */
#include <stdlib.h>
#include "world.h"
extern int g_missile_count, g_party_x, g_party_y, g_snd_base_combat; extern unsigned char g_world_active;
extern void missile_launch(int type, int dir, int caster, int row, int col);
void missile_remove(int index);
#include "world.h"
  extern struct monster_type *g_monster_types;
#include "records.h"
extern int dice_roll(int, int, int, int); extern void combat_damage_monster(struct monster *, unsigned char *, int, int, int);
#pragma aux dice_roll modify [ebx ecx edx];
#include "world.h"
#include "dice.h"
/* @fragment CODE2:m186c4:4 */

extern void hud_msg_draw(void), gfx_page_show_back(void), hud_msg_expire(void), ui_click_flush(void); extern int mouse_poll_buttons(void);
extern unsigned char g_opt_step_movement; extern char *g_cast_where_prompt; extern short g_mouse, g_mouse_col; extern int g_party_facing;
#include "c2rules.h"
/* Asks the player for a direction (the UI half of the direction picker; what a click means is the rule
   spell_direction_of_click, step 3.11). With step movement off: posts the prompt and waits for a mouse click inside the
   view; mode 1 returns a bearing in degrees 0..359, mode 0 the view column 0..255. With step movement on nothing is asked:
   spell_direction_default (the party facing in mode 1, the middle column 0x80 in mode 0). */
int spell_pick_direction(int mode)
{
    int bearing;
    if (g_opt_step_movement == 0) {
        hud_msg_post(g_cast_where_prompt);
        hud_msg_draw();
        gfx_page_show_back();
        do {
            while (mouse_poll_buttons()) ;
            while (!mouse_poll_buttons()) ;
            bearing = spell_direction_of_click(mode, g_mouse, g_mouse_col);
        } while (bearing == -1);
        hud_msg_expire();
        ui_click_flush();
    } else bearing = spell_direction_default(mode);
    return bearing;
}

extern int view_sprite_screen_box(struct draw_entry *, int);
extern struct draw_entry g_view_draw_list[2][400];
extern int g_draw_page;
/* Finds the hostile monster drawn under the point (x, y) of the view: walks the previous frame's draw list from the last drawn entry
   backwards and returns the monster index of the first visible hostile whose screen box contains the point, or -1. */
int spell_monster_at_point(int x, int y)
{
    int order, entry; struct draw_entry *ent;
    for (order = g_view_draw_count[g_draw_page ^ 1] - 1; order >= 0; order--) {
        for (entry = 0; entry < g_view_draw_count[g_draw_page ^ 1]; entry++) {
            if (g_view_draw_list[g_draw_page ^ 1][entry].order == order) break;
        }
        ent = &g_view_draw_list[g_draw_page ^ 1][entry];
        if (ent->kind == 0 && mon_type_is_hostile(g->monsters[ent->index].type) && view_sprite_screen_box(ent, 0)
            && x >= ent->top && x < ent->bottom && y >= ent->left && y < ent->right)
            return ent->index;
    }
    return -1;
}

extern short g_mouse_buttons;

/* Lets the player pick a visible monster with the mouse (the UI half of the monster picker; the rules are
   spell_view_has_monster and spell_monster_at_click, step 3.11). Gives up with -1 at once when the previous frame's draw
   list has no monster sprite entry; otherwise posts the prompt and waits for clicks until one hits a hostile monster;
   Escape or the right button cancels. Returns the monster index, or -1 when none is visible or the choice was cancelled. */
int spell_pick_monster(void)
{
    int picked, cancelled;
    if (!spell_view_has_monster()) {
        hud_msg_post(g_cast_no_monsters);
        hud_msg_draw();
        return -1;
    }
    hud_msg_post(g_cast_pick_monster);
    picked = -1;
    cancelled = 0;
    hud_msg_draw();
    gfx_page_show_back();
    do {
        while (mouse_poll_buttons()) {
            if (eng_key_peek() == KEY_ESCAPE) { cancelled = 1; break; }
        }
        if (cancelled) break;
        while (!mouse_poll_buttons()) {
            if (eng_key_peek() == KEY_ESCAPE) { cancelled = 1; break; }
        }
        if (cancelled) break;
        if (g_mouse_buttons & 2) break;
        picked = spell_monster_at_click(g_mouse, g_mouse_col);
    } while (picked == -1);
    hud_msg_expire();
    ui_click_flush();
    return picked;
}

#include "chars.h"

/* Moves one of two items into the first free pack slot of `member`: item_a when `take_a` is set (returns 0), else item_b (returns 1). When
   the pack (PACK_SLOTS slots) is full the chosen item is dropped on the floor at the party position instead (floor_item_drop, with
   ident_a / ident_b, the identified flags the caller read from the hand slots). Used to clear a hand before a spell fills it. */
int party_give_item_or_drop(int item_a, int item_b, int ident_a, int ident_b, int take_a, int member)
{
    int slot, result;
    for (slot = 0; slot < PACK_SLOTS; slot++) {
        if (g->party[member].inv[slot] == -1) {
            if (take_a) { result = 0; g->party[member].inv[slot] = item_a; }
            else { result = 1; g->party[member].inv[slot] = item_b; }
            break;
        }
    }
    if (slot == PACK_SLOTS) {
        if (take_a) { floor_item_drop(0x80, item_a, ident_a, g_party_x, g_party_y, 1, 0); result = 0; }
        else { floor_item_drop(0x80, item_b, ident_b, g_party_x, g_party_y, 1, 0); result = 1; }
    }
    return result;
}


/* Puts a spell-conjured item into the hands of `member`. Returns 0 (nothing changed) when the item effect `effect_bit` (-1: none) is already
   active on the member or when neither hand can be replaced; a hand holding a spell item (ITEM_SPELL_FIRST..ITEM_SPELL_LAST) is never replaced.
   Item 0x80 takes both hands, what they held going to the pack or the floor (party_give_item_or_drop). Item 0xa5 (a shield) goes
   into each hand that holds ammunition (ITEM_CLASS_BULLET) other than the item itself; an empty hand does not take it (as coded). Any other
   item goes into the first hand when that is empty, else the second when that is empty, else it replaces the first hand (second when the
   first is blocked), the old item going to the pack or the floor; when it lands in the second hand the member's g_open_container record is
   cleared. The item's identified flag is cleared, both hand boxes are redrawn, sound `sound` plays when non-negative, and when
   `effect_bit` is not -1 that item effect bit is set with the end time now + dur_units * unit_ticks in item timer `timer_slot`. */
int spell_conjure_hand_item(int item, int member, int sound, int effect_bit, int timer_slot, int dur_units, int unit_ticks)
{
    unsigned hand0, hand1; int ident0, ident1, hand0_ok, hand1_ok, hand, result;

    hand0 = g->party[member].inv[SLOT_HAND0];
    hand1 = g->party[member].inv[SLOT_HAND1];
    ident0 = party_slot_identified(member, SLOT_HAND0);
    ident1 = party_slot_identified(member, SLOT_HAND1);
    if (effect_bit != -1 && (g->party[member].item_effects & effect_bit)) return 0;
    result = 1;
    hand1_ok = 1;
    hand0_ok = 1;
    hand = 0;
    if (hand0 >= ITEM_SPELL_FIRST && hand0 <= ITEM_SPELL_LAST) hand0_ok = 0;
    if (hand1 >= ITEM_SPELL_FIRST && hand1 <= ITEM_SPELL_LAST) hand1_ok = 0;
    if (!hand0_ok && !hand1_ok) return 0;
    if (item == 0xa5) {
        if (!hand0_ok || hand0 == -1 || ITEMS[hand0].cls != ITEM_CLASS_BULLET || hand0 == item) hand0_ok = 0;
        if (!hand1_ok || hand1 == -1 || ITEMS[hand1].cls != ITEM_CLASS_BULLET || hand1 == item) hand1_ok = 0;
    } else if (item == 0x80) {
        if (!hand0_ok || !hand1_ok) return 0;
        if (hand0_ok && hand0 != -1) party_give_item_or_drop(hand0, hand1, ident0, ident1, 1, member);
        if (hand1_ok && hand1 != -1) party_give_item_or_drop(hand0, hand1, ident0, ident1, 0, member);
        hand = 1;
    } else if (hand0 == -1) hand = 0;
    else if (hand1 == -1) hand = 1;
    else hand = party_give_item_or_drop(hand0, hand1, ident0, ident1, hand0_ok, member);
    if (hand == 1) {
        g_open_container[member].kind = -1;
        g_open_container[member].type = -1;
        g_open_container[member].state = -1;
        g_open_container[member].item = -1;
    }
    if (item == 0x80) {
        g->party[member].inv[SLOT_HAND0] = item;
        g->party[member].inv[SLOT_HAND1] = item;
        party_set_slot_identified(member, SLOT_HAND0, 0);
        party_set_slot_identified(member, SLOT_HAND1, 0);
    } else if (item == 0xa5) {
        if (!hand0_ok && !hand1_ok) result = 0;
        else {
            if (hand0_ok) {
                g->party[member].inv[SLOT_HAND0] = item;
                party_set_slot_identified(member, SLOT_HAND0, 0);
            }
            if (hand1_ok) {
                g->party[member].inv[SLOT_HAND1] = item;
                party_set_slot_identified(member, SLOT_HAND1, 0);
            }
        }
    } else {
        g->party[member].inv[SLOT_HAND0 + hand] = item;
        party_set_slot_identified(member, hand + SLOT_HAND0, 0);
        result = 1;
    }
    hud_draw_hand_button(member, hand, -1);
    hud_draw_hand_button(member, hand ^ 1, -1);
    if (sound >= 0) {
        snd_sfx_queue(g_snd_base_combat + sound, 0xff, 0, 1);
        snd_sfx_flush_queue();
    }
    gfx_page_copy_region(g_draw_page, 0x114, hand * 33 + 4 + member % 2 * 0x35 + member / 2 * 0xd3, 0x20, 0x10);
    gfx_page_copy_region(g_draw_page, 0x114, (hand ^ 1) * 33 + 4 + member % 2 * 0x35 + member / 2 * 0xd3, 0x20, 0x10);
    if (effect_bit != -1) {
        g->party[member].item_effects |= effect_bit;
        g->party[member].item_timer[timer_slot] = dur_units * unit_ticks + clock_game_ticks();
    }
    return result;
}

extern int g_res_base_hud;
/* Plays the spell effect animation `anim_index` (g_spell_fx_anims: image, position, frame sequence) over the portrait of party member
   `who`, or over every member still alive when `all_members` is set; one frame per three ticks. Animation 5 is drawn twice, the second copy
   0x21 lower. */
void spell_play_fx(int who, int anim_index, int all_members)
{
    struct spell_fx_anim *anim; unsigned char *frame, *frame_all, *frame_ptr; int panel_y, step, step_all, member;
    anim = &g_spell_fx_anims[anim_index];
    frame = anim->frames;
    if (!all_members) {
        panel_y = who % 2 * 0x35 + who / 2 * 0xd3;
        for (step = 0; step < anim->frame_count; step++) {
            sys_frame_mark();
            (&g_portrait_dirty)[who] = 1;
            hud_draw_party_panels(0);
            gfx_draw_res(*frame, anim->x, panel_y + anim->y, g_res_base_hud + anim->image, 0);
            if (anim_index == 5) gfx_draw_res(*frame, anim->x, panel_y + 0x21 + anim->y, g_res_base_hud + anim->image, 0);
            gfx_page_copy_region(g_draw_page, 0x113, panel_y, 0x7d, 0x35);
            snd_sfx_flush_queue();
            frame++;
            sys_wait_ticks(3, 0);
        }
    } else {
        for (step_all = 0, frame_all = frame; step_all < anim->frame_count; frame_all++, step_all++) {
            sys_frame_mark();
            frame_ptr = frame_all;
            for (member = 0; member < 4; member++) {
                if (g->party[member].status < MEMBER_DEAD) {
                    panel_y = member % 2 * 0x35 + member / 2 * 0xd3;
                    (&g_portrait_dirty)[member] = 1;
                    hud_draw_party_panels(0);
                    gfx_draw_res(*frame_ptr, anim->x, panel_y + anim->y, g_res_base_hud + anim->image, 0);
                    if (anim_index == 5) gfx_draw_res(*frame_ptr, anim->x, panel_y + 0x21 + anim->y, g_res_base_hud + anim->image, 0);
                }
            }
            gfx_page_copy_region(g_draw_page, 0x113, 0, 0x7d, 0x140);
            snd_sfx_flush_queue();
            sys_wait_ticks(3, 0);
        }
    }
    (&g_portrait_dirty)[who] = 1;
    hud_draw_party_panels(0);
    gfx_page_copy_region(g_draw_page, 0x113, panel_y, 0x7d, 0x35);
}

#pragma aux dice_roll modify [ebx ecx edx];
/* Applies a healing or cure effect to member `target` for spell number `spell` cast by member `caster`. -1: a healing potion (1d4 + 8
   hit points, cures disease and poison). SPELL_RAISE_DEAD: only for a dead member who is not gone and not an elf (message otherwise);
   refused when one of the three level slots is 0; costs one point of the current Constitution and leaves 1 hit point.
   SPELL_CURE_LIGHT, SPELL_CURE_SERIOUS, SPELL_CURE_CRITICAL: 1d8, 2d8+1, 3d8+3 hit points, the maximum when the caster has the 0x8000 bonus
   flag (which is then used up). SPELL_HEAL: all ailments cleared, full hit points. SPELL_NEUTRALIZE_POISON, SPELL_CURE_DISEASE,
   SPELL_REMOVE_PARALYSIS: clear that ailment. SPELL_LAY_ON_HANDS: twice the caster's paladin level in hit points. Hit points never exceed
   the maximum. Returns 0 when a resurrection was refused, else 1.
   NOTE (original behaviour): the "maximum" of Cure Serious Wounds is 16 although 2d8+1 can roll 17; the resurrection test
   `current Constitution - rolled Constitution < 5` has the operands the wrong way round for a loss counter. */
int spell_apply_cure(int spell, int target, int caster)
{
    struct party_member *pm = &g->party[target], *pc = &g->party[caster];
    int result = 1;
    int amount;
    switch (spell) {
    case -1:
        pm->status &= ~(MEMBER_POISONED | MEMBER_DISEASED);
        pm->hp += dice_roll(1, 4, 0, 8);
        if (pm->hp > pm->hp_max) pm->hp = pm->hp_max;
        break;
    case SPELL_RAISE_DEAD:
        if (!(pm->status & MEMBER_DEAD)) {
            sprintf(g_text_buf, g_member_still_alive, pm->name);
            result = 0;
            hud_msg_post(g_text_buf);
            break;
        }
        if (pm->status & MEMBER_GONE) break;
        if (pm->race != RACE_ELF) {
            if (pm->level[0] == 0 || pm->level[1] == 0 || pm->level[2] == 0) {
                sprintf(g_text_buf, g_member_not_resurrectable, pm->name);
                hud_msg_post(g_text_buf);
                result = 0;
            } else if (pm->ability[ABIL_CON][1] && pm->ability[ABIL_CON][1] - pm->ability[ABIL_CON][0] < 5) {
                pm->hp = 1;
                pm->status &= ~MEMBER_DEAD;
                (&g_portrait_dirty)[target] = 1;
                pm->ability[ABIL_CON][1]--;
                sprintf(g_text_buf, g_member_resurrected, pm->name);
                result = 1;
                hud_msg_post(g_text_buf);
            } else {
                sprintf(g_text_buf, g_member_not_resurrectable, pm->name);
                result = 0;
                hud_msg_post(g_text_buf);
            }
        } else {
            hud_msg_post(g_no_resurrect_elf);
            result = 0;
        }
        break;
    case SPELL_CURE_LIGHT:
        amount = dice_roll(1, 8, 0, 0);
        if (pc->effects & EFFECT_MAX_CURE) {
            pc->effects &= ~EFFECT_MAX_CURE;
            amount = 8;
        }
        pm->hp += amount;
        if (pm->hp > pm->hp_max) pm->hp = pm->hp_max;
        break;
    case SPELL_CURE_SERIOUS:
        amount = dice_roll(2, 8, 0, 1);
        if (pc->effects & EFFECT_MAX_CURE) {
            amount = 0x10;
            pc->effects &= ~EFFECT_MAX_CURE;
        }
        pm->hp += amount;
        if (pm->hp > pm->hp_max) pm->hp = pm->hp_max;
        break;
    case SPELL_CURE_CRITICAL:
        amount = dice_roll(3, 8, 0, 3);
        if (pc->effects & EFFECT_MAX_CURE) {
            amount = 0x1b;
            pc->effects &= ~EFFECT_MAX_CURE;
        }
        pm->hp += amount;
        if (pm->hp > pm->hp_max) pm->hp = pm->hp_max;
        break;
    case SPELL_HEAL:
        pm->status &= 0x1c0;
        (&g_portrait_dirty)[target] = 1;
        pm->hp = pm->hp_max;
        break;
    case SPELL_NEUTRALIZE_POISON:
        if (pm->status & MEMBER_POISONED) pm->status &= ~MEMBER_POISONED;
        break;
    case SPELL_CURE_DISEASE:
        if (pm->status & MEMBER_DISEASED) pm->status &= ~MEMBER_DISEASED;
        break;
    case SPELL_REMOVE_PARALYSIS:
        if (pm->status & MEMBER_PARALYSED) pm->status &= ~MEMBER_PARALYSED;
        break;
    case SPELL_LAY_ON_HANDS:
        amount = party_class_level(CLASS_PALADIN, caster) * 2;
        pm->hp += amount;
        if (pm->hp > pm->hp_max) pm->hp = pm->hp_max;
        break;
    }
    return result;
}

#include "c2rules.h"
/* Asks which member should receive a spell (click on a portrait; the right button cancels) and applies it. `spell_or_effect` is the effect
   bit number (index of effect_timer) for a timed buff and the spell number for a cure; `effect_mask` is the effect bit to set (-1 for a
   cure). A click is valid depending on the spell: raise dead needs a member who is not gone, the cures for paralysis / poison / disease
   need that ailment, everything else needs a living member (an invalid click is ignored). On a valid click: sound `sound` plays when
   non-negative, animation `anim` plays (spell_play_fx), then a buff sets the effect bit with the end time now + duration * tick_unit
   (no timer when duration is 0; Stoneskin adds 1d4 + half the caster's mage level to the counter at +0x1f2, bit 0x800 adds 1d8 to
   the second absorption pool) and a cure (`is_cure` set, or no animation) goes to spell_apply_cure. Armour (effect 0) then clears
   its timer and sets the armour absorption pool to the target's mage level + 8. The spell panels are hidden while asking.
   Returns 1 when applied, 0 when cancelled (the callers count 0 as a failed cast), or the result of spell_apply_cure.
   NOTE (original behaviour): the Armour pool uses the target's mage level, not the caster's; the SPELL_SLOW_POISON test can never match
   (the buff is passed with effect number 0x10). */
int spell_cast_on_member(int effect_mask, int spell_or_effect, int anim, int duration, int sound, int caster, int is_cure, int tick_unit)
{
    int target, saved_panel0, done, saved_panel1, result;

    (&g_portrait_dirty)[0] = 1;
    (&g_portrait_dirty)[1] = 1;
    (&g_portrait_dirty)[2] = 1;
    (&g_portrait_dirty)[3] = 1;
    saved_panel0 = g_spellpanel_open;
    g_spellpanel_open = 0;
    saved_panel1 = g_spellpanel_open_1;
    g_spellpanel_open_1 = 0;
    hud_draw_party_panels(1);
    hud_msg_post(g_cast_pick_member);
    hud_msg_draw();
    done = 0;
    result = 1;
    while (!done) {
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        if (g_mouse_buttons & 2) {
            result = 0;
            done = 1;
        } else {
            target = spell_member_at_click(g_mouse, g_mouse_col);
            if (target != -1 && spell_member_targetable(spell_or_effect, target)) {
                if (sound >= 0) snd_sfx_queue(g_snd_base_combat + sound, 0xff, 0, 1);
                if (anim >= 0) {
                    spell_play_fx(target, anim, 0);
                    if (!is_cure) spell_member_effect_apply(effect_mask, spell_or_effect, duration, caster, tick_unit, target);
                    else result = spell_apply_cure(spell_or_effect, target, caster);
                } else result = spell_apply_cure(spell_or_effect, target, caster);
                spell_member_cast_end(spell_or_effect, target);
                done = 1;
            }
        }
    }
    hud_msg_expire();
    g_spellpanel_open = saved_panel0;
    g_spellpanel_open_1 = saved_panel1;
    (&g_portrait_dirty)[0] = 1;
    (&g_portrait_dirty)[1] = 1;
    (&g_portrait_dirty)[2] = 1;
    (&g_portrait_dirty)[3] = 1;
    if (g_spellpanel_open) g_spellpanel_open = 2;
    if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
    hud_draw_party_panels(1);
    ui_click_flush();
    return result;
}

extern unsigned char g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right; extern void hud_draw_party_panels(int);
/* Marks the four portraits dirty, remembers which of the two spell panels were open and closes them, then redraws the party panels. */
void ui_hide_side_panels(void)
{
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    g_ui_saved_panel_left = g_spellpanel_open;
    g_spellpanel_open = 0;
    g_ui_saved_panel_right = g_spellpanel_open_1;
    g_spellpanel_open_1 = 0;
    hud_draw_party_panels(1);
}

/* Reopens the spell panels saved by ui_hide_side_panels (flagged for a full redraw), marks the portraits dirty and redraws. */
void ui_restore_side_panels(void)
{
    g_spellpanel_open = g_ui_saved_panel_left;
    g_spellpanel_open_1 = g_ui_saved_panel_right;
    if (g_spellpanel_open) g_spellpanel_open = 2;
    if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    hud_draw_party_panels(1);
}

extern int party_class_level(int, int);
#include "c2rules.h"
/* Party-wide timed buff cast by member `caster` (a priest spell): plays a sound and the spell animation over every member, then gives every
   member who is not gone the effect bit 21 (0x200000) for one game hour per cleric level of the caster. */
void spell_party_buff(int caster)
{
    snd_sfx_queue(g_snd_base_combat + 0x3e, 0xff, 0, 1);
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    g_ui_saved_panel_left = g_spellpanel_open;
    g_spellpanel_open = 0;
    g_ui_saved_panel_right = g_spellpanel_open_1;
    g_spellpanel_open_1 = 0;
    hud_draw_party_panels(1);
    spell_play_fx(caster, 2, 1);
    g_spellpanel_open = g_ui_saved_panel_left;
    g_spellpanel_open_1 = g_ui_saved_panel_right;
    if (g_spellpanel_open) g_spellpanel_open = 2;
    if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    hud_draw_party_panels(1);
    spell_party_buff_apply(caster);
}

/* Invisibility cast by member `caster`: plays a sound and the animation over every member and sets EFFECT_INVISIBLE on the caster (the loop
   visits every member who is not gone, but always sets the bit on the caster). */
void spell_invisibility(int caster)
{
    snd_sfx_queue(g_snd_base_combat + 0x30, 0xff, 0, 1);
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    g_ui_saved_panel_left = g_spellpanel_open;
    g_spellpanel_open = 0;
    g_ui_saved_panel_right = g_spellpanel_open_1;
    g_spellpanel_open_1 = 0;
    hud_draw_party_panels(1);
    spell_play_fx(caster, 2, 1);
    g_spellpanel_open = g_ui_saved_panel_left;
    g_spellpanel_open_1 = g_ui_saved_panel_right;
    if (g_spellpanel_open) g_spellpanel_open = 2;
    if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
    g_portrait_dirty = 1;
    g_portrait_dirty_1 = 1;
    g_portrait_dirty_2 = 1;
    g_portrait_dirty_3 = 1;
    hud_draw_party_panels(1);
    spell_invisibility_apply(caster);
}

/* Strength spell (effect bit 12) cast by `member` on themselves: refuses (returns 0) when the member already has it; otherwise plays sound and
   animation, sets the timer to one game hour per cleric level and raises the strength by 1 + cleric level / 3 (the result is capped at 18, 17
   for race 2), remembering the amount actually added in strength_boost. Returns 1. */
int spell_strength_boost(int member)
{
    int result;
    if (g->party[member].effects & 0x1000) {
        result = 0;
    } else {
        snd_sfx_queue(g_snd_base_combat + 0x1a, 0xff, 0, 1);
        g_portrait_dirty = 1;
        g_portrait_dirty_1 = 1;
        g_portrait_dirty_2 = 1;
        g_portrait_dirty_3 = 1;
        g_ui_saved_panel_left = g_spellpanel_open;
        g_spellpanel_open = 0;
        g_ui_saved_panel_right = g_spellpanel_open_1;
        g_spellpanel_open_1 = 0;
        hud_draw_party_panels(1);
        spell_play_fx(member, 2, 0);
        g_spellpanel_open = g_ui_saved_panel_left;
        g_spellpanel_open_1 = g_ui_saved_panel_right;
        if (g_spellpanel_open) g_spellpanel_open = 2;
        if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
        g_portrait_dirty = 1;
        g_portrait_dirty_1 = 1;
        g_portrait_dirty_2 = 1;
        g_portrait_dirty_3 = 1;
        hud_draw_party_panels(1);
        spell_strength_boost_apply(member);
        result = 1;
    }
    return result;
}

/* Dexterity spell (effect bit 13) cast by `member` on themselves: like spell_strength_boost for dexterity: +1 + cleric level / 3, the result
   capped at 19 for races 2 and 5 and 18 for the others; returns 0 when the member already has it. */
int spell_dexterity_boost(int member)
{
    int result;
    if (g->party[member].effects & 0x2000) {
        result = 0;
    } else {
        snd_sfx_queue(g_snd_base_combat + 0x19, 0xff, 0, 1);
        g_portrait_dirty = 1;
        g_portrait_dirty_1 = 1;
        g_portrait_dirty_2 = 1;
        g_portrait_dirty_3 = 1;
        g_ui_saved_panel_left = g_spellpanel_open;
        g_spellpanel_open = 0;
        g_ui_saved_panel_right = g_spellpanel_open_1;
        g_spellpanel_open_1 = 0;
        hud_draw_party_panels(1);
        spell_play_fx(member, 2, 0);
        g_spellpanel_open = g_ui_saved_panel_left;
        g_spellpanel_open_1 = g_ui_saved_panel_right;
        if (g_spellpanel_open) g_spellpanel_open = 2;
        if (g_spellpanel_open_1) g_spellpanel_open_1 = 2;
        g_portrait_dirty = 1;
        g_portrait_dirty_1 = 1;
        g_portrait_dirty_2 = 1;
        g_portrait_dirty_3 = 1;
        hud_draw_party_panels(1);
        spell_dexterity_boost_apply(member);
        result = 1;
    }
    return result;
}

#include "world.h"
#include "records.h"

/* Wizard Lock: plays a sound, then sets the lock bit (DOOR_LOCKED) of the door object (type 1) in the map cell seen in view column `column`.
   NOTE (original behaviour): the cell's coordinates are computed as pos % width and pos % height; the row should be pos / width. */
void spell_lock_door(int column)
{
    int cell_index = g->view_columns[column].cell;
    int cell_x, cell_y;
    struct cell_object *object;
    cell_x = cell_index % g_level_header.width;
    cell_y = cell_index % g_level_header.height;
    snd_sfx_queue(g_snd_base_combat + 0x49, 0xff, 0, 1);
    object = (struct cell_object *)level_find_cell_object(cell_x, cell_y);
    if (object && object->kind == 1) object->bit6 = 1;     /* DOOR_LOCKED */
}

extern void script_run_trigger(int), hud_party_say(int, int);  extern int interact_lock_key_pickable(int), party_random_able_member(void);

/* Knock on the cell seen in view column `column`: a locked door (object type 1) is unlocked; an unlocked door that has a key number
   is toggled through door_try_toggle (with its open flag forced on during the call); a chest-like object (type 4) whose key is pickable
   runs its script trigger and has flag 4 cleared, otherwise a random able member comments (text 0x320).
   NOTE (original behaviour): the cell's coordinates are computed as pos % width and pos % height; the row should be pos / width. */
void spell_knock(int column)
{
    int cell_index = g->view_columns[column].cell;
    int cell_x, cell_y, saved_open; struct cell_object *object;
    cell_x = cell_index % g_level_header.width;
    cell_y = cell_index % g_level_header.height;
    snd_sfx_queue(g_snd_base_combat + 0x32, 0xff, 0, 1);
    object = (struct cell_object *)level_find_cell_object(cell_x, cell_y);
    if (object) {
        if (object->kind == 1) {
            if (object->bit6) object->bit6 = 0;                 /* DOOR_LOCKED */
            else if (object->key) {
                saved_open = object->enabled;
                object->enabled = 1;
                door_try_toggle(cell_x, cell_y, (unsigned char *)object);
                object->enabled = saved_open;
            }
        } else if (object->kind == 4) {
            if (interact_lock_key_pickable(object->key)) {
                script_run_trigger(object->script);
                object->enabled = 0;
                return;
            }
            hud_party_say(party_random_able_member(), 0x320);
        }
    }
}

/* Dispel Magic on member `who` (-1: all four): skips members who are gone; ends every timed effect bit 0..25 that is set
   (spell_effect_expire: message and side effects), then every active spell item effect (bit and timer cleared, spell_item_expire takes
   the item out of the hand), and finally runs party_expire_effects. The sound is played by the caller. */
void spell_dispel_magic(int who)
{
    int first, end, member, effect;
    if (who == -1) { first = 0; end = 4; }
    else { first = who; end = who + 1; }
    for (member = first; member < end; member++) {
        if (!(g->party[member].status & MEMBER_GONE))
            for (effect = 0; effect < SPELL_EFFECT_COUNT; effect++) if (g->party[member].effects & (1 << effect)) spell_effect_expire(member, effect);
    }
    for (member = first; member < end; member++) {
        if (!(g->party[member].status & MEMBER_GONE))
            for (effect = 0; effect < ITEM_EFFECT_COUNT; effect++) {
                if (g->party[member].item_effects & (1 << effect)) {
                    g->party[member].item_effects ^= 1 << effect;
                    (&g_portrait_dirty)[member] = 1;
                    g->party[member].item_timer[effect] = 0;
                    spell_item_expire(member, effect);
                }
            }
    }
    party_expire_effects();
}

extern void move_step_vector(int *, int *, int, int), view_render_frame(void), gfx_present_page(void); extern short move_can_stand_at(int, int, int);
/* Wizard Eye: plays a sound, then moves the party position forward along its facing in steps of 0x5000 (16.16 units), rendering and
   presenting each frame, until move_can_stand_at fails; the position is then restored and the view redrawn. */
void spell_wizard_eye(void)
{
    int saved_x, saved_y, step[2];
    saved_x = g_party_x;
    saved_y = g_party_y;
    snd_sfx_queue(g_snd_base_combat + 0x48, 0xff, 0, 1);
    while (1) {
        move_step_vector(&step[1], &step[0], WIZARD_EYE_STEP, g_party_facing);
        g_party_x += step[1];
        g_party_y += step[0];
        if (move_can_stand_at(g_party_y, g_party_x, -2) == 0) break;
        view_render_frame();
        gfx_present_page();
    }
    g_party_x = saved_x;
    g_party_y = saved_y;
    view_render_frame();
    gfx_present_page();
}

#include "world.h"
/* Death Spell: rolls 4d20, the number of monsters it may kill. On the 2x2 map cells ending at the party's cell every live hostile monster
   (except type 8 and types flagged unkillable) is struck with its hit points + 1 damage, one count used per kill, until the count is
   used up. The caster `who` is not used. */
void spell_death_spell(int who)
{
    int mon, row_off, col_off, cell_x, cell_y, first_x, first_y, kills_left, cell_index;
    struct monster *m;

    kills_left = dice_roll(4, 20, 0, 0);
    first_x = (g_party_x >> 16) - 1;      /* the party's map column and row (high halves of the 16.16 positions) */
    first_y = (g_party_y >> 16) - 1;
    snd_sfx_queue(g_snd_base_combat + 0x12, 0xff, 0, 1);
    for (row_off = 0; row_off < 2; row_off++) {
        if (first_y + row_off >= 0 && first_y + row_off < g_level_header.height) {
            cell_y = first_y + row_off;
            for (col_off = 0; col_off < 2; col_off++) {
                cell_x = first_x + col_off;
                if (cell_x >= 0 && cell_x < g_level_header.width) {
                    cell_index = g_level_header.width * cell_y + cell_x;
                    for (mon = 0; mon < g_level_header.n_monsters; mon++) {
                        m = &g->monsters[mon];
                        if (!m->absent && mon_type_is_hostile(m->type) && m->type != 8 && m->cell == cell_index) {
                            if (kills_left <= 0) return;
                            if (!(g_monster_types[m->type].flags_31 & 0x80)) {      /* not proof against Death Spell */
                                kills_left--;
                                combat_damage_monster(m, (unsigned char *)&g_monster_types[m->type], mon, m->hp + 1, 0);
                            }
                        }
                    }
                }
            }
        }
    }
}

#define MAP_CELLS ((struct map_cell *)g->level_map)
#define MONSTER_FLAGS(m) (*(int *)&(m)->unk_8) /* STANDIN: view, the monster's flag word at +8 (MONSTER_*): struct monster has no member for it (4.H) */
#define MONSTER_TYPE_DWORD_31(t) (*(int *)&(t)->flags_31) /* STANDIN: view, the dword at +0x31 of the monster type (overlaps immunity at +0x32; 4.H) */
extern int g_snd_base_world;
/* Fires rays for the damage spells: one ray per degree from `angle_first` to `angle_last` (relative to the party facing), each
   starting at (origin_x, origin_y) (16.16 positions, first leaving the party's own area) and marching in steps of 0xa000 for up to `range`
   steps, stopping at a wall or a closed door. Every cell a ray enters gets a temporary record of type `kind` in g_missiles (with
   `mark_cells` set only one per cell, shared by all rays), and every active monster in that cell takes `damage` unless its immunity bits
   match `immunity_mask` (the mask is pre-shifted by 8: it is tested against the dword at +0x31 of the monster type); kind 0xb only
   hurts type 8 monsters with 10 hit points or fewer (2 points). Afterwards plays the sound (a fixed one for kinds 0 and 8, else `sound`),
   redraws the view four times and removes the records of that kind again. Step movement is switched off meanwhile.
   NOTE (original behaviour): records are added without checking the 150 record limit; the monster loop runs one monster past
   n_monsters; a ray starting outside the map returns at once, leaving the records unremoved and the view undrawn. */
void spell_ray_fan(int angle_first, int angle_last, int range, int damage, int immunity_mask, int mark_cells, int kind, int sound, int origin_x, int origin_y)
{
    int pos_x, pos_y, step, angle, cell_index, saved_step_mode, dx, dy, done, rec, mon, face_frame, heading, blocked;
    struct placed_object *ray; struct monster *m;

    saved_step_mode = g_opt_step_movement;
    g_opt_step_movement = 0;
    for (angle = angle_first; angle <= angle_last; angle++) {
        face_frame = (unsigned)rng_next() * 3 >> 15;
        heading = g_party_facing + angle;
        while (heading < 0) heading += DEG_360;
        while (heading >= DEG_360) heading -= DEG_360;
        move_step_vector(&dx, &dy, RAY_STEP, heading);
        pos_y = origin_y;
        pos_x = origin_x;
        while (move_point_near_party(pos_y, pos_x)) {
            pos_y += dy;
            pos_x += dx;
        }
        if ((pos_y >> 16) > g_level_header.height || (pos_x >> 16) > g_level_header.width) {
            g_opt_step_movement = saved_step_mode;
            return;
        }
        blocked = 0;
        for (step = 0; step <= range; step++) {
            pos_y += dy;
            pos_x += dx;
            if ((pos_y >> 16) >= g_level_header.height || (pos_x >> 16) >= g_level_header.width) continue;
            cell_index = (pos_y >> 16) * g_level_header.width + (pos_x >> 16);
            if (MAP_CELLS[cell_index].door) {
                if (level_door_open_state(cell_index)) blocked = 1;
            } else if (MAP_CELLS[cell_index].wall) blocked = 1;
            if (blocked) break;
            if (mark_cells) {
                for (rec = 0; rec < g_missile_count; rec++)
                    if (g_missiles[rec].cell == cell_index) break;
            } else rec = g_missile_count;
            if (rec == g_missile_count) {
                ray = &g_missiles[rec];
                if (mark_cells) {                       /* in the middle of the cell */
                    ray->col = (pos_x & ~0xffff) | 0x8000;
                    ray->row = (pos_y & ~0xffff) | 0x8000;
                } else {
                    ray->col = pos_x;
                    ray->row = pos_y;
                }
                ray->cell = cell_index;
                ray->type = kind;
                ray->frame = face_frame;
                if (kind == 8) ray->frame = (unsigned)rng_next() * 3 >> 15;
                g_missile_count++;
                for (mon = 0; mon <= g_level_header.n_monsters; mon++) {
                    m = &g->monsters[mon];
                    if (!(MONSTER_FLAGS(m) & MONSTER_ABSENT) && m->cell == cell_index && (MONSTER_FLAGS(m) & MONSTER_HUNTING) && m->hp != 0) {
                        if (kind == 0xb) {
                            if (m->type == 8 && m->hp <= 10) {
                                m->hp -= 2;
                                combat_damage_monster(m, (unsigned char *)&g_monster_types[m->type], mon, 0, 0);
                            }
                        } else if (!(MONSTER_TYPE_DWORD_31(&g_monster_types[m->type]) & immunity_mask))
                            combat_damage_monster(m, (unsigned char *)&g_monster_types[m->type], mon, damage, 0);
                    }
                }
            }
        }
    }
    if (kind == 8 || kind == 0) snd_sfx_queue(g_snd_base_world + 0x19, 0xff, 0, 1);
    else snd_sfx_queue(g_snd_base_combat + sound, 0xff, 0, 1);
    view_render_frame();
    gfx_present_page();
    snd_sfx_flush_queue();
    view_render_frame();
    gfx_present_page();
    view_render_frame();
    gfx_present_page();
    view_render_frame();
    gfx_present_page();
    done = 0;
    do {
        for (rec = 0; rec < g_missile_count; rec++) {
            if (g_missiles[rec].type == kind) {
                missile_remove(rec);
                break;
            }
        }
        if (rec == g_missile_count) done = 1;
    } while (!done);
    g_opt_step_movement = saved_step_mode;
}


#include "dice.h"

/* Flame Strike on monster `monster`: puts an explosion record (missile type 10) at its position, deals 6d8 damage unless its immunity bits
   0x21 cover it, plays two sounds over four redrawn frames and removes the record again. */
void spell_flame_strike(int monster)
{
    int damage; struct placed_object *blast; struct monster *m = &g->monsters[monster];
    blast = &g_missiles[g_missile_count];
    blast->type = 10;
    blast->col = m->col;
    blast->row = m->row;
    blast->cell = m->cell;
    g_missile_count++;
    damage = dice_roll(6, 8, 0, 0);
    if (!(g_monster_types[m->type].immunity & 0x21)) combat_damage_monster(m, (unsigned char *)&g_monster_types[m->type], monster, damage, 0);
    snd_sfx_queue(g_snd_base_combat + 0x20, 0xff, 0, 1);
    view_render_frame();
    gfx_present_page();
    snd_sfx_flush_queue();
    view_render_frame();
    gfx_present_page();
    snd_sfx_queue(g_snd_base_combat + 0x21, 0xff, 0, 1);
    snd_sfx_flush_queue();
    view_render_frame();
    gfx_present_page();
    snd_sfx_flush_queue();
    view_render_frame();
    gfx_present_page();
    snd_sfx_flush_queue();
    missile_remove(g_missile_count - 1);
}

#include <stdlib.h>
/* Turn Undead cast by member `caster`; `is_paladin` is set for a paladin, who turns as a cleric two levels lower. Does nothing when the caster
   has EFFECT_INVIS_UNDEAD. Rolls 1d20 and 2d6 (the budget of monsters to affect). Each undead monster (MTYPE_UNDEAD) in a map cell the party can
   see and less than 10 cells away on both axes is looked up in g_turn_undead_table by hit dice and level: a negative entry destroys it
   (its hit points as damage; entry -2 also lets 2d4 more monsters of the same hit dice be affected without using the budget), otherwise the
   monster is turned (flag 0x10) when the table value is not above the roll; a type with bit 4 of the dword at +0x31 lowers the roll by 4
   for the rest of the cast. Each affected monster uses one from the budget.
   NOTE (original behaviour): party_class_level is called with its two arguments swapped (member as class, 1 or 3 as member), so the level
   comes from the wrong member; the 2d4 counters are never decreased; the table index is not range-checked. */
void spell_turn_undead(int caster, int is_paladin)
{
    int remaining_by_hd[5];
    int mon, turn_level, roll, turn_budget, hit_dice, table_index, dy, dx;
    struct monster *m; struct monster_type *type;
    if (g->party[caster].effects & EFFECT_INVIS_UNDEAD) return;
    memset(remaining_by_hd, 0, sizeof(remaining_by_hd));
    roll = dice_roll(1, 0x14, 0, 0);
    if (is_paladin) turn_level = party_class_level(caster, 1) - 2;
    else turn_level = party_class_level(caster, 3);
    turn_budget = dice_roll(2, 6, 0, 0);
    for (mon = 0; mon < g_level_header.n_monsters; mon++) {
        m = &g->monsters[mon];
        type = &g_monster_types[m->type];
        if (!MAP_CELLS[m->cell].in_view) continue;
        if (!(type->flags & MTYPE_UNDEAD)) continue;
        dx = g_party_x - m->col;
        dy = g_party_y - m->row;
        if (abs(dy) >= TEN_CELLS || abs(dx) >= TEN_CELLS) continue;
        hit_dice = type->hit_dice;
        table_index = 12 - hit_dice + turn_level;
        if (turn_budget || (hit_dice < 6 && remaining_by_hd[hit_dice - 1])) {
            if (g_turn_undead_table[table_index] < 0) {
                turn_budget--;
                combat_damage_monster(m, (unsigned char *)type, mon, m->hp, 0);
                if (g_turn_undead_table[table_index] == -2) remaining_by_hd[hit_dice - 1] = dice_roll(2, 4, 0, 0);
            } else {
                if (MONSTER_TYPE_DWORD_31(type) & 4) roll -= 4;
                if (g_turn_undead_table[table_index] <= roll) {
                    turn_budget--;
                    MONSTER_FLAGS(m) |= MONSTER_FLEES;
                }
            }
        }
    }
}

/* Detect Undead: sets flag 0x200 on every present monster whose type is undead (MTYPE_UNDEAD); there is no visibility test. No code calls it. */
void spell_mark_undead(void)
{
    int mon;
    for (mon = 0; mon < g_level_header.n_monsters; mon++)
        if (!(MONSTER_FLAGS(&g->monsters[mon]) & MONSTER_ABSENT) && (g_monster_types[g->monsters[mon].type].flags & MTYPE_UNDEAD))
            MONSTER_FLAGS(&g->monsters[mon]) |= 0x200;
}


#include "dice.h"
/* Casts spell number `spell` (mage spells 0..0x4f, priest spells from 0x50; see MAGE_SPELL / PRIEST_SPELL) for party member `caster` and applies its
   effect with one switch: ray fans, missiles, buffs on one member or the party, cures, conjured hand items, monster debuffs on a picked
   monster (flag 8 plus a timer), door spells, Dispel Magic, Wizard Eye, Death Spell, Flame Strike, Turn Undead and the strength and
   dexterity boosts. The game clock is stopped and the world marked inactive while it runs. Result as the callers use it: 1 = cast, the
   spell slot is spent; 0 = failed (including a cancelled member or Flame Strike pick), the slot is spent too; -1 = aborted (a cancelled
   monster pick), nothing is spent; -2 = cast without spending a slot (Turn Undead). */
int spell_cast(unsigned spell, int caster)
{
    int result, value, temp, k;
    result = 1;
    clock_state_push(0);
    g_world_active = 0;
    switch (spell) {
    case 1:
        party_break_invisibility(caster);
        spell_ray_fan(-0x3c, 0x3c, 7, 2 * party_class_level(CLASS_MAGE, caster) + dice_roll(1, 3, 0, 0), 0x2100, 1, 8, 7, g_party_x, g_party_y);
        break;
    case 10:
        value = spell_pick_direction(1);
        party_break_invisibility(caster);
        spell_ray_fan(value - g_party_facing, value - g_party_facing, 0x14, dice_roll(3, 6, 0, 0), 0x2100, 0, 8, 0, g_party_x, g_party_y);
        break;
    case SPELL_FLAME_STRIKE:
        temp = spell_pick_monster();
        if (temp != -1) spell_flame_strike(temp);
        else result = 0;
        break;
    case 0x35:
        value = spell_pick_direction(1);
        party_break_invisibility(caster);
        spell_ray_fan(value - g_party_facing, value - g_party_facing, 0x14, dice_roll(3, 6, 0, 0), 0x900, 0, 9, 0x3d, g_party_x, g_party_y);
        break;
    case 0x1f:
        temp = spell_pick_monster();
        if (temp != -1) {
            party_break_invisibility(caster);
            spell_ray_fan(-0xb4, 0xb4, 7, dice_roll(3, 0xa, 0, 0), 0x900, 1, 9, 0x2c, g->monsters[temp].col, g->monsters[temp].row);
        } else result = 0;
        break;
    case 0:
        result = spell_cast_on_member(EFFECT_ARMOUR, 0, 0, 0, 3, caster, 0, CLOCK_TICKS_PER_HOUR);
        break;
    case 4:
        g->party[caster].effects |= EFFECT_LIGHT;
        temp = party_class_level(CLASS_MAGE, caster) * CLOCK_TICKS_PER_TEN_HOURS;
        g->party[caster].effect_timer[1] = clock_game_ticks() + temp;
        (&g_portrait_dirty)[caster] = 1;
        snd_sfx_queue(g_snd_base_combat + 0x34, 0xff, 0, 1);
        shade_set_boost(g_light_boost);
        break;
    case 0x55:
        g->party[caster].effects |= 0x400;
        temp = (party_class_level(CLASS_CLERIC, caster) + 10) * CLOCK_TICKS_PER_TEN_HOURS;
        g->party[caster].effect_timer[10] = temp + clock_game_ticks();
        (&g_portrait_dirty)[caster] = 1;
        snd_sfx_queue(g_snd_base_combat + 0x35, 0xff, 0, 1);
        shade_set_boost(g_light_boost);
        break;
    case 3:
        g->party[caster].effects |= EFFECT_DETECT_UNDEAD;
        g->party[caster].effect_timer[18] = clock_game_ticks() + CLOCK_TICKS_PER_HOUR;
        g_detect_undead_count++;
        (&g_portrait_dirty)[caster] = 1;
        snd_sfx_queue(g_snd_base_combat + 0x14, 0xff, 0, 1);
        break;
    case 0x70:
        g->party[caster].effects |= EFFECT_MAX_CURE;
        (&g_portrait_dirty)[caster] = 1;
        snd_sfx_queue(g_snd_base_combat + 0x22, 0xff, 0, 1);
        break;
    case 6:
        result = spell_cast_on_member(EFFECT_SHIELD, 2, 0, party_class_level(CLASS_MAGE, caster) * 5, 0x42, caster, 0, CLOCK_TICKS_PER_HOUR);
        break;
    case 0xb:
        result = spell_cast_on_member(EFFECT_BLUR, 3, 1, party_class_level(CLASS_MAGE, caster) + 3, 6, caster, 0, CLOCK_TICKS_PER_HOUR);
        break;
    case 0x17:
        result = spell_cast_on_member(EFFECT_HASTE, 4, 1, party_class_level(CLASS_MAGE, caster) + 3, 0x25, caster, 0, CLOCK_TICKS_PER_HOUR);
        break;
    case 0x37:
        result = spell_cast_on_member(EFFECT_DRAGON_SCALES, 7, 0, party_class_level(CLASS_MAGE, caster) * 10, 0x18, caster, 0, CLOCK_TICKS_PER_TEN_HOURS);
        break;
    case 0x20:
        result = spell_cast_on_member(EFFECT_STONESKIN, 6, 0, 0, 0x45, caster, 0, CLOCK_TICKS_PER_HOUR);
        break;
    case 0x50:
        result = spell_cast_on_member(EFFECT_BLESS, 8, 2, 6, 5, caster, 0, CLOCK_TICKS_PER_HOUR);
        break;
    case 0x54:
        result = spell_cast_on_member(EFFECT_INVIS_UNDEAD, 9, 1, 6, 0x30, caster, 0, CLOCK_TICKS_PER_HOUR);
        break;
    case 0x1b:
        spell_invisibility(caster);
        break;
    case SPELL_SLOW_POISON:
        result = spell_cast_on_member(0x10000, 0x10, 4, party_class_level(CLASS_CLERIC, caster), 0x44, caster, 0, CLOCK_TICKS_PER_HOUR);
        break;
    case 0x5a:
        result = spell_cast_on_member(0x800, 0xb, 3, party_class_level(CLASS_CLERIC, caster) + 1, 2, caster, 0, CLOCK_TICKS_PER_HOUR);
        break;
    case 0xc:
        snd_sfx_queue(g_snd_base_combat + 0x2d, 0xff, 0, 1);
        (&g_portrait_dirty)[0] = 1;
        (&g_portrait_dirty)[1] = 1;
        (&g_portrait_dirty)[2] = 1;
        (&g_portrait_dirty)[3] = 1;
        g_ui_saved_panel_left = g_spellpanel_open;
        g_ui_saved_panel_right = g_spellpanel_open_1;
        g_spellpanel_open = g_spellpanel_open_1 = 0;
        hud_draw_party_panels(1);
        spell_play_fx(caster, 5, 0);
        ui_restore_side_panels();
        for (k = 0; k < INV_SLOTS; k++) party_set_slot_identified(caster, k, 1);
        (&g_portrait_dirty)[caster] = 1;
        result = 1;
        break;
    case SPELL_CURE_LIGHT:
        result = spell_cast_on_member(-1, SPELL_CURE_LIGHT, 3, -1, 0x10, caster, 1, 0);
        break;
    case SPELL_CURE_SERIOUS:
        result = spell_cast_on_member(-1, SPELL_CURE_SERIOUS, 3, -1, 0x11, caster, 1, 0);
        break;
    case SPELL_CURE_CRITICAL:
        result = spell_cast_on_member(-1, SPELL_CURE_CRITICAL, 3, -1, 0xe, caster, 1, 0);
        break;
    case SPELL_CURE_DISEASE:
        result = spell_cast_on_member(-1, SPELL_CURE_DISEASE, 4, -1, 0xf, caster, 1, 0);
        break;
    case SPELL_NEUTRALIZE_POISON:
        result = spell_cast_on_member(-1, SPELL_NEUTRALIZE_POISON, 4, -1, 0x3c, caster, 1, 0);
        break;
    case SPELL_REMOVE_PARALYSIS:
        result = spell_cast_on_member(-1, SPELL_REMOVE_PARALYSIS, 4, -1, 0x41, caster, 1, 0);
        break;
    case SPELL_HEAL:
        result = spell_cast_on_member(-1, SPELL_HEAL, 3, -1, 0x26, caster, 1, 0);
        break;
    case 2:
        result = spell_conjure_hand_item(0x7e, caster, 0xa, 1, 0, party_class_level(CLASS_MAGE, caster) + 3, CLOCK_TICKS_PER_HOUR);
        break;
    case 0x1d:
        result = spell_conjure_hand_item(0x7f, caster, 0x47, 2, 1, 1, CLOCK_TICKS_PER_TEN_HOURS);
        break;
    case 0x32:
        result = spell_conjure_hand_item(0x80, caster, 0xb, 4, 2, party_class_level(CLASS_MAGE, caster), CLOCK_TICKS_PER_HOUR);
        break;
    case 0x52:
        result = spell_conjure_hand_item(0x81, caster, -1, -1, -1, -1, -1);
        break;
    case 0x6f:
        result = spell_conjure_hand_item(0x82, caster, 8, -1, -1, -1, -1);
        break;
    case 0x79:
        result = spell_conjure_hand_item(0x83, caster, 8, -1, -1, -1, -1);
        break;
    case 0x83:
        result = spell_conjure_hand_item(0x84, caster, 0x23, -1, -1, -1, -1);
        break;
    case 0x5b:
        result = spell_conjure_hand_item(0x85, caster, 0x1f, 0x80, 7, party_class_level(CLASS_CLERIC, caster) / 2 + 4, CLOCK_TICKS_PER_HOUR);
        break;
    case 0x34:
        result = spell_conjure_hand_item(0x86, caster, 0x33, 0x100, 8, party_class_level(CLASS_MAGE, caster), CLOCK_TICKS_PER_HOUR);
        break;
    case 0x18:
        temp = spell_pick_monster();
        if (temp != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x43, 0xff, 0, 1);
            if (!(g_monster_types[g->monsters[temp].type].immunity & 1)) MONSTER_FLAGS(&g->monsters[temp]) |= MONSTER_SLOW;
        } else {
            result = -1;
        }
        break;
    case 0x1a:
        temp = spell_pick_monster();
        if (temp != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x2a, 0xff, 0, 1);
            if (!(MONSTER_TYPE_DWORD_31(&g_monster_types[g->monsters[temp].type]) & 0x102)) {
                MONSTER_FLAGS(&g->monsters[temp]) |= 8;
                g->monsters[temp].timer = (party_class_level(CLASS_MAGE, caster) + dice_roll(1, 4, 0, 0)) * CLOCK_TICKS_PER_HOUR;
            }
        } else {
            result = -1;
        }
        break;
    case 0x19:
        temp = spell_pick_monster();
        if (temp != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x27, 0xff, 0, 1);
            if (!(MONSTER_TYPE_DWORD_31(&g_monster_types[g->monsters[temp].type]) & 0x108)) {
                MONSTER_FLAGS(&g->monsters[temp]) |= 8;
                g->monsters[temp].timer = party_class_level(CLASS_MAGE, caster) * (2 * CLOCK_TICKS_PER_HOUR);
            }
        } else {
            result = -1;
        }
        break;
    case 0x5c:
        temp = spell_pick_monster();
        if (temp != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x28, 0xff, 0, 1);
            if (!(MONSTER_TYPE_DWORD_31(&g_monster_types[g->monsters[temp].type]) & 0x108)) {
                MONSTER_FLAGS(&g->monsters[temp]) |= 8;
                g->monsters[temp].timer = party_class_level(CLASS_CLERIC, caster) * (2 * CLOCK_TICKS_PER_HOUR);
            }
        } else {
            result = -1;
        }
        break;
    case 0x29:
        temp = spell_pick_monster();
        if (temp != -1) {
            snd_sfx_queue(g_snd_base_combat + 0x29, 0xff, 0, 1);
            if (!(MONSTER_TYPE_DWORD_31(&g_monster_types[g->monsters[temp].type]) & 0x110)) {
                MONSTER_FLAGS(&g->monsters[temp]) |= 8;
                g->monsters[temp].timer = party_class_level(CLASS_MAGE, caster) * CLOCK_TICKS_PER_HOUR;
            }
        } else {
            result = -1;
        }
        break;
    case 0x67:
        spell_party_buff(caster);
        (&g_portrait_dirty)[caster] = 1;
        break;
    case 0x1c:
        value = spell_pick_direction(1);
        missile_launch(1, value, caster, g_party_y, g_party_x);
        break;
    case 0x15:
        value = spell_pick_direction(1);
        missile_launch(0, value, caster, g_party_y, g_party_x);
        break;
    case 0xf:
        value = spell_pick_direction(1);
        missile_launch(2, value, caster, g_party_y, g_party_x);
        break;
    case 0x28:
        value = spell_pick_direction(1);
        missile_launch(3, value, caster, g_party_y, g_party_x);
        break;
    case 0x16:
        value = spell_pick_direction(1);
        missile_launch(4, value, caster, g_party_y, g_party_x);
        break;
    case 0x56:
        result = spell_conjure_hand_item(0xa5, caster, 0x38, -1, -1, -1, -1);
        break;
    case 5:
        value = spell_pick_direction(1);
        missile_launch(6, value, caster, g_party_y, g_party_x);
        break;
    case 0x66:
        snd_sfx_queue(g_snd_base_combat + 0x3b, 0xff, 0, 1);
        result = spell_cast_on_member(0x4000, 0xe, 2, 0, 0x42, caster, 0, 0);
        break;
    case SPELL_RAISE_DEAD:
        snd_sfx_queue(g_snd_base_combat + 0x3f, 0xff, 0, 1);
        result = spell_cast_on_member(SPELL_RAISE_DEAD, SPELL_RAISE_DEAD, 1, 0, 0x42, caster, 1, 0);
        break;
    case SPELL_WIZARD_LOCK:
        spell_lock_door(spell_pick_direction(0));
        break;
    case SPELL_KNOCK:
        spell_knock(spell_pick_direction(0));
        break;
    case SPELL_DISPEL_MAGIC:
        snd_sfx_queue(g_snd_base_combat + 0x16, 0xff, 0, 1);
        spell_dispel_magic(-1);
        break;
    case SPELL_PRIEST_DISPEL_MAGIC:
        snd_sfx_queue(g_snd_base_combat + 0x17, 0xff, 0, 1);
        spell_dispel_magic(-1);
        break;
    case SPELL_LAY_ON_HANDS:
        result = spell_cast_on_member(-1, SPELL_LAY_ON_HANDS, 3, -1, 0x10, caster, 1, 0);
        break;
    case 0x36:
        if (!(g->party[caster].effects & EFFECT_SEE_ILLUSIONS)) g_see_illusions_count++;
        snd_sfx_queue(g_snd_base_combat + 0x46, 0xff, 0, 1);
        g->party[caster].effects |= EFFECT_SEE_ILLUSIONS;
        temp = party_class_level(CLASS_CLERIC, caster) * CLOCK_TICKS_PER_HOUR;
        g->party[caster].effect_timer[17] = clock_game_ticks() + temp;
        (&g_portrait_dirty)[caster] = 1;
        break;
    case SPELL_WIZARD_EYE:
        spell_wizard_eye();
        break;
    case SPELL_DEATH_SPELL:
        spell_death_spell(caster);
        break;
    case 0x1e:
        snd_sfx_queue(g_snd_base_combat + 0x15, 0xff, 0, 1);
        hud_party_say(caster, 0x31d);
        break;
    case 0x53:
        if (!(g->party[caster].effects & EFFECT_DETECT_MAGIC)) g_detect_magic_count++;
        snd_sfx_queue(g_snd_base_combat + 0x13, 0xff, 0, 1);
        g->party[caster].effects |= EFFECT_DETECT_MAGIC;
        g->party[caster].effect_timer[20] = clock_game_ticks() + CLOCK_TICKS_PER_TEN_HOURS;
        (&g_portrait_dirty)[0] = 1;
        (&g_portrait_dirty)[1] = 1;
        (&g_portrait_dirty)[2] = 1;
        (&g_portrait_dirty)[3] = 1;
        break;
    case SPELL_TURN_UNDEAD:
        if (g->party[caster].cls[0] == CLASS_PALADIN) spell_turn_undead(caster, 1);
        else spell_turn_undead(caster, 0);
        result = -2;
        break;
    case 0x5e:
        result = spell_strength_boost(caster);
        break;
    case 0x5f:
        result = spell_dexterity_boost(caster);
        break;
    }
    clock_state_pop();
    g_world_active = 1;
    return result;
}
