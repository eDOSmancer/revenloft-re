/* @fragment CODE1:m15d90:1 */
#include "c1chgen.h"
#include "codes.h"
/* Character creation: class combination index and starting equipment of the two new party members
   (g_chargen_party[0..1]). Main entry points: chargen_class_combo, chargen_assign_start_equipment.
   Class combination index (row of g_start_equipment): 0..5 = the single class (CLASS_*), 6..12 the
   two-class pairs, 13 and 14 the three-class combinations. */
#include "records.h"

/* combination indexes of the two-class pairs */
#define START_PACK_SLOTS 10 /* pack slots (inv[0..9]) given by the starting equipment */

#define g_chargen_party_class0 ((signed char *)((char *)&g_chargen_party + 21)) /* STANDIN: view, g_chargen_party + 0x15 */
#define g_chargen_party_class1 ((signed char *)((char *)&g_chargen_party + 22)) /* STANDIN: view, g_chargen_party + 0x16 */
#define g_chargen_party_class2 ((signed char *)((char *)&g_chargen_party + 23)) /* STANDIN: view, g_chargen_party + 0x17 */

#define C0 g_chargen_party_class0[member * MEMBER_SIZE]
#define C1 g_chargen_party_class1[member * MEMBER_SIZE]
#define C2 g_chargen_party_class2[member * MEMBER_SIZE]
/* Returns the class combination index of party member `member` (0 or 1) from its three class slots
   (CLASS_NONE = -1 = unused): the class itself for one class, COMBO_* for the supported pairs (in
   either slot order) and the triples (COMBO_TRIPLE_THIEF if a slot holds the thief, else COMBO_TRIPLE).
   NOTE (original behaviour): an unsupported pair leaves the result unassigned (indeterminate). */
int chargen_class_combo(int member)
{
    unsigned char combo;
    if (C1 == CLASS_NONE) combo = C0;
    else if (C2 == CLASS_NONE) {
        if (C0 == CLASS_FIGHTER) {
            if (C1 == CLASS_THIEF) combo = COMBO_FIGHTER_THIEF;
            if (C1 == CLASS_CLERIC) combo = COMBO_FIGHTER_CLERIC;
            if (C1 == CLASS_MAGE) combo = COMBO_FIGHTER_MAGE;
        }
        if (C0 == CLASS_THIEF) {
            if (C1 == CLASS_FIGHTER) combo = COMBO_FIGHTER_THIEF;
            if (C1 == CLASS_CLERIC) combo = COMBO_CLERIC_THIEF;
            if (C1 == CLASS_MAGE) combo = COMBO_MAGE_THIEF;
        }
        if (C0 == CLASS_RANGER) combo = COMBO_RANGER_CLERIC;
        if (C0 == CLASS_CLERIC) {
            if (C1 == CLASS_FIGHTER) combo = COMBO_FIGHTER_CLERIC;
            if (C1 == CLASS_THIEF) combo = COMBO_CLERIC_THIEF;
            if (C1 == CLASS_MAGE) combo = COMBO_CLERIC_MAGE;
            if (C1 == CLASS_RANGER) combo = COMBO_RANGER_CLERIC;
        }
        if (C0 == CLASS_MAGE) {
            if (C1 == CLASS_FIGHTER) combo = COMBO_FIGHTER_MAGE;
            if (C1 == CLASS_CLERIC) combo = COMBO_CLERIC_MAGE;
            if (C1 == CLASS_THIEF) combo = COMBO_MAGE_THIEF;
        }
    } else if (C0 == CLASS_THIEF || C1 == CLASS_THIEF || C2 == CLASS_THIEF) combo = COMBO_TRIPLE_THIEF;
    else combo = COMBO_TRIPLE;
    return combo;
}

#undef C0
#undef C1
#undef C2
/* Gives both new party members (g_chargen_party[0..1]) the starting equipment of their class combination
   and race (g_start_equipment[combo][race]): head, body, both hands and the first 10 pack slots. If both
   members have the same combination and race, the second member's containers are removed from the pack
   again (so the pair does not start with duplicate sacks). */
struct start_equipment { short head, body, hand0, hand1, pack[START_PACK_SLOTS]; };
 extern unsigned char *g_chargen_item_types; extern struct start_equipment g_start_equipment[][6];  
#define W(a, o) (*(short *)((a) + (o)))
/* STANDIN: `race = 0` initialiser at the declaration and the order of the locals only reproduce the original register allocation */
void chargen_assign_start_equipment(void) { int slot, combo, race = 0, member, i; for (member = 0; member < 2; member++) { combo = chargen_class_combo(member); race = g_chargen_party[member].race; g_chargen_party[member].inv[SLOT_HAND0] = g_start_equipment[combo][race].hand0; g_chargen_party[member].inv[SLOT_HAND1] = g_start_equipment[combo][race].hand1; g_chargen_party[member].inv[SLOT_BODY] = g_start_equipment[combo][race].body; g_chargen_party[member].inv[SLOT_HEAD] = g_start_equipment[combo][race].head; for (slot = 0; slot < START_PACK_SLOTS; slot++) g_chargen_party[member].inv[slot] = g_start_equipment[combo][race].pack[slot]; } if (chargen_class_combo(0) == chargen_class_combo(1) && g_chargen_party[0].race == g_chargen_party[1].race) for (i = 0; i < START_PACK_SLOTS; i++) if (g_chargen_item_types[g_chargen_party[1].inv[i] * ITEM_TYPE_SIZE + ITEM_OFS_CLASS] == ITEM_CLASS_CONTAINER) g_chargen_party[1].inv[i] = -1; }
