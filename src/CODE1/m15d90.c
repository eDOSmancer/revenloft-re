#include "c1chgen.h"
#include "codes.h"
/* Character creation: class combination index and starting equipment of the two new party members
   (g_chargen_party[0..1]). Main entry points: chargen_class_combo, chargen_assign_start_equipment.
   Class combination index (row of g_start_equipment): 0..5 = the single class (CLASS_*), 6..12 the
   two-class pairs, 13 and 14 the three-class combinations. */
#include "records.h"

/* combination indexes of the two-class pairs */
#define COMBO_FIGHTER_THIEF 6
#define COMBO_FIGHTER_CLERIC 7
#define COMBO_FIGHTER_MAGE 8
#define COMBO_CLERIC_THIEF 9
#define COMBO_RANGER_CLERIC 10
#define COMBO_CLERIC_MAGE 11
#define COMBO_MAGE_THIEF 12
#define COMBO_TRIPLE_THIEF 13 /* three classes including the thief */
#define COMBO_TRIPLE 14 /* three classes without the thief */
#define START_PACK_SLOTS 10 /* pack slots (inv[0..9]) given by the starting equipment */
#define ITEM_TYPE_SIZE 0x41 /* bytes of one item type record (struct item_type) */
#define ITEM_TYPE_CLS_OFFSET 0x2f /* offset of struct item_type.cls */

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
void chargen_assign_start_equipment(void) { int slot, combo, race = 0, member, i; for (member = 0; member < 2; member++) { combo = chargen_class_combo(member); race = g_chargen_party[member].race; g_chargen_party[member].inv[SLOT_HAND0] = g_start_equipment[combo][race].hand0; g_chargen_party[member].inv[SLOT_HAND1] = g_start_equipment[combo][race].hand1; g_chargen_party[member].inv[SLOT_BODY] = g_start_equipment[combo][race].body; g_chargen_party[member].inv[SLOT_HEAD] = g_start_equipment[combo][race].head; for (slot = 0; slot < START_PACK_SLOTS; slot++) g_chargen_party[member].inv[slot] = g_start_equipment[combo][race].pack[slot]; } if (chargen_class_combo(0) == chargen_class_combo(1) && g_chargen_party[0].race == g_chargen_party[1].race) for (i = 0; i < START_PACK_SLOTS; i++) if (g_chargen_item_types[g_chargen_party[1].inv[i] * ITEM_TYPE_SIZE + ITEM_TYPE_CLS_OFFSET] == ITEM_CLASS_CONTAINER) g_chargen_party[1].inv[i] = -1; }

#undef W

/* Starting equipment per class combination (15 rows) and race (6 columns, RACE_* order): item ids for
   head, body armour, main hand, off hand and the pack slots; -1 = empty. Rows of unused combinations are
   all -1. */
struct start_equipment g_start_equipment[15][6] = {
    0x1b, 0xe, 0xfc, -1, 0x2b, 0x12e, -1, -1, -1, -1, -1, -1, -1, -1,
    0x1e, 0xe, 0xfc, -1, 0x2f, 0x3c, -1, -1, -1, -1, -1, -1, -1, -1,
    0xf0, 0xc, 0xfb, -1, 0x3c, 0x132, -1, -1, -1, -1, -1, -1, -1, -1,
    0x1a, 0xee, 0x27, 0x21, 0x31, 0x12f, -1, -1, -1, -1, -1, -1, -1, -1,
    0x1e, 0xe, 0xf4, -1, 0x3c, 0x130, -1, -1, -1, -1, -1, -1, -1, -1,
    0x1c, 0xe, 0xfc, -1, 0x2b, 0x30, 0x131, -1, -1, -1, -1, -1, -1, -1,
    0x1e, 0xe, 0xfe, 0x22, 0x133, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    0x1a, 0xec, 0xfc, 0x21, 0x27, 0x30, 0x134, -1, -1, -1, -1, -1, -1, -1,
    0x1a, 0xec, 0xfc, 0x21, 0x27, 0x2f, 0x2f, 0x2f, 0x136, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    0x1a, 0xc, 0xfc, 0x22, 0x102, 0x30, 0x135, -1, -1, -1, -1, -1, -1, -1,
    0x1b, 0x5d, 0x22, 0x25, 0xdc, 0xdf, -1, -1, -1, -1, -1, -1, -1, -1,
    0x1b, 0x5d, 0xf6, -1, 0xcb, 0xcb, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, 8, 0x25, -1, 0x31, 0xdc, 0xdc, 0x138, 0x139, -1, -1, -1, -1, -1,
    -1, 8, 0x25, 0x22, 0x31, 0xce, 0xdc, 0xdd, 0x137, -1, -1, -1, -1, -1,
    0x1b, 0xc, 0x100, 0x21, 0xd9, 0x3c, -1, -1, -1, -1, -1, -1, -1, -1,
    0x1c, 0x5d, 0xf8, 0x22, 0xd9, 0xdc, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, 10, -1, -1, 0xa6, 0x46, 0x51, 0x102, 0xa7, 0xae, 0x3c, -1, -1, -1,
    -1, 10, 0x26, -1, 0xa6, 0x51, 0x46, 0x2b, 0xb5, 0x3c, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, 10, 0xf8, -1, 0xa6, 0x51, 0x2b, 0xbb, 0x3c, 0x13a, -1, -1, -1, -1,
    0xf0, 0xec, 0x27, -1, 0xf8, 0x32, 0x40, -1, -1, -1, -1, -1, -1, -1,
    0x1a, 0xc, 0x2f, 0x21, 0xfa, 0x32, 0x3c, -1, -1, -1, -1, -1, -1, -1,
    0x1a, 0xc, 0xfa, -1, 0x32, 0x3c, 0x3e, -1, -1, -1, -1, -1, -1, -1,
    0x1a, 0xc, 0xf9, -1, 0x56, 0x32, 0x3c, -1, -1, -1, -1, -1, -1, -1,
    0xf0, 0xc, 0x102, -1, 0x46, 0x2a, 0x32, -1, -1, -1, -1, -1, -1, -1,
    -1, 0xc, 0x30, -1, 0x51, 0x46, 0xfa, 0x2b, 0x32, 0x13b, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    0x1a, 0xec, 0x21, 0xfd, 0x2f, 0x3f, 0x1e, 0x32, -1, -1, -1, -1, -1, -1,
    0xf0, 0xc, 0xfa, -1, 0x32, 0x3c, 0x40, 0x13e, -1, -1, -1, -1, -1, -1,
    0x1a, 0xec, 0xfa, -1, 0x31, 0x32, 0x3c, 0x3c, 0x13c, -1, -1, -1, -1, -1,
    0xf0, 0xc, 0xf4, 0xf2, 0x2b, 0x32, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, 0xec, 0xfc, -1, 0x2b, 0x30, 0x46, 0x32, 0x13d, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    0x1b, 0xe, 0xf6, -1, 0x3c, 0xdc, 0x140, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    0x1a, 0xee, 0x22, 0xf6, 0x31, 0xce, 0xdc, 0x13f, -1, -1, -1, -1, -1, -1,
    0x1e, 0xe, 0x100, -1, 0x3c, 0x3c, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, 10, -1, -1, 0xa6, 0x2f, 0x46, 0x3c, 0x51, 0x46, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, 10, 0xfc, -1, 0xa6, 0x30, 0xbb, 0x3f, 0x141, 0x142, 0x51, 0x46, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    0x1a, 0xc, 0x30, -1, 0xf8, 0x149, 0x32, 0xdc, 0xdc, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    0x1e, 0xec, 0x26, -1, 0x31, 0xce, 0xdc, 0xd3, 0x56, 0x32, 0x143, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, 0xec, 0x21, 0xf6, 0xdc, 0xdc, 0x144, 0x145, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, 0x5d, 0x25, -1, 0xa6, 0xdc, 0xf8, 0xac, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    0x1a, 0xc, 0xfa, -1, 0xa6, 0x2f, 0x32, 0x3c, 0x26, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, 0xec, 0x2b, -1, 0xa6, 0xbb, 0x3c, 0xfa, 0x30, 0x32, 0x148, 0x146, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, 0x5d, -1, 0xfa, 0xa6, 0x2f, 0x3c, 0x26, 0x32, 0x51, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, 0x5d, -1, 0xfc, 0xa6, 0x2b, 0x30, 0xbb, 0x3c, 0x32, 0x147, 0x51, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, 0x5d, -1, 0x100, 0xa6, 0x3c, 0x46, 0x26, 0xb5, 0xcb, 0x51, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1
};
