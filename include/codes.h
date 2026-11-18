/* Codes of the game records (records.h) and rule numbers, both programs.  The evidence for each group is in the lane
   notes docs/refactor/proposals/*.notes.md; every value here is compared with or assigned to the member it names.
   Not included by the record headers (m26810's res_load_game_data feels every text its compile sees): a file that uses a
   code includes this header itself. */
#ifndef _CODES_H
#define _CODES_H

#define PARTY_SIZE          4
#define MEMBER_SIZE         ((int)sizeof(struct party_member))     /* 0x248; int, like the literal it replaces */

/* struct party_member.status (the strings 0x28d.. of the game name POSSESSED .. PARALYZED) */
#define MEMBER_STATE_0040   0x0040      /* meaning not known: status icon 1, set by the possession speech */
#define MEMBER_GUEST        0x0080      /* NPC companion: skipped by party_random_able_member */
#define MEMBER_POSSESSED    0x0100      /* alternate portrait (face + 0x2e) */
#define MEMBER_HELD         0x0200
#define MEMBER_DISEASED     0x0400
#define MEMBER_POISONED     0x0800
#define MEMBER_PARALYSED    0x1000
#define MEMBER_STATE_2000   0x2000      /* meaning not known: cannot act, hand buttons tinted */
#define MEMBER_DEAD         0x4000      /* status < MEMBER_DEAD: alive */
#define MEMBER_GONE         0x8000      /* slot empty / member deleted */
#define MEMBER_CANNOT_ACT   0xf240

/* struct party_member.sex, .race, .cls[], .alignment */
#define SEX_MALE            0
#define SEX_FEMALE          1
#define RACE_HUMAN          0
#define RACE_HALF_ELF       1
#define RACE_HALFLING       2
#define RACE_GNOME          3
#define RACE_DWARF          4
#define RACE_ELF            5
#define CLASS_NONE          (-1)
#define CLASS_FIGHTER       0
#define CLASS_PALADIN       1
#define CLASS_RANGER        2
#define CLASS_CLERIC        3
#define CLASS_MAGE          4
#define CLASS_THIEF         5
#define ALIGN_LG            0
#define ALIGN_LN            1
#define ALIGN_NG            2
#define ALIGN_TN            3
#define ALIGN_CG            4
#define ALIGN_CN            5

/* struct party_member.ability[ABIL_*][AB_*] */
#define ABIL_STR            0
#define ABIL_DEX            1
#define ABIL_CON            2
#define ABIL_INT            3
#define ABIL_WIS            4
#define ABIL_CHA            5
#define ABIL_STR_PCT        6           /* exceptional strength percentile */
#define AB_ROLLED           0
#define AB_CUR              1

/* struct party_member.caster */
#define CASTER_PRIEST       1
#define CASTER_MAGE         2
#define CASTER_PALADIN      4

/* struct party_member.inv[] */
#define INV_SLOTS           21
#define PACK_SLOTS          12          /* inv[0 .. 11]: the 4 x 3 pack grid */
#define SLOT_RING0          12
#define SLOT_RING1          13
#define SLOT_HAND0          14          /* main hand */
#define SLOT_HAND1          15          /* off hand */
#define SLOT_BODY           16          /* body armour */
#define SLOT_HEAD           17

/* struct party_member.effects: bit n is shown with string 0x24c + n; effect_timer[n] holds its end */
#define EFFECT_ARMOUR       0x00000001
#define EFFECT_LIGHT        0x00000002
#define EFFECT_SHIELD       0x00000004
#define EFFECT_BLUR         0x00000008
#define EFFECT_HASTE        0x00000010
#define EFFECT_INVISIBLE    0x00000020  /* cleared by attacking */
#define EFFECT_STONESKIN    0x00000040
#define EFFECT_DRAGON_SCALES 0x00000080
#define EFFECT_BLESS        0x00000100
#define EFFECT_INVIS_UNDEAD 0x00000200
#define EFFECT_FIRE_RESIST  0x00080000
#define EFFECT_DETECT_MAGIC 0x00100000
#define EFFECT_GIANT_STR    0x00800000
#define EFFECT_SPEED        0x01000000
#define EFFECT_DETECT_ENEMY 0x02000000

/* struct item_type.cls (checked against the names in OBJECTS.DAT) */
#define ITEM_CLASS_CONTAINER 1
#define ITEM_CLASS_SHIELD   2
#define ITEM_CLASS_HELM     3
#define ITEM_CLASS_ARMOUR   4
#define ITEM_CLASS_RING     5
#define ITEM_CLASS_AMULET   6
#define ITEM_CLASS_GLOVES   7
#define ITEM_CLASS_CLOAK    8
#define ITEM_CLASS_BLUNT    9
#define ITEM_CLASS_EDGED    10
#define ITEM_CLASS_THROWN   11
#define ITEM_CLASS_KEY      12
#define ITEM_CLASS_BULLET   13
#define ITEM_CLASS_SCROLL   14
#define ITEM_CLASS_ARROW    15
#define ITEM_GRIP_TWO_HANDED 2          /* struct item_type.grip */

/* struct monster_type.flags */
#define MTYPE_UNDEAD        0x20

/* spell numbers: mage spells 0 .. 0x4f, priest spells from 0x50; level 1 .. 8, index 0 .. 9 within the level */
#define MAGE_SPELL(level, index)    (10 * ((level) - 1) + (index))
#define PRIEST_SPELL(level, index)  (0x50 + 10 * ((level) - 1) + (index))

/* struct level_header.sky_set */
#define SKY_NONE            0xff        /* no sky: the ceiling is drawn */

#define LEVEL_COUNT         32

#endif
