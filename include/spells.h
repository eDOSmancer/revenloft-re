/* Spell numbers (MAGE_SPELL / PRIEST_SPELL of codes.h: mage 0 .. 0x4f, priest from 0x50, 10 per level), named by
   the code that handles them (m186c4 spell_cast, m13a78), and the related item and string numbers.  Values only. */
#ifndef _SPELLS_H
#define _SPELLS_H

/* spell numbers */
#define SPELL_KNOCK              0x0d   /* MAGE_SPELL(2, 3) */
#define SPELL_WIZARD_LOCK        0x0e   /* MAGE_SPELL(2, 4) */
#define SPELL_DISPEL_MAGIC       0x14   /* MAGE_SPELL(3, 0) */
#define SPELL_WIZARD_EYE         0x21   /* MAGE_SPELL(4, 3) */
#define SPELL_DEATH_SPELL        0x33   /* MAGE_SPELL(6, 1) */
#define SPELL_CURE_LIGHT         0x51   /* PRIEST_SPELL(1, 1) */
#define SPELL_LAY_ON_HANDS       0x57   /* PRIEST_SPELL(1, 7): paladin, spell cell [0][7] */
#define SPELL_TURN_UNDEAD        0x58   /* PRIEST_SPELL(1, 8): spell cell [0][8] */
#define SPELL_SLOW_POISON        0x5d   /* PRIEST_SPELL(2, 3) */
#define SPELL_CURE_DISEASE       0x64   /* PRIEST_SPELL(3, 0) */
#define SPELL_PRIEST_DISPEL_MAGIC 0x65  /* PRIEST_SPELL(3, 1) */
#define SPELL_REMOVE_PARALYSIS   0x68   /* PRIEST_SPELL(3, 4) */
#define SPELL_CURE_SERIOUS       0x6e   /* PRIEST_SPELL(4, 0) */
#define SPELL_NEUTRALIZE_POISON  0x71   /* PRIEST_SPELL(4, 3) */
#define SPELL_CURE_CRITICAL      0x78   /* PRIEST_SPELL(5, 0) */
#define SPELL_FLAME_STRIKE       0x7a   /* PRIEST_SPELL(5, 2) */
#define SPELL_RAISE_DEAD         0x7b   /* PRIEST_SPELL(5, 3) */
#define SPELL_HEAL               0x82   /* PRIEST_SPELL(6, 0) */

/* spell tables */
#define PRIEST_SPELL_BASE        0x50   /* spell number of the first priest spell */
#define SPELLS_PER_LEVEL         10
#define SPELL_NOT_KNOWN          0xf    /* struct spell_cell.memorised: the spell is not in the book */
#define STR_SPELL_NAMES_MAGE     0x42   /* string number of mage spell 0 (+ level * 10 + index) */
#define STR_SPELL_NAMES_PRIEST   0x92   /* string number of priest spell 0x50 */

/* spell items: the hand items a spell conjures (struct party_member.item_effects) */
#define ITEM_SPELL_FIRST         0x7e   /* items 0x7e .. 0x86 */
#define ITEM_SPELL_LAST          0x86

#endif
