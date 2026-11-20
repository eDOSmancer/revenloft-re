/* @fragment CODE1:m15d90:1 */
#include "c1chgen.h"
#include "codes.h"
/* Character creation: class combination index and starting equipment of the two new party members
   (g_chargen_party[0..1]). Main entry points: chargen_class_combo, chargen_assign_start_equipment.
   Class combination index (row of g_start_equipment): 0..5 = the single class (CLASS_*), 6..12 the
   two-class pairs, 13 and 14 the three-class combinations. */
#include "records.h"

/* Returns the class combination index of party member `member` (0 or 1) from its three class slots
   (CLASS_NONE = -1 = unused): the class itself for one class, COMBO_* for the supported pairs (in
   either slot order) and the triples (COMBO_TRIPLE_THIEF if a slot holds the thief, else COMBO_TRIPLE).
   NOTE (original behaviour): an unsupported pair leaves the result unassigned (indeterminate; B011, B220). */
int chargen_class_combo(int member)
{
    const signed char *cls = g_chargen_party[member].cls;
    unsigned char combo;

    if (cls[1] == CLASS_NONE) combo = cls[0];
    else if (cls[2] == CLASS_NONE) {
        if (cls[0] == CLASS_FIGHTER) {
            if (cls[1] == CLASS_THIEF) combo = COMBO_FIGHTER_THIEF;
            if (cls[1] == CLASS_CLERIC) combo = COMBO_FIGHTER_CLERIC;
            if (cls[1] == CLASS_MAGE) combo = COMBO_FIGHTER_MAGE;
        }
        if (cls[0] == CLASS_THIEF) {
            if (cls[1] == CLASS_FIGHTER) combo = COMBO_FIGHTER_THIEF;
            if (cls[1] == CLASS_CLERIC) combo = COMBO_CLERIC_THIEF;
            if (cls[1] == CLASS_MAGE) combo = COMBO_MAGE_THIEF;
        }
        if (cls[0] == CLASS_RANGER) combo = COMBO_RANGER_CLERIC;
        if (cls[0] == CLASS_CLERIC) {
            if (cls[1] == CLASS_FIGHTER) combo = COMBO_FIGHTER_CLERIC;
            if (cls[1] == CLASS_THIEF) combo = COMBO_CLERIC_THIEF;
            if (cls[1] == CLASS_MAGE) combo = COMBO_CLERIC_MAGE;
            if (cls[1] == CLASS_RANGER) combo = COMBO_RANGER_CLERIC;
        }
        if (cls[0] == CLASS_MAGE) {
            if (cls[1] == CLASS_FIGHTER) combo = COMBO_FIGHTER_MAGE;
            if (cls[1] == CLASS_CLERIC) combo = COMBO_CLERIC_MAGE;
            if (cls[1] == CLASS_THIEF) combo = COMBO_MAGE_THIEF;
        }
    } else if (cls[0] == CLASS_THIEF || cls[1] == CLASS_THIEF || cls[2] == CLASS_THIEF) combo = COMBO_TRIPLE_THIEF;
    else combo = COMBO_TRIPLE;
    return combo;
}

/* Gives both new party members (g_chargen_party[0..1]) the starting equipment of their class combination
   and race (g_start_equipment[combo][race]): head, body, both hands and the first START_PACK_SLOTS pack slots.
   If both members have the same combination and race, the second member's containers are removed from the
   pack again (so the pair does not start with duplicate sacks). */
extern unsigned char *g_chargen_item_types;      /* the item type records of OBJECTS.DAT (ITEM_TYPE_SIZE bytes each; chargen.c) */

void chargen_assign_start_equipment(void)
{
    struct party_member *pm;
    const struct start_equipment *start;
    int member, slot;

    for (member = 0; member < 2; member++) {
        pm = &g_chargen_party[member];
        start = &g_start_equipment[chargen_class_combo(member)][pm->race];
        pm->inv[SLOT_HAND0] = start->hand0;
        pm->inv[SLOT_HAND1] = start->hand1;
        pm->inv[SLOT_BODY] = start->body;
        pm->inv[SLOT_HEAD] = start->head;
        for (slot = 0; slot < START_PACK_SLOTS; slot++) pm->inv[slot] = start->pack[slot];
    }
    if (chargen_class_combo(0) == chargen_class_combo(1) && g_chargen_party[0].race == g_chargen_party[1].race) {
        pm = &g_chargen_party[1];
        for (slot = 0; slot < START_PACK_SLOTS; slot++)
            if (g_chargen_item_types[pm->inv[slot] * ITEM_TYPE_SIZE + ITEM_OFS_CLASS] == ITEM_CLASS_CONTAINER) pm->inv[slot] = -1;
    }
}
