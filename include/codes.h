/* Codes of the game records (records.h) and rule numbers, both programs.  The evidence for each group is in the lane
   notes docs/refactor/proposals/NAME.notes.md; every value here is compared with or assigned to the member it names.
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

/* struct party_member.inv[] (continued) */
#define SLOT_AMULET              18
#define SLOT_KEY                 19     /* keys, or the quiver / pouch of a bow or sling user */
#define SLOT_GLOVES              20     /* gloves and bracers (items 0x51, 0x53, 0x54) */

/* struct party_member.effects (continued; bit n = effect_timer[n]) */
#define EFFECT_MAX_CURE          0x00008000 /* bit 15: the next cure spell heals the maximum */
#define EFFECT_SEE_ILLUSIONS     0x00020000 /* bit 17 */
#define EFFECT_DETECT_UNDEAD     0x00040000 /* bit 18 */

/* game clock (g_game_clock ticks) and time of day (g_time_of_day: hour in the high word) */
#define CLOCK_TICKS_PER_HOUR     0x438  /* one game hour (clock_advance_time); rest_party advances it per rest MINUTE */
#define CLOCK_TICKS_PER_HALF_HOUR 0x21c                   /* one poison and disease tick (clock_advance_time) */
#define CLOCK_TICKS_PER_TEN_HOURS 0x2a30 /* unit of the long effects (strength drain, potions, Dragon Scales) */
#define TIME_OF_DAY_PER_MINUTE   0x445  /* g_time_of_day units of one minute (0x10000 per hour) */
#define MINUTES_PER_HOUR         60
#define MINUTES_PER_DAY          1440

/* record sizes of the level tables and the data files */
#define OBJECT_RECORD_SIZE       0x16   /* one record of g_monsters, g_fixtures, g_floor_items, g_missiles (struct placed_object) */
#define OBJECT_TYPE_SIZE         7      /* fixture / missile type record: +0 image base, +4 frame count, +6 light */
#define MONSTER_TYPE_SIZE        0x45   /* NPCS.DAT record (struct monster_type) */
#define ITEM_TYPE_SIZE           0x41   /* OBJECTS.DAT record (struct item_type) */
#define FLOOR_ITEM_MAX           300    /* capacity of the floor item list */
#define MISSILE_MAX              150    /* capacity of the missile list */

/* struct item_type: byte offsets used through byte views */
#define ITEM_OFS_ICON            0x2d   /* icon resource number (short) */
#define ITEM_OFS_CLASS           0x2f   /* ITEM_CLASS_* */
#define ITEM_OFS_WEIGHT          0x30
#define ITEM_OFS_SUB             0x31   /* container type index or charges */
#define ITEM_OFS_AC              0x34
#define ITEM_OFS_ENCHANT         0x37   /* magic bonus */

/* struct monster_type: byte offsets used through byte views */
#define MTYPE_OFS_RADIUS         0x16   /* 16.16 radius */
#define MTYPE_OFS_HIT_DICE       0x1d   /* offset of its hit dice */
#define MTYPE_OFS_FLAGS          0x3a   /* flag word (MTYPE_*) */

/* monster record flag word (+8, copied from the monster type in level_enter) */
#define MONSTER_FLEES            0x10   /* monster flags: runs away */
#define MONSTER_SLOW             0x80   /* acts at a third of the speed */
#define MONSTER_ABSENT           0x2000000 /* not present: dead, or hidden at this hour */
#define MONSTER_ABSENT_0B        2      /* MONSTER_ABSENT when the flags are read from byte +0x0b */
#define MONSTER_AMBIENT          0x4000000 /* ambient mover */
#define MONSTER_HUNTING          0x10000000 /* monster flags: follows the party */
#define MONSTER_WAITING          0x20000000 /* flags word: has lost the party, stands still */
#define MONSTER_ERRATIC          0x40000000 /* flags word: moves in random directions */
#define MONSTER_ACTIVE_MASK      0x70000000 /* any of the three movement states */

/* monster and fixture type numbers */
#define MONSTER_TYPE_STRAHD      8      /* revived by story_strahd_returns */
#define FIXTURE_TYPE_SECRET_DOOR 0x54   /* fixture type of a secret door (the doors the "open" trigger operation acts on) */

/* item type numbers */
#define ITEM_BOW                 0x30
#define ITEM_SLING               0x31
#define ITEM_FIERY_OIL           0x41   /* explodes where it lands */
#define ITEM_RING_ARMOUR         0x46   /* armour class +1 */
#define ITEM_RING_SPELL_SLOTS    0x48   /* doubles the level 3 mage slots */
#define ITEM_BRACERS             0x51   /* glove slot: armour class 5 without body armour */
#define ITEM_DEXTERITY_GLOVES    0x53   /* glove slot: +1 dexterity */
#define ITEM_STRENGTH_GLOVES     0x54   /* glove slot: strength 20 */
#define ITEM_RETURNING_AXE       0x57   /* AXE OF HURLING: flies back to the thrower */
#define ITEM_RETURNING_DAGGER    0x59   /* DAGGER OF THROWING: flies back to the thrower */
#define ITEM_MAGNIFYING_GLASS    0x7a
#define ITEM_PUZZLE_MARKER       0x89   /* the four marker objects of the seed puzzle */
#define ITEM_SPELL_BOOK          0xa6   /* target of a mage scroll */
#define ITEM_SCROLL_MAGE_FIRST   0xa7   /* mage scrolls 0xa7 .. 0xc9 */
#define ITEM_SCROLL_MAGE_LAST    0xc9
#define ITEM_SCROLL_PRIEST_FIRST 0xca   /* priest scrolls 0xca .. 0xe4 and 0x12d */
#define ITEM_SCROLL_PRIEST_LAST  0xe4
#define ITEM_SCROLL_PRIEST_EXTRA 0x12d

/* struct container_type.kind */
#define CONTAINER_KIND_BULLETS   3      /* sling pouch: ITEM_CLASS_BULLET only */
#define CONTAINER_KIND_SCROLLS   4      /* scroll case: only ITEM_CLASS_SCROLL */
#define CONTAINER_KIND_KEYS      5      /* key ring: only ITEM_CLASS_KEY */
#define CONTAINER_KIND_ARROWS    6      /* quiver */

/* class combinations (chargen_class_combo, chargen_order_classes) */
#define COMBO_FIGHTER_THIEF      6
#define COMBO_FIGHTER_CLERIC     7
#define COMBO_FIGHTER_MAGE       8
#define COMBO_CLERIC_THIEF       9
#define COMBO_RANGER_CLERIC      10
#define COMBO_CLERIC_MAGE        11
#define COMBO_MAGE_THIEF         12
#define COMBO_TRIPLE_THIEF       13     /* three classes including the thief */
#define COMBO_TRIPLE             14     /* three classes without the thief */

/* map cells (g_level_map words) and positions */
#define CELL_IN_VIEW             0x40   /* bit 6: in the current view */
#define CELL_SEEN_BYTE1          4      /* bit 10 (bit 2 of the second byte): seen (automap) */
#define CELL_CENTRE              0x8000 /* fraction word of a 16.16 position: the middle of a cell */

/* angles (degrees; facings are multiples of 45) */
#define DEG_45                   0x2d   /* 8 facings of the sprites, 45 degrees each */
#define DEG_90                   0x5a
#define DEG_180                  0xb4
#define DEG_360                  0x168  /* degrees in a circle; facings are degrees */

/* screens and draw lists */
#define UI_SCREEN_VIEW           0      /* g_ui_screen */
#define UI_SCREEN_INVENTORY      1
#define UI_SCREEN_PICTURE        2
#define UI_SCREEN_AUTOMAP        4      /* also the spell screens */
#define SPRITE_KIND_MONSTER      0      /* draw list entry kind */
#define SPRITE_KIND_FIXTURE      1
#define SPRITE_KIND_FLOOR_ITEM   2
#define SPRITE_KIND_MISSILE      3
#define DRAW_LIST_MAX            400    /* entries of the draw list of one page */
#define DRAW_ENTRY_SIZE          0x16   /* bytes of one entry of the view draw list */
#define DRAW_LIST_PAGE_BYTES     0x2260 /* DRAW_LIST_MAX * DRAW_ENTRY_SIZE */
#define SKY_PIC_SUN              0x18   /* first sky object by day */

/* sound and configuration */
#define MUSIC_FADE_TIME          0x9c4  /* fade time of a music change */
#define SND_SONG_SLOTS           8      /* song slots per group */
#define CONFIG_NO_DEVICE         0x71   /* device code: no sound hardware */
#define CONFIG_SIZE              0x100  /* the configuration block g_cfg */

#endif
