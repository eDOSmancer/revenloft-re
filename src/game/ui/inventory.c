/* @modular CODE2 */
#include "c2state.h"
#include "fixes.h"
#if FIX_B1122
extern void rng_draw_seed(unsigned); extern int rng_draw_next(void);   /* FIX_B1122: the drawing generator (src/core/rng.c) */
#endif
#include "c2res.h"
#include "rescodes.h"                  /* FONT_SPRITE_SET (lane 5.X) */
/* @fragment CODE2:m1eee0:2 */
#include "codes.h"
#include "c2amap.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2inv.h"
#include "c2items.h"
#include "c2level.h"
#include "c2lib.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2text.h"
#include "c2spbook.h"
#include "c2story.h"
#include "c2world.h"
#include "c2scrn.h"
/* Inventory screen: the paper doll and item grid of the four party members, the open container windows, the item
   cursor, moving items between hand, pack, equipment slots and containers, carried weight and encumbrance, armour
   class, and the item helper predicates (keys, elven chain, thief armour, rings).
   Main entry points: inventory_enter / inventory_loop (the screen), party_armour_class, party_encumbrance_level,
   party_has_item / party_remove_item, party_set_slot_identified, container_put_item, member_scribe_scroll.

   Screen layout: the four member panels are PANEL_SIZE apart along the y axis and 0x190 wide along x (the drawing
   functions take their coordinates as x, y in that order); the description bar of the held item runs along y at
   x = 0x62. Within a panel: portrait box at x 0x10, paper doll at x 0x72, pack grid / character sheet at x 0x129. */

/* Size of one member panel along y. */
#define PANEL_SIZE          0x50
/* Click buttons in the mode argument of the click handlers. */
#include "keys.h"
#include "spells.h"
/* Ailment bits of the member status (MEMBER_POSSESSED .. MEMBER_PARALYSED). */
#define MEMBER_AILMENTS     0x1f00
/* Equipment slots of struct party_member.inv[] beyond those of codes.h. */
/* Record layout of the item table (struct item_type, records.h) and the container kinds of struct container_type.kind. */
/* Items this module treats specially. */

/* Views of the first record of g_container_types (record of 10 bytes: container kind +4, slot list pointer +5,
   identified bits +9), of g_encumbrance_limits and of g_open_container. */
#pragma pack(1)
#pragma pack()
#include "world.h"
#include "chars.h"

/* party_wears_body_armour: 1 when the member wears an item of class ITEM_CLASS_ARMOUR in the body slot (a cloak in
   that slot does not count), else 0. Used by the armour class rules (bracers, armor spell cap) and the spell casting
   checks. */
int party_wears_body_armour(int member)
{
    int body_item = g->party[member].inv[SLOT_BODY];
    return body_item != -1 && P32_GET(gw->item_types)[body_item].cls == ITEM_CLASS_ARMOUR;
}

/* party_effective_hp: Hit points of the member as the health bars show them: current hit points plus the two pools
   that absorb damage before them (the temporary hit points and the extra absorbing pool). */
int party_effective_hp(int member)
{
    int total = g->party[member].hp;
    total += g->party[member].absorb_extra;
    total += g->party[member].temp_hp;
    return total;
}

/* item_armour_enchant_bonus: Armour class bonus from the enchantment of an item: -enchantment for the armour classes
   (shield 2 .. cloak 8), 0 for any other class and for no item (-1). Lower armour class is better in AD&D 2nd
   edition, so a +2 shield gives -2. */
#include "world.h"

int item_armour_enchant_bonus(int item)
{
    int cls;
    if (item == -1) return 0;
    cls = P32_GET(gw->item_types)[item].cls;
    if (cls >= ITEM_CLASS_SHIELD && cls <= ITEM_CLASS_CLOAK) return -P32_GET(gw->item_types)[item].enchantment;
    return 0;
}

/* item_armour_ac_value: Armour class value of one worn item: its base value (signed byte, -ac_bonus is what the
   description shows) plus the enchantment bonus; 0 for no item (-1). */
#include "world.h"

int item_armour_ac_value(int item)
{
    int value;
    if (item == -1) return 0;
    value = P32_GET(gw->item_types)[item].ac_bonus;
    value += item_armour_enchant_bonus(item);
    return value;
}

#include "world.h"

/* party_armour_class: Armour class of a member (AD&D 2nd edition: descending, lower is better): the base value of the
   record, plus the armour (body slot), helm and shield / hand items, the dexterity adjustment, +1 / +3 for the heavy
   / severe encumbrance bands, with the armor spell (effect bit 1) capping a worse class at 6 when no body armour is
   worn, -2 with dragon scales and -1 with the ring of protection. Bracers (glove slot) give class 5 and then add
   their enchantment, when no body armour is worn.
   Record offsets: +0x1b base class, +0x35 current dexterity, +0x5c / +0x5e the hands, +0x60 body, +0x62 head,
   +0x68 glove slot, +0x132 effect bits. */
int party_armour_class(int member)
{
    struct party_member *pm = &g->party[member];
    int hand_item, band, ac, effects;
    ac = pm->ac_base;
    ac += item_armour_ac_value(pm->inv[SLOT_BODY]);
    if (pm->inv[SLOT_GLOVES] == ITEM_BRACERS && !party_wears_body_armour(member)) {
        if (ac > 5) ac = 5;
        ac += item_armour_enchant_bonus(pm->inv[SLOT_BODY]);
    }
    ac += item_armour_ac_value(pm->inv[SLOT_HEAD]);
    ac += g_dex_adj_and_slot_store.dex_adjust[pm->ability[ABIL_DEX][AB_CUR] - 1];
    hand_item = pm->inv[SLOT_HAND0];
    if (hand_item != -1 && member_hand_usable(member, 0)) ac += item_armour_ac_value(hand_item);
    hand_item = pm->inv[SLOT_HAND1];
    if (hand_item != -1 && member_hand_usable(member, 1)) ac += item_armour_ac_value(hand_item);
    band = party_encumbrance_level(member);
    if (band == 3) ac++;
    if (band == 4) ac += 3;
    effects = pm->effects;
    if ((effects & EFFECT_ARMOUR) && ac > 6 && !party_wears_body_armour(member)) ac = 6;
    if (effects & EFFECT_DRAGON_SCALES) ac -= 2;
    if (party_wears_ring(member, ITEM_RING_ARMOUR)) ac--;
    return ac;
}

/* item_is_key: 1 for the thirteen items that count as keys (they fit the key slot and use the key sprite); 0 for all
   others. */
int item_is_key(int item)
{
    if (item == 6) return 1;
    if (item == 0x109) return 1;
    if (item == 0x10e) return 1;
    if (item == 0x120) return 1;
    if (item == 0x127) return 1;
    if (item == 0x131) return 1;
    if (item == 0x134) return 1;
    if (item == 0x135) return 1;
    if (item == 0x13b) return 1;
    if (item == 0x13d) return 1;
    if (item == 0x141) return 1;
    if (item == 0x146) return 1;
    if (item == 0x147) return 1;
    return 0;
}

/* party_slot_identified: 1 when the item in the given slot of the member is identified (bit slot of the identified
   mask of the record), else 0. */
unsigned char party_slot_identified(int member, int slot) { return (g->party[member].identified & (1 << slot)) >> slot; }

/* party_set_slot_identified: Set (identified 1) or clear (0) the identified flag of an inventory slot of the member;
   does nothing when the slot is empty. */
void party_set_slot_identified(int member, int slot, int identified)
{
    if (g->party[member].inv[slot] != -1) {
        g->party[member].identified &= ~(1 << slot);
        g->party[member].identified |= identified << slot;
    }
}

/* container_slot_identified: 1 when the item in the given slot of a container type is identified (bit slot of the
   identified mask byte of the type), else 0. The flags live in the type, not in the item: containers of one type
   share one contents list. */
unsigned char container_slot_identified(int type, int slot) { return (g_container_types[type].id_mask & (1 << slot)) >> slot; }

/* container_set_slot_identified: Set (identified 1) or clear (0) the identified bit of a slot of a container type. */
void container_set_slot_identified(int type, int slot, int identified)
{
    g_container_types[type].id_mask &= ~(1 << slot);
    g_container_types[type].id_mask |= identified << slot;
}

/* item_is_elven_chain: 1 for items 0x10 and 0x5f (elven chain mail), the armour a mage may wear and still cast
   spells; item_is_thief_armour below uses it. */
int item_is_elven_chain(int item)
{
    if (item == 0x10) return 1;
    if (item == 0x5f) return 1;
    return 0;
}

/* party_wears_ring: 1 when the member has the given item in one of the two ring slots, else 0. */

int party_wears_ring(int member, int item)
{
    if (g->party[member].inv[SLOT_RING0] == item) return 1;
    if (g->party[member].inv[SLOT_RING1] == item) return 1;
    return 0;
}

/* inventory_draw_item_icon: Draw the inventory icon (sprite) of an item at (x, y); while detect magic is active a
   magic item (non-zero enchantment or non-zero magic field) is drawn through the magic tint palette. */
#include "world.h"
extern void gfx_draw_res(int, int, int, int, int);
void inventory_draw_item_icon(int x, int y, int sprite, int item)
{
    if (g_detect_magic_count) {
        if (P32_GET(gw->item_types)[item].enchantment || P32_GET(gw->item_types)[item].magic) { gfx_draw_res_remap(0, x, y, sprite, 1, g_status_tint_5); return; }
    }
    gfx_draw_res(0, x, y, sprite, 1);
}

/* party_race_is_medium: 0 for the small races (halfling, gnome, dwarf), 1 otherwise: selects the paper-doll variant
   and the hot-spot table of the doll. */
int party_race_is_medium(int member)
{
    if (g->party[member].race == RACE_DWARF || g->party[member].race == RACE_GNOME || g->party[member].race == RACE_HALFLING) return 0;
    return 1;
}

/* item_container_holds: 1 when the container item is the searched item or contains it, looking through nested
   containers (recursive); 0 otherwise. */
#include "world.h"
int item_container_holds(short container, short item)
{
    int k; short *slots; struct container_type *ct;
    if (container == item) return 1;
    if (P32_GET(gw->item_types)[container].cls == ITEM_CLASS_CONTAINER) {
        ct = &g_container_types[P32_GET(gw->item_types)[container].sub];
        slots = P32_GET(ct->slots);
        for (k = 0; k < ct->capacity; slots++, k++)
            if (*slots != -1 && item_container_holds(*slots, item)) return 1;
    }
    return 0;
}

/* item_container_remove: Remove the item from inside the container item (recursive through nested containers): the
   slot becomes -1 and its identified flag is cleared. Returns 1 when the item was found and removed. */
#include "world.h"

int item_container_remove(short container, short item)
{
    short *slots; int k; int type;
    if (P32_GET(gw->item_types)[container].cls == ITEM_CLASS_CONTAINER) {
        type = P32_GET(gw->item_types)[container].sub;
        slots = P32_GET(g_container_types[type].slots);
        for (k = 0; k < g_container_types[type].capacity; slots++, k++) {
            if (*slots != -1) {
                if (*slots == item) {
                    *slots = -1;
                    container_set_slot_identified(type, k, 0);
                    return 1;
                }
                if (item_container_remove(*slots, item)) return 1;
            }
        }
    }
    return 0;
}

/* party_has_item: 1 when the item in the hand, or in any slot (also inside containers) of a member who is not gone,
   is the searched item; used to test for quest items. */
#include "chars.h"

int party_has_item(short item)
{
    int member, k;
    if (pnt->cursor.held_item != -1) {
        if (item_container_holds(pnt->cursor.held_item, item)) return 1;
    }
    for (member = 0; member < PARTY_SIZE; member++) {
        if (!(g->party[member].status & MEMBER_GONE)) {
            for (k = 0; k < INV_SLOTS; k++) {
                if (g->party[member].inv[k] != -1) {
                    if (item_container_holds(g->party[member].inv[k], item)) return 1;
                }
            }
        }
    }
    return 0;
}

/* party_remove_item: Take one copy of the item away from the party: from the hand (the cursor is emptied), from a
   slot of a member who is not gone (the slot is cleared) or from inside a container; stops at the first hit. */
#include "chars.h"

void party_remove_item(int item)
{
    int k, j;
    short *inv;
    if (pnt->cursor.held_item != -1) {
        if (pnt->cursor.held_item == item) { cursor_set_held_item(-1, 0); return; }
        if (item_container_remove(pnt->cursor.held_item, item)) return;
    }
    for (k = 0; k < PARTY_SIZE; k++) {
        if (!(g->party[k].status & MEMBER_GONE)) {
            inv = g->party[k].inv;
            for (j = 0; j < INV_SLOTS; j++) {
                if (inv[j] != -1) {
                    if (inv[j] == item) {
                        inv[j] = -1;
                        party_set_slot_identified(k, j, 0);
                    } else if (item_container_remove(inv[j], item)) return;
                }
            }
        }
    }
}

#include "world.h"

/* item_container_weight: Weight (half pounds) of the contents of a container type, nested containers included. Type
   0x14 holds nothing in its list: its weight is the weight of item 0x50 (the one item that fits in any container). */
int item_container_weight(int type)
{
    unsigned short weight = 0; int k; short *slots; struct item_type *it;
    if (type != 0x14) {
        for (k = 0, slots = P32_GET(g_container_types[type].slots); k < g_container_types[type].capacity; slots++, k++) {
            if (*slots != -1) {
                it = &P32_GET(gw->item_types)[*slots];
                weight += it->weight;
                if (it->cls == ITEM_CLASS_CONTAINER) weight += item_container_weight(it->sub);
            }
        }
    } else {
        weight = P32_GET(gw->item_types)[0x50].weight;
    }
    return weight;
}

/* inventory_draw_title_bar: Draw the decorated description bar (a left end piece, a random mix of middle pieces with
   a divider every 0x50 and a right end piece) centred on the screen, with the text centred on it. The middle pieces
   are picked with rng_next(); inventory_describe_item reseeds the generator with the item number first so the same item
   always gets the same bar. */
extern void gfx_draw_res(int, int, int, int, int);
void inventory_draw_title_bar(char *text)
{
    int start, y, y4, body_end, bar_end;
    start = text_width(text, 1) + 16;
    start = start / 2 + 3;
    start &= 0xfffc;
    start = 0xa0 - start;
    if (start % 8 == 0) start -= 4;
    if ((start + 4) % 0x50 == 0) start -= 8;
    body_end = 0x138 - start;
    bar_end = 0x140 - start;
    for (y = start, y4 = start + 4; y < bar_end; y += 8, y4 += 8) {
        if (y == start) gfx_draw_res(0, 0x62, y, 3, 2);
        else if (y < body_end) {
            if (y4 % 0x50 == 0) gfx_draw_res(1, 0x62, y, 3, 2);
#if FIX_B1122
            /* FIX_B1122 (docs/fixes.md): drawing takes the drawing generator */
            else gfx_draw_res(((unsigned)(rng_draw_next() * 3) >> 15) + 2, 0x62, y, 3, 2);
#else
            else gfx_draw_res(((unsigned)(rng_next() * 3) >> 15) + 2, 0x62, y, 3, 2);
#endif
        } else gfx_draw_res(5, 0x62, y, 3, 2);
    }
    text_draw_centred(0x65, 0, 0x140, text, 1);
}

/* inventory_describe_item: Show the one-line description of an item in the bar: name, " +n" when identified and
   enchanted, "DAMAGE: min-max/min-max" (small-medium / large) for weapons or "AC: n" for shields, helms and body
   armour, "WEIGHT: n" (containers include their contents), the weight limit of a container, or the "; CHARGES: n"
   of an item with charges when identified. With the message flag set it shows the pending message (g_text_buf)
   instead; with no item (-1) it only clears the bar. */
#include <string.h>
#include <stdlib.h>
#include "world.h"
  extern P32T(char) g_charges_label; extern unsigned char g_desc_msg_active; extern P32T(void) g_desc_bar_save; /* void * as in the module's other files (was int) */
extern char *str_long_to_dec(int);
void inventory_describe_item(int item, int identified)
{
    struct item_type *it; int min_damage, max_damage; unsigned short weight; char unused_text[4];
    gfx_put_block(P32_GET(g_desc_bar_save), 0x62, 0, 0x10, 0x140);
    if (g_desc_msg_active) {
        inventory_draw_title_bar(g_text_buf);
        return;
    }
    res_string_get(unused_text, 0x3f); /* NOTE (original behaviour): string 0x3f is fetched into a local buffer that is never used */
    if (item == -1) return;
    it = &P32_GET(gw->item_types)[item];
    strcpy(g_text_buf, it->name);
    if (it->enchantment && identified) {
        strcat(g_text_buf, " +");
        strcat(g_text_buf, str_int_to_dec(it->enchantment));
    }
    strcat(g_text_buf, "; ");
    switch (it->cls) {
    case ITEM_CLASS_BLUNT: case ITEM_CLASS_EDGED: case ITEM_CLASS_THROWN:
        /* two damage triples (dice, sides, bonus): small-medium targets, then large targets */
        min_damage = it->dmg_dice + it->dmg_add;
        max_damage = it->dmg_add + it->dmg_dice * it->dmg_sides;
        res_string_get(g_text_buf + strlen(g_text_buf), 0x3e);
        strcat(g_text_buf, " ");
        strcat(g_text_buf, str_int_to_dec(min_damage));
        strcat(g_text_buf, "-");
        strcat(g_text_buf, str_int_to_dec(max_damage));
        min_damage = it->dmg_large_dice + it->dmg_large_add;
        max_damage = it->dmg_large_add + it->dmg_large_dice * it->dmg_large_sides;
        strcat(g_text_buf, "/");
        strcat(g_text_buf, str_int_to_dec(min_damage));
        strcat(g_text_buf, "-");
        strcat(g_text_buf, str_int_to_dec(max_damage));
        strcat(g_text_buf, "; ");
        break;
    case ITEM_CLASS_SHIELD: case ITEM_CLASS_HELM: case ITEM_CLASS_ARMOUR:
        res_string_get(g_text_buf + strlen(g_text_buf), 0x40);
        strcat(g_text_buf, " ");
        strcat(g_text_buf, str_int_to_dec(-it->ac_bonus));
        strcat(g_text_buf, "; ");
        break;
    }
    res_string_get(g_text_buf + strlen(g_text_buf), 0x3d);
    weight = it->weight;
    if (it->cls == ITEM_CLASS_CONTAINER) weight += item_container_weight(it->sub);
    strcat(g_text_buf, str_long_to_dec(weight / 2));
    if (weight & 1) strcat(g_text_buf, ".5");
    if (it->cls == ITEM_CLASS_CONTAINER) {
        if (g_container_types[it->sub].max_weight != 0x7f) { /* 0x7f: no weight limit */
            strcat(g_text_buf, "; ");
            res_string_get(g_text_buf + strlen(g_text_buf), 0x41);
            strcat(g_text_buf, " ");
            strcat(g_text_buf, str_int_to_dec(g_container_types[it->sub].max_weight));
        }
    } else if ((it->sub || item == 0x4a) && identified) { /* item 0x4a shows its charges even when it has none */
        strcat(g_text_buf, P32_GET(g_charges_label));
        strcat(g_text_buf, str_int_to_dec(cmbt->item_charges[it->sub]));
    }
#if FIX_B1122
    /* FIX_B1122 (docs/fixes.md): drawing takes the drawing generator, seeded as the original seeds the game's */
    rng_draw_seed(item);
    inventory_draw_title_bar(g_text_buf);
    rng_draw_seed(clock_ticks());
#else
    rng_seed(item);
    inventory_draw_title_bar(g_text_buf);
    rng_seed(clock_ticks());
#endif
}

/* party_carried_weight: Weight the member carries, in pounds: half the sum of the weights (half pounds) of the 21
   item slots, containers counting with their contents. */
#include "world.h"

int party_carried_weight(int member)
{
    int sum = 0, k, item;
    for (k = 0; k < INV_SLOTS; k++) {
        item = g->party[member].inv[k];
        if (item != -1) {
            sum += P32_GET(gw->item_types)[item].weight;
            if (P32_GET(gw->item_types)[item].cls == ITEM_CLASS_CONTAINER) sum += item_container_weight(P32_GET(gw->item_types)[item].sub);
        }
    }
    return sum / 2;
}

/* party_max_carry: Heaviest load (pounds) the member can carry without being slowed: the last threshold of the row of
   g_encumbrance_limits for the rolled strength. Exceptional strength (the percentile of an 18) moves the row up
   by 1 (1-50), 2 (51-75), 3 (76-90), 4 (91-99) or 5 (100).
   NOTE (original behaviour): this reads the rolled strength and percentile (AB_ROLLED) while
   party_encumbrance_level reads the current ones, so strength spells and items change the band but not "Max:". */

int party_max_carry(int member)
{
    int strength = g->party[member].ability[ABIL_STR][AB_ROLLED];
    int percentile = g->party[member].ability[ABIL_STR_PCT][AB_ROLLED];
    if (percentile >= 1 && percentile <= 0x32) strength += 1;
    if (percentile >= 0x33 && percentile <= 0x4b) strength += 2;
    if (percentile >= 0x4c && percentile <= 0x5a) strength += 3;
    if (percentile >= 0x5b && percentile <= 0x63) strength += 4;
    if (percentile == 100) strength += 5;
    return g_encumbrance_limits[strength - 2][4];   /* B162: no bound on the row */
}

/* party_encumbrance_level: Encumbrance band 0..4 of the member (unencumbered, light, moderate, heavy, severe): the
   first column of the strength row of g_encumbrance_limits whose limit the carried weight does not exceed; 4 when
   all are exceeded. The row comes from the current strength (an 18 is refined by the exceptional strength
   percentile, same bands as party_max_carry). */
int party_encumbrance_level(int member)
{
    int strength, percentile, weight, band;
    strength = g->party[member].ability[ABIL_STR][AB_CUR];
    if (strength == 0x12) {
        percentile = g->party[member].ability[ABIL_STR_PCT][AB_CUR];
        if (percentile >= 1 && percentile <= 0x32) strength++;
        if (percentile >= 0x33 && percentile <= 0x4b) strength += 2;
        if (percentile >= 0x4c && percentile <= 0x5a) strength += 3;
        if (percentile >= 0x5b && percentile <= 0x63) strength += 4;
        if (percentile == 0x64) strength += 5;
    }
    strength -= 2;
    weight = party_carried_weight(member);
    for (band = 0; band < 5; band++) if (weight <= g_encumbrance_limits[strength][band]) return band;
    return 4;
}

/* inventory_draw_ac_badge: Draw the armour class badge of a member panel: the encumbrance icon (frame = band 0..4),
   the badge frame and the armour class number. */
 extern void gfx_draw_res(int, int, int, int, int);  
void inventory_draw_ac_badge(int member)
{
    gfx_draw_res(party_encumbrance_level(member), 0x10, g_panel_y + 0x44, 0x11, 2);
    gfx_draw_res(0, 0x10, g_panel_y + 0x38, 0x10, 2);
    text_draw_centred(0x16, g_panel_y + 0x38, 0xe, str_int_to_dec(party_armour_class(member)), 0);
}

/* inventory_draw_portrait_box: Draw the portrait box at the top of a member panel: the frame, the name, the portrait
   (picture from sex and face, 0x2e further when possessed, tinted by the status icon), the health bar (80 units
   wide: full green, yellow up to a quarter, red below; not drawn for a dead member), the armour class badge and
   the effect / ailment icons when the member has any.
   Record offsets: +0x10 status, +0x12 face, +0x13 sex, +0x1c hit points, +0x1e maximum, +0x113 temporary hit
   points, +0x132 effect bits, +0x1ea extra absorbing pool. */
void inventory_draw_portrait_box(int member)
{
    struct party_member *pm = &g->party[member];
    int status_icon, portrait, hp, hp_max, bar_len, bar_x;
    gfx_draw_resource_picture(0, g_panel_y, 0, 2);
    text_draw_centred(2, g_panel_y, 0x50, pm->name, 1);
    status_icon = party_status_icon(member);
    portrait = pm->sex * 0x17 + gd->res_base_portraits + pm->face;
    if (pm->status & MEMBER_POSSESSED) portrait += 0x2e;
    gfx_draw_res_remap(0, 0x10, g_panel_y + 3, portrait, 1, g_status_tint_0_2 + status_icon * 0x100);
    if (!(pm->status & MEMBER_DEAD)) {
        hp = pm->hp;
        hp += pm->absorb_extra;
        hp += pm->temp_hp;
        hp_max = pm->hp_max;
        bar_len = (hp * 0x50 + (hp_max >> 1)) / hp_max;
        bar_x = g_panel_y + 0x2f;
        if (bar_len > 0x50) gfx_rect_fill(0x10, bar_x, 0x50, 4, 0x1b);
        else if (bar_len > 0x14) gfx_rect_fill(0x50 - bar_len + 0x10, bar_x, bar_len, 4, 0x43);
        else gfx_rect_fill(0x50 - bar_len + 0x10, bar_x, bar_len, 4, 0x57);
    }
    inventory_draw_ac_badge(member);
    if (pm->effects) gfx_draw_res(0, 0x2a, g_panel_y + 0x44, 0x13, 2);
    if (pm->status & MEMBER_AILMENTS) gfx_draw_res(0, 0x2a, g_panel_y + 0x38, 0x12, 2);
}

 extern int g_draw_page;
/* inventory_show_item_cursor: Make an item the mouse cursor image (on the current draw page, then flip the page).
   Picking up a mage scroll (items 0xa7 .. 0xc9) raises story event 0x3a. */
void inventory_show_item_cursor(unsigned item, unsigned identified)
{
    if (item >= ITEM_SCROLL_MAGE_FIRST && item <= ITEM_SCROLL_MAGE_LAST) g_pending_story_event = 0x3a;
    gfx_page_show_with_item(g_draw_page, item, identified);
    g_draw_page ^= 1;
}

extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_draw_page;
/* inventory_show_item_cursor_rect: Like inventory_show_item_cursor, but only the rectangle (x, y, w, h) of the page is
   refreshed; raises story event 0x3a for a mage scroll in the same way. */
void inventory_show_item_cursor_rect(unsigned item, unsigned identified, int x, int y, int w, int h)
{
    if (item >= ITEM_SCROLL_MAGE_FIRST && item <= ITEM_SCROLL_MAGE_LAST) g_pending_story_event = 0x3a;
    gfx_page_copy_region_with_item(g_draw_page, item, identified, x, y, w, h);
    g_draw_page ^= 1;
}

#include <stdio.h>
#include <string.h>
 extern int g_panel_y; extern unsigned char g_desc_msg_active; 

extern char *str_long_to_dec(int); 
/* inventory_draw_character_sheet: Draw the character sheet in a member panel (the alternative to the pack grid):
   titles, the class names joined by "/" (up to three classes), the levels per class, the alignment, race and sex, the
   six ability scores (strength with its exceptional percentile "18/nn") twice - current and rolled - the armour
   class, hit points (coloured like the health bar) and per class the experience points and the points still needed
   for the next level (g_xp_table is in thousands). Clears the description message flag.
   Record offsets: +0x13 sex, +0x14 race, +0x15 .. +0x17 classes, +0x1a alignment, +0x1c / +0x1e hit points,
   +0x20 levels, +0x26 experience, +0x32 rolled and +0x33 current scores (pairs, six abilities), +0x3e / +0x3f
   exceptional strength, +0x113 temporary hit points, +0x1ea extra absorbing pool. */
void inventory_draw_character_sheet(int member)
{
    struct party_member *pm = &g->party[member];
    int class_count, pos, k, hp_pos, bar_len;
    gfx_draw_res(0, 0x45, g_panel_y + 0x38, 0x24, 2);
    g_desc_msg_active = 0;
    res_string_get(g_text_buf, 0x3a);
    text_draw_centred(0x126, g_panel_y, 0x50, g_text_buf, 1);
    res_string_get(g_text_buf, 0x3b);
    text_draw_centred(0x15b, g_panel_y, 0x50, g_text_buf, 1);
    res_string_get(g_text_buf, pm->cls[0] + 0x15);
    if (pm->cls[1] >= 0) {
        strcat(g_text_buf, "/");
        res_string_get(g_text_buf + strlen(g_text_buf), pm->cls[1] + 0x15);
    }
    if (pm->cls[2] >= 0) {
        strcat(g_text_buf, "/");
        res_string_get(g_text_buf + strlen(g_text_buf), pm->cls[2] + 0x15);
    }
    text_draw_centred(0x7b, g_panel_y, 0x50, g_text_buf, 1);
    res_string_get(g_text_buf, 0x3c);
    strcat(g_text_buf, "  ");
    strcat(g_text_buf, str_int_to_dec(pm->level[0]));
    if (pm->level[1] > 0) {
        strcat(g_text_buf, "/");
        strcat(g_text_buf, str_int_to_dec(pm->level[1]));
    }
    if (pm->level[2] > 0) {
        strcat(g_text_buf, "/");
        strcat(g_text_buf, str_int_to_dec(pm->level[2]));
    }
    text_draw_centred(0x88, g_panel_y, 0x50, g_text_buf, 1);
    res_string_get(g_text_buf, pm->alignment + 0x1d);
    text_draw_centred(0x95, g_panel_y, 0x50, g_text_buf, 1);
    res_string_get(g_text_buf, pm->race + 0xf);
    strcat(g_text_buf, " ");
    res_string_get(g_text_buf + strlen(g_text_buf), pm->sex + 0x1b);
    text_draw_centred(0xa2, g_panel_y, 0x50, g_text_buf, 1);
    for (k = 0x2f, pos = 0xb8; k != 0x35; k++, pos += 0xc) {
        res_string_get(g_text_buf, k);
        text_draw_at(pos, g_panel_y + 0xc, g_text_buf, 1);
    }
    /* current scores (strength 18 with its percentile as "18/nn") */
    for (k = 0; k < 0x100; k++) g_text_buf[k] = k;
    g_text_buf[0x1b] = 0x45;
    gfx_remap_picture(g_text_buf, (unsigned char *)FONT_SPRITE_SET(res_get(1, 0)));
    for (k = 0, pos = 0xb8; k < 6; k++, pos += 0xc) {
        if (k == 0 && pm->ability[ABIL_STR][AB_CUR] == 0x12 && pm->ability[ABIL_STR_PCT][AB_CUR]) sprintf(g_text_buf, "%02d/%02d", pm->ability[k][AB_CUR], pm->ability[ABIL_STR_PCT][AB_CUR] % 100);
        else sprintf(g_text_buf, "%02d", pm->ability[k][AB_CUR]);
        text_draw_right(pos, g_panel_y + 0x2c, g_text_buf, 1);
    }
    /* rolled scores: the percentile shown whenever it is not 0 */
    for (k = 0; k < 0x100; k++) g_text_buf[k] = k;
    g_text_buf[0x45] = 0x1b;
    gfx_remap_picture(g_text_buf, (unsigned char *)FONT_SPRITE_SET(res_get(1, 0)));
    for (k = 0, pos = 0xb8; k < 6; k++, pos += 0xc) {
        if (k == 0 && pm->ability[ABIL_STR_PCT][AB_ROLLED]) sprintf(g_text_buf, "%02d/%02d", pm->ability[k][AB_ROLLED], pm->ability[ABIL_STR_PCT][AB_ROLLED] % 100);
        else sprintf(g_text_buf, "%02d", pm->ability[k][AB_ROLLED]);
        text_draw_right(pos, g_panel_y + 0x43, g_text_buf, 1);
    }
    res_string_get(g_text_buf, 0x36);
    strcat(g_text_buf, " ");
    strcat(g_text_buf, str_int_to_dec(party_armour_class(member)));
    text_draw_centred(0x104, g_panel_y, 0x50, g_text_buf, 1);
    res_string_get(g_text_buf, 0x39);
    strcat(g_text_buf, " ");
    strcat(g_text_buf, str_int_to_dec(pm->hp));
    strcat(g_text_buf, "/");
    strcat(g_text_buf, str_int_to_dec(pm->hp_max));
    hp_pos = g_panel_y + 0x28 - text_width(g_text_buf, 1) / 2;
    res_string_get(g_text_buf, 0x39);
    strcat(g_text_buf, " ");
    text_draw_at(0x112, hp_pos, g_text_buf, 1);
    for (k = 0; k < 0x100; k++) g_text_buf[k] = k;
    bar_len = (pm->hp + pm->absorb_extra + pm->temp_hp) * 80;
    bar_len = (bar_len + (pm->hp_max >> 1)) / pm->hp_max;
    if (bar_len > 0x50) g_text_buf[0x1b] = 0x1b;
    else g_text_buf[0x1b] = 0x43;
    text_set_colour(g_text_buf);
    text_draw_string(str_int_to_dec(pm->hp), 1);
    text_set_colour(0);
    text_draw_string("/", 1);
    text_draw_string(str_int_to_dec(pm->hp_max), 1);
    class_count = 0;
    for (k = 0; k < 3; k++) if (pm->cls[k] >= 0) class_count++;
    pos = 0x145 - class_count * 0xb / 2;
    for (k = 0; k < class_count; k++, pos += 0xb) {
        res_string_get(g_text_buf, pm->cls[k] + 0x15);
        text_draw_right(pos, g_panel_y + 0x22, g_text_buf, 1);
        text_draw_right(pos + 0x35, g_panel_y + 0x22, g_text_buf, 1);
        text_draw_right(pos, g_panel_y + 0x43, str_long_to_dec(pm->xp[k]), 1);
        text_draw_right(pos + 0x35, g_panel_y + 0x43, str_long_to_dec(g_xp_table[pm->cls[k]][pm->level[k]] * 1000 - pm->xp[k]), 1);
    }
}

#include "world.h"
#include "records.h"

/* inventory_draw_open_container: Draw the open container window of a member: part 1 and 2 are the two frames of the
   lid (also used by the opening animation), part 3 is the open box with its slots - the slots are laid out in
   columns of g_container_types[type].slots_per_col slots - each cleared and filled with the icon of its item. */
void inventory_draw_open_container(int member, int part)
{
    int kind, k, x, y;
    short *slots;
    struct container_type *ct;
    kind = g_open_container[member].kind;
    ct = &g_container_types[g_open_container[member].type];
    switch (part) {
    case 1:
    case 2:
        gfx_draw_resource_picture(0xc4, g_panel_y, kind * 2 + 0x14 + part - 1, 2);
        break;
    case 3:
        kind += 9;
        gfx_draw_resource_picture(0xce, g_panel_y, kind, 2);
        slots = P32_GET(ct->slots);
        for (k = 0; k < ct->capacity; k++) {
            x = k / ct->slots_per_col * 0x22 + 0xdb;
            y = member * 80 + ct->slot_y0 + k % ct->slots_per_col * 0x12;
            gfx_rect_fill(x, y, 0x20, 0x10, 0);
            if (slots[k] != -1) inventory_draw_item_icon(x, y, P32_GET(gw->item_types)[slots[k]].icon, slots[k]);
        }
        break;
    }
}

#include "world.h"


/* inventory_draw_paper_doll: Draw the paper doll of a member: the body picture (picture 5 + sex, 7 + sex for the small
   races), then the icon of the item in each equipment slot at its place on the doll - key slot, body, amulet, head,
   glove slot (drawn twice, the second time mirrored), the two rings (in their boxes), the main hand (a key shows the
   key sprite) and the off hand, which shows the open container window instead while a container is open there (a
   key in the off hand is drawn mirrored). Record offsets: +0x13 sex, +0x58 .. +0x68 equipment slots (inv[12] ..
   inv[20]); small races use the shifted positions side by 0x12-0x15. */
void inventory_draw_paper_doll(int member)
{
    struct party_member *pm = &g->party[member];
    int small_race, item, sprite, x;
    unsigned char *sprite_data;
    small_race = party_race_is_medium(member) ^ 1;
    gfx_draw_resource_picture(0x72, g_panel_y, pm->sex + small_race * 2 + 5, 2);
    if (pm->inv[SLOT_KEY] >= 0) inventory_draw_item_icon(small_race * 0x15 + 0x72, g_panel_y, P32_GET(gw->item_types)[6].icon + gd->res_base_item_icons, 6); /* key slot: always the key sprite of item 6 */
    if (pm->inv[SLOT_BODY] >= 0) {
        item = pm->inv[SLOT_BODY];
        inventory_draw_item_icon(0x72, g_panel_y, P32_GET(gw->item_types)[item].icon + gd->res_base_item_icons + small_race, item);
    }
    if (pm->inv[SLOT_AMULET] >= 0) {
        item = pm->inv[SLOT_AMULET];
        inventory_draw_item_icon(small_race * 0x13 + 0x72, g_panel_y, P32_GET(gw->item_types)[item].icon + gd->res_base_item_icons, item);
    }
    if (pm->inv[SLOT_HEAD] >= 0) {
        item = pm->inv[SLOT_HEAD];
        inventory_draw_item_icon(small_race * 0x14 + 0x72, g_panel_y, P32_GET(gw->item_types)[item].icon + gd->res_base_item_icons, item);
    }
    if (pm->inv[SLOT_GLOVES] >= 0) {
        /* the glove slot: drawn at the top and, mirrored, at the bottom of the doll */
        item = pm->inv[SLOT_GLOVES];
        sprite = P32_GET(gw->item_types)[item].icon + gd->res_base_item_icons;
        sprite_data = res_get(sprite, 1);
        x = small_race * 0x12 + 0x72;
        inventory_draw_item_icon(x, g_panel_y, sprite, item);
        gfx_image_mirror(0, sprite_data);
        inventory_draw_item_icon(x, 0x50 - sprite_data[6] * 8 + g_panel_y, sprite, item);
        gfx_image_mirror(0, sprite_data);
    }
    if (pm->inv[SLOT_RING0] >= 0) {
        gfx_rect_fill(0xf8, g_panel_y + 3, 0x20, 0x10, 0);
        item = pm->inv[SLOT_RING0];
        inventory_draw_item_icon(0xf8, g_panel_y + 3, P32_GET(gw->item_types)[item].icon, item);
    }
    if (pm->inv[SLOT_RING1] >= 0) {
        gfx_rect_fill(0xf8, g_panel_y + 0x3d, 0x20, 0x10, 0);
        item = pm->inv[SLOT_RING1];
        inventory_draw_item_icon(0xf8, g_panel_y + 0x3d, P32_GET(gw->item_types)[item].icon, item);
    }
    if (pm->inv[SLOT_HAND0] >= 0) {
        x = small_race * 0x12 + 0x72;
        if (item_is_key(pm->inv[SLOT_HAND0])) inventory_draw_item_icon(x, g_panel_y, P32_GET(gw->item_types)[6].icon + gd->res_base_item_icons + 1, 6);
        else {
            item = pm->inv[SLOT_HAND0];
            inventory_draw_item_icon(x, g_panel_y, P32_GET(gw->item_types)[item].icon + gd->res_base_item_icons, item);
        }
    }
    if (pm->inv[SLOT_HAND1] >= 0) {
        if (g_open_container[member].kind != -1) inventory_draw_open_container(member, g_open_container[member].state);
        else {
            /* the off hand: drawn mirrored at the bottom of the doll (a key shows the key sprite) */
            if (item_is_key(pm->inv[SLOT_HAND1])) {
                item = 6;
                sprite = P32_GET(gw->item_types)[6].icon + gd->res_base_item_icons + 1;
            } else {
                item = pm->inv[SLOT_HAND1];
                sprite = P32_GET(gw->item_types)[item].icon + gd->res_base_item_icons;
            }
            sprite_data = res_get(sprite, 1);
            gfx_image_mirror(0, sprite_data);
            inventory_draw_item_icon(small_race * 0x12 + 0x72, 0x4f - sprite_data[6] * 8 + g_panel_y, sprite, item);
            gfx_image_mirror(0, sprite_data);
        }
    }
}

/* inventory_open_container_anim: Open the container window of the member's off hand: record the open container
   (kind, type and item in g_open_container), preload the four lid frames and play them (state 0..3), refreshing the
   window region of the panel after each. */
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int);
extern int g_draw_page;
void inventory_open_container_anim(int member, int kind, int type, int item)
{
    int frame, state;
    g_open_container[member].kind = kind;
    g_open_container[member].type = type;
    g_open_container[member].item = item;
    for (frame = 0; frame < 4; frame++) res_get(kind * 2 + 0x14 + frame, 2);
    for (state = 0; state <= 3; state++) {
        gfx_set_draw_page(g_draw_page);
        g_open_container[member].state = state;
        inventory_draw_paper_doll(member);
        inventory_show_item_cursor_rect(pnt->cursor.held_item, pnt->cursor.held_identified, 0xc4, member * 0x50, 100, 0x50);
    }
}

#include "records.h"

/* inventory_close_container_anim: Close the open container window of a member: play the lid frames backwards
   (state 3 .. 0), refreshing the window region after each, then mark the slot closed (all three bytes 0xff). */
void inventory_close_container_anim(int member)
{
    int state = 3;
    do {
        gfx_set_draw_page(g_draw_page);
        g_open_container[member].state = state;
        inventory_draw_paper_doll(member);
        inventory_show_item_cursor_rect(pnt->cursor.held_item, pnt->cursor.held_identified, 0xc4, member * 80, 100, 0x50);
        state--;
    } while (state >= 0);
    g_open_container[member].kind = -1;
    g_open_container[member].type = -1;
    g_open_container[member].item = -1;
}

#include "world.h"

/* inventory_draw_pack_grid: Draw the pack panel of a member: the first 12 inventory slots as a grid of item icons
   (columns of 4, 0x22 apart along x, 0x12 along y), the spell book (item 0xa6) drawn as the large book picture
   instead, then the paper doll. */
void inventory_draw_pack_grid(int member)
{
    short *inv = g->party[member].inv; int k, item;
    gfx_draw_res(0, 0x45, g_panel_y + 0x38, 1, 2);
    gfx_draw_resource_picture(0x128, g_panel_y, 4, 2);
    for (k = 0; k < 0xc; k++) {
        item = inv[k];
        if (item != -1) {
            if (item == ITEM_SPELL_BOOK) gfx_draw_res(0, 0x127, g_panel_y, P32_GET(gw->item_types)[item].icon, 1);
            else inventory_draw_item_icon(k / 4 * 0x22 + 0x129, g_panel_y + 5 + k % 4 * 0x12, P32_GET(gw->item_types)[item].icon, item);
        }
    }
    inventory_draw_paper_doll(member);
}

/* inventory_redraw_member: Redraw the whole panel of a member at g_panel_y: an empty panel picture for a member who
   is gone, else the portrait box plus the character sheet or the pack grid (by pnl->member_sheet_mode); the selected
   member (g_panel_selected, while members are swapped) gets a frame. */
#include "chars.h"
extern void gfx_draw_resource_picture(int, int, int, int); extern void gfx_draw_frame(int, int, int, int, unsigned char);
void inventory_redraw_member(int member)
{
    if (g->party[member].status & MEMBER_GONE) gfx_draw_resource_picture(0, g_panel_y, 2, 2);
    else {
        inventory_draw_portrait_box(member);
        if (pnl->member_sheet_mode[member]) inventory_draw_character_sheet(member);
        else inventory_draw_pack_grid(member);
    }
    if (member == g_panel_selected) gfx_draw_frame(0, member * 80, 0x190, 0x50, 0x1a);
}

 extern int g_draw_page;

/* inventory_enter: Open the inventory screen: draw the four member panels, allocate the 0x1400-byte buffer that
   saves the description bar and fill it, show the description of the held item and its cursor, flush pending
   clicks and select the inventory as the active screen (g_ui_screen = 1). */
extern int g_draw_page, g_panel_y; extern P32T(void) g_desc_bar_save;
void inventory_enter(void)
{
    int member;
    gfx_set_draw_page(g_draw_page);
    for (member = 0; member < PARTY_SIZE; member++) {
        g_panel_y = member * 0x50;
        inventory_redraw_member(member);
    }
    P32_SET(g_desc_bar_save, eng_mem_alloc(0x1400));
    gfx_get_block(P32_GET(g_desc_bar_save), 0x62, 0, 0x10, 0x140);
    inventory_describe_item(pnt->cursor.held_item, pnt->cursor.held_identified);
    inventory_show_item_cursor(pnt->cursor.held_item, pnt->cursor.held_identified);
    ui_click_flush();
    g_ui_screen = 1;
}

/* container_accepts_kind: Rule table for putting a container into another container: whether a container of the
   outer kind may hold a container of the inner kind (outer 0: inner kind 3 or 5 only; outer 1: any but 1, 2 and 6;
   outer 2: any but 2; other kinds hold no containers). Returns 1 or 0. */
int container_accepts_kind(unsigned outer_kind, int inner_kind)
{
    int result = 0;
    switch (outer_kind) {
    case 0: if (inner_kind == 5 || inner_kind == 3) result = 1; break;
    case 1: if (inner_kind != 1 && inner_kind != 6 && inner_kind != 2) result = 1; break;
    case 2: if (inner_kind != 2) result = 1; break;
    }
    return result;
}

#include "world.h"
#include "records.h"

/* container_put_item: Put an item (with its identified flag) into the first free slot of the container carried in
   an inventory slot of a member. Returns 1 when done and 0 when a rule forbids it: the container kind takes only
   bullets / scrolls / keys / arrows, a two-handed item (grip below 2 is allowed only in kinds 2 and up), a
   container inside a container the kind table refuses (item 0x50 always fits), the scroll case refusing items 0x114,
   0x115 and 0x128, no free slot, or the contents would exceed the weight limit (twice max_weight, in half pounds).
   Passing item -1 empties the slot instead (a dry run of the rules). Redraws on the current draw page.
   NOTE (original behaviour): the weight check subtracts ITEMS[type].weight, the weight of the item whose number
   equals the container type, not of the container item itself. Lane 4.U4: the rules are container_put_slot
   (src/game/items/invrules.c); this function sets the draw page and stores. */
int container_put_item(int member, int slot, int item, int identified)
{
    int type, index;
    type = P32_GET(gw->item_types)[g->party[member].inv[slot]].sub;
    index = container_put_slot(type, item);   /* the rules (src/game/items/invrules.c, lane 4.U4) */
    if (index == -1) return 0;
    gfx_set_draw_page(g_draw_page);
    container_slot_store(type, index, item, identified);
    return 1;
}


#include <stdio.h>
#include <string.h>
#include "records.h"


/* member_scribe_scroll: A mage member reads a spell scroll (items 0xa7 .. 0xc9, one per mage spell of levels 1 - 6)
   onto the spell book. The level and the index in the level come from the scroll number. The scroll is refused
   with "you do not understand this spell to scribe it." when the member already knows as many spells of that level
   as the intelligence allows (g_mage_max_spells_by_int), and with "that spell is already in your spell book." when
   the spell is known; otherwise the spell is learned (its cell becomes 0 memorised, 0 casts) and the spell name
   plus " SPELL SCRIBED." is shown for 0x36 ticks. Sets quest flag 0xba on every reading. Returns 1 when learned.
   Lane 4.U4: the decision and the learning are the rules member_scribe_check / member_learn_spell (src/game/spells/
   scribe.c); this function keeps the quest flag and the message. */
int member_scribe_scroll(int member, int scroll)
{
    int spell_level, index, outcome;
    quest_flag_set(0xba);
    outcome = member_scribe_check(member, scroll, &spell_level, &index);   /* the rule (src/game/spells/scribe.c, lane 4.U4) */
    if (outcome == SCRIBE_NOT_UNDERSTOOD) {
        sprintf(g_text_buf, P32_GET(g_scribe_not_understood));
    } else if (outcome == SCRIBE_NEW) {
        res_string_get(g_text_buf, 0x42 + spell_level * 10 + index);   /* spell names: strings 0x42 + level * 10 + index */
        strcat(g_text_buf, P32_GET(g_spell_scribed));
        g_desc_msg_active = 1;
        g_desc_msg_until = clock_ticks() + 0x36;
        inventory_describe_item(pnt->cursor.held_item, pnt->cursor.held_identified);
        member_learn_spell(member, spell_level, index);
        return 1;
    } else {
        sprintf(g_text_buf, P32_GET(g_spell_already_known));
    }
    g_desc_msg_active = 1;
    g_desc_msg_until = clock_ticks() + 0x36;
    inventory_describe_item(pnt->cursor.held_item, pnt->cursor.held_identified);
    return 0;
}


 extern int g_draw_page;

#include "world.h"
#include "records.h"

/* inventory_swap_hand_slot: Exchange the item in the hand (the cursor) with an inventory slot of a member, or - when
   the click came with `mode` and the slot holds a container - put the held item into that container. Special cases:
   the spell book slot (item 0xa6) takes a mage scroll from the hand (member_scribe_scroll); item 0x35 takes one of
   the items 0x61 .. 0x64 (sets the quest flag of that number: the four pieces of a quest item are inserted); the spell
   items 0x7e .. 0x86 never leave their slot. Redraws the slot, the doll, the armour class badge and the description.
   Afterwards: removing the ring 0x48 refits the mage's spell slots, and holding item 0x67 in a hand sets effect
   bit 0x400000 (cleared otherwise). Lane 4.U4: the quest piece, the store into the slot and the after-effects are the
   rules of src/game/items/invrules.c; this function keeps the drawing, the description and the cursor. */
void inventory_swap_hand_slot(int member, int slot, int mode)
{
    unsigned slot_item, held_item;
    struct party_member *pm = &g->party[member];
    int held_identified, slot_identified, x, y, had_ring;
    slot_item = pm->inv[slot];
    slot_identified = party_slot_identified(member, slot);
    held_item = pnt->cursor.held_item;
    held_identified = pnt->cursor.held_identified;
    if (slot_item >= ITEM_SPELL_FIRST && slot_item <= ITEM_SPELL_LAST) return;
    had_ring = party_wears_ring(member, ITEM_RING_SPELL_SLOTS);
    if (slot_item == ITEM_SPELL_BOOK) {
        if (held_item >= ITEM_SCROLL_MAGE_FIRST && held_item <= ITEM_SCROLL_MAGE_LAST && member_scribe_scroll(member, held_item)) {
            cursor_set_held_item(-1, 0);
            inventory_describe_item(-1, 0);
        }
        return;
    }
    if (member_insert_quest_piece(slot_item, held_item)) {
        cursor_set_held_item(-1, 0);
        inventory_describe_item(-1, 0);
        return;
    }
    if (held_item != -1 || slot_item != -1) {
        gfx_set_draw_page(g_draw_page);
        if (held_item != -1 && slot_item != -1 && P32_GET(gw->item_types)[slot_item].cls == ITEM_CLASS_CONTAINER && mode && container_put_item(member, slot, held_item, held_identified)) {
            inventory_draw_ac_badge(member);
            inventory_describe_item(-1, 0);
            inventory_show_item_cursor(-1, 0);
            return;
        }
        member_slot_store(member, slot, held_item, held_identified);
        if (slot < PACK_SLOTS) {
            x = slot / 4 * 0x22 + 0x129;
            y = g_panel_y + 5 + slot % 4 * 0x12;
            gfx_rect_fill(x, y, 0x20, 0x10, 0);
            if (held_item != -1) inventory_draw_item_icon(x, y, P32_GET(gw->item_types)[held_item].icon, pm->inv[slot]);
        } else inventory_draw_paper_doll(member);
        inventory_draw_ac_badge(member);
        inventory_describe_item(slot_item, slot_identified);
        if (slot_item != -1) inventory_show_item_cursor(slot_item, slot_identified);
        else inventory_show_item_cursor(-1, 0);
    }
    member_equipment_changed(member, had_ring);
}


#include "records.h"


/* inventory_toggle_sheet: Switch a member panel between the pack grid and the character sheet. With the right
   button (CLICK_RIGHT) all four panels are set to the opposite of this member's mode. Redraws, describes the held
   item again and refreshes the cursor. */
void inventory_toggle_sheet(int member, int mode)
{
    int k, new_mode;
    if (mode & CLICK_RIGHT) {
        new_mode = pnl->member_sheet_mode[member] ^ 1;
        gfx_set_draw_page(g_draw_page);
        for (k = 0; k < PARTY_SIZE; k++) {
            g_panel_y = k * 0x50;
            pnl->member_sheet_mode[k] = new_mode;
            inventory_redraw_member(k);
        }
    } else {
        pnl->member_sheet_mode[member] ^= 1;
        gfx_set_draw_page(g_draw_page);
        inventory_redraw_member(member);
    }
    inventory_describe_item(pnt->cursor.held_item, pnt->cursor.held_identified);
    if (mode & CLICK_RIGHT) inventory_show_item_cursor(pnt->cursor.held_item, pnt->cursor.held_identified);
    else inventory_show_item_cursor_rect(pnt->cursor.held_item, pnt->cursor.held_identified, 0, g_panel_y, 400, 0x50);
}

#include "world.h"
#include "records.h"

/* inventory_mode_no_right_click: Returns 1 when the right button is not part of the mode; same expression as the test in
   inventory_panel_click. NOTE: never called; it stays here because it is part of the original module. */
int inventory_mode_no_right_click(int mode) { return (mode & CLICK_RIGHT) == 0; }

/* inventory_click_container: Click at (x, y) in the open container window of a member: find the slot (columns of
   0x22 along x, rows of 0x12 along y) and exchange the held item with it. Returns 1 when the click belonged to the
   window (even when nothing was done), 0 when it did not apply (right button, or the panel shows the character
   sheet). Refused (nothing changes) when the held item does not fit the container kind (bullets / scrolls / keys /
   arrows), is a two-handed item in a kind below 2, is a container of the same kind, or when the weight limit
   would be exceeded after the exchange. Lane 4.U4: these rules and the store are container_window_accepts,
   container_exchange_fits and container_slot_store (src/game/items/invrules.c); this function keeps the hit test of
   the click and the drawing. */
int inventory_click_container(int member, int x, int y, int mode)
{
    int held, old_identified, row, slot, type, held_identified, old_item;
    struct container_type *ct;
    if ((mode & CLICK_RIGHT) || pnl->member_sheet_mode[member]) return 0;
    type = g_open_container[member].type;
    ct = &g_container_types[type];
    if (y >= ct->slot_y0 && y <= ct->slot_y0 + ct->slots_per_col * 0x12) {
        held_identified = pnt->cursor.held_identified;
        held = pnt->cursor.held_item;
        if (container_window_accepts(ct->kind, held)) {
            row = (y - ct->slot_y0) / 0x12;
            if (row < ct->slots_per_col) {
                slot = (x - 0xdb) / 0x22 * ct->slots_per_col + row;
                if (slot < ct->capacity) {
                    old_item = P32_GET(ct->slots)[slot];
                    old_identified = container_slot_identified(type, slot);
                    if ((held != -1 || old_item != -1) && container_exchange_fits(type, g_open_container[member].item, old_item, held)) {
                        gfx_set_draw_page(g_draw_page);
                        container_slot_store(type, slot, held, held_identified);
                        inventory_draw_paper_doll(member);
                        inventory_describe_item(old_item, old_identified);
                        if (old_item != -1) inventory_show_item_cursor(old_item, old_identified);
                        else inventory_show_item_cursor(-1, 0);
                    }
                }
            }
        }
    }
    return 1;
}

/* inventory_click_pack_grid: Click on the pack grid of a member at (x, y): compute the slot (columns of 0x22 along
   x from 0x129, rows of 0x12 along y from 5) and exchange it with the hand through inventory_swap_hand_slot. Returns
   1, or 0 when the right button was used or the panel shows the character sheet. */
int inventory_click_pack_grid(int member, int x, int y, int mode)
{
    int slot;
    if ((mode & CLICK_RIGHT) || pnl->member_sheet_mode[member] != 0) return 0;
    slot = (x - 0x129) / 0x22 % 0x20 * 4;
    slot += (y - 5) / 0x12 % 0x10;
    inventory_swap_hand_slot(member, slot, 1);
    return 1;
}

#include "chars.h"
  
#define GLOVES_ITEM(member)  (g->party[member].inv[SLOT_GLOVES])
#define STRENGTH_CUR(member)  (g->party[member].ability[ABIL_STR][AB_CUR])
#define STRENGTH_SAVED(member) (g->party[member].item_strength_saved[0])
/* member_add_strength: Add an amount to the current strength of a member (capped at 20) and return the change that
   was applied. With the strength gloves (item 0x54) worn the strength is 20 and fixed: the change goes to the saved
   real strength instead. Used by the strength spell effects and their expiry. */
int member_add_strength(int member, int amount)
{
    if (GLOVES_ITEM(member) == ITEM_STRENGTH_GLOVES) {
        if (STRENGTH_SAVED(member) + amount > 0x14) amount = 0x14 - STRENGTH_SAVED(member);
        STRENGTH_SAVED(member) += amount;
        return amount;
    }
    if (STRENGTH_CUR(member) + amount > 0x14) amount = 0x14 - STRENGTH_CUR(member);
    STRENGTH_CUR(member) += amount;
    return amount;
}

#undef GLOVES_ITEM
#undef STRENGTH_CUR
#undef STRENGTH_SAVED
/* member_base_strength: Strength of a member without the strength gloves: the saved value while the gloves (item
   0x54) override it, else the current score. */
  
int member_base_strength(int member)
{
    if (g->party[member].inv[SLOT_GLOVES] == ITEM_STRENGTH_GLOVES)
        return g->party[member].item_strength_saved[0];
    return g->party[member].ability[ABIL_STR][AB_CUR];
}

#include "chars.h"
 
#define STRENGTH_CUR(member)  (g->party[member].ability[ABIL_STR][AB_CUR])
#define DEXTERITY_CUR(member)  (g->party[member].ability[ABIL_DEX][AB_CUR])
#define STRENGTH_SAVED(member) (g->party[member].item_strength_saved[0])
/* party_glove_item_effects: Apply the stat effects of a change in the glove slot (inventory slot 20): taking off the
   strength gloves (0x54) restores the saved strength, putting them on saves the strength and sets 20; the
   dexterity gloves (0x53) give +1 dexterity while worn. Called with the item taken out and the item put in. */
void party_glove_item_effects(int member, int old_item, int new_item)
{
    int strength;
    if (old_item == ITEM_STRENGTH_GLOVES) STRENGTH_CUR(member) = STRENGTH_SAVED(member);
    if (new_item == ITEM_STRENGTH_GLOVES) { strength = STRENGTH_CUR(member); STRENGTH_CUR(member) = 0x14; STRENGTH_SAVED(member) = strength; }
    if (old_item == ITEM_DEXTERITY_GLOVES) DEXTERITY_CUR(member)--;
    if (new_item == ITEM_DEXTERITY_GLOVES) DEXTERITY_CUR(member)++;
}

#undef STRENGTH_CUR
#undef DEXTERITY_CUR
#undef STRENGTH_SAVED
/* item_is_thief_armour: 1 for the body armour a thief may wear and still use thief abilities: elven chain (0x10,
   0x5f) and items 0xc, 0xec and 0xee; 0 for all other items. */
int item_is_thief_armour(int item)
{
    if (item_is_elven_chain(item) || item == 0xc || item == 0xec || item == 0xee) return 1;
    return 0;
}

#include "world.h"

/* inventory_click_doll: Click at (x, y) on the paper doll of a member (`click` holds the button mask). With an
   item in the hand: choose the equipment slot from the item class (helm -> head, armour and cloak -> body, amulet,
   gloves -> glove slot, ring -> ring 0 above y 0x28 else ring 1, key -> key slot, other items -> main hand above y
   0x28 else off hand); body armour is refused for a pure mage and for a thief unless it is thief armour. With the
   hand empty: find the slot whose hot spot (g_doll_hotspots, 10 entries per race size) contains the click and
   that holds an item. Refuses the spell items 0x7e .. 0x86. Then swaps with the hand; the hand slots close or open
   the container window; the glove slot applies the glove effects. Returns 1 when a slot was used, 0 otherwise.
   NOTE (original behaviour): with an empty hand `held` is -1 and the container test after the swap reads the item
   table at index -1 (and the glove effects get -1 as the new item); the container test is only reached for the
   off hand slot. Lane 4.U4: the slot for an item from the hand is the rule member_doll_slot_for_item. */
int inventory_click_doll(int member, int x, int y, int click)
{
    struct party_member *pm = &g->party[member];
    int slot, held, k, slot_item;
    slot = -1;
    if ((click & CLICK_RIGHT) || pnl->member_sheet_mode[member]) return 0;
    held = pnt->cursor.held_item;
    if (held != -1) slot = member_doll_slot_for_item(member, held, y);   /* the rule (src/game/items/invrules.c, lane 4.U4) */
    else {
        for (k = 0; k < 10; k++) {
            if (x >= P32_GET(g_doll_hotspots)[k].x0 && x <= P32_GET(g_doll_hotspots)[k].x1 && y >= P32_GET(g_doll_hotspots)[k].y0 && y <= P32_GET(g_doll_hotspots)[k].y1 && (click & P32_GET(g_doll_hotspots)[k].mask)
                && pm->inv[P32_GET(g_doll_hotspots)[k].slot] != -1) {
                slot = P32_GET(g_doll_hotspots)[k].slot;
                break;
            }
        }
    }
    if (slot == -1) return 0;
    slot_item = pm->inv[slot];
    if ((unsigned)slot_item >= ITEM_SPELL_FIRST && (unsigned)slot_item <= ITEM_SPELL_LAST) return 0;
    if (slot == SLOT_HAND1 || slot == SLOT_HAND0) {
        if (slot == SLOT_HAND1 && P32_GET(gw->item_types)[slot_item].cls == ITEM_CLASS_CONTAINER) inventory_close_container_anim(member);
        inventory_swap_hand_slot(member, slot, 0);
        if (slot == SLOT_HAND1 && P32_GET(gw->item_types)[held].cls == ITEM_CLASS_CONTAINER)   /* B061: held is -1 with an empty hand (item -1 read) */
            inventory_open_container_anim(member, g_container_types[P32_GET(gw->item_types)[held].sub].kind, P32_GET(gw->item_types)[held].sub, held);
    } else {
        if (slot == SLOT_GLOVES) party_glove_item_effects(member, slot_item, held);
        inventory_swap_hand_slot(member, slot, 1);
    }
    return 1;
}

#include "world.h"
extern void gfx_page_copy_region(int, int, int, int, int), ui_click_flush(void);

extern int g_draw_page;

/* party_swap_members: Reorder the party: the member whose left strip was clicked is highlighted, then the next click
   selects the other member (by the panel row under the mouse) and the two records swap places completely - the
   0x248-byte records, the sheet / pack mode, the open container windows - and both panels are redrawn. Clicking the
   same panel cancels. The owner field of every missile in flight and every floor item is swapped too, so thrown
   objects stay attributed to the right member. Closes the spell panel. Lane 4.U4: the exchange of the records and of
   the owners is the rule party_members_swap (src/game/party/order.c), made before the panels are redrawn (they do not
   read the missiles or the floor items); this function keeps the selection, the panel modes, the open container
   windows and the drawing. */
void party_swap_members(int member)
{
    struct open_container open;
    int other, mode;
    gfx_set_draw_page(g_draw_page);
    g_panel_selected = member;
    inventory_redraw_member(member);
    gfx_page_copy_region(g_draw_page, 0, member * 0x50, 0x190, 0x50);
    while (mouse_poll_buttons());
    while (!mouse_poll_buttons());
    other = pnt->mouse.y / 0x50;
    g_panel_selected = -1;
    if (other == member) {
        inventory_redraw_member(member);
        gfx_page_copy_region(g_draw_page, 0, member * 0x50, 0x190, 0x50);
    } else {
        pnl->spellpanel_open[0] = 0;
        pnl->spellpanel_open[1] = 0;
        party_members_swap(member, other);   /* the rule (src/game/party/order.c, lane 4.U4): records, missile and floor item owners */
        mode = pnl->member_sheet_mode[member];
        pnl->member_sheet_mode[member] = pnl->member_sheet_mode[other];
        pnl->member_sheet_mode[other] = mode;
        open = g_open_container[member];
        g_open_container[member] = g_open_container[other];
        g_open_container[other] = open;
        g_panel_y = member * 0x50;
        inventory_redraw_member(member);
        gfx_page_copy_region(g_draw_page, 0, member * 0x50, 0x190, 0x50);
        g_panel_y = other * 0x50;
        inventory_redraw_member(other);
        gfx_page_copy_region(g_draw_page, 0, other * 0x50, 0x190, 0x50);
    }
    ui_click_flush();
}

extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_draw_page;



extern int g_panel_y; extern unsigned char g_desc_msg_active;

#include "records.h"
 
/* inventory_show_effects: Show the list of the spell effects active on a member (clicked on the effects icon): an
   icon and the name (string 0x24c + effect bit number) per set bit of the effect mask, up to 14 lines, in an
   overlay on the panel until the next click; then the panel is redrawn. Does nothing when no effect is active. */
void inventory_show_effects(int member)
{
    int k, bit_mask, x, shown;
    g_desc_msg_active = 0;
    if (g->party[member].effects) {
        gfx_set_draw_page(g_draw_page);
        inventory_draw_portrait_box(member);
        gfx_draw_resource_picture(0x73, g_panel_y, 0x25, 2);
        if (!pnl->member_sheet_mode[member]) gfx_draw_res(0, 0x45, g_panel_y + 0x38, 1, 2);
        x = 0x88;
        for (k = 0, shown = 0, bit_mask = 1; bit_mask <= 0x2000000 && shown < 14; k++, bit_mask <<= 1) {
            if (g->party[member].effects & bit_mask) {
                res_string_get(g_text_buf, 0x24c + k);
                gfx_draw_res(2 + k, x, g_panel_y + 7, gd->res_base_hud + 0x4d, 0);
                text_draw_at(x + 4, g_panel_y + 0x10, g_text_buf, 1);
                shown++;
                x += 0x12;
            }
        }
        inventory_describe_item(pnt->cursor.held_item, pnt->cursor.held_identified);
        inventory_show_item_cursor_rect(pnt->cursor.held_item, pnt->cursor.held_identified, 0x73, member * 0x50, 0x11d, 0x50);
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        gfx_set_draw_page(g_draw_page);
        inventory_redraw_member(member);
        inventory_describe_item(pnt->cursor.held_item, pnt->cursor.held_identified);
        inventory_show_item_cursor_rect(pnt->cursor.held_item, pnt->cursor.held_identified, 0, g_panel_y, 400, 0x50);
        while (mouse_poll_buttons()) ;
        ui_click_flush();
    }
}

extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_draw_page;



extern int g_panel_y; extern unsigned char g_desc_msg_active;
#include "records.h"
 /* struct cursor_state from records.h as in the module's other files */
/* inventory_show_load: Show the load screen of a member (clicked on the encumbrance icon): "Max:" the heaviest load
   it can carry (party_max_carry), "Current:" the weight it carries and the name of the encumbrance band (strings
   0x268 + band), in an overlay on the panel until the next click; then the panel is redrawn. */
void inventory_show_load(int member)
{
    int carried, band, max_carry;
    g_desc_msg_active = 0;
    gfx_set_draw_page(g_draw_page);
    inventory_draw_portrait_box(member);
    gfx_draw_resource_picture(0x73, g_panel_y, 0x25, 2);
    if (!pnl->member_sheet_mode[member]) gfx_draw_res(0, 0x45, g_panel_y + 0x38, 1, 2);
    carried = party_carried_weight(member);
    band = party_encumbrance_level(member);
    max_carry = party_max_carry(member);
    res_string_get(g_text_buf, 0x266);
    text_draw_at(0x88, g_panel_y + 7, g_text_buf, 1);
    text_draw_right(0x88, g_panel_y + 0x45, str_int_to_dec(max_carry), 1);
    res_string_get(g_text_buf, 0x267);
    text_draw_at(0x96, g_panel_y + 7, g_text_buf, 1);
    text_draw_right(0x96, g_panel_y + 0x45, str_int_to_dec(carried), 1);
    res_string_get(g_text_buf, 0x268 + band);
    text_draw_centred(0xa4, g_panel_y + 6, 0x3c, g_text_buf, 1);
    inventory_describe_item(pnt->cursor.held_item, pnt->cursor.held_identified);
    inventory_show_item_cursor_rect(pnt->cursor.held_item, pnt->cursor.held_identified, 0x73, member * 0x50, 0x11d, 0x50);
    while (mouse_poll_buttons()) ;
    while (!mouse_poll_buttons()) ;
    gfx_set_draw_page(g_draw_page);
    inventory_redraw_member(member);
    inventory_describe_item(pnt->cursor.held_item, pnt->cursor.held_identified);
    inventory_show_item_cursor_rect(pnt->cursor.held_item, pnt->cursor.held_identified, 0, g_panel_y, 400, 0x50);
    while (mouse_poll_buttons()) ;
    ui_click_flush();
}

extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_draw_page;



extern int g_panel_y; extern unsigned char g_desc_msg_active;

#include "records.h"
 
/* inventory_show_ailments: Show the ailments of a member (clicked on the ailment icon): an icon and the name (string
   0x28d + k) for each of possessed, held, diseased, poisoned and paralysed (status bits 0x100 .. 0x1000), in an
   overlay on the panel until the next click; then the panel is redrawn. Does nothing without an ailment. */
void inventory_show_ailments(int member)
{
    int k, bit_mask, x;
    g_desc_msg_active = 0;
    if (g->party[member].status & MEMBER_AILMENTS) {
        gfx_set_draw_page(g_draw_page);
        inventory_draw_portrait_box(member);
        gfx_draw_resource_picture(0x73, g_panel_y, 0x25, 2);
        if (!pnl->member_sheet_mode[member]) gfx_draw_res(0, 0x45, g_panel_y + 0x38, 1, 2);
        x = 0x88;
        for (k = 0, bit_mask = MEMBER_POSSESSED; bit_mask <= MEMBER_PARALYSED; k++, bit_mask <<= 1) {
            if (g->party[member].status & bit_mask) {
                res_string_get(g_text_buf, 0x28d + k);
                gfx_draw_res(0x1c + k, x, g_panel_y + 7, gd->res_base_hud + 0x4d, 0);
                text_draw_at(x + 4, g_panel_y + 0x10, g_text_buf, 1);
                x += 0x12;
            }
        }
        inventory_describe_item(pnt->cursor.held_item, pnt->cursor.held_identified);
        inventory_show_item_cursor_rect(pnt->cursor.held_item, pnt->cursor.held_identified, 0x73, member * 0x50, 0x11d, 0x50);
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        gfx_set_draw_page(g_draw_page);
        inventory_redraw_member(member);
        inventory_describe_item(pnt->cursor.held_item, pnt->cursor.held_identified);
        inventory_show_item_cursor_rect(pnt->cursor.held_item, pnt->cursor.held_identified, 0, g_panel_y, 400, 0x50);
        while (mouse_poll_buttons()) ;
        ui_click_flush();
    }
}


extern int g_panel_y; 
extern P32T(void) g_desc_bar_save;
/* mode_has_no_right_button: local helper of inventory_panel_click: true when the right button is not part of the click mode. */
static int mode_has_no_right_button(int mode)
{
    return (mode & CLICK_RIGHT) == 0;
}
/* inventory_panel_click: Dispatch a click at (x, y) on the party panels. The member is chosen by y / 0x50, the
   doll hot-spot table by race size; then, in order: the open container window; the left strip (x < 0x10: swap
   members); the portrait box (left button: ignored, kept open unless the right button was used); the sheet / pack
   toggle button; the pack grid; the paper doll; the encumbrance icon (load screen); the ailment icon; the effects
   icon. When the click falls through to the end with the right button in the mode, the inventory screen is torn down
   (description buffer freed, 3D view redrawn); a click on a gone member's panel does the same. Mode: CLICK_LEFT 1,
   CLICK_RIGHT 2 (the pack grid and doll handlers return 0 for the right button, which leaves via the same end). */
void inventory_panel_click(int x, int y, int mode)
{
    int member;
    member = y / 0x50;
    g_panel_y = member * 0x50;
    y -= g_panel_y;
    if (g->party[member].status & MEMBER_GONE) goto done;
    if (!party_race_is_medium(member)) P32_SET(g_doll_hotspots, (struct doll_hotspot *)g_doll_hotspots_small);
    else P32_SET(g_doll_hotspots, (struct doll_hotspot *)g_doll_hotspots_medium);
    if (g_open_container[member].kind != -1 && x >= 0xdb && x <= 0x11f && y >= 5 && y <= 0x4d) {
        if (inventory_click_container(member, x, y, mode)) return;
    }
    if (x < 0x10) {
        party_swap_members(member);
        mode = 0;
        g_panel_y = member * 0x50;
    }
    if (x >= 0x10 && x <= 0x5f && y >= 3 && y <= 0x32 && (mode & CLICK_LEFT)) {
        if (mode_has_no_right_button(mode)) return;
        goto done;
    }
    if (x >= 0x45 && x <= 0x60 && y >= 0x39 && y <= 0x4d) {
        inventory_toggle_sheet(member, mode);
        return;
    }
    if (x >= 0x129 && x <= 0x18c && y >= 5 && y <= 0x4a && (mode & CLICK_LEFT)) {
        if (inventory_click_pack_grid(member, x, y, mode)) return;
        goto done;
    }
    if (x >= 0x6e && x <= 0x123 && y >= 2 && y <= 0x4d && (mode & CLICK_LEFT)) {
        if (inventory_click_doll(member, x, y, mode)) return;
        goto done;
    }
    if (x >= 0x10 && x <= 0x27 && y >= 0x44 && y <= 0x4d && (mode & CLICK_LEFT)) { inventory_show_load(member); goto done; }
    if (x >= 0x2b && x <= 0x40 && y >= 0x39 && y <= 0x42 && (mode & CLICK_LEFT)) { inventory_show_ailments(member); goto done; }
    if (x >= 0x2b && x <= 0x40 && y >= 0x44 && y <= 0x4d && (mode & CLICK_LEFT)) inventory_show_effects(member);
done:
    if (mode & CLICK_RIGHT) {
        eng_mem_free(P32_GET(g_desc_bar_save));
        view_redraw_screen();
        mouse_poll_move_input();
    }
}

/* debug_pick_item: Debug item picker: while no mouse button is pressed the mouse position selects an item number
   (clamped to the item count) and its description is shown; the left button puts that item into the hand. */
extern int mouse_poll_buttons(void); extern void gfx_page_copy_region(int, int, int, int, int), cursor_set_held_item(short, unsigned char);
 extern int g_draw_page;
void debug_pick_item(void)
{
    int last_item, item, buttons;
    last_item = -1;
    item = 0;
    while (!(buttons = mouse_poll_buttons())) {
        item = pnt->mouse.y;
        if (item == last_item) continue;
        if (item > gd->item_type_count) item = gd->item_type_count;
        gfx_set_draw_page(g_draw_page);
        inventory_describe_item(item, 0);
        last_item = item;
        gfx_page_copy_region(g_draw_page, 0x62, 0, 0x10, 0x140);
    }
    if (buttons & 1) cursor_set_held_item(item, 0);
}

/* inventory_loop: Main loop of the inventory screen: runs while g_ui_screen is 1. Each pass: key 0x44 drops the held
   item on the floor at the party position (floor_item_drop); a description message (the scribe result) is cleared and
   the held item described again once its time (g_desc_msg_until) has passed; then pending clicks are dispatched. The
   clock state is saved on entry and restored on exit. */
extern void clock_state_push(int), floor_item_drop(int, int, int, int, int, int, int), ui_click_dispatch(void), clock_state_pop(void);
extern unsigned g_desc_msg_until; extern unsigned char g_desc_msg_active;
#if FIX_B1131 && !defined(__WATCOMC__)
int (*g_pad_screen_step)(void);         /* FIX_B1131 (lane 6.N): set by the main loop's module - one step of the pad on this screen */
extern void pad_inv_begin(void), pad_ui_after_screen(void);
#endif
void inventory_loop(void)
{
    struct eng_event ev;
    g_desc_msg_until = 0;
    g_desc_msg_active = 0;
    clock_state_push(0);
    inventory_enter();
#if FIX_B1131 && !defined(__WATCOMC__)
    if (g_pad_screen_step) pad_inv_begin();     /* lane 6.N: the pad's highlight on this screen, the buttons held now used up
                                                   (only with the main loop's module: a test linking this file has no pad) */
#endif
    while (g_ui_screen == 1) {
        if (eng_next_event(&ev, ENG_EVENT_PEEK) && ev.code == 0x44 && pnt->cursor.held_item != -1)
            floor_item_drop(0x80, pnt->cursor.held_item, pnt->cursor.held_identified, gw->party_x, gw->party_y, 1, 1);
        if (g_desc_msg_active) {
            if (clock_ticks() > g_desc_msg_until) {
                g_desc_msg_until = 0;
                g_desc_msg_active = 0;
                inventory_describe_item(pnt->cursor.held_item, pnt->cursor.held_identified);
            }
        }
#if FIX_B1131 && !defined(__WATCOMC__)
        if (g_pad_screen_step) g_pad_screen_step();     /* FIX_B1131 (lane 6.N): the pad's step on this screen (the app reads it) */
#endif
        ui_click_dispatch();
    }
#if FIX_B1131 && !defined(__WATCOMC__)
    if (g_pad_screen_step) pad_ui_after_screen();   /* lane 6.N: the buttons held now are used up for the 3D view (B, Back, A ...) */
#endif
    clock_state_pop();
}

#if FIX_B1131 && !defined(__WATCOMC__)
/* ------------------------------------------------------------------------------------------------------------------
   FIX_B1131, lane 6.N (docs/gamepad.md 7, 8; docs/fixes.md "B1131", fifth slice): the inventory screen on the game pad.

   The screen is the original's (inventory_loop: the world stopped, the clock state pushed); the pad adds a highlight
   instead of the cursor.  Once per pass of the screen's loop the main loop's module reads the pad (g_pad_screen_step,
   src/app/code2/main.c: the step paced as a world step) and calls pad_inv_act.  The highlight's targets are the places
   the mouse clicks on this screen, in the screen's own coordinates (row 0 .. 399, column 0 .. 319; the member panels are
   the four columns of 0x50): per member who is there his name bar (rows 0 .. 0xf: the party order), and while his panel
   shows the pack (not the character sheet) the ten hot spots of the paper doll (g_doll_hotspots_medium / _small: the
   click's own table, each at a point that the click gives to that hot spot and not to one before it in the table or to
   the open container window), the slots of the container window open in his off hand, and the twelve pack slots.
   Every action is the click the mouse makes there (inventory_panel_click, as ui_click_dispatch hands it over) - so the
   game's rules (classes, two-handed weapons, quivers and pouches, containers and their kinds and weights, the spell
   items fixed in a hand, scribing, the quest pieces, the glove effects, identified flags) apply unchanged:
     the stick / D-pad   the highlight to the nearest target in that direction (columns count twice: the picture's
                         columns are twice as wide as its rows are high); pad-doll-order 1: up / down step through the
                         paper doll in a fixed order (head, amulet, body, key / quiver, gloves, left hand, right hand,
                         left ring, right ring), past its ends to the nearest target above / below;
     LB / RB             the previous / next member's column (the same place, else his name bar);
     A                   a tap: the click at the highlight - lift an item, place or swap the carried one (on the paper
                         doll the game chooses the slot by the item's class; the highlight's side chooses the ring and the
                         hand); on a name bar the member is lifted (the game's frame), the highlight moves along the name
                         bars, A places him there (the records swapped as party_swap_members swaps them), B cancels;
                         held `hold` steps on an item: the members' columns are lit with their D-pad marks, a member's
                         direction gives the item to him (lifted and placed into his first free pack slot by the clicks),
                         A released or B without one cancels;
     X (attack)          quick equip: a pack or container item lifted and placed on the paper doll (the empty one of the
                         hands / rings first, else the left one), what it replaced placed into the slot it came from;
                         an item of the paper doll lifted and placed into the member's first free pack slot;
     Y (use)             the favourite mark of the highlighted (else the carried) item's number (pad_fav_set);
     LT (left hand)      drop: the item lifted if none is carried, then what the screen's D key does (floor_item_drop at
                         column 0x80, thrown: 1.5 cells ahead, at the party's feet when blocked);
     RT (right hand)     throw: the item lifted if none is carried, the screen left (the right click), then what the 3D
                         view's click does with a carried item where nothing takes it (thrown_item_throw at the view's
                         middle column, the cursor emptied);
     R3 / L3 (sheet)     the sheet / pack button of the highlighted member clicked with the left / right button (this
                         member / all members);
     B, Back             a carried item lifted by the pad put back where it came from (else into the first free pack
                         slot of the highlighted member, then of the others); otherwise the screen is left by the
                         right click (inventory_panel_click's end).  With no room anywhere the item stays carried and
                         a second B leaves with it on the cursor - the mouse's rule: the screen keeps nothing.
   The status icons (load, ailments, effects) are not targets: their screens wait for a mouse click (slice 6). */
#include "padui.h"
#define PADI_PACK       1                   /* a target's kind: a pack slot (id 0 .. 11) */
#define PADI_DOLL       2                   /* a hot spot of the paper doll (id: its index in the table, 0 .. 9) */
#define PADI_BOX        3                   /* a slot of the open container window (id: the container's slot) */
#define PADI_NAME       4                   /* the member's name bar (id 0) */
#define PADI_ICON       5                   /* lane 6.O: a status icon of the portrait box (id 0 load, 1 ailments, 2 effects) */
#define PADI_MAX        160
#define PADI_INTS       9                   /* pad_inv_layout's ints per target: kind, member, id, row, col, h, w, click row, click column */
#define PADI_MSG_STEPS  18                  /* the steps a message of the line stays */
#define PADI_WIN_ROW0   0xdb                /* the container window (inventory_panel_click: rows 0xdb .. 0x11f, columns 5 .. 0x4d) */
#define PADI_WIN_ROW1   0x11f
#define PADI_WIN_COL0   5
#define PADI_WIN_COL1   0x4d
#define PADI_ACT_TAP    1                   /* src/game/world/interact.c pad_ui_map: PAD_ACT_TAP, _CHOOSE, _MEMBER, _CANCEL */
#define PADI_ACT_CHOOSE 4
#define PADI_ACT_MEMBER 5
#define PADI_ACT_CANCEL 6
extern int pad_fav_is(int item), pad_ui_map(int *st, unsigned bits, int hold, int item, int *member);
extern void pad_fav_set(int item, int on), pad_ui_get(unsigned *bits, int *hold), thrown_item_throw(int item, int identified, int screen_col, int thrower);
extern int pad_step_due(int *held, int delay, int repeat), g_pad_cursor_hidden, g_pad_last_member;

/* the order of pad-doll-order 1, by hot spot (table index 0 .. 9: head, amulet, body, key, gloves, gloves, rings, hands) */
static const signed char padi_rank[10] = { 0, 1, 2, 3, 4, 4, 7, 8, 5, 6 };

/* The highlight's move (pure): from target cur of n (centres rows[], cols[]; member[] and rank[] - a paper doll slot's
   place in the fixed order, -1 for the others) one step in the direction (dx, dy) - the nearest target whose centre lies
   that way, within a cone of twice the distance along (the distance along the direction plus twice the distance across
   it; a column counts as two rows); none: cur.  order: up / down from a paper doll slot go to the slot of that member one rank before / after (past the ends: the
   nearest target that way that is not his paper doll).  Returns the new target. */
int pad_inv_nav(const int *rows, const int *cols, const int *member, const int *rank, int n, int cur, int dx, int dy, int order)
{
    int k, best = -1, bd = 0, along, across, d, skip;
    if (n <= 0) return -1;
    if (cur < 0 || cur >= n) return 0;
    if (!dx && !dy) return cur;
    if (dx && dy) dy = 0;                   /* one axis: the horizontal one */
    if (order && dy && rank[cur] >= 0) {
        for (k = 0; k < n; k++)
            if (member[k] == member[cur] && rank[k] == rank[cur] + dy) return k;
    }
    for (k = 0; k < n; k++) {
        if (k == cur) continue;
        skip = order && dy && rank[cur] >= 0 && member[k] == member[cur] && rank[k] >= 0;
        if (skip) continue;
        if (dx) { along = 2 * (cols[k] - cols[cur]) * dx; across = rows[k] - rows[cur]; }
        else { along = (rows[k] - rows[cur]) * dy; across = 2 * (cols[k] - cols[cur]); }
        if (along <= 0) continue;
        if (across < 0) across = -across;
        if (across > 2 * along) continue;   /* outside the direction's cone (no jump across the screen's edge) */
        d = along + 2 * across;
        if (best < 0 || d < bd) { best = k; bd = d; }
    }
    return best >= 0 ? best : cur;
}

/* a point of hot spot k of the table t at which the click is that hot spot's: inside its box, in no box before it in the
   table (the click takes the first box that holds the point), not in the container window when one is open (the click
   goes there first); the one nearest the box's centre.  Returns 0 when there is none. */
static int padi_doll_point(const struct doll_hotspot *t, int k, int open, int *x, int *y)
{
    int cx = (t[k].x0 + t[k].x1) / 2, cy = (t[k].y0 + t[k].y1) / 2, r, i, j, px, py, ok, best = -1, bx = 0, by = 0, d;
    for (r = t[k].x0; r <= t[k].x1; r++)
        for (i = t[k].y0; i <= t[k].y1; i++) {
            px = r; py = i; ok = 1;
            for (j = 0; j < k && ok; j++) if (px >= t[j].x0 && px <= t[j].x1 && py >= t[j].y0 && py <= t[j].y1) ok = 0;
            if (ok && open && px >= PADI_WIN_ROW0 && px <= PADI_WIN_ROW1 && py >= PADI_WIN_COL0 && py <= PADI_WIN_COL1) ok = 0;
            if (!ok) continue;
            d = (px - cx) * (px - cx) + 4 * (py - cy) * (py - cy);
            if (best < 0 || d < best) { best = d; bx = px; by = py; }
        }
    if (best < 0) return 0;
    *x = bx; *y = by;
    return 1;
}

/* The targets of member m's column (pure but for the hot spot table): medium - his race's table (party_race_is_medium),
   sheet - his panel shows the character sheet, box_cap / box_per_col / box_y0 - the open container window's slots
   (box_cap 0: none open).  PADI_INTS ints per target into out (at most max); returns their number. */
int pad_inv_layout(int m, int medium, int sheet, int box_cap, int box_per_col, int box_y0, int *out, int max)
{
    const struct doll_hotspot *t = (const struct doll_hotspot *)(medium ? g_doll_hotspots_medium : g_doll_hotspots_small);
    int n = 0, k, c0 = m * 0x50, x, y, r1;
#define PADI_PUT(a, b, c, d1, e, f, g1, h1, i1) do { if (n < max) { int *o_ = out + PADI_INTS * n; o_[0] = a; o_[1] = b; o_[2] = c; o_[3] = d1; o_[4] = e; o_[5] = f; o_[6] = g1; o_[7] = h1; o_[8] = i1; n++; } } while (0)
    PADI_PUT(PADI_NAME, m, 0, 0, c0, 0x10, 0x50, 8, c0 + 0x28);
    /* lane 6.O: the status icons (inventory_panel_click: load rows 0x10 .. 0x27, columns 0x44 .. 0x4d; ailments rows 0x2b ..
       0x40, columns 0x39 .. 0x42; effects rows 0x2b .. 0x40, columns 0x44 .. 0x4d) - their screens wait for a click, which
       the pad's A or B gives (src/engine/input/events.c) */
    PADI_PUT(PADI_ICON, m, 0, 0x10, c0 + 0x44, 0x18, 0xa, 0x1b, c0 + 0x48);
    PADI_PUT(PADI_ICON, m, 1, 0x2b, c0 + 0x39, 0x16, 0xa, 0x35, c0 + 0x3d);
    PADI_PUT(PADI_ICON, m, 2, 0x2b, c0 + 0x44, 0x16, 0xa, 0x35, c0 + 0x48);
    if (sheet) return n;
    for (k = 0; k < 10; k++) {
        if (!padi_doll_point(t, k, box_cap > 0, &x, &y)) continue;
        r1 = t[k].x1;
        if (box_cap > 0 && x < PADI_WIN_ROW0 && r1 >= PADI_WIN_ROW0 && t[k].y1 >= PADI_WIN_COL0) r1 = PADI_WIN_ROW0 - 1;   /* the window covers the rest */
        PADI_PUT(PADI_DOLL, m, k, t[k].x0, c0 + t[k].y0, r1 - t[k].x0 + 1, t[k].y1 - t[k].y0 + 1, x, c0 + y);
    }
    for (k = 0; k < box_cap && box_per_col > 0; k++) {
        x = PADI_WIN_ROW0 + k / box_per_col * 0x22; y = c0 + box_y0 + k % box_per_col * 0x12;
        PADI_PUT(PADI_BOX, m, k, x, y, 0x20, 0x10, x + 0x10, y + 8);
    }
    for (k = 0; k < PACK_SLOTS; k++) {
        x = 0x129 + k / 4 * 0x22; y = c0 + 5 + k % 4 * 0x12;
        PADI_PUT(PADI_PACK, m, k, x, y, 0x20, 0x10, x + 0x10, y + 8);
    }
#undef PADI_PUT
    return n;
}

struct padi_target { int kind, member, id, row, col, h, w, crow, ccol; };
static struct padi_target padi_t[PADI_MAX];
static int padi_n, padi_cur;
static int padi_kind = PADI_PACK, padi_member = -1, padi_id;     /* the highlight (kept across the rebuilds of the list) */
static int padi_from_kind, padi_from_member, padi_from_id = -1;  /* where the item the pad lifted came from (-1: none) */
static int padi_lifted = -1, padi_order_at;                      /* the party order: the member lifted, the name bar at */
static int padi_st[4], padi_nav_held, padi_nav_dx, padi_nav_dy, padi_b_again;
static unsigned padi_prev;
static int padi_dx, padi_dy, padi_order, padi_delay = 5, padi_repeat = 1;
static int padi_msg_steps; static char padi_msg[40];

/* the targets of every member who is there, the highlight found again in them (gone: his name bar, else the first) */
static void padi_build(void)
{
    int m, k, n, d[PADI_INTS * 40], cap, per, y0;
    struct container_type *ct;
    padi_n = 0;
    for (m = 0; m < PARTY_SIZE; m++) {
        if (g->party[m].status & MEMBER_GONE) continue;
        cap = per = y0 = 0;
        if (g_open_container[m].kind != -1 && g_open_container[m].type >= 0) {
            ct = &g_container_types[g_open_container[m].type];
            cap = ct->capacity; per = ct->slots_per_col; y0 = ct->slot_y0;
        }
        n = pad_inv_layout(m, party_race_is_medium(m), pnl->member_sheet_mode[m] != 0, cap, per, y0, d, 40);
        for (k = 0; k < n && padi_n < PADI_MAX; k++) memcpy(&padi_t[padi_n++], d + PADI_INTS * k, sizeof padi_t[0]);
    }
    padi_cur = -1;
    for (k = 0; k < padi_n; k++) if (padi_t[k].kind == padi_kind && padi_t[k].member == padi_member && padi_t[k].id == padi_id) padi_cur = k;
    if (padi_cur < 0) for (k = 0; k < padi_n; k++) if (padi_t[k].kind == PADI_NAME && padi_t[k].member == padi_member) padi_cur = k;
    if (padi_cur < 0 && padi_n) padi_cur = 0;
    if (padi_cur >= 0) { padi_kind = padi_t[padi_cur].kind; padi_member = padi_t[padi_cur].member; padi_id = padi_t[padi_cur].id; }
}
static int padi_find(int kind, int m, int id) { int k; for (k = 0; k < padi_n; k++) if (padi_t[k].kind == kind && padi_t[k].member == m && padi_t[k].id == id) return k; return -1; }
static void padi_go(int k) { if (k >= 0 && k < padi_n) { padi_cur = k; padi_kind = padi_t[k].kind; padi_member = padi_t[k].member; padi_id = padi_t[k].id; } }

/* the item at target t (-1: none, a name bar), its identified flag */
static int padi_item(const struct padi_target *t, int *ident)
{
    const struct doll_hotspot *h; int slot, type, item = -1;
    *ident = 0;
    if (!t) return -1;
    switch (t->kind) {
    case PADI_PACK: item = g->party[t->member].inv[t->id]; *ident = party_slot_identified(t->member, t->id); break;
    case PADI_DOLL:
        h = (const struct doll_hotspot *)(party_race_is_medium(t->member) ? g_doll_hotspots_medium : g_doll_hotspots_small);
        slot = h[t->id].slot; item = g->party[t->member].inv[slot]; *ident = party_slot_identified(t->member, slot); break;
    case PADI_BOX:
        type = g_open_container[t->member].type;
        if (type < 0 || t->id >= g_container_types[type].capacity) return -1;
        item = P32_GET(g_container_types[type].slots)[t->id]; *ident = container_slot_identified(type, t->id); break;
    }
    return item;
}
static struct padi_target *padi_at(void) { return padi_cur >= 0 && padi_cur < padi_n ? &padi_t[padi_cur] : 0; }
/* lane 6.S: what the player sees of target t - its frame (*r, *c, *h, *w): a paper doll's hot spot holding an item, the
   item's picture as inventory_draw_paper_doll draws it (its visible part; the glove and the off hand mirrored on the right
   half of the panel, a ring in its box, the open container window as the window), a status icon's picture, the name's
   strip; every other place as it is */
static void padi_seen(const struct padi_target *t, int *r, int *c, int *h, int *w)
{
    const struct doll_hotspot *hs; int slot, item, small, row, sprite = -1, mirror = 0, cols, rr, cc, hh, ww; const unsigned char *pic;
    *r = t->row; *c = t->col; *h = t->h; *w = t->w;
    if (t->kind == PADI_NAME) { *w = 0x4d; return; }   /* the name's strip, inside the panel's dark right edge */
    if (t->kind == PADI_ICON) {             /* a status icon's picture where inventory_draw_portrait_box draws it (none: the place) */
        int res = t->id == 0 ? 0x11 : t->id == 1 ? 0x12 : 0x13, frame = t->id == 0 ? party_encumbrance_level(t->member) : 0;
        if (t->id == 1 && !(g->party[t->member].status & MEMBER_AILMENTS)) return;
        if (t->id == 2 && !g->party[t->member].effects) return;
        if (pad_res_extent(res, 2, frame, &rr, &cc, &hh, &ww)) { *r = (t->id ? 0x2a : 0x10) + rr; *c = t->member * 0x50 + (t->id == 1 ? 0x38 : 0x44) + cc; *h = hh; *w = ww; }
        return;
    }
    if (t->kind != PADI_DOLL) return;
    hs = (const struct doll_hotspot *)(party_race_is_medium(t->member) ? g_doll_hotspots_medium : g_doll_hotspots_small);
    slot = hs[t->id].slot; item = g->party[t->member].inv[slot];
    if (item < 0) return;
    small = party_race_is_medium(t->member) ^ 1;
    row = 0x72;
    switch (slot) {
    case SLOT_KEY: sprite = P32_GET(gw->item_types)[6].icon + gd->res_base_item_icons; row += small * 0x15; break;
    case SLOT_BODY: sprite = P32_GET(gw->item_types)[item].icon + gd->res_base_item_icons + small; break;
    case SLOT_AMULET: sprite = P32_GET(gw->item_types)[item].icon + gd->res_base_item_icons; row += small * 0x13; break;
    case SLOT_HEAD: sprite = P32_GET(gw->item_types)[item].icon + gd->res_base_item_icons; row += small * 0x14; break;
    case SLOT_GLOVES: sprite = P32_GET(gw->item_types)[item].icon + gd->res_base_item_icons; row += small * 0x12; mirror = hs[t->id].y0 >= 0x28; break;
    case SLOT_RING0: *r = 0xf8; *c = t->member * 0x50 + 3; *h = 0x20; *w = 0x10; return;
    case SLOT_RING1: *r = 0xf8; *c = t->member * 0x50 + 0x3d; *h = 0x20; *w = 0x10; return;
    case SLOT_HAND0: case SLOT_HAND1:
        if (slot == SLOT_HAND1 && g_open_container[t->member].kind != -1) return;
        sprite = P32_GET(gw->item_types)[item_is_key(item) ? 6 : item].icon + gd->res_base_item_icons + (item_is_key(item) ? 1 : 0);
        row += small * 0x12; mirror = slot == SLOT_HAND1; break;
    default: return;
    }
    pic = (const unsigned char *)res_get(sprite, 1);
    if (!pic || !pad_sprite_extent(pic, 0, &rr, &cc, &hh, &ww)) return;
    cols = pic[6] * 8;
    if (mirror) cc = cols - cc - ww;        /* drawn mirrored, its right edge at the panel's column 0x50 (0x4f the off hand) */
    *r = row + rr; *h = hh; *w = ww;
    *c = t->member * 0x50 + (mirror ? (slot == SLOT_HAND1 ? 0x4f : 0x50) - cols : 0) + cc;
}
static void padi_say(const char *s) { strncpy(padi_msg, s, sizeof padi_msg - 1); padi_msg[sizeof padi_msg - 1] = 0; padi_msg_steps = PADI_MSG_STEPS; }

/* the mouse's click at (row, col) with the buttons `mode`, as ui_click_dispatch hands a click to this screen */
static void padi_click(int row, int col, int mode)
{
    pnt->save_rects[0].x = -1; pnt->save_rects[0].y = -1; pnt->save_rects[0].w = -1; pnt->save_rects[0].h = -1;
    inventory_panel_click(row, col, mode);
}
static void padi_click_t(const struct padi_target *t) { padi_click(t->crow, t->ccol, CLICK_LEFT); padi_build(); }
static int padi_held(void) { return pnt->cursor.held_item; }
/* the first free pack slot of member m (-1: none) */
static int padi_free_pack(int m) { int k; if (g->party[m].status & MEMBER_GONE) return -1; for (k = 0; k < PACK_SLOTS; k++) if (g->party[m].inv[k] == -1) return k; return -1; }
/* the carried item placed by a click on the first free pack slot of member `first`, then of the others; 1 when placed */
static int padi_stow(int first)
{
    int i, m, s;
    for (i = 0; i < PARTY_SIZE && padi_held() != -1; i++) {
        m = (first + i) % PARTY_SIZE;
        if ((s = padi_free_pack(m)) < 0) continue;
        padi_click(0x129 + s / 4 * 0x22 + 0x10, m * 0x50 + 5 + s % 4 * 0x12 + 8, CLICK_LEFT);
    }
    padi_build();
    return padi_held() == -1;
}
/* the screen left: the right click at member m's portrait (it falls through to inventory_panel_click's end) */
static void padi_leave(int m)
{
    if (m < 0 || m >= PARTY_SIZE) m = 0;
    padi_lifted = -1;
    padi_click(0x30, m * 0x50 + 0x30, CLICK_RIGHT);
}
/* the item at target t lifted onto the cursor (nothing carried); 1 when it is carried afterwards */
static int padi_lift(const struct padi_target *t)
{
    int ident, item = padi_item(t, &ident), kind = t->kind, m = t->member, id = t->id;
    if (item == -1 || padi_held() != -1) return 0;
    padi_click_t(t);
    if (padi_held() == -1) return 0;
    padi_from_kind = kind; padi_from_member = m; padi_from_id = id;
    return 1;
}
/* B with a carried item: back where the pad lifted it (if that place is empty), else stowed; 1 when the cursor is empty */
static int padi_put_back(void)
{
    int k, ident;
    if (padi_from_id >= 0 && (k = padi_find(padi_from_kind, padi_from_member, padi_from_id)) >= 0 && padi_item(&padi_t[k], &ident) == -1) padi_click_t(&padi_t[k]);
    padi_from_id = -1;
    if (padi_held() != -1) padi_stow(padi_member >= 0 ? padi_member : 0);
    return padi_held() == -1;
}

/* the party order (party_swap_members without its waits for the mouse): member m lifted - framed as the game frames him */
static void padi_order_lift(int m)
{
    gfx_set_draw_page(g_draw_page);
    g_panel_selected = m;
    g_panel_y = m * 0x50;
    inventory_redraw_member(m);
    gfx_page_copy_region(g_draw_page, 0, m * 0x50, 0x190, 0x50);
    padi_lifted = m; padi_order_at = m;
}
/* ... placed at `other` (the same: put down where he was) - what party_swap_members does after its second click */
static void padi_order_place(int member, int other)
{
    struct open_container open;
    int mode;
    padi_lifted = -1;
    gfx_set_draw_page(g_draw_page);
    g_panel_selected = -1;
    if (other == member) {
        g_panel_y = member * 0x50;
        inventory_redraw_member(member);
        gfx_page_copy_region(g_draw_page, 0, member * 0x50, 0x190, 0x50);
    } else {
        pnl->spellpanel_open[0] = 0;
        pnl->spellpanel_open[1] = 0;
        party_members_swap(member, other);
        mode = pnl->member_sheet_mode[member];
        pnl->member_sheet_mode[member] = pnl->member_sheet_mode[other];
        pnl->member_sheet_mode[other] = mode;
        open = g_open_container[member];
        g_open_container[member] = g_open_container[other];
        g_open_container[other] = open;
        g_panel_y = member * 0x50;
        inventory_redraw_member(member);
        gfx_page_copy_region(g_draw_page, 0, member * 0x50, 0x190, 0x50);
        g_panel_y = other * 0x50;
        inventory_redraw_member(other);
        gfx_page_copy_region(g_draw_page, 0, other * 0x50, 0x190, 0x50);
    }
    ui_click_flush();
    padi_member = other; padi_kind = PADI_NAME; padi_id = 0;
    padi_build();
}

/* X: quick equip / unequip at target t (nothing carried) */
static void padi_equip(const struct padi_target *t)
{
    int ident, item = padi_item(t, &ident), m = t->member, cls, left = 1, s, kind = t->kind, id = t->id, k;
    struct padi_target src;
    if (item == -1 || padi_held() != -1) return;
    if (kind == PADI_DOLL) {                /* unequip: into the first free pack slot */
        if ((s = padi_free_pack(m)) < 0) { padi_say("NO ROOM IN THE PACK"); return; }
        if (!padi_lift(t)) return;
        padi_click(0x129 + s / 4 * 0x22 + 0x10, m * 0x50 + 5 + s % 4 * 0x12 + 8, CLICK_LEFT);
        padi_from_id = -1;
        padi_build();
        return;
    }
    cls = P32_GET(gw->item_types)[item].cls;
    if (cls == ITEM_CLASS_RING) left = !(g->party[m].inv[SLOT_RING0] != -1 && g->party[m].inv[SLOT_RING1] == -1);
    else if (!item_is_key(item)) left = !(g->party[m].inv[SLOT_HAND0] != -1 && g->party[m].inv[SLOT_HAND1] == -1);
    src = *t;
    if (!padi_lift(t)) return;
    padi_click(0x80, m * 0x50 + (left ? 0x10 : 0x40), CLICK_LEFT);   /* the paper doll: the game picks the slot by the class */
    padi_build();
    if (padi_held() == item) padi_say("CANNOT EQUIP");
    if (padi_held() != -1 && (k = padi_find(kind, m, id)) >= 0) padi_click_t(&padi_t[k]);   /* refused, or what it replaced */
    else if (padi_held() != -1 && kind == PADI_PACK) padi_click_t(&src);
    if (padi_held() != -1) padi_stow(m);
    if (padi_held() == -1) padi_from_id = -1;
}

/* The main loop's module, once per step of the screen: the highlight's direction this step (dx, dy: -1, 0, 1 - the D-pad
   or the left stick), the doll order setting, the repeat of a held direction (pad-step-delay, pad-step-repeat) */
void pad_inv_input(int dx, int dy, int order, int delay, int repeat) { padi_dx = dx; padi_dy = dy; padi_order = order; padi_delay = delay; padi_repeat = repeat; }

/* inventory_loop, entering the screen: the highlight on the pack of the member of the last wheel action (else the first
   who is there), the buttons held now used up (the Back that opened the screen) */
void pad_inv_begin(void)
{
    unsigned bits; int hold, m;
    pad_ui_get(&bits, &hold);
    padi_prev = bits;
    memset(padi_st, 0, sizeof padi_st);
    padi_st[2] = (int)bits; padi_st[0] = (bits & PADUI_INTERACT) ? -1 : 0;
    padi_lifted = -1; padi_from_id = -1; padi_msg_steps = 0; padi_nav_held = 0; padi_nav_dx = padi_nav_dy = 0; padi_b_again = 0;
    m = g_pad_last_member >= 0 && g_pad_last_member < PARTY_SIZE ? g_pad_last_member : 0;
    if (g->party[m].status & MEMBER_GONE) for (m = 0; m < PARTY_SIZE - 1 && (g->party[m].status & MEMBER_GONE); m++) ;
    padi_kind = PADI_PACK; padi_member = m; padi_id = 0;
    padi_build();
}

/* lane 6.O: a wait of the screen (a status screen: its "click to continue") read the pad - the buttons held now are used
   up (the press that ended the wait is no click here) */
void pad_inv_after_wait(void)
{
    unsigned bits; int hold;
    pad_ui_get(&bits, &hold);
    padi_prev = bits;
    padi_st[2] = (int)bits; if (bits & PADUI_INTERACT) padi_st[0] = -1;
}

/* The main loop's module, once per step of the screen (after pad_ui_input and pad_inv_input): this step's action.
   Returns the PAD_ACT_* of the A machine (for the tests). */
int pad_inv_act(void)
{
    unsigned bits, pressed; int hold, act, member = -1, ident, item, k, m, n, rows[PADI_MAX], cols[PADI_MAX], mem[PADI_MAX], rank[PADI_MAX];
    struct padi_target *t;
    pad_ui_get(&bits, &hold);
    pressed = bits & ~padi_prev;
    padi_prev = bits;
    if (g_ui_screen != UI_SCREEN_INVENTORY) return 0;
    if (padi_msg_steps > 0 && --padi_msg_steps == 0) padi_b_again = 0;
    padi_build();
    t = padi_at();
    if (padi_lifted >= 0) {                 /* the party order: the name bars, A places, B / Back put him back */
        if (pressed & (PADUI_CANCEL | PADUI_INVENTORY)) { padi_order_place(padi_lifted, padi_lifted); return 0; }
        if (pressed & PADUI_INTERACT) { padi_order_place(padi_lifted, padi_order_at); padi_st[0] = -1; return 0; }
        k = (pressed & PADUI_PREV) ? -1 : (pressed & PADUI_NEXT) ? 1 : 0;
        if (!k && (padi_dx != padi_nav_dx || !padi_dx)) padi_nav_held = 0;
        padi_nav_dx = padi_dx;
        if (!k && padi_dx && pad_step_due(&padi_nav_held, padi_delay, padi_repeat)) k = padi_dx;
        if (k && padi_order_at + k >= 0 && padi_order_at + k < PARTY_SIZE) padi_order_at += k;
        padi_st[2] = (int)bits;
        return 0;
    }
    item = padi_item(t, &ident);
    act = pad_ui_map(padi_st, bits & (PADUI_INTERACT | PADUI_CANCEL | PADUI_MEMBERS), hold,
                     t && t->kind != PADI_NAME && item != -1 && padi_held() == -1, &member);
    switch (act) {
    case PADI_ACT_TAP:                      /* the click at the highlight */
        if (!t) break;
        if (t->kind == PADI_ICON) { padi_click_t(t); break; }   /* lane 6.O: a status screen (it waits for its own click) */
        if (t->kind == PADI_NAME) {
            if (padi_held() == -1) padi_order_lift(t->member);
            break;
        }
        if (padi_held() == -1) { padi_lift(t); break; }
        k = padi_held();
        padi_click_t(t);
        if (padi_held() == -1) padi_from_id = -1;
        else if (padi_held() == k) padi_say("NOT HERE");
        else { padi_from_kind = padi_kind; padi_from_member = padi_member; padi_from_id = padi_id; }   /* swapped: the new one came from here */
        break;
    case PADI_ACT_MEMBER:                   /* the item given to `member` */
        if (!t || item == -1 || padi_held() != -1) break;
        if ((k = padi_free_pack(member)) < 0) { padi_say("NO ROOM"); break; }
        if (!padi_lift(t)) break;
        padi_click(0x129 + k / 4 * 0x22 + 0x10, member * 0x50 + 5 + k % 4 * 0x12 + 8, CLICK_LEFT);
        padi_build();
        if (padi_held() != -1) padi_put_back();
        padi_from_id = -1;
        break;
    }
    if (act == PADI_ACT_CHOOSE || act == PADI_ACT_MEMBER || act == PADI_ACT_CANCEL || padi_st[1]) return act;     /* the give chooser's */
    if (g_ui_screen != UI_SCREEN_INVENTORY) return act;
    if (pressed & (PADUI_CANCEL | PADUI_INVENTORY)) {
        if (padi_held() == -1) { padi_leave(padi_member); return act; }
        if (padi_b_again && padi_msg_steps) { padi_leave(padi_member); return act; }   /* the second B: left with it carried */
        if (!padi_put_back()) { padi_say("NO ROOM: LT DROPS, B LEAVES"); padi_b_again = 1; }
        return act;
    }
    if ((pressed & PADUI_ATTACK) && t) padi_equip(t);
    if (pressed & PADUI_USE) {
        k = padi_held() != -1 ? padi_held() : item;
        if (k != -1) pad_fav_set(k, !pad_fav_is(k));
    }
    if (pressed & (PADUI_LEFT_HAND | PADUI_RIGHT_HAND)) {
        if (padi_held() == -1 && t && item != -1) padi_lift(t);
        if ((k = padi_held()) != -1) {
            ident = pnt->cursor.held_identified;
            padi_from_id = -1;
            if (pressed & PADUI_LEFT_HAND) floor_item_drop(0x80, k, ident, gw->party_x, gw->party_y, 1, 1);   /* the screen's D key */
            else {
                padi_leave(padi_member);
                if (g_ui_screen != UI_SCREEN_INVENTORY) { thrown_item_throw(k, ident, 0x80, -1); cursor_set_held_item(-1, 0); }   /* the view's click */
                return act;
            }
            padi_build();
        }
    }
    if ((pressed & (PADUI_SHEET | PADUI_SHEET_ALL)) && padi_member >= 0) {
        padi_click(0x52, padi_member * 0x50 + 0x43, (pressed & PADUI_SHEET) ? CLICK_LEFT : CLICK_RIGHT);
        padi_build();
    }
    if ((pressed & (PADUI_PREV | PADUI_NEXT)) && padi_member >= 0) {
        for (k = 1; k < PARTY_SIZE; k++) {
            m = ((padi_member + ((pressed & PADUI_NEXT) ? k : -k)) % PARTY_SIZE + PARTY_SIZE) % PARTY_SIZE;
            if (g->party[m].status & MEMBER_GONE) continue;
            n = padi_find(padi_kind, m, padi_id);
            padi_go(n >= 0 ? n : padi_find(PADI_NAME, m, 0));
            break;
        }
    }
    /* the highlight's move: at the direction's edge, then repeated as a held stick repeats (not while A is held) */
    if ((!padi_dx && !padi_dy) || padi_dx != padi_nav_dx || padi_dy != padi_nav_dy) padi_nav_held = 0;
    padi_nav_dx = padi_dx; padi_nav_dy = padi_dy;
    if ((padi_dx || padi_dy) && padi_st[0] == 0 && pad_step_due(&padi_nav_held, padi_delay, padi_repeat) && padi_cur >= 0) {
        for (k = 0; k < padi_n; k++) {
            rows[k] = padi_t[k].crow; cols[k] = padi_t[k].ccol; mem[k] = padi_t[k].member;
            rank[k] = padi_t[k].kind == PADI_DOLL ? padi_rank[padi_t[k].id] : -1;
        }
        padi_go(pad_inv_nav(rows, cols, mem, rank, padi_n, padi_cur, padi_dx, padi_dy, padi_order));
    }
    return act;
}

/* the name of a paper doll slot (an empty one on the line); the left ones are those the 3D view's Weapons wheel calls
   left (hand 0, LT), as the doll shows them (hand 0 and ring 0 on the panel's left side) */
static const char *padi_slot_name(int slot)
{
    switch (slot) {
    case SLOT_RING0: return "LEFT RING";
    case SLOT_RING1: return "RIGHT RING";
    case SLOT_HAND0: return "LEFT HAND";
    case SLOT_HAND1: return "RIGHT HAND";
    case SLOT_BODY: return "BODY";
    case SLOT_HEAD: return "HEAD";
    case SLOT_AMULET: return "AMULET";
    case SLOT_KEY: return "KEY / QUIVER";
    case SLOT_GLOVES: return "GLOVES";
    }
    return "SLOT";
}
static void padi_item_name(char *b, int item, int ident)
{
    sprintf(b, "%.28s", P32_GET(gw->item_types)[item].name);
    if (ident && P32_GET(gw->item_types)[item].enchantment) sprintf(b + strlen(b), " +%d", P32_GET(gw->item_types)[item].enchantment);
}
/* The line of the screen's overlay (pad_overlay_label on this screen): a message of the pad, the give chooser's
   question, the party order's, else the highlighted item (name, "+N" identified and enchanted) or empty place - after
   the carried item's name and ">" while one is carried.  Returns the length (at most max - 1). */
int pad_inv_label(char *out, int max)
{
    char b[96], c[48]; int ident, item, n, slot;
    struct padi_target *t;
    if (max <= 0) return 0;
    b[0] = 0;
    padi_build();
    t = padi_at();
    if (padi_msg_steps > 0) strcpy(b, padi_msg);
    else if (padi_lifted >= 0) sprintf(b, "MOVE %.15s HERE? A: YES B: NO", g->party[padi_lifted].name);
    else if (padi_st[1] && (item = padi_item(t, &ident)) != -1) { padi_item_name(c, item, ident); sprintf(b, "GIVE %.24s TO?", c); }
    else if (t) {
        if (padi_held() != -1) { padi_item_name(c, padi_held(), pnt->cursor.held_identified); sprintf(b, "%.20s > ", c); }
        item = padi_item(t, &ident);
        if (t->kind == PADI_NAME) sprintf(b + strlen(b), "%.15s: ORDER", g->party[t->member].name);
        else if (t->kind == PADI_ICON) strcat(b, t->id == 0 ? "LOAD" : t->id == 1 ? "AILMENTS" : "EFFECTS");   /* lane 6.O */
        else if (item != -1) { padi_item_name(c, item, ident); strcat(b, c); }
        else if (t->kind == PADI_DOLL) {
            slot = ((const struct doll_hotspot *)(party_race_is_medium(t->member) ? g_doll_hotspots_medium : g_doll_hotspots_small))[t->id].slot;
            sprintf(b + strlen(b), "EMPTY %s", padi_slot_name(slot));
        } else strcat(b, t->kind == PADI_BOX ? "EMPTY CONTAINER SLOT" : "EMPTY PACK SLOT");
    }
    n = (int)strlen(b);
    if (n > max - 1) n = max - 1;
    memcpy(out, b, (size_t)n); out[n] = 0;
    return n;
}

/* The screen's overlay (pad_overlay_describe on this screen; drawn anywhere on the picture - pad_overlay_screen): the
   line over the description bar (a dim field behind it), the highlight's frame (dim on an empty place), the carried item's
   picture at the highlight while the cursor is hidden for the pad, the give chooser's frames round the members' columns
   with their D-pad marks, the party order's frame round the name bar he would go to, and a star on every item of a
   favourite number in sight (the pack, the paper doll, the container window, the carried item).  PADOVL_INTS ints per
   item; returns their number. */
int pad_inv_describe(int *out, int max)
{
    int n = 0, k, m, ident, item, col, row, f[4], sr, sc, sh, sw;
    struct padi_target *t;
#define PADI_OUT(a, b, c, d1, e, f, g1) do { if (n < max) { out[0] = a; out[1] = b; out[2] = c; out[3] = d1; out[4] = e; out[5] = f; out[6] = g1; out += PADOVL_INTS; n++; } } while (0)
    padi_build();
    t = padi_at();
    PADI_OUT(PADOVL_FILL, 0, PADOVL_DIM, 0, 0x62, 320, 0x10);
    PADI_OUT(PADOVL_TEXT, 0, padi_msg_steps > 0 ? PADOVL_HIGHLIGHT : PADOVL_WHITE, 4, 0x63, 312, 14);
    if (padi_lifted >= 0) PADI_OUT(PADOVL_FRAME, 0, PADOVL_HIGHLIGHT, padi_order_at * 0x50, 0, 0x50, 0x10);
    else if (padi_st[1]) {
        for (m = 0; m < PARTY_SIZE; m++) {
            if (g->party[m].status & MEMBER_GONE) continue;
            PADI_OUT(PADOVL_FRAME, 0, PADOVL_HIGHLIGHT, m * 0x50, 0, 0x50, 400);
            PADI_OUT(PADOVL_MEMBER, m, PADOVL_HIGHLIGHT, m * 0x50 + 0x21, 0x40, 0x0e, 0x1c);
        }
    } else if (t) {
        item = padi_item(t, &ident);
        padi_seen(t, &sr, &sc, &sh, &sw);   /* lane 6.S: just outside what is seen (include/padui.h) */
        PADOVL_ROUND(sr, sc, sh, sw, f);
        PADI_OUT(PADOVL_FRAME, 0, t->kind == PADI_NAME || t->kind == PADI_ICON || item != -1 ? PADOVL_HIGHLIGHT : PADOVL_DIM, f[0], f[1], f[2], f[3]);
        if (padi_held() != -1 && g_pad_cursor_hidden) {
            col = t->ccol; row = t->crow;
            if (col + 16 > 320) col = 320 - 16;
            if (row + 32 > 400) row = 400 - 32;
            PADI_OUT(PADOVL_ICON, padi_held(), PADOVL_WHITE, col, row, 16, 32);
            if (pad_fav_is(padi_held())) PADI_OUT(PADOVL_STAR, 0, PADOVL_HIGHLIGHT, col + 10, row, 6, 10);
        }
    }
    for (k = 0; k < padi_n; k++) {          /* the favourites' stars (one per slot: the gloves' second hot spot has none) */
        if (padi_t[k].kind == PADI_NAME || padi_t[k].kind == PADI_ICON || (padi_t[k].kind == PADI_DOLL && padi_t[k].id == 5)) continue;
        if ((item = padi_item(&padi_t[k], &ident)) == -1 || !pad_fav_is(item)) continue;
        PADI_OUT(PADOVL_STAR, 0, PADOVL_HIGHLIGHT, padi_t[k].col + padi_t[k].w - 7, padi_t[k].row + 1, 6, 10);
    }
#undef PADI_OUT
    return n;
}

/* for the tests: out[0..6] = the highlight's kind, member, id, the party order's member lifted and name bar, the give
   chooser open, the targets; returns the kind */
int pad_inv_get(int *out)
{
    padi_build();
    out[0] = padi_kind; out[1] = padi_member; out[2] = padi_id; out[3] = padi_lifted; out[4] = padi_order_at; out[5] = padi_st[1]; out[6] = padi_n;
    return padi_kind;
}
/* for the tests: the highlight put on target (kind, m, id); 1 when there is one */
int pad_inv_set(int kind, int m, int id)
{
    int k;
    padi_build();
    if ((k = padi_find(kind, m, id)) < 0) return 0;
    padi_go(k);
    return 1;
}
#endif
