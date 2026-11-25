/* Rule functions split out of CODE.2 functions that drew, asked or waited (docs/REFACTOR.md 6.4 step 3.11).  Each one
   is the decision part of a function that keeps its name and its place as the UI wrapper: the wrapper asks (prompt,
   click, key), calls the rule and shows the result.  The rules take what was asked as arguments and return a result
   or a request; they draw nothing, read no input and wait for nothing, so a unit test calls them with data stubs only.
   Made in phase 3: no original, no row in the symbol database. */
#ifndef C2RULES_H
#define C2RULES_H

/* src/game/spells/target.c: the spell target pickers (spell_pick_direction, spell_pick_monster) */
int spell_direction_of_click(int mode, int click_x, int click_y);  /* -1: the click is outside the view */
int spell_direction_default(int mode);                              /* step movement: nothing is asked */
int spell_view_has_monster(void);                                   /* 0: "no visible creatures" */
int spell_monster_at_click(int click_x, int click_y);               /* monster index, or -1 */

/* src/game/script/trigops.c: one operation of a trigger script (script_run_trigger) */
#define TRIG_DONE (-1)                                              /* the operation is done; otherwise its opcode */
struct OBJ;
int script_trigger_op(unsigned char *op, struct OBJ *obj);         /* the state part; returns TRIG_DONE or the opcode */

/* src/game/party/mirror.c: the mirror wall textures (story_mirror_touch) */
#define MIRROR_NONE   0                                             /* not a mirror, or one that does nothing */
#define MIRROR_FLIGHT 1                                             /* the closing flight (story_mirror_flight) */
#define MIRROR_GATE   2                                             /* the party goes to level 0x1f */
#define MIRROR_HURT   3                                             /* every living member is hurt, the party turns round */
int story_mirror_kind(int slot);
/* src/game/combat/damage.c: damage to a party member (combat_damage_member) */
int combat_member_absorb_damage(int member, int dmg, int now);    /* 1: the member died */
void combat_member_died(int member, int irmgarde);                  /* panel, Irmgarde's story event */
int combat_party_all_down(void);                                    /* 1: game over */
/* src/game/spells/boost.c: the party and member buffs (spell_party_buff, spell_invisibility, spell_strength_boost,
   spell_dexterity_boost) */
void spell_strength_boost_apply(int member);                         /* effect bit 12, duration, capped bonus */
void spell_dexterity_boost_apply(int member);                        /* effect bit 13, duration, capped bonus */
void spell_party_buff_apply(int caster);                             /* effect bit 21 on the members not gone */
void spell_invisibility_apply(int caster);                           /* the caster invisible */
/* src/game/spells/memtgt.c: the member target of a spell (spell_cast_on_member) */
int spell_member_at_click(int click_x, int click_y);                /* member 0..3 whose portrait holds the click, or -1 */
int spell_member_targetable(int spell_or_effect, int target);       /* may the member receive it? */
void spell_member_effect_apply(int effect_mask, int spell_or_effect, int duration, int caster, int tick_unit, int target);
void spell_member_cast_end(int spell_or_effect, int target);        /* effect 0 (Armour): its absorption */
/* src/game/items/hands.c: the hand slots and the healing potion (hud_clear_hand, hud_set_hand_cooldown, item_potion_heal) */
void member_hand_clear(int who, int hand);                          /* slot -1, identified flag cleared */
void member_hand_cooldown(int member, int hand, int duration);      /* unusable for `duration` ticks (0: nothing) */
int member_needs_healing(int member);
void member_heal(int member, int amount);                           /* capped at the maximum */

/* lane 4.U3: src/game/script/dialogue.c: the state operations of a dialogue script instruction (script_step) */
#define SCRIPT_OP_UI (-1)                                           /* the operation is script_step's: nothing done */
int script_dialogue_op(int op);                                     /* STEP_* (story.h), or SCRIPT_OP_UI */
int party_npc_join_free_slot(void);                                 /* party_npc_join: 0 when the party is full */
void party_npc_replace(int replaced);                               /* party_npc_join: after the player's choice */

/* lane 4.U3: src/game/story/events.c: the steps of a story event (story_event_dispatch plays them in this order) */
#define STORY_STEPS          2                                      /* at most */
#define STORY_REMARK         1                                      /* story_party_remark(arg[0] .. arg[8]) */
#define STORY_REMARK_RELICS  2                                      /* story_party_remark(-1, 33, story_relics_line(), -1 ...) */
#define STORY_SAY            3                                      /* hud_party_say(arg[0], arg[1]) */
#define STORY_VISION         4                                      /* party_elf_vision() */
#define STORY_FLAG           5                                      /* quest_flag_set(arg[0]) */
struct story_step { int kind; int arg[9]; };
int story_event_plan(int event, struct story_step *steps);          /* the number of steps */
int story_relics_line(void);                                        /* 79: the five relics held, else 80 */

/* lane 4.U3: src/game/level/load.c: the steps of level_enter (it keeps the order, the music, shading, sky, palette, the
   possession of level 8 and the end of the game when the party is down) */
struct level_file_record;
void level_entry_flags(int level_no);                               /* quest flags of entering levels 0x1a, 0xb */
int level_open(int level_no, int *from_levels_dat);                 /* the level file, positioned behind its header */
void level_read(int file, int from_levels_dat);                     /* the rest of the level; the file closed */
void level_place_monster(int k, const struct level_file_record *rec);       /* a record of levels.dat */
void level_place_fixture(int k, const struct level_file_record *rec);
void level_place_floor_item(int k, const struct level_file_record *rec);
void level_settle(void);                                            /* clock, missiles, fog distance */
void level_arrival_events(int level_no);                            /* the story event of arriving */
void level_arrival_quests(int level_no, int old_level);             /* leaving level 6; arriving in level 0xc */

#endif
