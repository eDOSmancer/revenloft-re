#include "farproc.h"
#include "c2amap.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2party.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2world.h"
#include "codes.h"
/* Item use and equipment rules of the game (CODE.2).
   Which items a member's classes may wield (item_allowed_*, member_can_use_item), whether a hand can attack right now
   (member_hand_usable, member_hand_can_attack), the hand buttons of the party panel (hud_clear_hand,
   hud_set_hand_cooldown), the document and magnifying glass screens (item_read_document, item_read_with_glass,
   ui_magnifier_run), the special story items (story_use_*, story_dig_with_pick) and the dispatcher that runs when a hand
   button is clicked: item_use_hand. */

/* file-local item numbers and ranges */
#define ITEM_BOW            0x30
#define ITEM_SLING          0x31
#define ITEM_MAGNIFYING_GLASS 0x7a
#define ITEM_SPELL_FIRST    0x7e        /* items 0x7e .. 0x86: the nine spell items (struct party_member.item_effects) */
#define ITEM_SPELL_LAST     0x86
#define ITEM_SCROLL_MAGE_FIRST 0xa7     /* scrolls 0xa7 .. 0xc9 hold mage spells, 0xca .. 0xe4 and 0x12d priest spells */
#define ITEM_SCROLL_MAGE_LAST 0xc9
#define ITEM_SCROLL_PRIEST_FIRST 0xca
#define ITEM_SCROLL_PRIEST_LAST 0xe4
#define ITEM_SCROLL_PRIEST_EXTRA 0x12d
#define THROW_DIR_AHEAD     0x80        /* direction argument of thrown_item_throw: straight ahead */
#define HAND_COOLDOWN_CHARGED 0x12      /* game ticks a hand stays busy after a charged item was used */
#define EFFECT_DURATION_UNIT 0x2a30     /* game ticks per rolled unit of a potion effect */
#define SCREEN_WIDTH        400
#define SCREEN_HEIGHT       0x140
#define AMMO_IN_HAND        99          /* item_fire_sling: the ammunition is the loose stone held in the other hand */

/* views of the first container type record (g_container_types) */
#define g_container_type0_kind (((struct container_type *)&g_container_types)->kind)
#define g_container_type0_slots_p (((struct container_type *)&g_container_types)->slots)
#include "world.h"
#include "chars.h"
#define g_member0_flags (&g_party[0].status)
#define g_member1_flags (&g_party[1].status)

extern void cine_play(int);

/* Ends the game (the five-item ending): redraws the view one last time, flushes the sound queue, plays cinematic 10
   and leaves to screen 0xc. */
void story_end_game(void)
{
    g_world_active = 0;
    view_render_frame();
    gfx_present_page();
    snd_sfx_flush_queue();
    cine_play(10);
    game_exit(0xc);
}

/* Rear-rank rule: returns 0 when the level has no sky (dungeon), the member is in the rear rank (index >= 2) and one of
   the two front-rank members (0, 1) is still alive; else 1. */
int party_member_can_act(int member)
{
    if (B00075618_b1.sky_set == SKY_NONE && member >= 2 && (g_member0_flags[0] < MEMBER_DEAD || g_member1_flags[0] < MEMBER_DEAD)) return 0;
    return 1;
}

/* Is the item a melee weapon: spell items, edged and blunt weapons, thrown weapons, and the bow. */
int item_is_weapon(unsigned item)
{
    if (item >= ITEM_SPELL_FIRST && item <= ITEM_SPELL_LAST) return 1;
    if (((unsigned char *)g_item_types)[item * 0x41 + 0x2f] == ITEM_CLASS_BLUNT || ((unsigned char *)g_item_types)[item * 0x41 + 0x2f] == ITEM_CLASS_EDGED || ((unsigned char *)g_item_types)[item * 0x41 + 0x2f] == ITEM_CLASS_THROWN) return 1;
    if (item == ITEM_BOW) return 1;
    return 0;
}

/* Does party member `member` have class `cls` (CLASS_*) in any of its three class slots? */
int member_has_class(int member, int cls)
{
    if (g_party[member].cls[0] == cls || g_party[member].cls[1] == cls || g_party[member].cls[2] == cls) return 1;
    return 0;
}

/* Is the item one of the six daggers (item numbers 0x2b, 0x59, 0x68, 0x9f, 0x102, 0x103)? */
int item_is_dagger(int item)
{
    if (item == 0x2b) return 1;
    if (item == 0x59) return 1;
    if (item == 0x68) return 1;
    if (item == 0x9f) return 1;
    if (item == 0x102) return 1;
    if (item == 0x103) return 1;
    return 0;
}

/* Is the item one of the nine spell items (0x7e .. 0x86) that work from a hand? */
int item_is_hand_spell(unsigned item) { if (item >= ITEM_SPELL_FIRST && item <= ITEM_SPELL_LAST) return 1; return 0; }

/* Is the item a thrown or missile item: six item numbers (0x2e, 0x2f, 0x41, 0x57, 0x59, 0x5a) or an item of class
   arrow / bullet. */
int item_is_throwable(int item)
{
    int cls;
    if (item == 0x2e) return 1;
    if (item == 0x2f) return 1;
    if (item == 0x41) return 1;
    if (item == 0x57) return 1;
    if (item == 0x59) return 1;
    if (item == 0x5a) return 1;
    cls = (unsigned char)((char *)g_item_types)[item * 0x41 + 0x2f];
    if (cls == ITEM_CLASS_ARROW) return 1;
    if (cls == ITEM_CLASS_BULLET) return 1;
    return 0;
}

/* The weapons a thief may wield (AD&D thief weapon list): spell items, missiles, daggers, the bow and a list of
   short weapons by item number. */
int item_thief_may_wield(int item)
{
    int result; /* STANDIN: the callee results are kept in a local before the tests (original code generation) */
    if ((unsigned)item >= ITEM_SPELL_FIRST && (unsigned)item <= ITEM_SPELL_LAST) return 1;
    result = item_is_throwable(item);
    if (result) return 1;
    result = item_is_dagger(item);
    if (result) return 1;
    if (item == ITEM_BOW || item == 0x29 || item == 0xfe || item == 0xff || item == 0x28 || item == 0xfc || item == 0xfd || item == 0x27 || item == 0xfa || item == 0xfb || item == 0x26 || item == 0xf8 || item == 0xf9) return 1;
    return result;
}

/* The weapons a mage may wield (AD&D mage weapon list): spell items, daggers, slings (0x31, 0x5b) and the staff-like
   items 0x26, 0xf8, 0xf9. */
int item_mage_may_wield(unsigned item)
{
    return (item >= ITEM_SPELL_FIRST && item <= ITEM_SPELL_LAST) || item_is_dagger(item) || item == ITEM_SLING || item == 0x5b || item == 0x26 || item == 0xf8 || item == 0xf9;
}

#include "world.h"

/* file-local views of the party record and the item table with only the members this function needs */
#define party_view ((struct member_view *)&g_party)

struct item_grip_bits { unsigned short grip : 2, rest : 14; };
struct item_view { char name[0x2f]; unsigned char cls, weight; signed char sub; unsigned char unk_32, unk_33; signed char ac_bonus; unsigned short grip : 2, rest : 14; unsigned char enchantment, unk_38[6], unk_3e[3]; };
struct member_view { char name[0x10]; unsigned short status; char unk_12[3]; signed char cls[3]; char unk_18[8]; short level[3]; char unk_26[0x222]; };

#define MEMBER_CLASS(member, n) party_view[member].cls[n]
#define MEMBER_LEVEL(member, n) party_view[member].level[n]

/* May party member `member` use item `item` (AD&D class weapon rules, scroll rules, and the rear-rank rule)?
   *kind is set to 1 when the item is a weapon or a missile item (the class and rank rules apply), else 0 / the result of
   item_is_throwable.  Returns 1 = usable.  Weapons: mages and thieves are restricted to their weapon lists unless the
   member also has a fighting class (fighter, paladin; thieves also cleric), clerics may not use edged weapons, and a
   rear-rank member (no sky, index >= 2, a front member alive) may only use two-handed items or missiles.  Scrolls:
   mage scrolls need a mage (or a thief of level 10), priest scrolls a cleric (or a thief of level 10). */
int member_can_use_item(int member, int item, int *kind)
{
    int ok = 1, limited;
    *kind = item_is_weapon(item);
    if (!*kind) *kind = item_is_throwable(item);
    if (*kind == 1) {
        if (item != -1) {
            if (member_has_class(member, CLASS_MAGE)) {
                if (!member_has_class(member, CLASS_FIGHTER) && !member_has_class(member, CLASS_THIEF) && !member_has_class(member, CLASS_PALADIN)) ok = item_mage_may_wield(item);
                if (member_has_class(member, CLASS_THIEF)) {
                    limited = !member_has_class(member, CLASS_FIGHTER) && !member_has_class(member, CLASS_PALADIN);
                    if (limited) {
                    ok = item_mage_may_wield(item);
                    ok |= item_thief_may_wield(item);
                    }
                }
            } else if (member_has_class(member, CLASS_THIEF)) {
                limited = !member_has_class(member, CLASS_FIGHTER) && !member_has_class(member, CLASS_PALADIN) && !member_has_class(member, CLASS_CLERIC);
                if (limited) ok = item_thief_may_wield(item);
            }
            if (member_has_class(member, CLASS_CLERIC) && ((struct item_view *)g_item_types)[item].cls == ITEM_CLASS_EDGED) ok = 0;
        }
        if (B00075618_b1.sky_set == SKY_NONE && member >= 2 && (party_view[0].status != MEMBER_GONE || party_view[1].status != MEMBER_GONE)) {
            if (item == -1) goto deny; /* STANDIN: jump into the final "ok = 0" block of the scroll rules (original control flow) */
            if (((struct item_view *)g_item_types)[item].grip != ITEM_GRIP_TWO_HANDED && !item_is_throwable(item)) ok = 0;
        }
        return ok;
    }
    if (item >= ITEM_SCROLL_MAGE_FIRST && item <= ITEM_SCROLL_MAGE_LAST) {
        if (MEMBER_CLASS(member, 0) != CLASS_MAGE && MEMBER_CLASS(member, 1) != CLASS_MAGE && MEMBER_CLASS(member, 2) != CLASS_MAGE && (MEMBER_CLASS(member, 0) != CLASS_THIEF || MEMBER_LEVEL(member, 0) < 10) && (MEMBER_CLASS(member, 1) != CLASS_THIEF || MEMBER_LEVEL(member, 1) < 10) && (MEMBER_CLASS(member, 2) != CLASS_THIEF || MEMBER_LEVEL(member, 2) < 10)) ok = 0;
    } else if (item >= ITEM_SCROLL_PRIEST_FIRST && item <= ITEM_SCROLL_PRIEST_LAST || item == ITEM_SCROLL_PRIEST_EXTRA) {
        if (MEMBER_CLASS(member, 0) != CLASS_CLERIC && MEMBER_CLASS(member, 1) != CLASS_CLERIC && MEMBER_CLASS(member, 2) != CLASS_CLERIC && (MEMBER_CLASS(member, 0) != CLASS_THIEF || MEMBER_LEVEL(member, 0) < 10) && (MEMBER_CLASS(member, 1) != CLASS_THIEF || MEMBER_LEVEL(member, 1) < 10) && (MEMBER_CLASS(member, 2) != CLASS_THIEF || MEMBER_LEVEL(member, 2) < 10)) {
        deny:
            ok = 0;
        }
    }
    return ok;
}

#undef party_view
#undef MEMBER_CLASS
#undef MEMBER_LEVEL
#include "chars.h"
#include "world.h"
#define member0_status (g_party[0].status)
#define member1_status (g_party[1].status)

#define g_member0_inv_hand0 (*(short *)((char *)&g_party + 92)) /* STANDIN: view of g_party + 0x5c (inv[SLOT_HAND0]) that only reproduces the original addressing */

/* May party member `member` attack with hand `hand` (0 or 1)?  Yes for a weapon, missile or spell item, and for an
   empty hand (fists) unless the rear-rank rule blocks the member (see party_member_can_act).  Returns 1 / 0. */
int member_hand_can_attack(int member, int hand)
{
    int item = *(short *)(hand * 2 + (char *)&g_member0_inv_hand0 + member * MEMBER_SIZE);
    int can_attack, can_act;
    can_attack = item_is_weapon(item);
    if (!can_attack) can_attack = item_is_throwable(item);
    if (!can_attack) {
        if ((unsigned)item >= ITEM_SPELL_FIRST && (unsigned)item <= ITEM_SPELL_LAST) can_attack = 1;
        else can_attack = 0;
    }
    if (!can_attack && item == -1) {
        can_attack = 1;
        if (B00075618_b1.sky_set == SKY_NONE && member >= 2 && (member0_status < MEMBER_DEAD || member1_status < MEMBER_DEAD)) can_act = 0; /* STANDIN: party_member_can_act written out (original expansion) */
        else can_act = 1;
        if (!can_act) can_attack = 0;
    }
    return can_attack;
}

#undef member0_status
#undef member1_status

#include "records.h"
#define party_rec ((struct party_member *)&g_party)

/* Which of the member's two hands can attack now?  Returns the flag of hand `hand` (0 main, 1 off hand).
   Rules per hand: the item must be usable by the member's classes (member_can_use_item), the member must not be
   dead / held / paralysed (status mask 0x7240), a spell item or an empty hand needs the rear-rank rule
   (party_member_can_act), and a hand with a cooldown is not usable.  With two weapons in hand: two-handed items
   exclude the other hand; only fighter, ranger, thief and paladin may wield two weapons, daggers excepted, and then the
   heavier weapon is blocked (the off hand on a tie); a lone one-handed-weapon check blocks the other hand for a
   two-handed one. */
int member_hand_usable(int who, int hand)
{
    int result, usable1, item1, weapon0, usable0, item0, weapon1; /* STANDIN: declaration order (searched; result first decides the result / table-base slot tie, the rest the remaining ties) */
    item0 = party_rec[who].inv[SLOT_HAND0];
    item1 = party_rec[who].inv[SLOT_HAND1];
    weapon0 = 0;
    weapon1 = 0;
    usable0 = member_can_use_item(who, item0, &weapon0);
    usable1 = member_can_use_item(who, item1, &weapon1);
    if (item0 == -1 && item0 == item1) {
        { int can_act, sky, copy; if ((sky = B00075618_b1.sky_set, copy = sky, sky = copy, sky) == SKY_NONE && who >= 2 && (g_member0_flags[0] < MEMBER_DEAD || g_member1_flags[0] < MEMBER_DEAD)) can_act = 0; else can_act = 1; if (!can_act) { usable0 = 0; usable1 = 0; } } /* STANDIN: party_member_can_act(who) written out as its expansion; named loads copied out and back raise their conflict savings (original code generation) */
    } else if (item_is_hand_spell(item0) && item_is_hand_spell(item1)) {
        usable1 = usable0 = 1;
        { int can_act, status0, status1, copy; if (B00075618_b1.sky_set == SKY_NONE && who >= 2 && ((status0 = g_member0_flags[0], copy = status0, status0 = copy, status0) < MEMBER_DEAD || (status1 = g_member1_flags[0], copy = status1, status1 = copy, status1) < MEMBER_DEAD)) can_act = 0; else can_act = 1; if (!can_act) { usable0 = 0; usable1 = 0; } } /* STANDIN: party_member_can_act(who) written out as its expansion; named loads copied out and back raise their conflict savings (original code generation) */
    } else {
        if (party_rec[who].status & (MEMBER_DEAD | MEMBER_STATE_2000 | MEMBER_PARALYSED | MEMBER_HELD | MEMBER_STATE_0040)) { usable0 = 0; usable1 = 0; }
        if (item0 == -1) {
            { int can_act, sky, status0, status1, copy; if ((sky = B00075618_b1.sky_set, copy = sky, sky = copy, sky) == SKY_NONE && who >= 2 && ((status0 = g_member0_flags[0], copy = status0, status0 = copy, status0) < MEMBER_DEAD || (status1 = g_member1_flags[0], copy = status1, status1 = copy, status1) < MEMBER_DEAD)) can_act = 0; else can_act = 1; if (!can_act) usable0 = 0; } /* STANDIN: party_member_can_act(who) written out as its expansion; named loads copied out and back raise their conflict savings (original code generation) */
        }
        if (item1 == -1) {
            { int can_act, sky, copy; if ((sky = B00075618_b1.sky_set, copy = sky, sky = copy, sky) == SKY_NONE && who >= 2 && (g_member0_flags[0] < MEMBER_DEAD || g_member1_flags[0] < MEMBER_DEAD)) can_act = 0; else can_act = 1; if (!can_act) usable1 = 0; } /* STANDIN: party_member_can_act(who) written out as its expansion; named loads copied out and back raise their conflict savings (original code generation) */
        }
        if (item_is_hand_spell(item0)) { int can_act, sky, status1, copy; if ((sky = B00075618_b1.sky_set, copy = sky, sky = copy, sky) == SKY_NONE && who >= 2 && (g_member0_flags[0] < MEMBER_DEAD || (status1 = g_member1_flags[0], copy = status1, status1 = copy, copy = status1, status1 = copy, status1) < MEMBER_DEAD)) can_act = 0; else can_act = 1; usable0 = can_act; } /* STANDIN: party_member_can_act(who) written out as its expansion; named loads copied out and back raise their conflict savings (original code generation) */
        if (item_is_hand_spell(item1)) usable1 = party_member_can_act(who);
        if (weapon0 && weapon1) {
            if (ITEMS[item0].grip == ITEMS[item1].grip) {
                if (ITEMS[item0].grip == ITEM_GRIP_TWO_HANDED) usable1 = usable0 = 0;
                else if (ITEMS[item1].grip == ITEM_GRIP_TWO_HANDED) usable1 = usable0 = 0;
                else if (member_has_class(who, CLASS_FIGHTER) || member_has_class(who, CLASS_RANGER) || member_has_class(who, CLASS_THIEF) || member_has_class(who, CLASS_PALADIN)) {
                    if (!item_is_dagger(item0) || !item_is_dagger(item1)) {
                        if (ITEMS[item1].weight >= ITEMS[item0].weight) usable1 = 0;
                        else if (ITEMS[item0].weight >= ITEMS[item1].weight) usable0 = 0;
                    }
                } else {
                    { struct item_type *rec1, *copy1, *copy2; rec1 = ITEMS + item1; copy1 = rec1; copy2 = copy1; rec1 = copy2; /* STANDIN: named off-hand item record address, copy out and back lifts it above the main-hand copy; the chain adds one savings-4 node (original code generation) */ if (rec1->weight >= ITEMS[item0].weight) usable1 = 0;
                    else { struct item_type *rec0, *copy0; rec0 = ITEMS + item0; copy0 = rec0; rec0 = copy0; /* STANDIN: named main-hand item record address, copy out and back lifts it above the off-hand copy */ if (rec0->weight >= ITEMS[item1].weight) usable0 = 0; } } /* STANDIN: closes the blocks */
                }
            } else if (ITEMS[item0].grip > ITEMS[item1].grip) {
                if (ITEMS[item0].grip == ITEM_GRIP_TWO_HANDED) { usable0 = 0; usable1 = 0; }
                else if (ITEMS[item1].grip == ITEM_GRIP_TWO_HANDED) { usable0 = 0; usable1 = 0; }
                else if (member_has_class(who, CLASS_FIGHTER) || member_has_class(who, CLASS_RANGER) || member_has_class(who, CLASS_THIEF) || member_has_class(who, CLASS_PALADIN)) {
                    if (!item_is_dagger(item0) || !item_is_dagger(item1)) {
                        { struct item_type *rec1, *copy1; rec1 = ITEMS + item1; copy1 = rec1; rec1 = copy1; /* STANDIN: named off-hand item record address lifted by a copy out and back */ if (rec1->weight >= ITEMS[item0].weight) usable1 = 0; }
                    }
                } else {
                    { struct item_type *rec1, *copy1; rec1 = ITEMS + item1; copy1 = rec1; rec1 = copy1; copy1 = rec1; rec1 = copy1; /* STANDIN: named off-hand item record address, copy out and back puts it first (it takes EBP) */ if (rec1->weight >= ITEMS[item0].weight) usable1 = 0;
                    else if (ITEMS[item0].weight >= rec1->weight) usable0 = 0; } /* STANDIN: closes the block */
                }
            } else {
                if (ITEMS[item0].grip == ITEM_GRIP_TWO_HANDED) { usable0 = 0; usable1 = 0; }
                else if (ITEMS[item1].grip == ITEM_GRIP_TWO_HANDED) { usable0 = 0; usable1 = 0; }
                else if (member_has_class(who, CLASS_FIGHTER) || member_has_class(who, CLASS_RANGER) || member_has_class(who, CLASS_THIEF) || member_has_class(who, CLASS_PALADIN)) {
                    if (!item_is_dagger(item0) || !item_is_dagger(item1)) {
                        { struct item_type *rec0; rec0 = ITEMS + item0; /* STANDIN: named main-hand item record address (original code generation) */ if (rec0->weight == ITEMS[item1].weight) usable0 = 0; }
                    }
                } else {
                    { struct item_type *rec0, *rec1, *copy; rec0 = ITEMS; rec1 = rec0 + item1; copy = rec1; rec1 = copy; rec0 += item0; /* STANDIN: table base and main-hand item record address in one local (it takes EBP first) */ if (rec1->weight >= rec0->weight) usable1 = 0;
                    else if (rec0->weight >= rec1->weight) usable0 = 0; } /* STANDIN: closes the block */
                }
            }
        } else if (weapon0) {
            { struct item_type *table_base, *copy; int item_off; item_off = item0 * 0x41; table_base = ITEMS; copy = table_base; table_base = copy; /* STANDIN: table base loaded after the product, copy out and back lifts it above the product (original code generation) */ if (((struct item_type *)((char *)table_base + item_off))->grip == ITEM_GRIP_TWO_HANDED) usable1 = 0; }
        } else if (weapon1) {
            { int item_off, copy; item_off = item1 * 0x41; copy = item_off; item_off = copy; copy = item_off; item_off = copy; /* STANDIN: named item offset, copy out and back lifts it above the table base (second pair; original code generation) */ if (((struct item_type *)((char *)ITEMS + item_off))->grip == ITEM_GRIP_TWO_HANDED) usable0 = 0; }
        }
    }
    if (party_rec[who].hand_cooldown[0]) usable0 = 0;
    if (party_rec[who].hand_cooldown[1]) usable1 = 0;
    if (hand == 0) result = usable0;
    if (hand == 1) result = usable1;
    return result;
}

#undef party_rec
#define member_hands ((char *)&g_member0_inv_hand0)

/* Empties hand slot `hand` of party member `who`: inventory entry set to -1, identified flag cleared, the hand button
   redrawn empty and copied to the screen. */
void hud_clear_hand(int who, int hand)
{
    int hand_off, button_x;
    hand_off = hand * 0x21;
    button_x = hand_off + 4 + who % 2 * 0x35 + who / 2 * 0xd3;
    *(short *)(member_hands + who * MEMBER_SIZE + hand * 2) = -1;
    party_set_slot_identified(who, hand + 0xe, 0);
    gfx_set_draw_page(g_draw_page);
    hud_draw_hand_button(who, hand, -1);
    gfx_page_copy_region(g_draw_page, 0x113, button_x, 0x7d, 0x35);
}

#undef member_hands
#include "chars.h"
extern void gfx_set_draw_page(unsigned char), hud_draw_hand_button(int, int, int), gfx_page_copy_region(int, int, int, int, int); extern int clock_game_ticks(void);
#define g_member0_runtime (*(int *)((char *)&g_party + 267)) /* STANDIN: view of g_party + 0x10b (hand_cooldown[0]) that only reproduces the original addressing */

/* Draws hand button `hand` of party member `member` in state `button_state` (tint, 0 normal, -1 empty) and, when
   `duration` is not 0, makes the hand unusable until `duration` game ticks from now (hand_cooldown). */
void hud_set_hand_cooldown(int member, int hand, int button_state, int duration)
{
    int button_x = hand * 33 + 4 + (member % 2) * 53 + (member / 2) * 211;
    gfx_set_draw_page(g_draw_page);
    hud_draw_hand_button(member, hand, button_state);
    gfx_page_copy_region(g_draw_page, 0x114, button_x, 0x20, 0x10);
    if (duration) ((int *)((char *)&g_member0_runtime + member * MEMBER_SIZE))[hand] = duration + clock_game_ticks();
}

extern void gfx_set_draw_page(unsigned char); extern int gfx_grab_sprite(int, int, int, int, int);

/* Computes the screen rectangle of the magnifier lens (0x55 x 0xa0 pixels around the mouse position, clipped to the
   screen, top aligned to 4 rows and height to 8 rows), grabs the picture behind it into a sprite and returns the
   sprite handle; the rectangle is stored through out_x, out_y, out_w, out_h. */
int ui_magnifier_save_rect(int mouse_x, int mouse_y, int *out_x, int *out_y, int *out_w, int *out_h)
{
    int left = mouse_x - 7, top = mouse_y - 0x1d, width = 0x55, height = 0xa0, adjust, sprite;
    if (left < 0) { width += left; left = 0; }
    if (top < 0) { height += top; top = 0; }
    if (top & 3) { adjust = top & 3; top &= ~3; height += adjust; }
    if (height & 7) height = (height + 7) & ~7;
    if (left + width > SCREEN_WIDTH) width = SCREEN_WIDTH - left;
    if (top + height > SCREEN_HEIGHT) height = SCREEN_HEIGHT - top;
    if (height & 7) { top -= height & 7; height = (height + 7) & ~7; }
    gfx_set_draw_page(g_draw_page);
    sprite = gfx_grab_sprite(left, top, width, height, 0xff);
    *out_x = left;
    *out_y = top;
    *out_w = width;
    *out_h = height;
    return sprite;
}

/* The magnifying glass screen: grabs the picture on screen as 400 one-pixel columns, then follows the mouse with a
   lens window (the background behind it saved and restored on each of the two display pages) until a mouse button is
   pressed.  Leaves with the cursor shapes enabled again and all sprites freed. */
extern void *mem_alloc(int); extern void mem_free(void *);
extern void gfx_page_show_back(void), gfx_draw_image(int, int, int, int), res_sprite_free(int);
extern void gfx_get_clip(int *), gfx_draw_image_clipped(int, int, int, int);
extern void gfx_draw_res_clip(int, int, int, int, int), gfx_page_show(int);
extern void pal_fade_in(unsigned char *, int, int, unsigned char, unsigned char, unsigned char);
extern int gfx_grab_sprite(int, int, int, int, int);
extern int g_cursor_shapes_enabled, g_res_base_hud;
extern short g_mouse, g_mouse_col, g_mouse_buttons;
extern unsigned char g_palette[];
void ui_magnifier_run(void)
{
    int *column_sprites, k;
    int clip[4], saved_sprite[2], saved_x[2], page_used[2], saved_w[2], saved_y[2], saved_h[2];
    int warmup, i, mouse_y, mouse_x, lens_x, lens_y;
    column_sprites = mem_alloc(SCREEN_WIDTH * sizeof(int));
    gfx_set_draw_page(g_draw_page);
    for (k = 0; k < SCREEN_WIDTH; k++) column_sprites[k] = gfx_grab_sprite(k, 0, 1, SCREEN_HEIGHT, 0xff);
    gfx_page_show_back();
    warmup = 2;
    page_used[1] = 0;
    page_used[0] = 0;
    g_cursor_shapes_enabled = 0;
    mouse_x = g_mouse;
    mouse_y = g_mouse_col;
    while (g_mouse_buttons == 0) {
        lens_y = mouse_y & ~3;
        gfx_set_draw_page(g_draw_page);
        lens_x = mouse_x;
        if (warmup == 0) {
            gfx_draw_image(0, saved_x[g_draw_page], saved_y[g_draw_page], saved_sprite[g_draw_page]);
            res_sprite_free(saved_sprite[g_draw_page]);
        } else warmup--;
        saved_sprite[g_draw_page] = ui_magnifier_save_rect(lens_x, lens_y, &saved_x[g_draw_page], &saved_y[g_draw_page], &saved_w[g_draw_page], &saved_h[g_draw_page]);
        page_used[g_draw_page] = 1;
        gfx_get_clip(clip);
        gfx_set_clip(lens_x, lens_y, lens_x + 0x27, lens_y + 0x63);
        for (i = 0; i < 0x28; i++) {
            if (lens_x + i < SCREEN_WIDTH) gfx_draw_image_clipped(0, lens_x + i, 0, column_sprites[lens_x + i]);
        }
        gfx_set_clip(clip[0], clip[2], clip[1], clip[3]);
        gfx_draw_res_clip(0, lens_x - 7, lens_y - 0x1d, g_res_base_hud + 0x4c, 0);
        gfx_page_show(g_draw_page);
        g_draw_page ^= 1;
        if (warmup == 1) pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
        while (lens_x == mouse_x && (mouse_y & ~3) == lens_y) {
            mouse_x = g_mouse;
            mouse_y = g_mouse_col;
            sys_poll_quit();
            if (g_mouse_buttons) break;
        }
        sys_poll_quit();
    }
    g_cursor_shapes_enabled = 1;
    if (page_used[0]) res_sprite_free(saved_sprite[0]);
    if (page_used[1]) res_sprite_free(saved_sprite[1]);
    for (i = 0; i < SCREEN_WIDTH; i++) res_sprite_free(column_sprites[i]);
    mem_free(column_sprites);
}

/* Shows a picture of a magnified document (scroll / letter half) read with the magnifying glass: picture `picture`
   (resource picture + 0xc, type 9) centred on a black screen with caption string `caption` (text box offset text_dx,
   text_dy), music `music` faded in; a second page shows the picture remapped with a tint, then ui_magnifier_run lets
   the player move the lens until a click.  The previous music is restored afterwards.  Fades in and out. */
#include "snd.h"
extern int snd_music_get_group(void), snd_music_get_song(void); extern void gfx_set_draw_page(unsigned char), pf_video_fill_rect(int, int, int, int, int), gfx_draw_picture(int, int, unsigned char *), res_string_get(void *, int), gfx_draw_text_wrapped(int, int, int, int, int, unsigned char *, int), gfx_page_show(int), gfx_remap_picture(unsigned char *, unsigned char *), text_set_colour(unsigned char *), res_release(int, int), view_redraw_screen(void), ui_click_flush(void); extern void pal_fade_in(unsigned char *, int, int, unsigned char, unsigned char, unsigned char); extern void pal_fade_out(unsigned char *, int, int, unsigned char, unsigned char, unsigned char);
extern unsigned char g_palette[], g_text_buf[], g_status_tint_5[]; extern int g_draw_page;
void item_read_with_glass(int picture, int caption, int text_dx, int text_dy, int music)
{
    int pic_height; int saved_song; int text_x; unsigned char *image; int pic_y; int pic_x; int saved_group; int pic_cols; int text_y; int text_width;
    saved_group = snd_music_get_group();
    saved_song = snd_music_get_song();
    snd_music_fade_out(0x9c4);
    snd_music_wait_fade();
    snd_music_play_fade(music, 1, 0x9c4);
    caption--;
    image = (unsigned char *)res_get(picture + 0xc, 9);
    pic_cols = *(unsigned short *)(image + 2);
    pic_height = image[6] * 8;
    pic_x = 0x84 - pic_cols * *(unsigned short *)(image + 4) / 2;
    pic_y = 0xa0 - pic_height / 2;
    if (pic_x < 0) pic_x = 0;
    if (pic_y < 0) pic_y = 0;
    pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
    gfx_set_draw_page(g_draw_page);
    pf_video_fill_rect(0, 0, 0x190, SCREEN_HEIGHT, 0);
    gfx_draw_picture(pic_x, pic_y, image);
    res_string_get(g_text_buf, caption + 0x360);
    gfx_draw_text_wrapped(0, text_x = text_dx + pic_x, text_y = text_dy + pic_y, 0x12, text_width = pic_height - text_dy * 2, g_text_buf, 4);
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    gfx_remap_picture(g_status_tint_5, image);
    text_set_colour(g_status_tint_5);
    gfx_set_draw_page(g_draw_page);
    pf_video_fill_rect(0, 0, 0x190, SCREEN_HEIGHT, 0);
    gfx_draw_picture(pic_x, pic_y, image);
    gfx_draw_text_wrapped(0, text_x, text_y, 0x12, text_width, g_text_buf, 3);
    text_set_colour(0);
    ui_magnifier_run();
    res_release(picture + 0xc, 9);
    snd_music_fade_out(0x9c4);
    pal_fade_out(g_palette, 0, 0xff, 0, 0, 0);
    view_redraw_screen();
    ui_click_flush();
    pal_fade_in(g_palette, 0, 0xff, 0, 0, 0);
    snd_music_wait_fade();
    if (saved_group != -1) snd_music_play(saved_group, saved_song);
}

#define gfx_draw_text_wrapped ((int (*)(int, int, int, int, int, unsigned char *, int))gfx_draw_text_wrapped)
#define res_string_get ((void (*)(unsigned char *, int))res_string_get)
#define res_get ((unsigned char *(*)(int, int))res_get)

extern void gfx_draw_picture(int, int, unsigned char *);
extern void gfx_page_show(int), gfx_page_show_with_item(int, short, unsigned char);
extern int g_draw_page; extern unsigned char g_text_buf[], g_held_item_flag; extern short g_held_item;

/* Shows a document (letter, scroll, map) full screen: picture `picture` (resource picture + 0xc, type 9) with caption
   string `caption` (1-based, 0 = none; 6 and 3 get four text lines) inside the text box offset by text_dx, text_dy;
   `music` is played meanwhile.  Picture 5 is the map of the land: it gets a mark for each of quest flags 0 .. 3.
   Waits for a click or key, then restores the previous music. */
void item_read_document(int picture, int caption, int text_dx, int text_dy, int music)
{
    int saved_song, saved_group, pic_x, pic_y, pic_height, text_lines; unsigned char *image;
    saved_group = snd_music_get_group();
    saved_song = snd_music_get_song();
    snd_music_fade_out(0x9c4);
    snd_music_wait_fade();
    snd_music_play(music, 1);
    image = res_get(picture + 0xc, 9);
    pic_height = image[6] * 8;
    pic_x = 0x84 - *(unsigned short *)(image + 2) * *(unsigned short *)(image + 4) / 2;
    pic_y = 0xa0 - pic_height / 2;
    caption--;
    if (pic_x < 0) pic_x = 0;
    if (pic_y < 0) pic_y = 0;
    gfx_set_draw_page(g_draw_page);
    gfx_draw_picture(pic_x, pic_y, res_get(picture + 0xc, 9));
    text_lines = 3;
    if (caption == 5 || caption == 2) text_lines = 4;
    if (caption != -1) {
        res_string_get(g_text_buf, caption + 0x360);
        gfx_draw_text_wrapped(0, pic_x + text_dx, pic_y + text_dy, 0x12, pic_height - text_dy * 2, g_text_buf, text_lines);
    }
    if (picture == 5) {
        if (quest_flag_test(0)) gfx_draw_resource_picture(3, 0x26, 0x1b, 9);
        if (quest_flag_test(1)) gfx_draw_resource_picture(4, 0x5c, 0x1c, 9);
        if (quest_flag_test(2)) gfx_draw_resource_picture(0x81, 0x1b, 0x1d, 9);
        if (quest_flag_test(3)) gfx_draw_resource_picture(0x10d, 0x37, 0x1e, 9);
    }
    gfx_page_show(g_draw_page);
    g_draw_page ^= 1;
    while (mouse_poll_buttons()) sys_poll_quit();
    while (!mouse_poll_buttons() && !pf_key_peek()) sys_poll_quit();
    while (mouse_poll_buttons() || pf_key_peek()) sys_poll_quit();
    gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
    g_draw_page ^= 1;
    ui_click_flush();
    snd_music_fade_out(0x9c4);
    snd_music_wait_fade();
    if (saved_group != -1) snd_music_play(saved_group, saved_song);
}

#undef gfx_draw_text_wrapped
#undef res_string_get
#undef res_get

/* Shoots the bow of party member `member`: takes the first arrow out of the quiver (inv[19], a container item) and
   throws it straight ahead; messages when there is no quiver or no arrow. */
#include "chars.h"
#include "world.h"
extern void hud_msg_post(char *), snd_sfx_queue(void *, int, int, int), thrown_item_throw(int, int, int, int), container_set_slot_identified(int, int, int); extern unsigned char container_slot_identified(int, int);
extern char *g_snd_base_world;
#pragma pack(1)
#pragma pack()
extern struct container_type g_container_types[];
void item_shoot_bow(int member)
{
    int container_type, k, quiver;
    quiver = *(short *)(CHAR_REC(member) + 0x66);
    if (quiver == -1) { hud_msg_post(g_msg_no_quiver); return; }
    container_type = *(signed char *)(quiver * 0x41 + ((int)g_item_types) + 0x31);
    for (k = 0; k < g_container_types[container_type].capacity; k++) {
        if (g_container_types[container_type].slots[k] != -1) {
            snd_sfx_queue(g_snd_base_world + 8, 0xff, 1, 2);
            thrown_item_throw(g_container_types[container_type].slots[k], container_slot_identified(container_type, k), THROW_DIR_AHEAD, member);
            g_container_types[container_type].slots[k] = -1;
            container_set_slot_identified(container_type, k, 0);
            break;
        }
    }
    if (k == g_container_types[container_type].capacity) hud_msg_post(g_msg_no_arrows);
}

#pragma pack()
/* Fires the sling in hand `slot ^ 1` of party member `member` (the sling item is `sling_item`); the ammunition is
   a sling stone held in hand `slot` (slot index relative to SLOT_HAND0) or the first stone in a sling pouch (container
   of kind 3) held there.  The first sling (item 0x31) throws straight ahead; the other aims at the nearest monster
   (type < 0x22) in the view, searching the draw list front to back.  The stone is used up (hand cleared or pouch
   slot emptied); messages when the stones are missing. */
#include "world.h"
extern unsigned char party_slot_identified(int, int), container_slot_identified(int, int); extern void thrown_item_throw(int, int, int, int), container_set_slot_identified(int, int, int), hud_msg_post(char *);
#include "records.h"
#define g_container_types (*(unsigned char *)&g_container_types)
#define party_rec ((struct party_member *)&g_party)
 extern int g_draw_page;   extern unsigned short g_view_draw_count[]; extern struct draw_entry g_view_draw_list[][400]; extern struct monster g_monsters[];

void item_fire_sling(int member, int sling_item, int slot)
{
    int ammo_item; int depth; int ammo_flag; int source; int found; int held_item; int stone_id; int type_off; int container_type; struct draw_entry *entry; int k;
    source = -1;
    held_item = party_rec[member].inv[SLOT_HAND0 + slot];
    if (held_item != -1) {
        found = 0;
        if (ITEMS[held_item].cls == ITEM_CLASS_BULLET) {
            found = 1;
            ammo_item = held_item;
            ammo_flag = party_slot_identified(member, slot + 0xe);
            source = AMMO_IN_HAND;
        } else if (ITEMS[held_item].cls == ITEM_CLASS_CONTAINER) {
            container_type = ITEMS[held_item].sub;
            type_off = container_type * 10;
            if ((&g_container_type0_kind)[type_off] == 3) {
                for (k = 0; k < (&g_container_types)[type_off]; k++) {
                    stone_id = (*(short **)((char *)&g_container_type0_slots_p + type_off))[k];
                    if (stone_id != -1) {
                        found = 1;
                        ammo_item = stone_id;
                        ammo_flag = container_slot_identified(container_type, k);
                        source = k;
                        break;
                    }
                }
            }
        }
        if (found) {
            if (sling_item == ITEM_SLING) {
                thrown_item_throw(ammo_item, ammo_flag, THROW_DIR_AHEAD, member);
            } else {
                for (depth = g_view_draw_count[g_draw_page ^ 1] - 1; depth >= 0; depth--) {
                    for (k = 0; k < g_view_draw_count[g_draw_page ^ 1]; k++) {
                        if (g_view_draw_list[g_draw_page ^ 1][k].order == depth) break;
                    }
                    entry = &g_view_draw_list[g_draw_page ^ 1][k];
                    if (entry->kind == 0 && g_monsters[entry->index].type < 0x22) {
                        thrown_item_throw(ammo_item, ammo_flag, entry->col, member);
                        break;
                    }
                }
                if (depth == -1) source = -1;
            }
            if (source == AMMO_IN_HAND) {
                hud_clear_hand(member, slot);
                return;
            }
            if (source == -1) return;
            *(short *)((char *)*(short **)((char *)&g_container_type0_slots_p + container_type * 10) + source * 2) = -1;
            container_set_slot_identified(container_type, source, 0);
            return;
        }
        hud_msg_post(g_msg_no_stones);
        return;
    }
    hud_msg_post(g_msg_need_sling_stone);
}

#undef g_container_types
#undef party_rec

/* Rod of rebirth: removes the first fixture of type 0x9b that stands on a map cell with flag 0x40 (compacting the
   fixture list), sets quest flag 0x30 and switches the monsters of types 0x29 / 0x2a / 0x2c (clears bit 2 of the
   flags of 0x2c and 0x2a, sets it for 0x29). */
#include "world.h"
void *memmove(void *, const void *, unsigned);

#define g_monster_flags (*(int *)((char *)&g_monsters + 11)) /* STANDIN: view of g_monsters + 0xb that only reproduces the original addressing */
#define g_monster0_type (*(unsigned short *)((char *)&g_monsters + 14)) /* STANDIN: view of g_monsters + 0xe that only reproduces the original addressing */
extern unsigned char g_fixtures[];
#define g_fixture0_type (*(unsigned short *)((char *)&g_fixtures + 14)) /* STANDIN: view of g_fixtures + 0xe that only reproduces the original addressing */
#define g_fixture0_cell (*(unsigned short *)((char *)&g_fixtures + 12)) /* STANDIN: view of g_fixtures + 0xc that only reproduces the original addressing */
 extern unsigned short g_level_map; extern unsigned char g_fixtures[];
#define FIXTURE_TYPE(i) (*(unsigned short *)((char *)&g_fixture0_type + (i) * 0x16))
#define FIXTURE_CELL(i) (*(unsigned short *)((char *)&g_fixture0_cell + (i) * 0x16))
#define CELL_FLAGS(cell) (*(int *)((char *)&g_level_map + (cell) * 2))
#define MONSTER_TYPE(i) (*(unsigned short *)((char *)&g_monster0_type + (i) * 0x16))
#define MONSTER_FLAGS(i) (*(int *)((char *)&g_monster_flags + (i) * 0x16))
void story_use_rod_of_rebirth(void)
{
    int i, j;
    for (i = 0; i < B00075618_b1.n_fixtures; i++) {
        if (FIXTURE_TYPE(i) == 0x9b && (CELL_FLAGS(FIXTURE_CELL(i)) & 0x40)) {
            memmove(g_fixtures + i * 0x16, g_fixtures + (i + 1) * 0x16, (B00075618_b1.n_fixtures - 1 - i) * 0x16);
            B00075618_b1.n_fixtures--;
            quest_flag_set(0x30);
            for (j = 0; j < B00075618_b1.n_monsters; j++) {
                if (MONSTER_TYPE(j) == 0x2c) MONSTER_FLAGS(j) &= ~2;
                if (MONSTER_TYPE(j) == 0x29) MONSTER_FLAGS(j) |= 2;
                if (MONSTER_TYPE(j) == 0x2a) MONSTER_FLAGS(j) &= ~2;
            }
            return;
        }
    }
}

#undef FIXTURE_TYPE
#undef FIXTURE_CELL
#undef CELL_FLAGS
#undef MONSTER_TYPE
#undef MONSTER_FLAGS

/* Tome of evil (the hidden-switch puzzle): when quest flag 0x2c is not yet set and quest flags 0, 1 and 2 are set, looks
   for a monster of type 0x39 standing on a map cell with flag 0x40; if there is one, sets quest flag 0x2c, starts
   encounter 0x17 and flips bit 2 of the flags of the monsters 0x29 / 0x39 (set) and 0x2a / 0x3a (cleared).  If the
   puzzle did not complete, the tome is read as a document (picture 5, caption 4); when the quest flags are all set but no
   monster matched, story event 0x19 is also queued.
   NOTE (original behaviour): quest flag 2 is tested twice and quest flag 3 never, probably a typo for flag 3. */
#include "world.h"
extern int quest_flag_test(int); extern void quest_flag_set(int), dialogue_start_encounter(int);
#define g_monster0_cell (*(unsigned short *)((char *)&g_monsters + 12)) /* STANDIN: view of g_monsters + 0xc that only reproduces the original addressing */
 extern unsigned short g_level_map; extern int g_pending_story_event;
#define MONSTER_TYPE(off) (*(unsigned short *)((char *)&g_monster0_type + (off)))
#define MONSTER_CELL(off) (*(unsigned short *)((char *)&g_monster0_cell + (off)))
#define MONSTER_FLAGS(off) (*(int *)((char *)&g_monster_flags + (off)))
#define CELL_FLAGS(cell) (*(int *)((char *)&g_level_map + (cell) * 2))
void story_use_tome_of_evil(void)
{
    int mon, mon_off, mon2, mon2_off;
    if (quest_flag_test(0x2c) == 0 && quest_flag_test(0) == 1 && quest_flag_test(1) == 1 && quest_flag_test(2) == 1 && quest_flag_test(2) == 1) {
        for (mon = 0, mon_off = 0; mon < B00075618_b1.n_monsters; mon_off += 0x16, mon++) {
            if (MONSTER_TYPE(mon_off) == 0x39 && (CELL_FLAGS(MONSTER_CELL(mon_off)) & 0x40)) {
                quest_flag_set(0x2c);
                dialogue_start_encounter(0x17);
                for (mon2 = 0, mon2_off = 0; mon2 < B00075618_b1.n_monsters; mon2_off += 0x16, mon2++) {
                    if (MONSTER_TYPE(mon2_off) == 0x29) MONSTER_FLAGS(mon2_off) |= 2;
                    if (MONSTER_TYPE(mon2_off) == 0x2a) MONSTER_FLAGS(mon2_off) &= ~2;
                    if (MONSTER_TYPE(mon2_off) == 0x39) MONSTER_FLAGS(mon2_off) |= 2;
                    if (MONSTER_TYPE(mon2_off) == 0x3a) MONSTER_FLAGS(mon2_off) &= ~2;
                }
                break;
            }
        }
        if (mon == B00075618_b1.n_monsters) g_pending_story_event = 0x19;
    } else {
        mon = B00075618_b1.n_monsters;
    }
    if (mon == B00075618_b1.n_monsters) item_read_document(5, 4, 0x40, 0x37, 0xf);
}

#undef MONSTER_TYPE
#undef MONSTER_CELL
#undef MONSTER_FLAGS
#undef CELL_FLAGS

/* Special scroll (quest flags 0x32 / 0x33 / 0x34, one per scroll item): unless quest flag 0x27 is set, looks for a
   monster of type 0x37 on a map cell with flag 0x40 while quest flag 0x43 is set; then sets quest flag
   `scroll_flag` and uses the scroll up (clears hand `hand` of `member`).  When all three scroll flags are set it
   sets quest flag 0x27, starts encounter 0x15 and flips bit 2 of the flags of every type 0x37 monster.  If no monster
   matched, story event 0x15 is queued. */
#include "world.h"
extern int quest_flag_test(int); extern void quest_flag_set(int), dialogue_start_encounter(int);
 extern unsigned short g_level_map; extern int g_pending_story_event;
#define MONSTER_TYPE(i) (*(unsigned short *)((char *)&g_monster0_type + (i) * 0x16))
#define MONSTER_CELL(i) (*(unsigned short *)((char *)&g_monster0_cell + (i) * 0x16))
#define MONSTER_FLAGS(i) (*(int *)((char *)&g_monster_flags + (i) * 0x16))
#define CELL_FLAGS(cell) (*(int *)((char *)&g_level_map + (cell) * 2))
void story_use_special_scroll(int scroll_flag, int member, int hand)
{
    int k, j, found;
    if (quest_flag_test(0x27) == 1) return;
    { int copy; copy = hand; hand = copy; }   /* STANDIN: copy out and back on parameter `hand`: its register-allocation weight drops from 238 to 236, so `member` wins the tie for EBP as in the original */
    found = 0;
    for (k = 0; k < B00075618_b1.n_monsters; k++) {
        if (MONSTER_TYPE(k) == 0x37 && (CELL_FLAGS(MONSTER_CELL(k)) & 0x40) && quest_flag_test(0x43) == 1) {
            quest_flag_set(scroll_flag);
            hud_clear_hand(member, hand);
            found = 1;
            if (quest_flag_test(0x32) == 1 && quest_flag_test(0x33) == 1 && quest_flag_test(0x34) == 1) {
                quest_flag_set(0x27);
                dialogue_start_encounter(0x15);
                for (j = 0; j < B00075618_b1.n_monsters; j++) {
                    if (MONSTER_TYPE(j) == 0x37) MONSTER_FLAGS(j) |= 2;
                }
                break;
            }
        }
    }
    if (k == B00075618_b1.n_monsters && found == 0) g_pending_story_event = 0x15;
}

#undef MONSTER_TYPE
#undef MONSTER_CELL
#undef MONSTER_FLAGS
#undef CELL_FLAGS

/* Golden dust: for each of two marked monsters (type 0x3b while quest flag 0x35 is clear, type 0x3c while quest flag
   0x36 is clear) standing on a map cell with flag 0x40, starts encounter 0x19 / 0x1a, sets that quest flag and
   uses the dust up (clears hand `hand` of `member`). */
#include "world.h"
extern int quest_flag_test(int); extern void dialogue_start_encounter(int), quest_flag_set(int);
 extern unsigned short g_level_map;
#define MONSTER_TYPE(i) (*(unsigned short *)((char *)&g_monster0_type + (i) * 0x16))
#define MONSTER_CELL(i) (*(unsigned short *)((char *)&g_monster0_cell + (i) * 0x16))
#define CELL_FLAGS(cell) (*(int *)((char *)&g_level_map + (cell) * 2))
void story_use_golden_dust(int member, int hand)
{
    int k;
    for (k = 0; k < B00075618_b1.n_monsters; k++) {
        if (MONSTER_TYPE(k) == 0x3b && quest_flag_test(0x35) == 0) {
            if (CELL_FLAGS(MONSTER_CELL(k)) & 0x40) {
                dialogue_start_encounter(0x19);
                quest_flag_set(0x35);
                hud_clear_hand(member, hand);
            }
        } else if (MONSTER_TYPE(k) == 0x3c && quest_flag_test(0x36) == 0) {
            if (CELL_FLAGS(MONSTER_CELL(k)) & 0x40) {
                dialogue_start_encounter(0x1a);
                quest_flag_set(0x36);
                hud_clear_hand(member, hand);
            }
        }
    }
}

#undef MONSTER_TYPE
#undef MONSTER_CELL
#undef CELL_FLAGS
/* Casts the spell of a scroll: the scroll sits in hand `hand` of party member `member` and holds the spell record
   `spell` (spell_cast).  The item is removed from the hand first (and its identified flag), then the spell is cast:
   result 1 or -2 prints "<member> CASTS <spell name>", 0 prints "THE INCANTATION FAILS" (the scroll stays used up), any
   other result prints "THE SPELL IS ABORTED" and puts the scroll back into the hand.  Marks the member's portrait for
   redraw. */
#include <string.h>
#include <stdio.h>
#define g_text_buf ((char *)g_text_buf)
#define party_view ((struct scroll_member_view *)&g_party)
#define res_string_get ((void (*)(char *, char *))res_string_get)
struct scroll_member_view { char name[0x5c]; short hand_item[0xf6]; };
 extern char *g_spell_msg_casts, *g_spell_msg_fails, *g_spell_msg_aborted; extern unsigned char g_portrait_dirty[];
extern unsigned char party_slot_identified(int, int); extern void party_set_slot_identified(int, int, int), hud_msg_post(char *); extern int spell_cast(char *, int);
void spell_cast_from_scroll(char *spell, int member, int hand)
{
    int saved_identified; char *member_name; char *spell_name; int saved_item; int result;
    saved_item = party_view[member].hand_item[hand];
    saved_identified = party_slot_identified(member, hand + 0xe);
    party_view[member].hand_item[hand] = -1;
    party_set_slot_identified(member, hand + 0xe, 0);
    result = spell_cast(spell, member);
    spell_name = spell + 0x42;
    member_name = party_view[member].name;
    if (result == 1) {
        sprintf(g_text_buf, g_spell_msg_casts, member_name);
        res_string_get(g_text_buf + strlen(g_text_buf), spell_name);
        hud_msg_post(g_text_buf);
    } else if (result == 0) {
        hud_msg_post(g_spell_msg_fails);
    } else if (result == -2) {
        sprintf(g_text_buf, g_spell_msg_casts, member_name);
        res_string_get(g_text_buf + strlen(g_text_buf), spell_name);
        hud_msg_post(g_text_buf);
    } else {
        hud_msg_post(g_spell_msg_aborted);
        party_view[member].hand_item[hand] = saved_item;
        party_set_slot_identified(member, hand + 0xe, saved_identified);
    }
    g_portrait_dirty[member] = 1;
}

#undef g_text_buf
#undef party_view
#undef res_string_get

/* Digging with the pick: on level 11 (0xb), standing at map column 2 .. 4 and row 0x77 .. 0x79 and while quest flag 0x40
   is clear, unearths a floor item (item 0x71) at the party position and sets quest flags 0x40 and 0x9d. */
extern int quest_flag_test(int); extern void floor_item_drop(int, int, int, int, int, int, int); extern void quest_flag_set(int);
#define g_party_col (*(short *)((char *)&g_party_x + 2)) /* STANDIN: view of g_party_x + 0x2 that only reproduces the original addressing */
#define g_party_row (*(short *)((char *)&g_party_y + 2)) /* STANDIN: view of g_party_y + 0x2 that only reproduces the original addressing */
extern int g_level, g_party_x, g_party_y;
void story_dig_with_pick(void)
{
    if (quest_flag_test(0x40) == 0 && g_level == 0xb && g_party_col >= 2 && g_party_col <= 4 && g_party_row >= 0x77 && g_party_row <= 0x79) {
        floor_item_drop(0x80, 0x71, 0, g_party_x, g_party_y, 1, 0);
        quest_flag_set(0x40);
        quest_flag_set(0x9d);
    }
}

/* Moves item `item` from the pack (inv[0 .. 11]) of party member `member` into equipment slot `hand` (0 / 1 = SLOT_HAND0
   + hand): the first pack slot holding the item is emptied and its identified flag moves with it; marks the
   portrait for redraw.  Both record fields must be addressed through the same base symbol, otherwise the compiler
   reorders the two stores. */
#include "chars.h"
extern unsigned char party_slot_identified(int, int); extern void party_set_slot_identified(int, int, int);
extern unsigned char g_portrait_dirty[];
#define PACK_ITEM(member, k) (*(short *)(CHAR_REC(member) + 0x40 + (k) * 2))
#define HAND_ITEM(member, k) (*(short *)(CHAR_REC(member) + 0x5c + (k) * 2))
void member_rearm_hand(int member, int hand, int item)
{
    int k;
    for (k = 0; k < 12; k++) {
        if (PACK_ITEM(member, k) == item) {
            HAND_ITEM(member, hand) = item;
            PACK_ITEM(member, k) = -1;
            party_set_slot_identified(member, hand + 0xe, party_slot_identified(member, k));
            party_set_slot_identified(member, k, 0);
            g_portrait_dirty[member] = 1;
            return;
        }
    }
}

#undef PACK_ITEM
#undef HAND_ITEM

/* Healing potion: heals party member `member` by `amount` hit points (capped at the maximum) and uses the potion up
   (clears hand `hand`, then a short cooldown).  Prints "<name> does not need healing." and keeps the potion when the member is
   at full hit points; `amount` is a short parameter. */
#include "chars.h"
#define g_text_buf ((char *)g_text_buf)
int sprintf(char *, const char *, ...);
extern void hud_msg_post(char *), snd_sfx_queue(void *, int, int, int);
extern char *g_fmt_no_healing_needed, *g_fmt_feels_better, *g_snd_base_world; extern unsigned char g_portrait_dirty[];
#define MEMBER_SHORT(member, off) (*(short *)(CHAR_REC(member) + (off)))
void item_potion_heal(int member, int hand, short amount)
{
    if (MEMBER_SHORT(member, 0x1c) == MEMBER_SHORT(member, 0x1e)) {
        sprintf(g_text_buf, g_fmt_no_healing_needed, CHAR_REC(member));
        hud_msg_post(g_text_buf);
        return;
    }
    snd_sfx_queue(g_snd_base_world + 2, 0xff, 1, 1);
    sprintf(g_text_buf, g_fmt_feels_better, CHAR_REC(member));
    hud_msg_post(g_text_buf);
    MEMBER_SHORT(member, 0x1c) += amount;
    if (MEMBER_SHORT(member, 0x1c) > MEMBER_SHORT(member, 0x1e)) MEMBER_SHORT(member, 0x1c) = MEMBER_SHORT(member, 0x1e);
    hud_clear_hand(member, hand);
    g_portrait_dirty[member] = 1;
    hud_set_hand_cooldown(member, hand, 0, 10);
}

#undef g_text_buf
#undef MEMBER_SHORT

/* The item in hand `hand` (0 / 1) of party member `member` is used (click on the hand button); `target` is the
   direction / target argument of an attack.  The clock is stopped meanwhile.  Nothing happens while the hand is on
   cooldown.  Dispatch: thrown / missile items are thrown (and the hand rearmed from the pack); weapons (blunt, edged,
   thrown class) attack through party_attack; scrolls (class 14) cast their spell (spell_cast_from_scroll; the three
   special scrolls 0x114, 0x115, 0x128 run story_use_special_scroll); everything else is dispatched on the item
   number: spell items, charged wands (missile_launch kinds 0, 3, 6; charges in g_item_charges, one used per
   use), potions (healing, extra healing, fire resistance, giant strength, speed, keoghtom's ointment), the bow and
   slings, documents and letters (item_read_document, with the magnifying glass 0x7a in the other hand
   item_read_with_glass), the story items (rod of rebirth, tome of evil, golden dust, pick) and the item that
   completes the game when the party holds all five relics (item 0x79). */
#include <stdio.h>
#include "records.h"
#include "world.h"
#include "dice.h"
#define g_text_buf ((char *)g_text_buf)
#define party_rec ((struct party_member *)&g_party)
#define g_snd_base_world (*(int *)&g_snd_base_world)
#define snd_sfx_queue ((void (*)(int, int, int, int))snd_sfx_queue)

int rand(void);

extern void party_attack(int, int, int, int);

extern void missile_launch(int, int, int, int, int), hud_msg_post(char *);

extern int party_has_item(int), clock_game_ticks(void), member_add_strength(int, int), spell_apply_cure(int, int, int);

extern int g_pending_story_event, g_party_x, g_party_y;
extern unsigned char g_portrait_dirty[];
extern signed char g_item_charges[];


extern struct monster g_monsters[];
void item_use_hand(int member, int hand, int target)
{
    struct item_type *table_copy, *table_base; int wand_off, wand_off2, speed_ticks, staff_off, id, class_or_mon, direction, detect_off, member_off, cured, bow_off, staff_off2, charge_off, strength_ticks; /* STANDIN: declaration order (searched; decides the remaining switch-index and record-product ties) */
    clock_state_push(0);
    { int copy; member_off = member * MEMBER_SIZE; copy = member_off; member_off = copy; } /* STANDIN: named member * MEMBER_SIZE, copy out and back lifts it above the two index temps */ if (((struct party_member *)((char *)party_rec + member_off))->hand_cooldown[hand]) return;
    id = ((struct party_member *)((char *)party_rec + member_off))->inv[SLOT_HAND0 + hand]; /* STANDIN: uses the named offset above */
    class_or_mon = ITEMS[id].cls;
    if (id == -1) class_or_mon = 10;
    if (item_is_throwable(id)) {
        thrown_item_throw(id, party_slot_identified(member, hand + 0xe), THROW_DIR_AHEAD, member);
        hud_clear_hand(member, hand);
        member_rearm_hand(member, hand, id);
        hud_set_hand_cooldown(member, hand, 0, HAND_COOLDOWN_CHARGED);
    } else switch (class_or_mon) {
    case ITEM_CLASS_BLUNT: case ITEM_CLASS_EDGED: case ITEM_CLASS_THROWN:
        party_attack(member, hand, id, target);
        break;
    case ITEM_CLASS_SCROLL:
        /* scroll item number -> spell number (mage scrolls 0xa7 .. 0xc9 give spells below 0x50, priest scrolls from 0x50) */
        switch (id) {
            case 0x114: story_use_special_scroll(0x32, member, hand); break;
            case 0x115: story_use_special_scroll(0x33, member, hand); break;
            case 0x128: story_use_special_scroll(0x34, member, hand); break;
            case 0xa7: spell_cast_from_scroll(0, member, hand); break;
            case 0xa8: spell_cast_from_scroll(0x1, member, hand); break;
            case 0xa9: spell_cast_from_scroll(0x2, member, hand); break;
            case 0xaa: spell_cast_from_scroll(0x3, member, hand); break;
            case 0xab: spell_cast_from_scroll(0x4, member, hand); break;
            case 0xac: spell_cast_from_scroll(0x5, member, hand); break;
            case 0xad: spell_cast_from_scroll(0x6, member, hand); break;
            case 0xae: spell_cast_from_scroll(0xa, member, hand); break;
            case 0xaf: spell_cast_from_scroll(0xb, member, hand); break;
            case 0xb0: spell_cast_from_scroll(0xc, member, hand); break;
            case 0xb1: spell_cast_from_scroll(0xd, member, hand); break;
            case 0xb2: spell_cast_from_scroll(0xe, member, hand); break;
            case 0xb3: spell_cast_from_scroll(0xf, member, hand); break;
            case 0xb4: spell_cast_from_scroll(0x14, member, hand); break;
            case 0xb5: spell_cast_from_scroll(0x15, member, hand); break;
            case 0xb6: spell_cast_from_scroll(0x16, member, hand); break;
            case 0xb7: spell_cast_from_scroll(0x17, member, hand); break;
            case 0xb8: spell_cast_from_scroll(0x18, member, hand); break;
            case 0xb9: case 0xd3: spell_cast_from_scroll(0x19, member, hand); break;
            case 0xba: spell_cast_from_scroll(0x1a, member, hand); break;
            case 0xbb: spell_cast_from_scroll(0x1b, member, hand); break;
            case 0xbc: spell_cast_from_scroll(0x1c, member, hand); break;
            case 0xbd: spell_cast_from_scroll(0x1d, member, hand); break;
            case 0xbe: spell_cast_from_scroll(0x1e, member, hand); break;
            case 0xbf: spell_cast_from_scroll(0x1f, member, hand); break;
            case 0xc0: spell_cast_from_scroll(0x20, member, hand); break;
            case 0xc1: spell_cast_from_scroll(0x21, member, hand); break;
            case 0xc2: spell_cast_from_scroll(0x28, member, hand); break;
            case 0xc3: spell_cast_from_scroll(0x29, member, hand); break;
            case 0xc4: spell_cast_from_scroll(0x32, member, hand); break;
            case 0xc5: spell_cast_from_scroll(0x33, member, hand); break;
            case 0xc6: spell_cast_from_scroll(0x34, member, hand); break;
            case 0xc7: spell_cast_from_scroll(0x35, member, hand); break;
            case 0xc8: spell_cast_from_scroll(0x36, member, hand); break;
            case 0xc9: spell_cast_from_scroll(0x37, member, hand); break;
            case 0xca: spell_cast_from_scroll(0x50, member, hand); break;
            case 0xcb: spell_cast_from_scroll(0x51, member, hand); break;
            case 0xcc: spell_cast_from_scroll(0x52, member, hand); break;
            case 0xcd: spell_cast_from_scroll(0x53, member, hand); break;
            case 0xce: spell_cast_from_scroll(0x54, member, hand); break;
            case 0xcf: spell_cast_from_scroll(0x55, member, hand); break;
            case 0xd0: spell_cast_from_scroll(0x56, member, hand); break;
            case 0xd1: spell_cast_from_scroll(0x5a, member, hand); break;
            case 0xd2: spell_cast_from_scroll(0x5b, member, hand); break;
            case 0xd4: spell_cast_from_scroll(0x5d, member, hand); break;
            case 0xd5: spell_cast_from_scroll(0x5e, member, hand); break;
            case 0xd6: spell_cast_from_scroll(0x5f, member, hand); break;
            case 0xd7: spell_cast_from_scroll(0x64, member, hand); break;
            case 0xd8: spell_cast_from_scroll(0x65, member, hand); break;
            case 0xd9: spell_cast_from_scroll(0x66, member, hand); break;
            case 0xda: spell_cast_from_scroll(0x67, member, hand); break;
            case 0xdb: spell_cast_from_scroll(0x68, member, hand); break;
            case 0xdc: spell_cast_from_scroll(0x6e, member, hand); break;
            case 0xdd: spell_cast_from_scroll(0x6f, member, hand); break;
            case 0xde: spell_cast_from_scroll(0x70, member, hand); break;
            case 0xdf: spell_cast_from_scroll(0x71, member, hand); break;
            case 0xe0: spell_cast_from_scroll(0x78, member, hand); break;
            case 0xe1: spell_cast_from_scroll(0x79, member, hand); break;
            case 0xe2: spell_cast_from_scroll(0x7a, member, hand); break;
            case 0xe3: spell_cast_from_scroll(0x82, member, hand); break;
            case 0xe4: spell_cast_from_scroll(0x83, member, hand); break;
            case 0x12d: spell_cast_from_scroll(0x7b, member, hand); break;
        }
        break;
    default:
        switch (id) {
        case 0x7f: case 0x81: case 0x82: case 0x83: case 0x84:
            /* spell items that are used up by one attack */
            party_attack(member, hand, id, target);
            hud_clear_hand(member, hand);
            g_portrait_dirty[member] = 1;
            break;
        case 0x4c: case 0x14a: case 0x14b: case 0x14c: case 0x14d:
            /* charged item: fires missile kind 0 in a direction the player picks */
            if (g_item_charges[ITEMS[id].sub]) {
                direction = spell_pick_direction(1);
                missile_launch(0, direction, member, g_party_y, g_party_x);
                if (!--g_item_charges[ITEMS[id].sub]) hud_clear_hand(member, hand);
            }
            hud_set_hand_cooldown(member, hand, 0, HAND_COOLDOWN_CHARGED);
            break;
        case 0x61: case 0x62: case 0x63: case 0x64:
            g_pending_story_event = 0x1a;
            break;
        case 0x49:
            story_use_rod_of_rebirth();
            break;
        case 0x35:
            story_use_tome_of_evil();
            break;
        case ITEM_BOW:
            item_shoot_bow(member);
            bow_off = id << 6; bow_off += id; /* STANDIN: item offset in two statements (product node before the table base) */
            hud_set_hand_cooldown(member, hand, 0, ((struct item_type *)((char *)ITEMS + bow_off))->speed * 9); /* STANDIN: uses the named offset above */
            break;
        case ITEM_SLING: case 0x5b:
            item_fire_sling(member, id, hand ^ 1);
            { struct item_type *table, *table_copy2; int item_off; item_off = id * 0x41; table = ITEMS; table_copy2 = table; table = table_copy2; /* STANDIN: table base loaded after the product, in a block local */ hud_set_hand_cooldown(member, hand, 0, ((struct item_type *)((char *)table + item_off))->speed * 9); }
            break;
        case 0x38:
            item_read_document(2, 1, 0x20, 0x1e, 0xe);
            quest_flag_set(0x53);
            break;
        case 0x126:
            ui_show_picture(0x1f);
            break;
        case 0x78:
            item_read_document(3, 2, 0x34, 0xf, 0xe);
            break;
        case 0x79:
            /* the ending: needs all five relics (items 0x74, 0x5c, 0x76, 0x8b, 0x77), else story event 0x35 */
            if (party_has_item(0x74) && party_has_item(0x5c) && party_has_item(0x76) && party_has_item(0x8b) && party_has_item(0x77)) {
                g_world_active = 0;  /* story_end_game, expanded in line in the original */
                view_render_frame();
                gfx_present_page();
                snd_sfx_flush_queue();
                cine_play(0xa);
                game_exit(0xc);
            } else g_pending_story_event = 0x35;
            break;
        case 0x113:
            item_read_document(0xe, 0xf, 0x20, 0x1e, 0xe);
            quest_flag_set(0x4a);
            g_pending_story_event = 0x6b;
            break;
        case 0x8c:
            item_read_document(0xa, 0xa, 0x20, 0x1e, 0xf);
            break;
        case 0x8d:
            item_read_document(0xb, 0xb, 0x20, 0x1e, 0xf);
            break;
        case 0x8e:
            item_read_document(0xc, 0xd, 0x20, 0x1e, 0xf);
            quest_flag_set(0x49);
            break;
        case 0x8f:
            item_read_document(7, 7, 0x10, 0x1e, 0xf);
            break;
        case 0xe5:
            item_read_document(8, 8, 0x66, 0x1e, 0xe);
            break;
        case 0xe6:
            /* letter half: read through the magnifying glass when it is in the other hand */
            if (party_rec[member].inv[(hand + SLOT_HAND0) ^ 1] == ITEM_MAGNIFYING_GLASS) item_read_with_glass(6, 6, 0x40, 0x1e, 0xf);
            else item_read_document(6, 6, 0x40, 0x1e, 0xe);
            break;
        case 0xe7:
            if (party_rec[member].inv[(hand + SLOT_HAND0) ^ 1] == ITEM_MAGNIFYING_GLASS) item_read_with_glass(4, 3, 0x40, 0x1e, 0xf);
            else item_read_document(4, 3, 0x40, 0x1e, 0xe);
            break;
        case ITEM_MAGNIFYING_GLASS:
            /* the glass itself: reads the letter half (0xe6 or 0xe7) held in the other hand; the second one also sets quest flag 0x4f */
            if (party_rec[member].inv[(hand + SLOT_HAND0) ^ 1] == 0xe6) item_read_with_glass(6, 6, 0x40, 0x1e, 0xf);
            { int other_slot, copy; other_slot = (hand + SLOT_HAND0) ^ 1; copy = other_slot; other_slot = copy; /* STANDIN: named slot index, copy out and back lifts it above hand + 0xe */ if (party_rec[member].inv[other_slot] == 0xe7) {
                item_read_with_glass(4, 3, 0x40, 0x1e, 0xf);
                quest_flag_set(0x4f);
            } } /* STANDIN: closes the block of the named slot index */
            break;
        case 0xe8:
            item_read_document(0, 5, 0x20, 0x1e, 0xe);
            break;
        case 0xe9:
            item_read_document(9, 9, 0x20, 0x1e, 0xe);
            break;
        case 0xea:
            item_read_document(8, 0xc, 0x3e, 0x1e, 0xe);
            break;
        case 0xeb:
            item_read_document(0xd, 0xe, 0x34, 0x1e, 0xe);
            break;
        case 0x4b:
            /* charged item: detect enemies (effect lasts 0x708 ticks, shows the map) */
            charge_off = id * 0x41; table_base = ITEMS; table_copy = table_base; table_base = table_copy; /* STANDIN: table base loaded after the product, copy out and back */ if (g_item_charges[((struct item_type *)((char *)table_base + charge_off))->sub]) {
                party_rec[member].effects |= EFFECT_DETECT_ENEMY;
                { int ticks, copy; ticks = clock_game_ticks() + 0x708; copy = ticks; ticks = copy; /* STANDIN: copy out and back lifts the sum above member * MEMBER_SIZE */ party_rec[member].effect_timer[25] = ticks; }
                detect_off = id << 6; detect_off += id; /* STANDIN: item offset in two statements (product node before the table base) */
                { int charge = ((struct item_type *)((char *)ITEMS + detect_off))->sub; g_detect_enemies_count++; /* STANDIN: the charge index is read before the counter is bumped */
                if (!--g_item_charges[charge]) hud_clear_hand(member, hand); }
                automap_screen(0);
            }
            hud_set_hand_cooldown(member, hand, 0, HAND_COOLDOWN_CHARGED);
            break;
        case 0x4e:
            /* charged item: fires missile kind 6 in a direction the player picks */
            wand_off = id << 6; wand_off += id; /* STANDIN: item offset in two statements (product node before the table base) */
            if (g_item_charges[((struct item_type *)((char *)ITEMS + wand_off))->sub]) { /* STANDIN: uses the named offset above */
                { int other_direction = spell_pick_direction(1); /* STANDIN: own local for this case's direction (no store to direction's slot) */
                missile_launch(6, other_direction, member, g_party_y, g_party_x); }
                wand_off2 = id << 6; wand_off2 += id; /* STANDIN: item offset in two statements (product node before the table base) */
                if (!--g_item_charges[((struct item_type *)((char *)ITEMS + wand_off2))->sub]) hud_clear_hand(member, hand); /* STANDIN: uses the named offset above */
            }
            hud_set_hand_cooldown(member, hand, 0, HAND_COOLDOWN_CHARGED);
            break;
        case 0x4d: case 0x14e: case 0x14f:
            /* charged item: fires missile kind 3 in a direction the player picks */
            if (g_item_charges[ITEMS[id].sub]) {
                direction = spell_pick_direction(1);
                missile_launch(3, direction, member, g_party_y, g_party_x);
                if (!--g_item_charges[ITEMS[id].sub]) hud_clear_hand(member, hand);
            }
            hud_set_hand_cooldown(member, hand, 0, HAND_COOLDOWN_CHARGED);
            break;
        case 0x4f:
            /* charged item: the player picks a monster; unless it is of type 8 its flag 8 is set and its timer gets 0 .. 4 * 180 ticks */
            staff_off = id << 6; staff_off += id; /* STANDIN: item offset in two statements (product node before the table base) */
            if (g_item_charges[((struct item_type *)((char *)ITEMS + staff_off))->sub]) { /* STANDIN: uses the named offset above */
                class_or_mon = spell_pick_monster();
                if (class_or_mon != -1) {
                    if (g_monsters[class_or_mon].type != 8) {
                        g_monsters[class_or_mon].unk_8 |= 8;
                        g_monsters[class_or_mon].timer = ((unsigned)(rand() * 5) >> 15) * 180;
                    }
                    staff_off2 = id << 6; staff_off2 += id; /* STANDIN: item offset in two statements (product node before the table base) */
                    if (!--g_item_charges[((struct item_type *)((char *)ITEMS + staff_off2))->sub]) hud_clear_hand(member, hand); /* STANDIN: uses the named offset above */
                }
            }
            hud_set_hand_cooldown(member, hand, 0, HAND_COOLDOWN_CHARGED);
            break;
        case 0x3d:
            /* potion of fire resistance */
            snd_sfx_queue(g_snd_base_world + 2, 0xff, 1, 1);
            party_rec[member].effects |= EFFECT_FIRE_RESIST;
            party_rec[member].effect_timer[19] = FUN_0002c328(1, 4, 0, 4) * EFFECT_DURATION_UNIT + clock_game_ticks();
            hud_clear_hand(member, hand);
            g_portrait_dirty[member] = 1;
            break;
        case 0x3e:
            /* potion of giant strength: strength raised by member_add_strength(.., 0x14), saved to be taken back */
            snd_sfx_queue(g_snd_base_world + 2, 0xff, 1, 1);
            { int strength, copy; strength = member_add_strength(member, 0x14); copy = strength; strength = copy; /* STANDIN: as above (copy out and back) */ party_rec[member].giant_strength_saved = strength; }
            party_rec[member].effects |= EFFECT_GIANT_STR;
            strength_ticks = FUN_0002c328(1, 4, 0, 4); strength_ticks *= EFFECT_DURATION_UNIT; /* STANDIN: product in two statements (product node before the call result) */ party_rec[member].effect_timer[23] = strength_ticks + clock_game_ticks();
            hud_clear_hand(member, hand);
            g_portrait_dirty[member] = 1;
            break;
        case 0x40:
            /* potion of speed */
            snd_sfx_queue(g_snd_base_world + 2, 0xff, 1, 1);
            party_rec[member].effects |= EFFECT_SPEED;
            speed_ticks = FUN_0002c328(1, 4, 0, 4); speed_ticks *= EFFECT_DURATION_UNIT; /* STANDIN: product in two statements (product node before the call result) */ party_rec[member].effect_timer[24] = speed_ticks + clock_game_ticks();
            hud_clear_hand(member, hand);
            g_portrait_dirty[member] = 1;
            break;
        case 0x3f:
            /* potion of healing: 2d4 + 2 */
            ((void (*)(int, int, int))item_potion_heal)(member, hand, FUN_0002c328(2, 4, 2, 0)); /* STANDIN: called as the int-argument callee the original pushes (no cwde); item_potion_heal keeps its short prototype */
            break;
        case 0x3c:
            /* potion of extra healing: 3d8 + 3 */
            ((void (*)(int, int, int))item_potion_heal)(member, hand, FUN_0002c328(3, 8, 3, 0)); /* STANDIN: as above */
            break;
        case 0x42:
            /* keoghtom's ointment: cures when the member is hurt or has no disease / poison bit */
            cured = 0;
            /* NOTE (original behaviour): the second test is inverted; the ointment is used up exactly when the member is NOT diseased or poisoned (or is hurt) */
            if (party_rec[member].hp != party_rec[member].hp_max || !(party_rec[member].status & (MEMBER_DISEASED | MEMBER_POISONED))) {
                hud_clear_hand(member, hand);
                spell_apply_cure(-1, member, member);
                cured = 1;
                g_portrait_dirty[member] = 1;
            }
            { int copy; copy = cured; cured = copy; } /* STANDIN: copy out and back lifts `cured` above the party-record temps */
            if (cured) sprintf(g_text_buf, g_fmt_feels_better, party_rec[member].name);
            else sprintf(g_text_buf, g_fmt_no_ointment_needed, party_rec[member].name);
            hud_msg_post(g_text_buf);
            break;
        case 0x7e: case 0x80: case 0x85: case 0x86:
            /* spell items that survive the attack */
            party_attack(member, hand, id, target);
            g_portrait_dirty[member] = 1;
            break;
        case 0x7c:
            story_use_golden_dust(member, hand);
            break;
        case 0x7b:
            snd_sfx_queue(g_snd_base_world + 2, 0xff, 1, 1);
            hud_clear_hand(member, hand);
            g_portrait_dirty[member] = 1;
            quest_flag_set(0x3e);
            hud_party_say(member, 0x31e);
            break;
        case 0x65:
            story_dig_with_pick();
            break;
        case 0x73:
            /* fan of rays (spell_ray_fan, 3d6 damage) in a direction the player picks; breaks invisibility */
            direction = spell_pick_direction(1);
            party_break_invisibility(member);
            spell_ray_fan(direction - g_party_facing, direction - g_party_facing, 0x14, FUN_0002c328(3, 6, 0, 0), 0x2100, 0, 0xb, 0, g_party_x, g_party_y);
            { struct item_type *table, *table_copy2; int item_off; item_off = id * 0x41; table = ITEMS; table_copy2 = table; table = table_copy2; /* STANDIN: table base loaded after the product, in a block local */ hud_set_hand_cooldown(member, hand, 0, ((struct item_type *)((char *)table + item_off))->speed * 9); }
            break;
        }
    }
    clock_state_pop();
}

#undef g_text_buf
#undef party_rec
#undef g_snd_base_world
#undef snd_sfx_queue

/* string and format data of this module (_DATA 0005d8c0-0005d8e0) */
char *g_msg_no_quiver = "YOU DO NOT HAVE A QUIVER EQUIPPED";
char *g_msg_no_arrows = "YOU DO NOT HAVE ANY ARROWS IN YOUR QUIVER";
char *g_msg_no_stones = "YOU HAVE NO STONES IN YOUR POUCH";
char *g_msg_need_sling_stone = "YOU MUST HOLD A SLING STONE OR SLING POUCH IN THE OTHER HAND.";
char *g_fmt_no_healing_needed = "%s does not need healing.";
char *g_fmt_feels_better = "%s feels better.";
char *g_fmt_no_ointment_needed = "%s does not need keoghtom's ointment";
unsigned char g_pad_5d8dc[4] = { 0, 0, 0, 0 };   /* filler bytes no code names */
/* ---- end of module data _DATA */
