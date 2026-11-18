#include "farproc.h"
/* BSS: the uninitialised data of this module (docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
struct doll_hotspot *g_doll_hotspots;
/* BSS end */
#include "codes.h"
#include "c2amap.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2inv.h"
#include "c2items.h"
#include "c2lib.h"
#include "c2party.h"
#include "c2pf.h"
#include "c2spbook.h"
#include "c2story.h"
#include "c2world.h"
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
#define CLICK_LEFT          1
#define CLICK_RIGHT         2
/* Ailment bits of the member status (MEMBER_POSSESSED .. MEMBER_PARALYSED). */
#define MEMBER_AILMENTS     0x1f00
/* Equipment slots of struct party_member.inv[] beyond those of codes.h. */
#define SLOT_AMULET         18
#define SLOT_KEY            19          /* the one slot that takes keys */
#define SLOT_GLOVES         20
/* Record layout of the item table (struct item_type, records.h) and the container kinds of struct container_type.kind. */
#define ITEM_SIZE           0x41
#define ITEM_OFS_ICON       0x2d
#define ITEM_OFS_CLASS      0x2f
#define ITEM_OFS_WEIGHT     0x30
#define ITEM_OFS_SUB        0x31        /* container type or charges */
#define ITEM_OFS_UNK_32     0x32        /* short; non-zero for magic items (with the enchantment) */
#define ITEM_OFS_AC         0x34
#define ITEM_OFS_ENCHANT    0x37
#define CONTAINER_KIND_BULLETS 3        /* sling pouch: takes only ITEM_CLASS_BULLET */
#define CONTAINER_KIND_SCROLLS 4        /* scroll case: only ITEM_CLASS_SCROLL */
#define CONTAINER_KIND_KEYS 5           /* key ring: only ITEM_CLASS_KEY */
#define CONTAINER_KIND_ARROWS 6         /* quiver: only ITEM_CLASS_ARROW */
/* Items this module treats specially. */
#define ITEM_RING_ARMOUR    0x46        /* ring that improves armour class by 1 */
#define ITEM_RING_SPELL_SLOTS 0x48      /* ring whose removal refits the mage's spell slots */
#define ITEM_BRACERS        0x51        /* worn in the glove slot: armour class 5 without body armour */
#define ITEM_STRENGTH_GLOVES 0x54       /* glove-slot item that sets strength to 20 while worn */
#define ITEM_DEXTERITY_GLOVES 0x53      /* glove-slot item with +1 dexterity */
#define ITEM_SPELL_BOOK     0xa6        /* target of a mage scroll */
#define ITEM_SCROLL_FIRST   0xa7        /* mage spell scrolls 0xa7 .. 0xc9, one per spell of levels 1 - 6 */
#define ITEM_SCROLL_LAST    0xc9
#define ITEM_SPELL_ITEM_FIRST 0x7e      /* the nine spell items 0x7e .. 0x86 never move once in a slot */
#define ITEM_SPELL_ITEM_LAST 0x86

/* Views of the first record of g_container_types (record of 10 bytes: container kind +4, slot list pointer +5,
   identified bits +9), of g_encumbrance_limits and of g_open_container. */
#define g_container_type0_kind ((unsigned char *)((char *)g_container_types + 0x4)) /* STANDIN: cast view that reproduces the original declaration of the object */
#define g_container_type0_slots_v (*(short * *)((char *)g_container_types + 0x5)) /* STANDIN: cast view that reproduces the original declaration of the object */
#define g_container_type0_slots_p g_container_type0_slots_v /* STANDIN: cast view that reproduces the original declaration of the object */
#define g_container_type0_idflags (*(unsigned char *)((char *)g_container_types + 0x9)) /* STANDIN: cast view that reproduces the original declaration of the object */
#pragma pack(1)
#pragma pack()
extern struct container_type g_container_types[];
extern unsigned short g_encumbrance_limits[][5];
#define g_encumbrance_limit_max0 (*(unsigned short *)((char *)g_encumbrance_limits + 0x8)) /* STANDIN: cast view that reproduces the original declaration of the object */
#define g_open_container0_type ((unsigned char *)((char *)g_open_container + 0x1)) /* STANDIN: cast view that reproduces the original declaration of the object */
#define g_open_container0_st_signed ((signed char *)((char *)g_open_container + 0x2)) /* STANDIN: cast view that reproduces the original declaration of the object */
#define g_open_container0_st g_open_container0_st_signed /* STANDIN: cast view that reproduces the original declaration of the object */
#define g_open_container0_item ((unsigned char *)((char *)g_open_container + 0x3)) /* STANDIN: cast view that reproduces the original declaration of the object */
#include "world.h"
#include "chars.h"

/* party_wears_body_armour: 1 when the member wears an item of class ITEM_CLASS_ARMOUR in the body slot (a cloak in
   that slot does not count), else 0. Used by the armour class rules (bracers, armor spell cap) and the spell casting
   checks. */
int party_wears_body_armour(int member)
{
    int body_item = g_party[member].inv[SLOT_BODY];
    if (body_item != -1 && ((unsigned char *)g_item_types)[body_item * ITEM_SIZE + ITEM_OFS_CLASS] == ITEM_CLASS_ARMOUR) return 1; /* STANDIN: if / return 1 / return 0 instead of the returned condition - orders the member * MEMBER_SIZE / body_item tie as the original under -oa */
    return 0;
}

/* party_effective_hp: Hit points of the member as the health bars show them: current hit points plus the two pools
   that absorb damage before them (the temporary hit points and the extra absorbing pool). */
int party_effective_hp(int member)
{
    int total = g_party[member].hp;
    total += g_party[member].absorb_extra;
    total += g_party[member].temp_hp;
    return total;
}

/* item_armour_enchant_bonus: Armour class bonus from the enchantment of an item: -enchantment for the armour classes
   (shield 2 .. cloak 8), 0 for any other class and for no item (-1). Lower armour class is better in AD&D 2nd
   edition, so a +2 shield gives -2. */
#include "world.h"

int item_armour_enchant_bonus(int item)
{
    unsigned char *record; int bonus, cls;
    if (item == -1) return 0;
    bonus = 0;
    { int tmp; tmp = item; item = tmp; } /* STANDIN: copy out and back on the item number, its memory temp gets savings so the item-table load temps keep their order under -oa */
    record = (unsigned char *)g_item_types + item * ITEM_SIZE;
    cls = record[ITEM_OFS_CLASS];
    if (cls >= ITEM_CLASS_SHIELD && cls <= ITEM_CLASS_CLOAK) bonus = -record[ITEM_OFS_ENCHANT];
    { int tmp; tmp = bonus; bonus = tmp; } /* STANDIN: copy out and back, +4 savings for the bonus so it sorts ahead of cls and the item copy (EDX as in the original) under -oa */
    return bonus;
}

/* item_armour_ac_value: Armour class value of one worn item: its base value (signed byte, -ac_bonus is what the
   description shows) plus the enchantment bonus; 0 for no item (-1). */
#include "world.h"

int item_armour_ac_value(int item)
{
    int value;
    if (item == -1) return 0;
    value = *(signed char *)(((char *)g_item_types) + item * ITEM_SIZE + ITEM_OFS_AC);
    value += item_armour_enchant_bonus(item);
    return value;
}

#include "world.h"
#define party_bytes ((char *)&g_party)

 extern signed char g_dex_adj_and_slot_store[];   /* the table is indexed from 1: g_dex_adj_and_slot_store - 1 is the dexterity table */
#define MEMBER_S16(m, o) (*(short *)(party_bytes + (m) * MEMBER_SIZE + (o)))

/* party_armour_class: Armour class of a member (AD&D 2nd edition: descending, lower is better): the base value of the
   record, plus the armour (body slot), helm and shield / hand items, the dexterity adjustment, +1 / +3 for the heavy
   / severe encumbrance bands, with the armor spell (effect bit 1) capping a worse class at 6 when no body armour is
   worn, -2 with dragon scales and -1 with the ring of protection. Bracers (glove slot) give class 5 and then add
   their enchantment, when no body armour is worn.
   Record offsets: +0x1b base class, +0x35 current dexterity, +0x5c / +0x5e the hands, +0x60 body, +0x62 head,
   +0x68 glove slot, +0x132 effect bits. */
int party_armour_class(int member)
{
    int hand_item, band, ac, effects;
    ac = *(signed char *)(party_bytes + member * MEMBER_SIZE + 0x1b);
    ac += item_armour_ac_value(MEMBER_S16(member, 0x60));
    if (MEMBER_S16(member, 0x68) == ITEM_BRACERS && !party_wears_body_armour(member)) {
        if (ac > 5) ac = 5;
        ac += item_armour_enchant_bonus(MEMBER_S16(member, 0x60));
    }
    ac += item_armour_ac_value(MEMBER_S16(member, 0x62));
    ac += (g_dex_adj_and_slot_store - 1)[*(unsigned char *)(party_bytes + member * MEMBER_SIZE + 0x35)];
    hand_item = MEMBER_S16(member, 0x5c);
    if (hand_item != -1 && member_hand_usable(member, 0)) ac += item_armour_ac_value(hand_item);
    hand_item = MEMBER_S16(member, 0x5e);
    if (hand_item != -1 && member_hand_usable(member, 1)) ac += item_armour_ac_value(hand_item);
    band = party_encumbrance_level(member);
    if (band == 3) ac++;
    if (band == 4) ac += 3;
    effects = *(int *)(party_bytes + member * MEMBER_SIZE + 0x132);
    if ((effects & EFFECT_ARMOUR) && ac > 6 && !party_wears_body_armour(member)) ac = 6;
    if (effects & EFFECT_DRAGON_SCALES) ac -= 2;
    if (party_wears_ring(member, ITEM_RING_ARMOUR)) ac--;
    return ac;
}

#undef party_bytes
#undef MEMBER_S16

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
unsigned char party_slot_identified(int member, int slot) { return (g_party[member].identified & (1 << slot)) >> slot; }

/* party_set_slot_identified: Set (identified 1) or clear (0) the identified flag of an inventory slot of the member;
   does nothing when the slot is empty. */
#define g_member0_inv (*(short *)((char *)&g_party + 64)) /* STANDIN: view, g_party + 0x40 */

void party_set_slot_identified(int member, int slot, int identified)
{
    if (((short *)((char *)&g_member0_inv + member * MEMBER_SIZE))[slot] != -1) {
        g_party[member].identified &= ~(1 << slot);
        g_party[member].identified |= identified << slot;
    }
}

/* container_slot_identified: 1 when the item in the given slot of a container type is identified (bit slot of the
   identified mask byte of the type), else 0. The flags live in the type, not in the item: containers of one type
   share one contents list. */
unsigned char container_slot_identified(int type, int slot) { return (*((unsigned char *)&g_container_type0_idflags + type * 10) & (1 << slot)) >> slot; }

#define CONTAINER_ID_FLAGS(type) (*((unsigned char *)&g_container_type0_idflags + (type) * 10))
/* container_set_slot_identified: Set (identified 1) or clear (0) the identified bit of a slot of a container type. */
void container_set_slot_identified(int type, int slot, int identified)
{
    CONTAINER_ID_FLAGS(type) &= ~(1 << slot);
    CONTAINER_ID_FLAGS(type) |= identified << slot;
}

#undef CONTAINER_ID_FLAGS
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
    if (g_party[member].inv[SLOT_RING0] == item) return 1;
    if (g_party[member].inv[SLOT_RING1] == item) return 1;
    return 0;
}

/* inventory_draw_item_icon: Draw the inventory icon (sprite) of an item at (x, y); while detect magic is active a
   magic item (non-zero enchantment or non-zero magic field) is drawn through the magic tint palette. */
#include "world.h"
extern void gfx_draw_res_remap(int, int, int, int, int, void *); extern void gfx_draw_res(int, int, int, int, int);
extern short g_detect_magic_count[]; /* STANDIN: declared as an array - under -oa the scalar is a zero-savings memory node that flips the item-offset tie; the element is none, same compare */ extern unsigned char g_status_tint_5[];
void inventory_draw_item_icon(int x, int y, int sprite, int item)
{
    if (g_detect_magic_count[0]) { /* STANDIN: element 0 of the array view */
        unsigned char *record = ((unsigned char *)g_item_types) + item * ITEM_SIZE;
        if (record[ITEM_OFS_ENCHANT] || *(short *)(record + ITEM_OFS_UNK_32)) { gfx_draw_res_remap(0, x, y, sprite, 1, g_status_tint_5); return; }
    }
    gfx_draw_res(0, x, y, sprite, 1);
}

/* party_race_is_medium: 0 for the small races (halfling, gnome, dwarf), 1 otherwise: selects the paper-doll variant
   and the hot-spot table of the doll. */
int party_race_is_medium(int member)
{
    if (g_party[member].race == RACE_DWARF || g_party[member].race == RACE_GNOME || g_party[member].race == RACE_HALFLING) return 0;
    return 1;
}

/* item_container_holds: 1 when the container item is the searched item or contains it, looking through nested
   containers (recursive); 0 otherwise. */
#include "world.h"
  extern struct container_type g_container_types[];
int item_container_holds(short container, short item)
{
    int k, type; short *slots; char *record;
    if (container == item) return 1;
    record = ((char *)g_item_types) + container * ITEM_SIZE;
    if ((unsigned char)record[ITEM_OFS_CLASS] == ITEM_CLASS_CONTAINER) {
        type = (signed char)record[ITEM_OFS_SUB];
        { int tmp; tmp = type; type = tmp; } /* STANDIN: copy out and back, +4 savings for the container type so the item-offset temps keep the original order under -oa */
        slots = *(short **)((char *)&g_container_type0_slots_p + type * 10);
        for (k = 0; k < *((unsigned char *)&g_container_types + type * 10); slots++, k++)
            if (*slots != -1 && item_container_holds(*slots, item)) return 1;
    }
    return 0;
}

/* item_container_remove: Remove the item from inside the container item (recursive through nested containers): the
   slot becomes -1 and its identified flag is cleared. Returns 1 when the item was found and removed. */
#include "world.h"
  extern struct container_type g_container_types[];

int item_container_remove(short container, short item)
{
    int offset; short *slots; int k; int type;
    offset = container * ITEM_SIZE;
    if ((unsigned char)((char *)g_item_types)[offset + ITEM_OFS_CLASS] == ITEM_CLASS_CONTAINER) {
        type = (signed char)((char *)g_item_types)[offset + ITEM_OFS_SUB];
        slots = *(short **)((char *)&g_container_type0_slots_p + type * 10);
        for (k = 0; k < *((unsigned char *)&g_container_types + type * 10); slots++, k++) {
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
#define g_member0_flags (g_party[0].status) /* STANDIN: cast view that reproduces the original declaration of the object */

int party_has_item(short item)
{
    int offset, k;
    if (g_held_item != -1) {
        if (item_container_holds(g_held_item, item)) return 1;
    }
    for (offset = 0; offset < 0x920; offset += MEMBER_SIZE) {
        if (!(*(unsigned short *)((char *)&g_member0_flags + offset) & MEMBER_GONE)) {
            for (k = 0; k < INV_SLOTS; k++) {
                if (*(short *)((char *)&g_member0_inv + offset + k * 2) != -1) {
                    if (item_container_holds(*(short *)((char *)&g_member0_inv + offset + k * 2), item)) return 1;
                }
            }
        }
    }
    return 0;
}

/* party_remove_item: Take one copy of the item away from the party: from the hand (the cursor is emptied), from a
   slot of a member who is not gone (the slot is cleared) or from inside a container; stops at the first hit. */
#include "chars.h"

#define MEMBER_SLOT(offset, j) (*(short *)((char *)&g_member0_inv + (offset) + (j) * 2))
void party_remove_item(int item)
{
    int k, j, offset;
    if (g_held_item != -1) {
        if (g_held_item == item) { cursor_set_held_item(-1, 0); return; }
        if (item_container_remove(g_held_item, item)) return;
    }
    for (k = 0, offset = 0; k < PARTY_SIZE; k++, offset += MEMBER_SIZE) {
        if (!(*(unsigned short *)((char *)&g_member0_flags + offset) & MEMBER_GONE)) {
            for (j = 0; j < INV_SLOTS; j++) {
                if (MEMBER_SLOT(offset, j) != -1) {
                    if (MEMBER_SLOT(offset, j) == item) {
                        MEMBER_SLOT(offset, j) = -1;
                        party_set_slot_identified(k, j, 0);
                    } else if (item_container_remove(MEMBER_SLOT(offset, j), item)) return;
                }
            }
        }
    }
}

#undef MEMBER_SLOT
#include "world.h"
#define g_container_types ((unsigned char *)&g_container_types) /* STANDIN: cast view that reproduces the original declaration of the object */
#undef g_container_type0_slots_p
#define g_container_type0_slots_p ((char *)&g_container_type0_slots_v) /* STANDIN: cast view that reproduces the original declaration of the object */

/* item_container_weight: Weight (half pounds) of the contents of a container type, nested containers included. Type
   0x14 holds nothing in its list: its weight is the weight of item 0x50 (the one item that fits in any container). */
int item_container_weight(int type)
{
    unsigned short weight = 0; int k; short *slots; unsigned char *record;
    if (type != 0x14) {
        for (k = 0, slots = *(short **)(g_container_type0_slots_p + type * 10); k < g_container_types[type * 10]; slots++, k++) {
            if (*slots != -1) {
                record = ((unsigned char *)g_item_types) + *slots * ITEM_SIZE;
                weight += record[ITEM_OFS_WEIGHT];
                if (record[ITEM_OFS_CLASS] == ITEM_CLASS_CONTAINER) weight += item_container_weight((signed char)record[ITEM_OFS_SUB]);
            }
        }
    } else {
        { unsigned short tmp; tmp = (unsigned char)((char *)g_item_types)[0x1480]; weight = tmp; } /* STANDIN: through a named same-width temp - one more in-block node orders the item-offset tie under -oa; 0x1480 is the weight byte (+0x30) of item 0x50 (0x50 * 0x41 + 0x30) */
    }
    return weight;
}

#undef g_container_types
#undef g_container_type0_slots_p
#define g_container_type0_slots_p g_container_type0_slots_v /* STANDIN: cast view that reproduces the original declaration of the object */
/* inventory_draw_title_bar: Draw the decorated description bar (a left end piece, a random mix of middle pieces with
   a divider every 0x50 and a right end piece) centred on the screen, with the text centred on it. The middle pieces
   are picked with rand(); inventory_describe_item reseeds the generator with the item number first so the same item
   always gets the same bar. */
int rand(void);
extern int text_width(char *, int); extern void gfx_draw_res(int, int, int, int, int), text_draw_centred(int, int, int, char *, int);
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
            else gfx_draw_res(((unsigned)(rand() * 3) >> 15) + 2, 0x62, y, 3, 2);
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
#define g_container_types ((struct container_type *)&g_container_types) /* STANDIN: cast view that reproduces the original declaration of the object */
struct IT { char name[0x2f]; unsigned char cls, weight; signed char sub; unsigned char unk_32, unk_33; signed char ac_bonus; unsigned short grip_speed; unsigned char enchantment, damage[6], unk_3e[3]; };
  extern char g_text_buf[], *g_charges_label; extern unsigned char g_desc_msg_active, g_item_charges[]; extern void *g_desc_bar_save; /* void * as in the module's other files (was int) */
extern void gfx_put_block(int, int, int, int, int), res_string_get(char *, int); extern char *str_int_to_dec(int), *str_long_to_dec(int);
 extern unsigned pf_ticks(void);
void inventory_describe_item(int item, int identified)
{
    int max_damage; int min_damage; unsigned short weight; char unused_text[4]; unsigned char *dice; /* STANDIN: max_damage declared before min_damage - the declaration order flips the item-pointer load / sum tie under -oa */
    gfx_put_block((int)g_desc_bar_save, 0x62, 0, 0x10, 0x140);
    if (g_desc_msg_active) {
        inventory_draw_title_bar(g_text_buf);
        return;
    }
    res_string_get(unused_text, 0x3f); /* NOTE (original behaviour): string 0x3f is fetched into a local buffer that is never used */
    if (item == -1) return;
    strcpy(g_text_buf, ((struct IT *)g_item_types)[item].name);
    if (((struct IT *)g_item_types)[item].enchantment && identified) {
        strcat(g_text_buf, " +");
        strcat(g_text_buf, str_int_to_dec(((struct IT *)g_item_types)[item].enchantment));
    }
    strcat(g_text_buf, "; ");
    switch (((struct IT *)g_item_types)[item].cls) {
    case ITEM_CLASS_BLUNT: case ITEM_CLASS_EDGED: case ITEM_CLASS_THROWN:
        /* two damage triples (dice, sides, bonus): small-medium targets, then large targets */
        dice = ((struct IT *)g_item_types)[item].damage;
        min_damage = dice[0] + dice[2];
        max_damage = dice[2] + dice[0] * dice[1];
        res_string_get(g_text_buf + strlen(g_text_buf), 0x3e);
        strcat(g_text_buf, " ");
        strcat(g_text_buf, str_int_to_dec(min_damage));
        strcat(g_text_buf, "-");
        strcat(g_text_buf, str_int_to_dec(max_damage));
        dice = ((struct IT *)g_item_types)[item].damage + 3;
        min_damage = dice[0] + dice[2];
        max_damage = dice[2] + dice[0] * dice[1];
        strcat(g_text_buf, "/");
        strcat(g_text_buf, str_int_to_dec(min_damage));
        strcat(g_text_buf, "-");
        strcat(g_text_buf, str_int_to_dec(max_damage));
        strcat(g_text_buf, "; ");
        break;
    case ITEM_CLASS_SHIELD: case ITEM_CLASS_HELM: case ITEM_CLASS_ARMOUR:
        res_string_get(g_text_buf + strlen(g_text_buf), 0x40);
        strcat(g_text_buf, " ");
        strcat(g_text_buf, str_int_to_dec(-((struct IT *)g_item_types)[item].ac_bonus));
        strcat(g_text_buf, "; ");
        break;
    }
    res_string_get(g_text_buf + strlen(g_text_buf), 0x3d);
    weight = ((struct IT *)g_item_types)[item].weight;
    if (((struct IT *)g_item_types)[item].cls == ITEM_CLASS_CONTAINER) weight += item_container_weight(((struct IT *)g_item_types)[item].sub);
    strcat(g_text_buf, str_long_to_dec(weight / 2));
    if (weight & 1) strcat(g_text_buf, ".5");
    if (((struct IT *)g_item_types)[item].cls == ITEM_CLASS_CONTAINER) {
        if (g_container_types[((struct IT *)g_item_types)[item].sub].max_weight != 0x7f) { /* 0x7f: no weight limit */
            strcat(g_text_buf, "; ");
            res_string_get(g_text_buf + strlen(g_text_buf), 0x41);
            strcat(g_text_buf, " ");
            strcat(g_text_buf, str_int_to_dec(g_container_types[((struct IT *)g_item_types)[item].sub].max_weight));
        }
    } else if ((((struct IT *)g_item_types)[item].sub || item == 0x4a) && identified) { /* item 0x4a shows its charges even when it has none */
        strcat(g_text_buf, g_charges_label);
        strcat(g_text_buf, str_int_to_dec(g_item_charges[((struct IT *)g_item_types)[item].sub]));
    }
    srand(item);
    inventory_draw_title_bar(g_text_buf);
    srand(pf_ticks());
}

#undef g_container_types
#pragma pack()
/* party_carried_weight: Weight the member carries, in pounds: half the sum of the weights (half pounds) of the 21
   item slots, containers counting with their contents. */
#include "world.h"

#define ITEM_BYTE(item, o) (((char *)g_item_types)[(item) * ITEM_SIZE + (o)])
int party_carried_weight(int member)
{
    int sum = 0, k, item;
    for (k = 0; k < INV_SLOTS; k++) {
        item = *(short *)((char *)&g_member0_inv + member * MEMBER_SIZE + k * 2);
        if (item != -1) {
            sum += (unsigned char)ITEM_BYTE(item, ITEM_OFS_WEIGHT);
            if ((unsigned char)ITEM_BYTE(item, ITEM_OFS_CLASS) == ITEM_CLASS_CONTAINER) sum += item_container_weight((signed char)ITEM_BYTE(item, ITEM_OFS_SUB));
        }
    }
    return sum / 2;
}

#undef ITEM_BYTE
/* party_max_carry: Heaviest load (pounds) the member can carry without being slowed: the last threshold of the row of
   g_encumbrance_limits for the rolled strength. Exceptional strength (the percentile of an 18) moves the row up
   by 1 (1-50), 2 (51-75), 3 (76-90), 4 (91-99) or 5 (100).
   NOTE (original behaviour): this reads the rolled strength and percentile (AB_ROLLED) while
   party_encumbrance_level reads the current ones, so strength spells and items change the band but not "Max:". */

int party_max_carry(int member)
{
    int strength = g_party[member].ability[ABIL_STR][AB_ROLLED];
    int percentile = g_party[member].ability[ABIL_STR_PCT][AB_ROLLED];
    if (percentile >= 1 && percentile <= 0x32) strength += 1;
    if (percentile >= 0x33 && percentile <= 0x4b) strength += 2;
    if (percentile >= 0x4c && percentile <= 0x5a) strength += 3;
    if (percentile >= 0x5b && percentile <= 0x63) strength += 4;
    if (percentile == 100) strength += 5;
    return *(unsigned short *)((char *)&g_encumbrance_limit_max0 + (strength - 2) * 10);
}

/* party_encumbrance_level: Encumbrance band 0..4 of the member (unencumbered, light, moderate, heavy, severe): the
   first column of the strength row of g_encumbrance_limits whose limit the carried weight does not exceed; 4 when
   all are exceeded. The row comes from the current strength (an 18 is refined by the exceptional strength
   percentile, same bands as party_max_carry). */
  extern unsigned short g_encumbrance_limits[][5];
int party_encumbrance_level(int member)
{
    int strength, percentile, weight, band;
    strength = *((unsigned char *)&g_member0_abilities + member * MEMBER_SIZE);
    if (strength == 0x12) {
        percentile = *((unsigned char *)&g_member0_byte3f + member * MEMBER_SIZE);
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

#define text_draw_centred ((void (*)(int, int, int, void *, int))text_draw_centred) /* STANDIN: cast view that reproduces the original declaration of the object */
/* inventory_draw_ac_badge: Draw the armour class badge of a member panel: the encumbrance icon (frame = band 0..4),
   the badge frame and the armour class number. */
 extern void gfx_draw_res(int, int, int, int, int);  extern void *str_int_to_dec(int); 
void inventory_draw_ac_badge(int member)
{
    gfx_draw_res(party_encumbrance_level(member), 0x10, g_panel_y + 0x44, 0x11, 2);
    gfx_draw_res(0, 0x10, g_panel_y + 0x38, 0x10, 2);
    text_draw_centred(0x16, g_panel_y + 0x38, 0xe, str_int_to_dec(party_armour_class(member)), 0);
}

#undef text_draw_centred
#define party_bytes ((char *)&g_party)
#define gfx_draw_res_remap ((void (*)(int, int, int, int, int, unsigned char *))gfx_draw_res_remap) /* STANDIN: cast view that reproduces the original declaration of the object */
extern void text_draw_centred(int, int, int, char *, int);

extern int g_panel_y, g_res_base_portraits;  extern unsigned char g_status_tint_0_2[];
#define MEMBER_U8(m, o) (*(unsigned char *)(party_bytes + (m) * MEMBER_SIZE + (o)))
#define MEMBER_S16(m, o) (*(short *)(party_bytes + (m) * MEMBER_SIZE + (o)))
#define MEMBER_U16(m, o) (*(unsigned short *)(party_bytes + (m) * MEMBER_SIZE + (o)))
#define MEMBER_I32(m, o) (*(int *)(party_bytes + (m) * MEMBER_SIZE + (o)))
/* inventory_draw_portrait_box: Draw the portrait box at the top of a member panel: the frame, the name, the portrait
   (picture from sex and face, 0x2e further when possessed, tinted by the status icon), the health bar (80 units
   wide: full green, yellow up to a quarter, red below; not drawn for a dead member), the armour class badge and
   the effect / ailment icons when the member has any.
   Record offsets: +0x10 status, +0x12 face, +0x13 sex, +0x1c hit points, +0x1e maximum, +0x113 temporary hit
   points, +0x132 effect bits, +0x1ea extra absorbing pool. */
void inventory_draw_portrait_box(int member)
{
    int status_icon, portrait, hp, hp_max, bar_len, bar_x;
    gfx_draw_resource_picture(0, g_panel_y, 0, 2);
    text_draw_centred(2, g_panel_y, 0x50, party_bytes + member * MEMBER_SIZE, 1);
    status_icon = party_status_icon(member);
    portrait = MEMBER_U8(member, 0x13) * 0x17 + g_res_base_portraits + *(signed char *)(party_bytes + member * MEMBER_SIZE + 0x12);
    if (MEMBER_U16(member, 0x10) & MEMBER_POSSESSED) portrait += 0x2e;
    gfx_draw_res_remap(0, 0x10, g_panel_y + 3, portrait, 1, g_status_tint_0_2 + status_icon * 0x100);
    if (!(MEMBER_U16(member, 0x10) & MEMBER_DEAD)) {
        hp = MEMBER_S16(member, 0x1c);
        hp += MEMBER_I32(member, 0x1ea);
        hp += MEMBER_I32(member, 0x113);
        hp_max = MEMBER_S16(member, 0x1e);
        bar_len = (hp * 0x50 + (hp_max >> 1)) / hp_max;
        bar_x = g_panel_y + 0x2f;
        if (bar_len > 0x50) pf_video_fill_rect(0x10, bar_x, 0x50, 4, 0x1b);
        else if (bar_len > 0x14) pf_video_fill_rect(0x50 - bar_len + 0x10, bar_x, bar_len, 4, 0x43);
        else pf_video_fill_rect(0x50 - bar_len + 0x10, bar_x, bar_len, 4, 0x57);
    }
    inventory_draw_ac_badge(member);
    if (MEMBER_I32(member, 0x132)) gfx_draw_res(0, 0x2a, g_panel_y + 0x44, 0x13, 2);
    if (MEMBER_U16(member, 0x10) & MEMBER_AILMENTS) gfx_draw_res(0, 0x2a, g_panel_y + 0x38, 0x12, 2);
}

#undef party_bytes
#undef gfx_draw_res_remap
#undef MEMBER_U8
#undef MEMBER_S16
#undef MEMBER_U16
#undef MEMBER_I32

extern void gfx_page_show_with_item(int, short, unsigned char); extern int g_pending_story_event, g_draw_page;
/* inventory_show_item_cursor: Make an item the mouse cursor image (on the current draw page, then flip the page).
   Picking up a mage scroll (items 0xa7 .. 0xc9) raises story event 0x3a. */
void inventory_show_item_cursor(unsigned item, unsigned identified)
{
    if (item >= ITEM_SCROLL_FIRST && item <= ITEM_SCROLL_LAST) g_pending_story_event = 0x3a;
    gfx_page_show_with_item(g_draw_page, item, identified);
    g_draw_page ^= 1;
}

extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;
/* inventory_show_item_cursor_rect: Like inventory_show_item_cursor, but only the rectangle (x, y, w, h) of the page is
   refreshed; raises story event 0x3a for a mage scroll in the same way. */
void inventory_show_item_cursor_rect(unsigned item, unsigned identified, int x, int y, int w, int h)
{
    if (item >= ITEM_SCROLL_FIRST && item <= ITEM_SCROLL_LAST) g_pending_story_event = 0x3a;
    gfx_page_copy_region_with_item(g_draw_page, item, identified, x, y, w, h);
    g_draw_page ^= 1;
}

#include <stdio.h>
#include <string.h>
#define party_bytes ((unsigned char *)&g_party)
extern char g_text_buf[]; extern int g_panel_y; extern unsigned char g_desc_msg_active; extern unsigned short g_xp_table[][20];

extern void res_string_get(char *, int), text_draw_centred(int, int, int, char *, int), text_draw_at(int, int, char *, int);
extern void gfx_remap_picture(char *, int), text_draw_right(int, int, char *, int), text_set_colour(char *), text_draw_string(char *, int);
extern char *str_int_to_dec(int), *str_long_to_dec(int); extern int *res_get(int, int), text_width(char *, int);
#define MEMBER_U8(m, o) (*(unsigned char *)(party_bytes + (m) * MEMBER_SIZE + (o)))
struct member_bytes { char bytes[MEMBER_SIZE]; };
#define MEMBER_U8_SIZEOF(m, o) (*(unsigned char *)(party_bytes + (m) * sizeof(struct member_bytes) + (o))) /* STANDIN: unsigned product (sizeof) is a different expression from the int product, so the second ability loop does not share its member * MEMBER_SIZE with the hit point section */
#define MEMBER_S8(m, o) (*(signed char *)(party_bytes + (m) * MEMBER_SIZE + (o)))
#define MEMBER_S16(m, o) (*(short *)(party_bytes + (m) * MEMBER_SIZE + (o)))
#define MEMBER_I32(m, o) (*(int *)(party_bytes + (m) * MEMBER_SIZE + (o)))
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
    unsigned record_copy; int class_count; int pos; int k; unsigned record_offset; int hp_pos; unsigned score_offset; int bar_len; /* STANDIN: declaration order (searched) decides the 404-savings tie order: score_offset before record_copy in the first ability loop, the +4 before the +1 induction in the class loop */
    gfx_draw_res(0, 0x45, g_panel_y + 0x38, 0x24, 2);
    g_desc_msg_active = 0;
    res_string_get(g_text_buf, 0x3a);
    text_draw_centred(0x126, g_panel_y, 0x50, g_text_buf, 1);
    res_string_get(g_text_buf, 0x3b);
    text_draw_centred(0x15b, g_panel_y, 0x50, g_text_buf, 1);
    res_string_get(g_text_buf, MEMBER_S8(member, 0x15) + 0x15);
    if (MEMBER_S8(member, 0x16) >= 0) {
        strcat(g_text_buf, "/");
        res_string_get(g_text_buf + strlen(g_text_buf), MEMBER_S8(member, 0x16) + 0x15);
    }
    if (MEMBER_S8(member, 0x17) >= 0) {
        strcat(g_text_buf, "/");
        res_string_get(g_text_buf + strlen(g_text_buf), MEMBER_S8(member, 0x17) + 0x15);
    }
    text_draw_centred(0x7b, g_panel_y, 0x50, g_text_buf, 1);
    res_string_get(g_text_buf, 0x3c);
    strcat(g_text_buf, "  ");
    strcat(g_text_buf, str_int_to_dec(MEMBER_S16(member, 0x20)));
    if (MEMBER_S16(member, 0x22) > 0) {
        strcat(g_text_buf, "/");
        strcat(g_text_buf, str_int_to_dec(MEMBER_S16(member, 0x22)));
    }
    if (MEMBER_S16(member, 0x24) > 0) {
        strcat(g_text_buf, "/");
        strcat(g_text_buf, str_int_to_dec(MEMBER_S16(member, 0x24)));
    }
    text_draw_centred(0x88, g_panel_y, 0x50, g_text_buf, 1);
    res_string_get(g_text_buf, MEMBER_U8(member, 0x1a) + 0x1d);
    text_draw_centred(0x95, g_panel_y, 0x50, g_text_buf, 1);
    res_string_get(g_text_buf, MEMBER_U8(member, 0x14) + 0xf);
    strcat(g_text_buf, " ");
    res_string_get(g_text_buf + strlen(g_text_buf), MEMBER_U8(member, 0x13) + 0x1b);
    text_draw_centred(0xa2, g_panel_y, 0x50, g_text_buf, 1);
    for (k = 0x2f, pos = 0xb8; k != 0x35; k++, pos += 0xc) {
        res_string_get(g_text_buf, k);
        text_draw_at(pos, g_panel_y + 0xc, g_text_buf, 1);
    }
    for (k = 0; k < 0x100; k++) g_text_buf[k] = k;
    g_text_buf[0x1b] = 0x45;
    gfx_remap_picture(g_text_buf, *res_get(1, 0));
    record_offset = member * sizeof(struct member_bytes); score_offset = record_offset; record_copy = record_offset; /* STANDIN: record_copy and score_offset both copies of record_offset (score_offset first) give record offset and stepped offset equal savings 404, so score_offset is allocated first (esi) and record_offset coalesces with record_copy (edi) as in the original */
    for (k = 0, pos = 0xb8; k < 6; k++, pos += 0xc) {
        if (k == 0 && party_bytes[record_copy + 0x33] == 0x12 && party_bytes[record_copy + 0x3f]) sprintf(g_text_buf, "%02d/%02d", party_bytes[score_offset + 0x33], party_bytes[record_copy + 0x3f] % 100);
        else sprintf(g_text_buf, "%02d", party_bytes[score_offset + 0x33]);
        score_offset += 2; /* STANDIN: explicit stepped record offset instead of [member].ab[k] (the strength-reduced induction) */
        text_draw_right(pos, g_panel_y + 0x2c, g_text_buf, 1);
    }
    for (k = 0; k < 0x100; k++) g_text_buf[k] = k;
    g_text_buf[0x45] = 0x1b;
    gfx_remap_picture(g_text_buf, *res_get(1, 0));
    for (k = 0, pos = 0xb8; k < 6; k++, pos += 0xc) {
        if (k == 0 && MEMBER_U8_SIZEOF(member, 0x3e)) sprintf(g_text_buf, "%02d/%02d", MEMBER_U8_SIZEOF(member, 0x32 + k * 2), MEMBER_U8_SIZEOF(member, 0x3e) % 100);
        else sprintf(g_text_buf, "%02d", MEMBER_U8_SIZEOF(member, 0x32 + k * 2));
        text_draw_right(pos, g_panel_y + 0x43, g_text_buf, 1);
    }
    res_string_get(g_text_buf, 0x36);
    strcat(g_text_buf, " ");
    strcat(g_text_buf, str_int_to_dec(party_armour_class(member)));
    text_draw_centred(0x104, g_panel_y, 0x50, g_text_buf, 1);
    res_string_get(g_text_buf, 0x39);
    strcat(g_text_buf, " ");
    strcat(g_text_buf, str_int_to_dec(MEMBER_S16(member, 0x1c)));
    strcat(g_text_buf, "/");
    strcat(g_text_buf, str_int_to_dec(MEMBER_S16(member, 0x1e)));
    hp_pos = g_panel_y + 0x28 - text_width(g_text_buf, 1) / 2;
    res_string_get(g_text_buf, 0x39);
    strcat(g_text_buf, " ");
    text_draw_at(0x112, hp_pos, g_text_buf, 1);
    for (k = 0; k < 0x100; k++) g_text_buf[k] = k;
    bar_len = MEMBER_S16(member, 0x1c) + MEMBER_I32(member, 0x1ea) + MEMBER_I32(member, 0x113); bar_len = (bar_len * 80 + (MEMBER_S16(member, 0x1e) >> 1)) / MEMBER_S16(member, 0x1e);
    if (bar_len > 0x50) g_text_buf[0x1b] = 0x1b;
    else g_text_buf[0x1b] = 0x43;
    text_set_colour(g_text_buf);
    text_draw_string(str_int_to_dec(MEMBER_S16(member, 0x1c)), 1);
    text_set_colour(0);
    text_draw_string("/", 1);
    text_draw_string(str_int_to_dec(MEMBER_S16(member, 0x1e)), 1);
    class_count = 0;
    for (k = 0; k < 3; k++) if (MEMBER_S8(member, 0x15 + k) >= 0) class_count++;
    pos = 0x145 - class_count * 0xb / 2;
    for (k = 0; k < class_count; k++, pos += 0xb) {
        res_string_get(g_text_buf, MEMBER_S8(member, 0x15 + k) + 0x15);
        text_draw_right(pos, g_panel_y + 0x22, g_text_buf, 1);
        text_draw_right(pos + 0x35, g_panel_y + 0x22, g_text_buf, 1);
        text_draw_right(pos, g_panel_y + 0x43, str_long_to_dec(MEMBER_I32(member, 0x26 + k * 4)), 1);
        text_draw_right(pos + 0x35, g_panel_y + 0x43, str_long_to_dec(g_xp_table[MEMBER_S8(member, 0x15 + k)][MEMBER_S16(member, 0x20 + k * 2)] * 1000 - MEMBER_I32(member, 0x26 + k * 4)), 1);
    }
}

#undef party_bytes
#undef MEMBER_U8
#undef MEMBER_U8_SIZEOF
#undef MEMBER_S8
#undef MEMBER_S16
#undef MEMBER_I32
#include "world.h"
#include "records.h"
#define g_container_types ((struct container_type *)&g_container_types) /* STANDIN: cast view that reproduces the original declaration of the object */

extern struct open_container g_open_container[];

/* inventory_draw_open_container: Draw the open container window of a member: part 1 and 2 are the two frames of the
   lid (also used by the opening animation), part 3 is the open box with its slots - the slots are laid out in
   columns of g_container_types[type].cols slots - each cleared and filled with the icon of its item. */
void inventory_draw_open_container(int member, int part)
{
    int kind, type, k;
    short *slots;
    int kind_tmp; /* STANDIN: named same-width temp for the kind copy: +1 pass-1 node (in-block) and one rough-sort entry; flips the t41/t42 tie at savings 162 */
    kind_tmp = g_open_container[member].kind; /* STANDIN: copy routed through kind_tmp (see declaration) */
    kind = kind_tmp;
    type = g_open_container[member].type;
    switch (part) {
    case 1:
    case 2:
        gfx_draw_resource_picture(0xc4, g_panel_y, kind * 2 + 0x14 + part - 1, 2);
        break;
    case 3:
        kind += 9;
        gfx_draw_resource_picture(0xce, g_panel_y, kind, 2);
        slots = g_container_types[type].slots;
        for (k = 0; k < g_container_types[type].capacity; k++) {
            pf_video_fill_rect(k / g_container_types[type].cols * 0x22 + 0xdb, member * 80 + g_container_types[type].col0 + k % g_container_types[type].cols * 0x12, 0x20, 0x10, 0);
            if (slots[k] != -1)
                inventory_draw_item_icon(k / g_container_types[type].cols * 0x22 + 0xdb, member * 80 + g_container_types[type].col0 + k % g_container_types[type].cols * 0x12, ITEMS[slots[k]].icon, slots[k]);
        }
        break;
    }
}

#undef g_container_types
#include "world.h"
#define g_open_container ((signed char *)g_open_container) /* STANDIN: cast view that reproduces the original declaration of the object */
#define party_bytes ((char *)&g_party)
#define res_get ((unsigned char *(*)(int, int))res_get) /* STANDIN: cast view that reproduces the original declaration of the object */

extern void gfx_mirror_sprite(int, unsigned char *);

extern int g_res_base_item_icons[];

struct panel_y_view { int value; };
#define g_panel_y (((struct panel_y_view *)((char *)&g_desc_bar_save + 4))->value) /* STANDIN: g_panel_y read through its neighbour g_desc_bar_save's address (same address and bytes): a record access is no -oa memory node */ /* STANDIN: g_res_base_item_icons declared as an array - under -oa its scalar is a zero-savings memory node; read as element 0 it is none */

#define DOLL_U8(o) ((unsigned char)party_bytes[(o) + member * MEMBER_SIZE])
#define DOLL_S16(o) (*(short *)(party_bytes + (o) + member * MEMBER_SIZE))
struct item_table_view { unsigned char *table; };
#define ITEM_TABLE (((struct item_table_view *)((char *)&B00075618_b1 - 0x40))->table) /* STANDIN: the item-table pointer g_item_types read through the level record B00075618_b1 (0x75618 - 0x40 = 0x755d8, same address and bytes): a record access is no -oa memory node */
#define ITEM_ICON(item) (*(short *)((ITEM_TABLE) + (item) * ITEM_SIZE + ITEM_OFS_ICON))
/* inventory_draw_paper_doll: Draw the paper doll of a member: the body picture (picture 5 + sex, 7 + sex for the small
   races), then the icon of the item in each equipment slot at its place on the doll - key slot, body, amulet, head,
   glove slot (drawn twice, the second time mirrored), the two rings (in their boxes), the main hand (a key shows the
   key sprite) and the off hand, which shows the open container window instead while a container is open there (a
   key in the off hand is drawn mirrored). Record offsets: +0x13 sex, +0x58 .. +0x68 equipment slots (inv[12] ..
   inv[20]); small races use the shifted positions side by 0x12-0x15. */
void inventory_draw_paper_doll(int member)
{
    int small_race, item, sprite, x;
    unsigned char *sprite_data;
    small_race = party_race_is_medium(member) ^ 1;
    { int base, offset; base = small_race * 2; base += 5; offset = DOLL_U8(0x13); offset += base; gfx_draw_resource_picture(0x72, g_panel_y, offset, 2); } /* STANDIN: first-block sum built in named locals */
    if (DOLL_S16(0x66) >= 0) inventory_draw_item_icon(small_race * 0x15 + 0x72, g_panel_y, ITEM_ICON(6) + g_res_base_item_icons[0], 6); /* key slot: always the key sprite of item 6 */
    if (DOLL_S16(0x60) >= 0) {
        item = DOLL_S16(0x60);
        inventory_draw_item_icon(0x72, g_panel_y, ITEM_ICON(item) + g_res_base_item_icons[0] + small_race, item);
    }
    if (DOLL_S16(0x64) >= 0) {
        { int amulet; amulet = DOLL_S16(0x64); /* STANDIN: block-local id */
        inventory_draw_item_icon(small_race * 0x13 + 0x72, g_panel_y, ITEM_ICON(amulet) + g_res_base_item_icons[0], amulet); }
    }
    if (DOLL_S16(0x62) >= 0) {
        item = DOLL_S16(0x62);
        inventory_draw_item_icon(small_race * 0x14 + 0x72, g_panel_y, ITEM_ICON(item) + g_res_base_item_icons[0], item);
    }
    if (DOLL_S16(0x68) >= 0) {
        int glove_x, glove_item; /* STANDIN: block-local copies of x / item for the glove block, glove_x declared first (slot order) */
        glove_item = DOLL_S16(0x68);
        sprite = ITEM_ICON(glove_item) + g_res_base_item_icons[0];
        sprite_data = res_get(sprite, 1);
        glove_x = small_race * 0x12 + 0x72;
        inventory_draw_item_icon(glove_x, g_panel_y, sprite, glove_item);
        gfx_mirror_sprite(0, sprite_data);
        inventory_draw_item_icon(glove_x, 0x50 - sprite_data[6] * 8 + g_panel_y, sprite, glove_item);
        gfx_mirror_sprite(0, sprite_data);
    }
    if (DOLL_S16(0x58) >= 0) {
        pf_video_fill_rect(0xf8, g_panel_y + 3, 0x20, 0x10, 0);
        { int ring; ring = DOLL_S16(0x58); /* STANDIN: block-local id */
        inventory_draw_item_icon(0xf8, g_panel_y + 3, ITEM_ICON(ring), ring); }
    }
    if (DOLL_S16(0x5a) >= 0) {
        pf_video_fill_rect(0xf8, g_panel_y + 0x3d, 0x20, 0x10, 0);
        item = DOLL_S16(0x5a);
        inventory_draw_item_icon(0xf8, g_panel_y + 0x3d, ITEM_ICON(item), item);
    }
    if (DOLL_S16(0x5c) >= 0) {
        int is_key;
        is_key = item_is_key(DOLL_S16(0x5c)); /* STANDIN: result named before x so x is built after the call */
        x = small_race * 0x12; x += 0x72; /* STANDIN: two statements raise x's savings above the call result */
        if (is_key) inventory_draw_item_icon(x, g_panel_y, ITEM_ICON(6) + g_res_base_item_icons[0] + 1, 6);
        else {
            int main_item; main_item = DOLL_S16(0x5c); /* STANDIN: block-local id */
            inventory_draw_item_icon(x, g_panel_y, ITEM_ICON(main_item) + g_res_base_item_icons[0], main_item);
        }
    }
    if (DOLL_S16(0x5e) >= 0) {
        int open_kind; open_kind = g_open_container[member * 4]; /* STANDIN: named compare value */
        if (open_kind != -1) inventory_draw_open_container(member, g_open_container0_st[member * 4]);
        else {
            if (item_is_key(DOLL_S16(0x5e))) {
                sprite = ITEM_ICON(6) + g_res_base_item_icons[0];
                item = 6;
                sprite++; /* STANDIN: add, load 6, then inc - the original order of the then-arm */
            } else {
                int icon; item = DOLL_S16(0x5e);
                icon = ITEM_ICON(item) + g_res_base_item_icons[0]; sprite = icon; /* STANDIN: sprite through a block-local */
            }
            sprite_data = res_get(sprite, 1);
            gfx_mirror_sprite(0, sprite_data);
            { int off_x; off_x = small_race * 0x12 + 0x72; inventory_draw_item_icon(off_x, 0x4f - sprite_data[6] * 8 + g_panel_y, sprite, item); } /* STANDIN: named x */
            gfx_mirror_sprite(0, sprite_data);
        }
    }
}

#undef g_open_container
#undef party_bytes
#undef res_get
#undef g_panel_y
#undef DOLL_U8
#undef DOLL_S16
#undef ITEM_TABLE
#undef ITEM_ICON
#define g_open_container ((unsigned char *)g_open_container) /* STANDIN: cast view that reproduces the original declaration of the object */
#undef g_open_container0_st
#define g_open_container0_st ((unsigned char *)g_open_container0_st_signed) /* STANDIN: cast view that reproduces the original declaration of the object */
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;

/* inventory_open_container_anim: Open the container window of the member's off hand: record the open container
   (kind, type and item in g_open_container), preload the four lid frames and play them (state 0..3), refreshing the
   window region of the panel after each. */
extern void *res_get(int, int); extern void gfx_set_draw_page(unsigned char), gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int);
extern unsigned char g_held_item_flag; extern short g_held_item; extern int g_draw_page, g_pending_story_event;
void inventory_open_container_anim(int member, int kind, int type, int item)
{
    int frame, state;
    g_open_container[member * 4] = kind;
    g_open_container0_type[member * 4] = type;
    g_open_container0_item[member * 4] = item;
    for (frame = 0; frame < 4; frame++) res_get(kind * 2 + 0x14 + frame, 2);
    for (state = 0; state <= 3; state++) {
        gfx_set_draw_page(g_draw_page);
        g_open_container0_st[member * 4] = state;
        inventory_draw_paper_doll(member);
        inventory_show_item_cursor_rect(g_held_item, g_held_item_flag, 0xc4, member * 0x50, 100, 0x50);
    }
}

#undef g_open_container
#undef g_open_container0_st
#define g_open_container0_st g_open_container0_st_signed /* STANDIN: cast view that reproduces the original declaration of the object */
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;

extern int g_draw_page, g_pending_story_event; extern short g_held_item; extern unsigned char g_held_item_flag;
#include "records.h"
#define g_open_container ((unsigned char *)g_open_container) /* STANDIN: cast view that reproduces the original declaration of the object */
#undef g_open_container0_st
#define g_open_container0_st ((unsigned char *)g_open_container0_st_signed) /* STANDIN: cast view that reproduces the original declaration of the object */
extern struct cursor_state g_cursor;
/* inventory_close_container_anim: Close the open container window of a member: play the lid frames backwards
   (state 3 .. 0), refreshing the window region after each, then mark the slot closed (all three bytes 0xff). */
void inventory_close_container_anim(int member)
{
    int dummy_a; /* STANDIN: dead helper declared ahead of state - a first-rough-sort entry (savings 23) between t7 and state */
    int state = 3, panel_y = member * 80, slot_index = member * 4;
    int dummy_b, dummy_c; /* STANDIN: dead helpers declared after slot_index - two first-rough-sort entries (savings 41 each) between slot_index and member */
    do {
        gfx_set_draw_page(g_draw_page);
        g_open_container0_st[slot_index] = state;
        inventory_draw_paper_doll(member);
        dummy_a = state; dummy_b = state; dummy_c = state; /* STANDIN: dead stores, one loop reference each (rough +20); deleted by AxeDeadCode */
        inventory_show_item_cursor_rect(g_cursor.held_item, g_held_item_flag, 0xc4, panel_y, 100, 0x50);
        dummy_b = state; dummy_c = state; /* STANDIN: second loop reference of dummy_b and dummy_c (rough 40) */
        state--;
    } while (state >= 0);
    g_open_container[slot_index] = 0xff;
    g_open_container0_type[slot_index] = 0xff;
    g_open_container0_item[slot_index] = 0xff;
    panel_y = dummy_a; dummy_a = dummy_b; dummy_a = dummy_c; /* STANDIN: dead reads that keep the dummies alive past InsDead (rough +1 each; panel_y is dead here) */
}

#undef g_open_container
#undef g_open_container0_st
#define g_open_container0_st g_open_container0_st_signed /* STANDIN: cast view that reproduces the original declaration of the object */
#include "world.h"
#define party_bytes ((char *)&g_party)

/* inventory_draw_pack_grid: Draw the pack panel of a member: the first 12 inventory slots as a grid of item icons
   (columns of 4, 0x22 apart along x, 0x12 along y), the spell book (item 0xa6) drawn as the large book picture
   instead, then the paper doll. */
void inventory_draw_pack_grid(int member)
{
    short *slot_ptr; int k, record_offset;
    gfx_draw_res(0, 0x45, g_panel_y + 0x38, 1, 2);
    gfx_draw_resource_picture(0x128, g_panel_y, 4, 2);
    slot_ptr = (short *)(party_bytes + member * MEMBER_SIZE + 0x40); /* STANDIN: pointer set ahead of the for, not in its init - with -ot the skip jump to the increment is then sized short as in the original */
    for (k = 0; k < 0xc; k++, slot_ptr++) {
        if (*slot_ptr != -1) {
            record_offset = *slot_ptr * ITEM_SIZE;
            if (*(volatile short *)slot_ptr == ITEM_SPELL_BOOK) gfx_draw_res(0, 0x127, g_panel_y, *(short *)(((char *)g_item_types) + record_offset + ITEM_OFS_ICON), 1);
            else inventory_draw_item_icon(k / 4 * 0x22 + 0x129, g_panel_y + 5 + k % 4 * 0x12, *(short *)(((char *)g_item_types) + record_offset + ITEM_OFS_ICON), *slot_ptr);
        }
    }
    inventory_draw_paper_doll(member);
}

#undef party_bytes
/* inventory_redraw_member: Redraw the whole panel of a member at g_panel_y: an empty panel picture for a member who
   is gone, else the portrait box plus the character sheet or the pack grid (by g_member_sheet_mode); the selected
   member (g_panel_selected, while members are swapped) gets a frame. */
#include "chars.h"
extern void gfx_draw_resource_picture(int, int, int, int); extern void gfx_draw_frame(int, int, int, int, unsigned char);
extern int g_member_sheet_mode[];
void inventory_redraw_member(int member)
{
    if (*(unsigned short *)(CHAR_REC(member) + 0x10) & MEMBER_GONE) gfx_draw_resource_picture(0, g_panel_y, 2, 2);
    else {
        inventory_draw_portrait_box(member);
        if (g_member_sheet_mode[member]) inventory_draw_character_sheet(member);
        else inventory_draw_pack_grid(member);
    }
    if (member == g_panel_selected) gfx_draw_frame(0, member * 80, 0x190, 0x50, 0x1a);
}

extern void gfx_page_show_with_item(int, short, unsigned char); extern int g_pending_story_event, g_draw_page;

/* inventory_enter: Open the inventory screen: draw the four member panels, allocate the 0x1400-byte buffer that
   saves the description bar and fill it, show the description of the held item and its cursor, flush pending
   clicks and select the inventory as the active screen (g_ui_screen = 1). */
extern void gfx_get_block(void *, int, int, int, int), gfx_page_show_with_item(int, short, unsigned char);
extern void *mem_alloc(int);
extern int g_draw_page, g_panel_y, g_pending_story_event; extern void *g_desc_bar_save; extern short g_held_item; extern unsigned char g_held_item_flag, g_ui_screen[]; /* STANDIN: g_ui_screen declared as an array - under -oa its scalar is a zero-savings memory node that puts t6 ahead of t11 in their tie; the element is none */
void inventory_enter(void)
{
    int member;
    gfx_set_draw_page(g_draw_page);
    for (member = 0; member < PARTY_SIZE; member++) {
        g_panel_y = member * 0x50;
        inventory_redraw_member(member);
    }
    g_desc_bar_save = mem_alloc(0x1400);
    gfx_get_block(g_desc_bar_save, 0x62, 0, 0x10, 0x140);
    inventory_describe_item(g_held_item, g_held_item_flag);
    inventory_show_item_cursor(g_held_item, g_held_item_flag);
    ui_click_flush();
    g_ui_screen[0] = 1; /* STANDIN: element 0 of the array view */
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
#define g_container_types ((struct container_type *)&g_container_types) /* STANDIN: cast view that reproduces the original declaration of the object */
#define party_records ((struct party_member *)&g_party)

/* container_put_item: Put an item (with its identified flag) into the first free slot of the container carried in
   an inventory slot of a member. Returns 1 when done and 0 when a rule forbids it: the container kind takes only
   bullets / scrolls / keys / arrows, a two-handed item (grip below 2 is allowed only in kinds 2 and up), a
   container inside a container the kind table refuses (item 0x50 always fits), the scroll case refusing items 0x114,
   0x115 and 0x128, no free slot, or the contents would exceed the weight limit (twice max_weight, in half pounds).
   Passing item -1 empties the slot instead (a dry run of the rules). Redraws on the current draw page.
   NOTE (original behaviour): the weight check subtracts ITEMS[type].weight, the weight of the item whose number
   equals the container type, not of the container item itself. */
int container_put_item(int member, int slot, int item, int identified)
{
    int type, index, weight;
    short *slots;
    type = party_records[member].inv[slot];
    type = ITEMS[type].sub;
    slots = g_container_types[type].slots;
    if (item != -1) {
        switch (g_container_types[type].kind) {
        case CONTAINER_KIND_BULLETS: if (ITEMS[item].cls != ITEM_CLASS_BULLET) return 0; break;
        case CONTAINER_KIND_SCROLLS: if (ITEMS[item].cls != ITEM_CLASS_SCROLL) return 0; break;
        case CONTAINER_KIND_KEYS: if (ITEMS[item].cls != ITEM_CLASS_KEY) return 0; break;
        case CONTAINER_KIND_ARROWS: if (ITEMS[item].cls != ITEM_CLASS_ARROW) return 0; break;
        }
    }
    if (g_container_types[type].kind >= 2 || item == -1 || !ITEMS[item].grip) {
        if (item != -1 && ITEMS[item].cls == ITEM_CLASS_CONTAINER && item != 0x50 && !container_accepts_kind(g_container_types[type].kind, g_container_types[ITEMS[item].sub].kind)) return 0;
        if (g_container_types[type].kind == CONTAINER_KIND_SCROLLS && (item == 0x114 || item == 0x115 || item == 0x128)) return 0;
        for (index = 0; index < g_container_types[type].capacity; index++)
            if (slots[index] == -1) break;
        if (index == g_container_types[type].capacity) return 0;
        weight = item_container_weight(type);
        weight -= ITEMS[type].weight;
        if (item != -1) {
            if (ITEMS[item].cls == ITEM_CLASS_CONTAINER) weight += item_container_weight(ITEMS[item].sub);
            weight += ITEMS[item].weight;
        }
        if (weight > g_container_types[type].max_weight * 2) return 0;
        gfx_set_draw_page(g_draw_page);
        slots[index] = item;
        container_set_slot_identified(type, index, identified);
        return 1;
    }
    return 0;
}

#undef g_container_types
#undef party_records

#include <stdio.h>
#include <string.h>
#include "records.h"
#define party_records ((struct party_member *)&g_party)

extern void res_string_get(char *, int);
extern unsigned pf_ticks(void);
extern char g_text_buf[];
extern unsigned char g_mage_max_spells_by_int[];

/* member_scribe_scroll: A mage member reads a spell scroll (items 0xa7 .. 0xc9, one per mage spell of levels 1 - 6)
   onto the spell book. The level and the index in the level come from the scroll number. The scroll is refused
   with "you do not understand this spell to scribe it." when the member already knows as many spells of that level
   as the intelligence allows (g_mage_max_spells_by_int), and with "that spell is already in your spell book." when
   the spell is known; otherwise the spell is learned (its cell becomes 0 memorised, 0 casts) and the spell name
   plus " SPELL SCRIBED." is shown for 0x36 ticks. Sets quest flag 0xba on every reading. Returns 1 when learned. */
int member_scribe_scroll(int member, int scroll)
{
    int scroll_range[6][2] = { { 173, 167 }, { 179, 174 }, { 189, 180 }, { 193, 190 }, { 195, 194 }, { 201, 196 } }; /* per spell level: last and first scroll item */
    int spell_level, k, known_count, index, max_spells, string_id;
    for (spell_level = 0; spell_level < 6; spell_level++) {
        if (scroll <= scroll_range[spell_level][0]) {
            index = scroll - scroll_range[spell_level][1];
            break;
        }
    }
    quest_flag_set(0xba);
    for (known_count = k = 0; k < 10; k++)
        if (party_records[member].mage_spell[spell_level][k].memorised != 0xf) known_count++;
    max_spells = g_mage_max_spells_by_int[party_records[member].ability[ABIL_INT][AB_CUR]];
    if (known_count == max_spells) {
        sprintf(g_text_buf, g_scribe_not_understood);
    } else if (party_records[member].mage_spell[spell_level][index].memorised == 0xf) {
        string_id = spell_level * 10 + 0x42; /* spell names: strings 0x42 + level * 10 + index */
        string_id += index;
        res_string_get(g_text_buf, string_id);
        strcat(g_text_buf, g_spell_scribed);
        g_desc_msg_active = 1;
        g_desc_msg_until = pf_ticks() + 0x36;
        inventory_describe_item(g_held_item, g_held_item_flag);
        party_records[member].mage_spell[spell_level][index].memorised = 0;
        party_records[member].mage_spell[spell_level][index].left = 0;
        return 1;
    } else {
        sprintf(g_text_buf, g_spell_already_known);
    }
    g_desc_msg_active = 1;
    { unsigned until; until = pf_ticks() + 0x36; g_desc_msg_until = until; } /* STANDIN: the time through a named temp - one more in-block node ahead of the -oa memory nodes puts the hoisted spell level * 10 ahead of the index (index to the frame as in the original) */
    inventory_describe_item(g_held_item, g_held_item_flag);
    return 0;
}

#undef party_records

extern void gfx_page_show_with_item(int, short, unsigned char); extern int g_pending_story_event, g_draw_page;

#include "world.h"
#include "records.h"
#define party_records ((struct party_member *)&g_party)

extern struct cursor_state g_cursor;

/* inventory_swap_hand_slot: Exchange the item in the hand (the cursor) with an inventory slot of a member, or - when
   the click came with `mode` and the slot holds a container - put the held item into that container. Special cases:
   the spell book slot (item 0xa6) takes a mage scroll from the hand (member_scribe_scroll); item 0x35 takes one of
   the items 0x61 .. 0x64 (sets the quest flag of that number: the four pieces of a quest item are inserted); the spell
   items 0x7e .. 0x86 never leave their slot. Redraws the slot, the doll, the armour class badge and the description.
   Afterwards: removing the ring 0x48 refits the mage's spell slots, and holding item 0x67 in a hand sets effect
   bit 0x400000 (cleared otherwise). */
void inventory_swap_hand_slot(int member, int slot, int mode)
{
    unsigned slot_item, held_item;
    int held_identified, slot_identified, x, y, had_ring;
    slot_item = party_records[member].inv[slot];
    slot_identified = party_slot_identified(member, slot);
    held_item = g_cursor.held_item;
    held_identified = g_cursor.held_identified;
    if (slot_item >= ITEM_SPELL_ITEM_FIRST && slot_item <= ITEM_SPELL_ITEM_LAST) return;
    had_ring = party_wears_ring(member, ITEM_RING_SPELL_SLOTS);
    if (slot_item == ITEM_SPELL_BOOK) {
        if (held_item >= ITEM_SCROLL_FIRST && held_item <= ITEM_SCROLL_LAST && member_scribe_scroll(member, held_item)) {
            cursor_set_held_item(-1, 0);
            inventory_describe_item(-1, 0);
        }
        return;
    }
    if (slot_item == 0x35 && held_item >= 0x61 && held_item <= 0x64) {
        quest_flag_set(held_item - 0x61);
        cursor_set_held_item(-1, 0);
        inventory_describe_item(-1, 0);
        return;
    }
    if (held_item != -1 || slot_item != -1) {
        gfx_set_draw_page(g_draw_page);
        if (held_item != -1 && slot_item != -1 && ITEMS[slot_item].cls == ITEM_CLASS_CONTAINER && mode && container_put_item(member, slot, held_item, held_identified)) {
            inventory_draw_ac_badge(member);
            inventory_describe_item(-1, 0);
            inventory_show_item_cursor(-1, 0);
            return;
        }
        party_records[member].inv[slot] = held_item;
        party_set_slot_identified(member, slot, held_identified);
        if (slot < PACK_SLOTS) {
            x = slot / 4 * 0x22 + 0x129;
            y = g_panel_y + 5 + slot % 4 * 0x12;
            pf_video_fill_rect(x, y, 0x20, 0x10, 0);
            if (held_item != -1) inventory_draw_item_icon(x, y, ITEMS[held_item].icon, party_records[member].inv[slot]);
        } else inventory_draw_paper_doll(member);
        inventory_draw_ac_badge(member);
        inventory_describe_item(slot_item, slot_identified);
        if (slot_item != -1) inventory_show_item_cursor(slot_item, slot_identified);
        else inventory_show_item_cursor(-1, 0);
    }
    if (!party_wears_ring(member, ITEM_RING_SPELL_SLOTS) && had_ring == 1 && spell_caster_slot(1, member))
        spellbook_fit_mage_slots(member, party_records[member].level[spell_caster_slot(1, member)]);
    if (party_records[member].inv[SLOT_HAND0] == 0x67 || party_records[member].inv[SLOT_HAND1] == 0x67) party_records[member].effects |= 0x400000;
    else party_records[member].effects &= ~0x400000;
}

#undef party_records
extern void gfx_page_show_with_item(int, short, unsigned char);
extern int g_pending_story_event;

#include "records.h"

extern int g_member_sheet_mode[];
extern struct cursor_state g_cursor;
/* inventory_toggle_sheet: Switch a member panel between the pack grid and the character sheet. With the right
   button (CLICK_RIGHT) all four panels are set to the opposite of this member's mode. Redraws, describes the held
   item again and refreshes the cursor. */
void inventory_toggle_sheet(int member, int mode)
{
    int k, new_mode;
    if (mode & CLICK_RIGHT) {
        new_mode = g_member_sheet_mode[member] ^ 1;
        gfx_set_draw_page(g_draw_page);
        for (k = 0; k < PARTY_SIZE; k++) {
            g_panel_y = k * 0x50;
            g_member_sheet_mode[k] = new_mode;
            inventory_redraw_member(k);
        }
    } else {
        g_member_sheet_mode[member] ^= 1;
        gfx_set_draw_page(g_draw_page);
        inventory_redraw_member(member);
    }
    inventory_describe_item(g_cursor.held_item, g_cursor.held_identified);
    if (mode & CLICK_RIGHT) inventory_show_item_cursor(g_cursor.held_item, g_cursor.held_identified);
    else inventory_show_item_cursor_rect(g_cursor.held_item, g_cursor.held_identified, 0, g_panel_y, 400, 0x50);
}

#include "world.h"
#include "records.h"
#define g_container_types ((struct container_type *)&g_container_types) /* STANDIN: cast view that reproduces the original declaration of the object */

extern struct open_container g_open_container[];
extern struct cursor_state g_cursor;
extern int g_member_sheet_mode[];

/* inventory_mode_is_click: Returns 1 when the right button is not part of the mode; same expression as the test in
   inventory_panel_click. NOTE: never called; it stays here because it is part of the original module. */
int inventory_mode_is_click(int mode) { return (mode & CLICK_RIGHT) == 0; }

/* inventory_click_container: Click at (x, y) in the open container window of a member: find the slot (columns of
   0x22 along x, rows of 0x12 along y) and exchange the held item with it. Returns 1 when the click belonged to the
   window (even when nothing was done), 0 when it did not apply (right button, or the panel shows the character
   sheet). Refused (nothing changes) when the held item does not fit the container kind (bullets / scrolls / keys /
   arrows), is a two-handed item in a kind below 2, is a container of the same kind, or when the weight limit
   would be exceeded after the exchange. */
int inventory_click_container(int member, int x, int y, int mode)
{
    int held, old_identified, row, slot, type, weight, held_identified, old_item;
    short *slots;
    if ((mode & CLICK_RIGHT) || g_member_sheet_mode[member]) return 0;
    type = g_open_container[member].type;
    slots = g_container_types[type].slots;
    if (y >= g_container_types[type].col0 && y <= g_container_types[type].col0 + g_container_types[type].cols * 0x12) {
        held_identified = g_cursor.held_identified;
        held = g_cursor.held_item;
        if (held != -1) {
            switch (g_container_types[type].kind) {
            case CONTAINER_KIND_BULLETS: if (ITEMS[held].cls != ITEM_CLASS_BULLET) return 1; break;
            case CONTAINER_KIND_SCROLLS: if (ITEMS[held].cls != ITEM_CLASS_SCROLL) return 1; break;
            case CONTAINER_KIND_KEYS: if (ITEMS[held].cls != ITEM_CLASS_KEY) return 1; break;
            case CONTAINER_KIND_ARROWS: if (ITEMS[held].cls != ITEM_CLASS_ARROW) return 1; break;
            }
        }
        if (g_container_types[type].kind >= 2 || held == -1 || ITEMS[held].grip < 2) {
            if (held == -1 || ITEMS[held].cls != ITEM_CLASS_CONTAINER || g_container_types[ITEMS[held].sub].kind != g_container_types[type].kind) {
                slot = (x - 0xdb) / 0x22;
                slot *= g_container_types[type].cols; /* STANDIN: ahead of the row division, the cols load conflicts with the idiv registers so the 0x12 divisor and y take ECX as in the original */
                row = (y - g_container_types[type].col0) / 0x12;
                if (row >= g_container_types[type].cols) return 1; /* STANDIN: an extra def of the return-value temp (savings 16 -> 18, sorted ahead of the type * 10 product), so EAX is given first and the product takes EAX */
                {
                    slot += row;
                    if (slot < g_container_types[type].capacity) {
                        old_item = slots[slot];
                        old_identified = container_slot_identified(type, slot);
                        if (held != -1 || old_item != -1) {
                            weight = item_container_weight(type);
                            weight -= ITEMS[g_open_container[member].item].weight;
                            if (old_item != -1) {
                                if (ITEMS[old_item].cls == ITEM_CLASS_CONTAINER) weight -= item_container_weight(ITEMS[old_item].sub);
                                weight -= ITEMS[old_item].weight;
                            }
                            if (held != -1) {
                                if (ITEMS[held].cls == ITEM_CLASS_CONTAINER) weight += item_container_weight(ITEMS[held].sub);
                                weight += ITEMS[held].weight;
                            }
                            if (weight <= g_container_types[type].max_weight * 2) {
                                gfx_set_draw_page(g_draw_page);
                                slots[slot] = held;
                                container_set_slot_identified(type, slot, held_identified);
                                inventory_draw_paper_doll(member);
                                inventory_describe_item(old_item, old_identified);
                                if (old_item != -1) inventory_show_item_cursor(old_item, old_identified);
                                else inventory_show_item_cursor(-1, 0);
                            }
                        }
                    }
                }
            }
        }
    }
    return 1;
}

#undef g_container_types
/* inventory_click_pack_grid: Click on the pack grid of a member at (x, y): compute the slot (columns of 0x22 along
   x from 0x129, rows of 0x12 along y from 5) and exchange it with the hand through inventory_swap_hand_slot. Returns
   1, or 0 when the right button was used or the panel shows the character sheet. */
 extern int g_member_sheet_mode[];
int inventory_click_pack_grid(int member, int x, int y, int mode)
{
    int slot;
    if ((mode & CLICK_RIGHT) || g_member_sheet_mode[member] != 0) return 0;
    slot = (x - 0x129) / 0x22 % 0x20 * 4;
    slot += (y - 5) / 0x12 % 0x10;
    inventory_swap_hand_slot(member, slot, 1);
    return 1;
}

#include "chars.h"
  
#define GLOVES_ITEM(member)  (g_party[member].inv[SLOT_GLOVES])
#define STRENGTH_CUR(member)  (*((unsigned char *)&g_member0_abilities + (member) * MEMBER_SIZE))
#define STRENGTH_SAVED(member) (g_party[member].item_strength_saved[0])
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
    if (g_party[member].inv[SLOT_GLOVES] == ITEM_STRENGTH_GLOVES)
        return g_party[member].item_strength_saved[0];
    return *((unsigned char *)&g_member0_abilities + member * MEMBER_SIZE);
}

#include "chars.h"
 
#define STRENGTH_CUR(member)  (*((unsigned char *)&g_member0_abilities + (member) * MEMBER_SIZE))
#define DEXTERITY_CUR(member)  (g_party[member].ability[ABIL_DEX][AB_CUR])
#define STRENGTH_SAVED(member) (g_party[member].item_strength_saved[0])
/* party_slot14_item_effects: Apply the stat effects of a change in the glove slot (inventory slot 20): taking off the
   strength gloves (0x54) restores the saved strength, putting them on saves the strength and sets 20; the
   dexterity gloves (0x53) give +1 dexterity while worn. Called with the item taken out and the item put in. */
void party_slot14_item_effects(int member, int old_item, int new_item)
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
#define MEMBER_CLASS0 ((signed char *)&g_member0_class0)
#define MEMBER_INV ((short *)&g_member0_inv)
#pragma pack(1)
struct item_head { char unk_00[0x2f]; unsigned char cls, weight; signed char sub; char unk_32[3]; unsigned char unk_35; char unk_36[0xb]; };
#pragma pack()
struct doll_hotspot { int slot, mask, x0, y0, x1, y1; };
extern struct doll_hotspot *g_doll_hotspots; extern int g_member_sheet_mode[]; extern short g_held_item;
 
#define g_member0_class1 (*(signed char (*)[])((char *)&g_party + 22)) /* STANDIN: view, g_party + 0x16 */
 

/* inventory_click_doll: Click at (x, y) on the paper doll of a member (`click` holds the button mask). With an
   item in the hand: choose the equipment slot from the item class (helm -> head, armour and cloak -> body, amulet,
   gloves -> glove slot, ring -> ring 0 above y 0x28 else ring 1, key -> key slot, other items -> main hand above y
   0x28 else off hand); body armour is refused for a pure mage and for a thief unless it is thief armour. With the
   hand empty: find the slot whose hot spot (g_doll_hotspots, 10 entries per race size) contains the click and
   that holds an item. Refuses the spell items 0x7e .. 0x86. Then swaps with the hand; the hand slots close or open
   the container window; the glove slot applies the glove effects. Returns 1 when a slot was used, 0 otherwise.
   NOTE (original behaviour): with an empty hand `held` is -1 and the container test after the swap reads the item
   table at index -1 (and the glove effects get -1 as the new item); the container test is only reached for the
   off hand slot. */
int inventory_click_doll(int member, int x, int y, int click)
{
    int slot, held, k, slot_item;
    slot = -1;
    if ((click & CLICK_RIGHT) || g_member_sheet_mode[member]) return 0;
    held = g_held_item;
    if (held != -1) {
        switch (((unsigned char *)g_item_types)[held * ITEM_SIZE + ITEM_OFS_CLASS]) {
        case ITEM_CLASS_HELM: slot = SLOT_HEAD; break;
        case ITEM_CLASS_ARMOUR:
            slot = SLOT_BODY;
            if (MEMBER_CLASS0[member * MEMBER_SIZE] == CLASS_MAGE && g_member0_class1[member * MEMBER_SIZE] == CLASS_NONE) slot = -1;
            if (member_has_class(member, CLASS_THIEF) && !item_is_thief_armour(held)) slot = -1;
            break;
        case ITEM_CLASS_CLOAK: slot = SLOT_BODY; break;
        case ITEM_CLASS_AMULET: slot = SLOT_AMULET; break;
        case ITEM_CLASS_GLOVES: slot = SLOT_GLOVES; break;
        case ITEM_CLASS_RING: if (y <= 0x28) slot = SLOT_RING0; else slot = SLOT_RING1; break;
        default:
            if (y <= 0x28) { slot = SLOT_HAND0; if (item_is_key(held)) slot = SLOT_KEY; }
            else slot = SLOT_HAND1;
            break;
        }
    } else {
        for (k = 0; k < 10; k++) {
            if (x >= g_doll_hotspots[k].x0 && x <= g_doll_hotspots[k].x1 && y >= g_doll_hotspots[k].y0 && y <= g_doll_hotspots[k].y1 && (click & g_doll_hotspots[k].mask)
                && *(short *)((char *)MEMBER_INV + (g_doll_hotspots[k].slot * 2 + member * MEMBER_SIZE)) != -1) {
                slot = g_doll_hotspots[k].slot;
                break;
            }
        }
    }
    if (slot == -1) return 0;
    slot_item = *(short *)((char *)MEMBER_INV + (slot * 2 + member * MEMBER_SIZE));
    if ((unsigned)slot_item >= ITEM_SPELL_ITEM_FIRST && (unsigned)slot_item <= ITEM_SPELL_ITEM_LAST) return 0;
    if (slot == SLOT_HAND1 || slot == SLOT_HAND0) {
        if (slot == SLOT_HAND1 && ((unsigned char *)g_item_types)[slot_item * ITEM_SIZE + ITEM_OFS_CLASS] == ITEM_CLASS_CONTAINER) inventory_close_container_anim(member);
        inventory_swap_hand_slot(member, slot, 0);
        if (slot == SLOT_HAND1 && ((struct item_head *)((unsigned char *)g_item_types))[held].cls == ITEM_CLASS_CONTAINER)
            inventory_open_container_anim(member, g_container_type0_kind[((struct item_head *)((unsigned char *)g_item_types))[held].sub * 10], ((struct item_head *)((unsigned char *)g_item_types))[held].sub, held);
    } else {
        if (slot == SLOT_GLOVES) party_slot14_item_effects(member, slot_item, held);
        inventory_swap_hand_slot(member, slot, 1);
    }
    return 1;
}

#undef MEMBER_CLASS0
#undef MEMBER_INV
#pragma pack()
#include "world.h"
#define g_open_container ((unsigned char (*)[4])g_open_container) /* STANDIN: cast view that reproduces the original declaration of the object */
#define party_bytes ((unsigned char *)&g_party)
void *memmove(void *, const void *, unsigned);
struct owned_record { unsigned short unk_lo : 11, owner : 3, unk_hi : 2; char unk_02[0x14]; };
extern void gfx_page_copy_region(int, int, int, int, int), mem_free(void *), ui_click_flush(void); extern void gfx_set_draw_page(unsigned char);

extern void *mem_alloc(int);
extern int g_draw_page; extern unsigned char g_spellpanel_open, g_spellpanel_open_1;
extern int g_member_sheet_mode[];
extern short g_mouse_col;
extern unsigned char g_missiles[];
#define g_missile0_state ((struct owned_record *)((char *)&g_missiles + 20)) /* STANDIN: view, g_missiles + 0x14 */
extern unsigned char g_floor_items[];
#define g_floor_item0_state ((struct owned_record *)((char *)&g_floor_items + 20)) /* STANDIN: view, g_floor_items + 0x14 */

/* party_swap_members: Reorder the party: the member whose left strip was clicked is highlighted, then the next click
   selects the other member (by the panel row under the mouse) and the two records swap places completely - the
   0x248-byte records, the sheet / pack mode, the open container windows - and both panels are redrawn. Clicking the
   same panel cancels. The owner field of every missile in flight and every floor item is swapped too, so thrown
   objects stay attributed to the right member. Closes the spell panel. */
void party_swap_members(int member)
{
    unsigned char *record_b; /* STANDIN: declaration order record_b, scratch, other, k, open_a, record_a, sheet_mode_a, open_b, value (pass-1 tie order) */
    unsigned char *scratch;
    int other;
    int k;
    unsigned char open_a;
    unsigned char *record_a;
    int sheet_mode_a;
    unsigned char open_b;
    int value;
    int value_copy; /* STANDIN: copy-through temp for value */
    gfx_set_draw_page(g_draw_page);
    g_panel_selected = member;
    inventory_redraw_member(member);
    gfx_page_copy_region(g_draw_page, 0, (member + member * 4) << 4, 0x190, 0x50); /* STANDIN: member * 0x50 spelled as its lea/add/shl expansion (other temps) */
    while (mouse_poll_buttons());
    while (!mouse_poll_buttons());
    other = g_mouse_col / 0x50;
    g_panel_selected = -1;
    if (other == member) {
        inventory_redraw_member(member);
        gfx_page_copy_region(g_draw_page, 0, member * 0x50, 0x190, 0x50);
    } else {
        g_spellpanel_open = 0;
        g_spellpanel_open_1 = 0;
        scratch = mem_alloc(MEMBER_SIZE);
        record_a = party_bytes + member * MEMBER_SIZE;
        memmove(scratch, record_a, MEMBER_SIZE);
        record_b = party_bytes + other * MEMBER_SIZE;
        memmove(record_a, record_b, MEMBER_SIZE);
        memmove(record_b, scratch, MEMBER_SIZE);
        mem_free(scratch);
        value = g_member_sheet_mode[other];
        sheet_mode_a = g_member_sheet_mode[member];
        g_member_sheet_mode[member] = value;
        { int tmp; tmp = sheet_mode_a; sheet_mode_a = tmp; } /* STANDIN: copy out and back on the mode - it leaves the savings-86 tie under -oa (mode in EAX, value in EBX as in the original) */
        g_member_sheet_mode[other] = sheet_mode_a;
        for (k = 0; k < 4; k++) {
            open_a = g_open_container[member][k];
            open_b = g_open_container[other][k];
            { unsigned char tmp; tmp = open_a; open_a = tmp; } /* STANDIN: copy out and back on open_a (loop depth 1) - it rises past open_b in the savings-162 byte tie under -oa (open_a BL, open_b BH as in the original) */
            g_open_container[member][k] = open_b;
            g_open_container[other][k] = open_a;
        }
        value_copy = member * 0x50; value = value_copy; /* STANDIN: copy through value_copy (+1 in-block node) */
        g_panel_y = value;
        inventory_redraw_member(member);
        gfx_page_copy_region(g_draw_page, 0, value, 0x190, 0x50);
        value = other * 0x50;
        g_panel_y = value;
        inventory_redraw_member(other);
        gfx_page_copy_region(g_draw_page, 0, value, 0x190, 0x50);
        for (k = 0; k < g_missile_count; k++) {
            if (g_missile0_state[k].owner == (unsigned short)member) g_missile0_state[k].owner = other;
            else if (g_missile0_state[k].owner == (unsigned short)other) g_missile0_state[k].owner = member;
        }
        for (k = 0; k < B00075618_b1.n_floor_items; k++) {
            if (g_floor_item0_state[k].owner == (unsigned short)member) g_floor_item0_state[k].owner = other;
            else if (g_floor_item0_state[k].owner == (unsigned short)other) g_floor_item0_state[k].owner = member;
        }
    }
    ui_click_flush();
}

#undef g_open_container
#undef party_bytes
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;

extern void res_string_get(char *, int);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int);
extern void text_draw_centred(int, int, int, char *, int);

extern char *str_int_to_dec(int);
extern int g_panel_y, g_member_sheet_mode[]; extern unsigned char g_desc_msg_active;
extern struct cursor_state g_cursor;
extern char g_text_buf[]; extern int g_res_base_hud;
#include "records.h"
#define party_records ((struct party_member *)&g_party)
 extern struct cursor_state g_cursor;
/* inventory_show_effects: Show the list of the spell effects active on a member (clicked on the effects icon): an
   icon and the name (string 0x24c + effect bit number) per set bit of the effect mask, up to 14 lines, in an
   overlay on the panel until the next click; then the panel is redrawn. Does nothing when no effect is active. */
void inventory_show_effects(int member)
{
    int k, bit_mask, x, shown;
    g_desc_msg_active = 0;
    if (party_records[member].effects) {
        gfx_set_draw_page(g_draw_page);
        inventory_draw_portrait_box(member);
        gfx_draw_resource_picture(0x73, g_panel_y, 0x25, 2);
        if (!g_member_sheet_mode[member]) gfx_draw_res(0, 0x45, g_panel_y + 0x38, 1, 2);
        x = 0x88;
        for (k = 0, shown = 0, bit_mask = 1; bit_mask <= 0x2000000 && shown < 14; k++, bit_mask <<= 1) {
            if (party_records[member].effects & bit_mask) {
                res_string_get(g_text_buf, 0x24c + k);
                gfx_draw_res(2 + k, x, g_panel_y + 7, g_res_base_hud + 0x4d, 0);
                text_draw_at(x + 4, g_panel_y + 0x10, g_text_buf, 1);
                shown++;
                x += 0x12;
            }
        }
        inventory_describe_item(g_cursor.held_item, g_cursor.held_identified);
        inventory_show_item_cursor_rect(g_cursor.held_item, g_cursor.held_identified, 0x73, member * 0x50, 0x11d, 0x50);
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        gfx_set_draw_page(g_draw_page);
        inventory_redraw_member(member);
        inventory_describe_item(g_cursor.held_item, g_cursor.held_identified);
        inventory_show_item_cursor_rect(g_cursor.held_item, g_cursor.held_identified, 0, g_panel_y, 400, 0x50);
        while (mouse_poll_buttons()) ;
        ui_click_flush();
    }
}

#undef party_records
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;

extern void res_string_get(char *, int);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int);
extern void text_draw_centred(int, int, int, char *, int);

extern char *str_int_to_dec(int);
extern int g_panel_y, g_member_sheet_mode[]; extern unsigned char g_desc_msg_active;
#include "records.h"
extern struct cursor_state g_cursor; /* struct cursor_state from records.h as in the module's other files */
extern char g_text_buf[];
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
    if (!g_member_sheet_mode[member]) gfx_draw_res(0, 0x45, g_panel_y + 0x38, 1, 2);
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
    inventory_describe_item(g_cursor.held_item, g_cursor.held_identified);
    inventory_show_item_cursor_rect(g_cursor.held_item, g_cursor.held_identified, 0x73, member * 0x50, 0x11d, 0x50);
    while (mouse_poll_buttons()) ;
    while (!mouse_poll_buttons()) ;
    gfx_set_draw_page(g_draw_page);
    inventory_redraw_member(member);
    inventory_describe_item(g_cursor.held_item, g_cursor.held_identified);
    inventory_show_item_cursor_rect(g_cursor.held_item, g_cursor.held_identified, 0, g_panel_y, 400, 0x50);
    while (mouse_poll_buttons()) ;
    ui_click_flush();
}

extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;

extern void res_string_get(char *, int);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int);
extern void text_draw_centred(int, int, int, char *, int);

extern char *str_int_to_dec(int);
extern int g_panel_y, g_member_sheet_mode[]; extern unsigned char g_desc_msg_active;
extern struct cursor_state g_cursor;
extern char g_text_buf[]; extern int g_res_base_hud;
#include "records.h"
#define party_records ((struct party_member *)&g_party)
 extern struct cursor_state g_cursor;
/* inventory_show_ailments: Show the ailments of a member (clicked on the ailment icon): an icon and the name (string
   0x28d + k) for each of possessed, held, diseased, poisoned and paralysed (status bits 0x100 .. 0x1000), in an
   overlay on the panel until the next click; then the panel is redrawn. Does nothing without an ailment. */
void inventory_show_ailments(int member)
{
    int k, bit_mask, x;
    g_desc_msg_active = 0;
    if (party_records[member].status & MEMBER_AILMENTS) {
        gfx_set_draw_page(g_draw_page);
        inventory_draw_portrait_box(member);
        gfx_draw_resource_picture(0x73, g_panel_y, 0x25, 2);
        if (!g_member_sheet_mode[member]) gfx_draw_res(0, 0x45, g_panel_y + 0x38, 1, 2);
        x = 0x88;
        for (k = 0, bit_mask = MEMBER_POSSESSED; bit_mask <= MEMBER_PARALYSED; k++, bit_mask <<= 1) {
            if (party_records[member].status & bit_mask) {
                res_string_get(g_text_buf, 0x28d + k);
                gfx_draw_res(0x1c + k, x, g_panel_y + 7, g_res_base_hud + 0x4d, 0);
                text_draw_at(x + 4, g_panel_y + 0x10, g_text_buf, 1);
                x += 0x12;
            }
        }
        inventory_describe_item(g_cursor.held_item, g_cursor.held_identified);
        inventory_show_item_cursor_rect(g_cursor.held_item, g_cursor.held_identified, 0x73, member * 0x50, 0x11d, 0x50);
        while (mouse_poll_buttons()) ;
        while (!mouse_poll_buttons()) ;
        gfx_set_draw_page(g_draw_page);
        inventory_redraw_member(member);
        inventory_describe_item(g_cursor.held_item, g_cursor.held_identified);
        inventory_show_item_cursor_rect(g_cursor.held_item, g_cursor.held_identified, 0, g_panel_y, 400, 0x50);
        while (mouse_poll_buttons()) ;
        ui_click_flush();
    }
}

#undef party_records
#define g_open_container ((signed char *)g_open_container) /* STANDIN: cast view that reproduces the original declaration of the object */
#define party_bytes ((char *)&g_party)

extern int g_panel_y; extern char g_doll_hotspots_small[], g_doll_hotspots_medium[];
extern struct doll_hotspot *g_doll_hotspots; extern void *g_desc_bar_save;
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
    if (*(unsigned short *)(party_bytes + member * MEMBER_SIZE + 0x10) & MEMBER_GONE) goto done;
    if (!party_race_is_medium(member)) g_doll_hotspots = (struct doll_hotspot *)g_doll_hotspots_small;
    else g_doll_hotspots = (struct doll_hotspot *)g_doll_hotspots_medium;
    if (g_open_container[member * 4] != -1 && x >= 0xdb && x <= 0x11f && y >= 5 && y <= 0x4d) {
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
        mem_free(g_desc_bar_save);
        view_redraw_screen();
        mouse_poll_move_input();
    }
}

#undef g_open_container
#undef party_bytes
/* debug_pick_item: Debug item picker: while no mouse button is pressed the mouse position selects an item number
   (clamped to the item count) and its description is shown; the left button puts that item into the hand. */
extern int mouse_poll_buttons(void); extern void gfx_set_draw_page(unsigned char), gfx_page_copy_region(int, int, int, int, int), cursor_set_held_item(short, unsigned char);
extern short g_mouse_col; extern int g_item_type_count, g_draw_page;
void debug_pick_item(void)
{
    int last_item, item, buttons;
    last_item = -1;
    item = 0;
    while (!(buttons = mouse_poll_buttons())) {
        item = g_mouse_col;
        if (item == last_item) continue;
        if (item > g_item_type_count) item = g_item_type_count;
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
extern void clock_state_push(int), floor_item_drop(int, int, int, int, int, int, int), ui_click_dispatch(void), clock_state_pop(void); extern int pf_key_peek(void); extern unsigned pf_ticks(void);
extern unsigned g_desc_msg_until; extern unsigned char g_desc_msg_active, g_ui_screen[], g_held_item_flag; /* STANDIN: g_ui_screen as an array, as inventory_enter declares it (one declaration for the module) */ extern short g_held_item; extern int g_party_x, g_party_y;
void inventory_loop(void)
{
    g_desc_msg_until = 0;
    g_desc_msg_active = 0;
    clock_state_push(0);
    inventory_enter();
    while (g_ui_screen[0] == 1) {
        if (pf_key_peek() == 0x44 && g_held_item != -1)
            floor_item_drop(0x80, g_held_item, g_held_item_flag, g_party_x, g_party_y, 1, 1);
        if (g_desc_msg_active) {
            if (pf_ticks() > g_desc_msg_until) {
                g_desc_msg_until = 0;
                g_desc_msg_active = 0;
                inventory_describe_item(g_held_item, g_held_item_flag);
            }
        }
        ui_click_dispatch();
    }
    clock_state_pop();
}

/* Initialised data of the module. */
/* Text pieces of the item description and the scribe messages. */
char *g_charges_label = "; CHARGES: ";
char *g_scribe_not_understood = "you do not understand this spell to scribe it.";
char *g_spell_scribed = " SPELL SCRIBED.";
char *g_spell_already_known = "that spell is already in your spell book.";
unsigned g_desc_msg_until = 0;
unsigned char g_desc_msg_active = 0;
unsigned char g_pad_00056dad[1] = { 0x2c };   /* STANDIN: one filler byte before the next name (alignment in the original: compiler buffer contents) */
short g_detect_magic_count[1] = { 0 };
/* Paper-doll hot spots, 10 records of struct doll_hotspot (ints: equipment slot, click mask, x0, y0, x1, y1) per race size. */
char g_doll_hotspots_medium[240] = {
    0x11, 0, 0, 0, 1, 0, 0, 0, -0x80, 0, 0, 0, 0x1e, 0, 0, 0,
    -0x67, 0, 0, 0, 0x31, 0, 0, 0, 0x12, 0, 0, 0, 1, 0, 0, 0,
    -0x66, 0, 0, 0, 0x22, 0, 0, 0, -0x56, 0, 0, 0, 0x2c, 0, 0, 0,
    0x10, 0, 0, 0, 1, 0, 0, 0, -0x66, 0, 0, 0, 0x1b, 0, 0, 0,
    0x23, 1, 0, 0, 0x34, 0, 0, 0, 0x13, 0, 0, 0, 1, 0, 0, 0,
    -0x7e, 0, 0, 0, 0x11, 0, 0, 0, -0x5d, 0, 0, 0, 0x1f, 0, 0, 0,
    0x14, 0, 0, 0, 1, 0, 0, 0, -0x4e, 0, 0, 0, 0x10, 0, 0, 0,
    -0x3d, 0, 0, 0, 0x1b, 0, 0, 0, 0x14, 0, 0, 0, 1, 0, 0, 0,
    -0x4e, 0, 0, 0, 0x34, 0, 0, 0, -0x3d, 0, 0, 0, 0x3f, 0, 0, 0,
    0xc, 0, 0, 0, 1, 0, 0, 0, -8, 0, 0, 0, 3, 0, 0, 0,
    0x17, 1, 0, 0, 0x12, 0, 0, 0, 0xd, 0, 0, 0, 1, 0, 0, 0,
    -8, 0, 0, 0, 0x3d, 0, 0, 0, 0x17, 1, 0, 0, 0x4c, 0, 0, 0,
    0xe, 0, 0, 0, 1, 0, 0, 0, 0x6e, 0, 0, 0, 3, 0, 0, 0,
    0x23, 1, 0, 0, 0x1a, 0, 0, 0, 0xf, 0, 0, 0, 1, 0, 0, 0,
    0x6e, 0, 0, 0, 0x35, 0, 0, 0, 0x23, 1, 0, 0, 0x4c
};
char g_doll_hotspots_small[240] = {
    0x11, 0, 0, 0, 1, 0, 0, 0, -0x6e, 0, 0, 0, 0x1e, 0, 0, 0,
    -0x55, 0, 0, 0, 0x31, 0, 0, 0, 0x12, 0, 0, 0, 1, 0, 0, 0,
    -0x54, 0, 0, 0, 0x22, 0, 0, 0, -0x44, 0, 0, 0, 0x2c, 0, 0, 0,
    0x10, 0, 0, 0, 1, 0, 0, 0, -0x54, 0, 0, 0, 0x1b, 0, 0, 0,
    0x23, 1, 0, 0, 0x34, 0, 0, 0, 0x13, 0, 0, 0, 1, 0, 0, 0,
    -0x6c, 0, 0, 0, 0x11, 0, 0, 0, -0x4b, 0, 0, 0, 0x1f, 0, 0, 0,
    0x14, 0, 0, 0, 1, 0, 0, 0, -0x3c, 0, 0, 0, 0x10, 0, 0, 0,
    -0x2b, 0, 0, 0, 0x1b, 0, 0, 0, 0x14, 0, 0, 0, 1, 0, 0, 0,
    -0x3c, 0, 0, 0, 0x34, 0, 0, 0, -0x2b, 0, 0, 0, 0x3f, 0, 0, 0,
    0xc, 0, 0, 0, 1, 0, 0, 0, -8, 0, 0, 0, 3, 0, 0, 0,
    0x17, 1, 0, 0, 0x12, 0, 0, 0, 0xd, 0, 0, 0, 1, 0, 0, 0,
    -8, 0, 0, 0, 0x3d, 0, 0, 0, 0x17, 1, 0, 0, 0x4c, 0, 0, 0,
    0xe, 0, 0, 0, 1, 0, 0, 0, -0x80, 0, 0, 0, 3, 0, 0, 0,
    0x23, 1, 0, 0, 0x1a, 0, 0, 0, 0xf, 0, 0, 0, 1, 0, 0, 0,
    -0x80, 0, 0, 0, 0x35, 0, 0, 0, 0x23, 1, 0, 0, 0x4c
};
/* Per member: 1 when the panel shows the character sheet, 0 for the pack grid (the four ints are one array). */
int g_member_sheet_mode[1] = { 0 };
int g_member_sheet_mode_1 = 0;   /* type from another module's declaration */
int g_member_sheet_mode_2 = 0;   /* type from another module's declaration */
int g_member_sheet_mode_3 = 0;   /* type from another module's declaration */
/* Per member: the open container window of the off hand (kind, type, state, item), all -1 when closed. */
struct open_container g_open_container[4] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
/* Dexterity armour class adjustments (indexed from 1), followed by the slot lists of the containers (shorts; g_container_types points into it). */
signed char g_dex_adj_and_slot_store[896] = {
    5, 5, 4, 3, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, -1, -2,
    -3, -4, -4, 0, 0x47, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, 0x46, 0, -1, -1, -1, -1, -1, -1, 0x45, 0, -1, -1,
    -1, -1, -1, -1, 0x46, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x5d, 0, -1, -1,
    -0x4b, 0, -0x4a, 0, -0x36, 0, -0x21, 0, -1, -1, -1, -1, 0x3c, 0, 0x3f, 0,
    0x41, 0, 0x41, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x2f, 0, 0x2f, 0,
    0x2f, 0, 0x2f, 0, 3, 0, 0x3f, 0, 0x3c, 0, 0x41, 0, 0x3f, 0, 0x3f, 0,
    0x3f, 0, 0x41, 0, -1, -1, -1, -1, -1, -1, -1, -1, 0xe, 0, 0x28, 0,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x5d, 0, 10, 0,
    0x12, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x42, 0, 0x3d, 0,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -0x2b, 0, -0x2a, 0,
    -0x29, 0, 0x5d, 0, -1, -1, -1, -1, -1, -1, -1, -1, 0x3c, 0, 0x3c, 0,
    0x1b, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x7c, 0, 0x44, 0,
    0x3e, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x5d, 0, 0x2b, 0,
    -0x24, 0, -0x3c, 0, 0x1d, 1, -1, -1, -1, -1, -1, -1, 0x1b, 0, 0x3f, 0,
    0x3f, 0, -0x24, 0, 0x3c, 0, 0x1a, 0, 0x2f, 0, 0x2f, 0, 0x42, 0, -0x27, 0,
    -0x20, 0, -0x25, 0, -1, -1, -1, -1, -1, -1, -1, -1, -0x3b, 0, 0x3f, 0,
    0x3c, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x44, 0, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x56, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -0x37, 0, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -0x2e, 0, -0x35, 0, -0x33, 0, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x58, 0, 0x58, 0, 0x58, 0, 0x58, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    -0x5c, 0, -0x5c, 0, -0x5c, 0, -0x5c, 0, -0x5c, 0, -0x5c, 0, -0x5c, 0, -0x5c
};
/* Container types: capacity, slots per column, weight limit (half pounds, 0x7f none), first y, kind, slot list, identified mask. */
struct container_type g_container_types[62] = {
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 20, 0,
    8, 4, 0x1e, 5, 1, (char *)&g_dex_adj_and_slot_store + 92, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 188, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 396, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 524, 0,
    6, 3, 0x7f, 0xe, 5, (char *)&g_dex_adj_and_slot_store + 620, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 656, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 536, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 672, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 204, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 28, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 688, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 220, 0,
    6, 3, 0x7f, 0xe, 5, (char *)&g_dex_adj_and_slot_store + 632, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 236, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 36, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 252, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 44, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 268, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 412, 0,
    8, 4, 0xff, 5, 1, (char *)&g_dex_adj_and_slot_store + 880, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 284, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 300, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 316, 0,
    6, 3, 0x7f, 0xe, 5, (char *)&g_dex_adj_and_slot_store + 644, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 704, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 332, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 52, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 548, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 720, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 348, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 364, 0,
    8, 4, 0x1e, 5, 1, (char *)&g_dex_adj_and_slot_store + 108, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 380, 0,
    8, 4, 0x1e, 5, 1, (char *)&g_dex_adj_and_slot_store + 124, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 428, 0,
    8, 4, 0x1e, 5, 1, (char *)&g_dex_adj_and_slot_store + 140, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 736, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 60, 0,
    8, 4, 0x1e, 5, 1, (char *)&g_dex_adj_and_slot_store + 156, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 752, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 768, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 68, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 444, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 460, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 560, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 572, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 784, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 476, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 800, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 76, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 492, 0,
    8, 4, 0x1e, 5, 1, (char *)&g_dex_adj_and_slot_store + 172, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 816, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 584, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 508, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 84, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 596, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 832, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 848, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 608, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 864
};
char g_text_buf[177] = { 0 };
unsigned char g_sprite_colour_a = 0;   /* type from another module's declaration */
unsigned char g_sprite_colour_gap[3] = { 0, 0, 0 };   /* no name in the sources */
unsigned char g_sprite_colour_b = 0;   /* type from another module's declaration */
unsigned char g_sprite_colour_tail[74] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
unsigned char g_automap_text_buf[1790] = { 0 };   /* only other modules name it: bytes */
unsigned char g_xp_table_head[2] = { 0 };   /* only other modules name it: bytes */
/* Experience points in thousands needed per level for each of six class tables. */
unsigned short g_xp_table[6][20] = {
    0, 2, 4, 8, 0x10, 0x20, 0x40, 0x7d, 0xfa, 0x1f4, 0x2ee, 0x3e8, 0x4e2, 0x5dc, 0x6d6, 0x7d0,
    0x8ca, 0x9c4, 0xabe, 0xbb8, 0, 2, 4, 9, 0x12, 0x24, 0x4b, 0x96, 0x12c, 0x258, 0x384, 0x4b0,
    0x5dc, 0x708, 0x834, 0x960, 0xa8c, 0xbb8, 0xce4, 0xe10, 0, 2, 4, 9, 0x12, 0x24, 0x4b, 0x96,
    0x12c, 0x258, 0x384, 0x4b0, 0x5dc, 0x708, 0x834, 0x960, 0xa8c, 0xbb8, 0xce4, 0xe10, 0, 1, 3, 6,
    0xd, 0x1b, 0x37, 0x6e, 0xe1, 0x1c2, 0x2a3, 0x384, 0x465, 0x546, 0x627, 0x708, 0x7e9, 0x807, 0x9ab, 0xa8c,
    0, 2, 5, 10, 0x14, 0x28, 0x3c, 0x5a, 0x87, 0xfa, 0x177, 0x2ee, 0x465, 0x5dc, 0x753, 0x8ca,
    0xa41, 0xbb8, 0xd2f, 0xea6, 0, 1, 2, 5, 10, 0x14, 0x28, 0x46, 0x6e, 0xa0, 0xdc, 0x1b8,
    0x294, 0x370, 0x44c, 0x528, 0x604, 0x6e0, 0x7bc, 0x898
};
/* Encumbrance limits (pounds) per strength row (strength 3 upwards, 18 split by percentile): the five bands. */
unsigned short g_encumbrance_limits[22][5] = {
    1, 2, 3, 4, 6, 5, 6, 7, 9, 10, 10, 0xd, 0x10, 0x13, 0x19, 10,
    0xd, 0x10, 0x13, 0x19, 0x14, 0x1d, 0x26, 0x2e, 0x37, 0x14, 0x1d, 0x26, 0x2e, 0x37, 0x23, 0x32,
    0x41, 0x50, 0x5a, 0x23, 0x32, 0x41, 0x50, 0x5a, 0x28, 0x3a, 0x4c, 0x60, 0x6e, 0x28, 0x3a, 0x4c,
    0x60, 0x6e, 0x2d, 0x45, 0x5d, 0x75, 0x8c, 0x2d, 0x45, 0x5d, 0x75, 0x8c, 0x37, 0x55, 0x73, 0x91,
    0xaa, 0x37, 0x55, 0x73, 0x91, 0xaa, 0x46, 0x64, 0x82, 0xa0, 0xc3, 0x55, 0x79, 0x9d, 0xc1, 0xdc,
    0x6e, 0x95, 0xbc, 0xe3, 0xff, 0x87, 0xae, 0xd5, 0xfc, 0x118, 0xa0, 0xc7, 0xee, 0x115, 0x131, 0xb9,
    0xe0, 0x107, 0x12e, 0x14a, 0xeb, 0x112, 0x139, 0x160, 0x17c, 0x14f, 0x176, 0x19d, 0x1c4, 0x1e0
};
void *g_desc_bar_save = 0;
int g_panel_y = 0;
int g_panel_selected = -1;
