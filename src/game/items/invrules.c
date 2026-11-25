/* @modular CODE2 */
#include "c2state.h"
/* The item and equipment rules of the inventory screen (docs/REFACTOR.md 6.5, lane 4.U4): the state part of
   inventory_swap_hand_slot, inventory_click_container and inventory_click_doll (src/game/ui/inventory.c), which keep
   the hit tests of the clicks, the drawing, the description bar and the item cursor.  The functions take and return
   plain data and draw, read and wait for nothing.  Made in phase 4: no original, no row in the symbol database. */
#include "codes.h"
#include "records.h"
#include "world.h"
#include "chars.h"
#include "c2items.h"
#include "c2party.h"
#include "c2spbook.h"
#include "c2story.h"
#include "c2scrn.h"

/* The quest item 0x35 in a slot takes one of its four pieces 0x61 .. 0x64 from the hand: the quest flag of the
   piece's number is set.  Returns 1 when the piece was inserted (the hand is then emptied by the caller), else 0. */
int member_insert_quest_piece(int slot_item, int held_item)
{
    if (slot_item == 0x35 && held_item >= 0x61 && held_item <= 0x64) {
        quest_flag_set(held_item - 0x61);
        return 1;
    }
    return 0;
}

/* Puts an item (with its identified flag) into inventory slot `slot` of member `member`. */
void member_slot_store(int member, int slot, int item, int identified)
{
    g->party[member].inv[slot] = item;
    party_set_slot_identified(member, slot, identified);
}

/* After a change of the member's equipment: taking off the ring 0x48 (`had_ring`: worn before the change) refits the
   mage spell slots of a mage, and the item 0x67 in either hand sets effect bit 0x400000 (cleared otherwise). */
void member_equipment_changed(int member, int had_ring)
{
    struct party_member *pm = &g->party[member];
    if (!party_wears_ring(member, ITEM_RING_SPELL_SLOTS) && had_ring == 1 && spell_caster_slot(1, member))
        spellbook_fit_mage_slots(member, pm->level[spell_caster_slot(1, member)]);
    if (pm->inv[SLOT_HAND0] == 0x67 || pm->inv[SLOT_HAND1] == 0x67) pm->effects |= 0x400000;
    else pm->effects &= ~0x400000;
}

/* The equipment slot an item from the hand goes to when it is dropped on the paper doll of member `member` at height
   `y`: helm -> head; armour -> body, refused (-1) for a pure mage and for a thief unless it is thief armour; cloak ->
   body; amulet; gloves -> the glove slot; ring -> ring 0 at y 0x28 and above it, else ring 1; any other item -> the
   main hand at y 0x28 and above it (the key slot for a key), else the off hand. */
int member_doll_slot_for_item(int member, int held, int y)
{
    struct party_member *pm = &g->party[member];
    int slot = -1;
    switch (g_item_types[held].cls) {
    case ITEM_CLASS_HELM: slot = SLOT_HEAD; break;
    case ITEM_CLASS_ARMOUR:
        slot = SLOT_BODY;
        if (pm->cls[0] == CLASS_MAGE && pm->cls[1] == CLASS_NONE) slot = -1;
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
    return slot;
}

/* May the open container window of a container of kind `kind` take the item `held` from the hand (-1: an empty hand)?
   The pouches, scroll cases, key rings and quivers (CONTAINER_KIND_*) take only their item class; a kind below 2 takes
   no two-handed item (grip 2 and more); no container takes a container of its own kind.  Returns 1 or 0.  (These are
   not the rules of container_put_item, which puts an item into a container carried in a slot.) */
int container_window_accepts(int kind, int held)
{
    if (held != -1) {
        switch (kind) {
        case CONTAINER_KIND_BULLETS: if (g_item_types[held].cls != ITEM_CLASS_BULLET) return 0; break;
        case CONTAINER_KIND_SCROLLS: if (g_item_types[held].cls != ITEM_CLASS_SCROLL) return 0; break;
        case CONTAINER_KIND_KEYS: if (g_item_types[held].cls != ITEM_CLASS_KEY) return 0; break;
        case CONTAINER_KIND_ARROWS: if (g_item_types[held].cls != ITEM_CLASS_ARROW) return 0; break;
        }
    }
    if (kind >= 2 || held == -1 || g_item_types[held].grip < 2)
        if (held == -1 || g_item_types[held].cls != ITEM_CLASS_CONTAINER || g_container_types[g_item_types[held].sub].kind != kind) return 1;
    return 0;
}

/* Does the exchange of the item `old_item` in a slot of the container type `type` (the container item
   `container_item`) for the item `held` keep the contents within the weight limit (twice max_weight, in half pounds)?
   The weight counted is that of the contents (item_container_weight) less the container item's own weight, less the
   item taken out and plus the item put in, each with its own contents when it is a container. */
int container_exchange_fits(int type, int container_item, int old_item, int held)
{
    int weight = item_container_weight(type);
    weight -= g_item_types[container_item].weight;
    if (old_item != -1) {
        if (g_item_types[old_item].cls == ITEM_CLASS_CONTAINER) weight -= item_container_weight(g_item_types[old_item].sub);
        weight -= g_item_types[old_item].weight;
    }
    if (held != -1) {
        if (g_item_types[held].cls == ITEM_CLASS_CONTAINER) weight += item_container_weight(g_item_types[held].sub);
        weight += g_item_types[held].weight;
    }
    return weight <= g_container_types[type].max_weight * 2;
}

/* Puts an item (with its identified flag) into slot `slot` of the container type `type`. */
void container_slot_store(int type, int slot, int item, int identified)
{
    g_container_types[type].slots[slot] = item;
    container_set_slot_identified(type, slot, identified);
}
