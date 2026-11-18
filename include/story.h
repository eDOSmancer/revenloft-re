/* Story machinery of CODE.2: trigger scripts (m10010), dialogue scripts (m23f70), cut scenes (m231dc) and the
   quest flags they test.  Values only. */
#ifndef _STORY_H
#define _STORY_H

/* trigger scripts: 26-byte records, a count byte and five 5-byte operations */
#define TRIGGER_SCRIPT_SIZE      0x1a   /* bytes per trigger script */
#define TRIGGER_OP_SIZE          5      /* +1 opcode, +2 row, +3 column, +4 argument, +5 second argument */
#define TRIGGER_SCRIPTS_SIZE     0x514  /* 50 scripts of a level */
#define TRIG_OPEN                0      /* trigger opcodes */
#define TRIG_CLOSE               1
#define TRIG_TOGGLE              2
#define TRIG_LAUNCH_MISSILE      3
#define TRIG_SET_DECORATION      4
#define TRIG_SOUND_EFFECT        5
#define TRIG_MUSIC               6
#define TRIG_SHOW_TEXT           7
#define TRIG_QUEST_SET           8
#define TRIG_QUEST_CLEAR         9
#define TRIG_QUEST_TOGGLE        10
#define TRIG_STORY               11     /* argument: STORY_* */
#define TRIG_STORY_EVENT         12
#define STORY_STRAHD_RETURNS     11     /* arguments of TRIG_STORY */
#define STORY_POSSESS_MEMBER     12
#define STORY_IRMGARDE_WALL      13

/* dialogue script opcodes (dialogue_step, m23f70) */
#define OP_SET_ANSWER_TEXTS      0      /* count, count text ids: set the text id of answers 0.. */
#define OP_SET_ANSWER_TARGETS    1      /* count, count script positions: set the targets of answers 0.. */
#define OP_SAY_LINE              2      /* voice number; the text variant follows as a condition list */
#define OP_SET_ANSWER_TARGET     3      /* position, answer: set the script position of one answer */
#define OP_SET_ANSWER_TEXT       4      /* text id, answer: set the text id of one answer and reload the texts */
#define OP_NPC_JOIN              5
#define OP_GIVE_ITEM             6      /* item type */
#define OP_RETURN                7      /* stop code 1: end of a called script */
#define OP_IF_HAS_ITEM           8      /* item type (0xffff: all pieces of item 0x75), target: jump if the party has it */
#define OP_IF_FLAG               9      /* quest flag, target: jump if set */
#define OP_SET_FLAG              10     /* quest flag */
#define OP_CLEAR_FLAG            11
#define OP_TOGGLE_FLAG           12
#define OP_IF_NOT_FLAG           13     /* quest flag, target: jump if clear */
#define OP_MENU                  14     /* stop code 2: show the answer menu */
#define OP_START_TIMER           15     /* timer, script position, period */
#define OP_DRAW_PICTURE          16     /* picture, x, y */
#define OP_SHOW_FRAME            17     /* draw the box corners and show the page */
#define OP_CALL                  18     /* script position: run it as a subroutine until it returns */
#define OP_ADD_ANSWER            19
#define OP_REMOVE_ANSWER         20
#define OP_FINISH                21     /* leave the dialogue after the current menu action */
#define OP_HIDE_MONSTERS         22
#define OP_SET_PICTURE_BASE      23
#define OP_JUMP                  24     /* script position */
#define OP_SET_TEXT_BASE         25
#define OP_ADD_ANSWER_FIRST      26
#define OP_END                   27     /* stop code 3: end of the dialogue */
#define OP_PLAY_SOUND            28     /* sound number (3 and 0x88 are ignored) */
#define OP_PLAY_MUSIC            29     /* music group (not in dialogue 0x1a) */
#define OP_SET_LOCAL             30     /* local flag number */
#define OP_CLEAR_LOCAL           31
#define OP_TOGGLE_LOCAL          32
#define OP_IF_LOCAL              33     /* local flag, target: jump if set */
#define OP_IF_NOT_LOCAL          34
#define OP_DRAW_PICTURE_RANDOM   35     /* picture, variant count, x, y: picture + random variant */
#define OP_PLAY_CINE             36     /* scene: play the cut scene and end the dialogue */
#define OP_DRAW_PICTURE_MIRROR   37     /* picture, x, y: drawn mirrored */
#define OP_DRAW_PICTURE_STRIPS   38     /* picture, x, y: drawn in strips inside the text area clip */
#define OP_SET_VOICE_BASE        39
#define OP_REMOVE_ITEM           40     /* item type */
#define OP_DROP_ITEM             41     /* item type: drop at the party position */

/* dialogue step results */
#define STEP_CONTINUE            0      /* script_step results: */
#define STEP_RETURN              1      /* end of a called script (op 7) */
#define STEP_MENU                2      /* show the answer menu (op 14) */
#define STEP_END                 3      /* end of the dialogue (op 27, op 36, abort flag) */

/* cut scene numbers (cine_play) */
#define CINE_SCENE_INTRO         0
#define CINE_SCENE_ENDING        10
#define CINE_SCENE_ENDING_DEAD   11     /* ending variant when no living member is left */
#define CINE_SCENE_PROLOGUE      12     /* plays without touching the music state */

/* quest flags (g_quest_flags bit numbers) whose meaning the code shows */
#define QUEST_STRAHD_RETURNED    0x3a
#define QUEST_POSSESSION_ACTIVE  0x3c   /* a party member is currently possessed */
#define QUEST_POSSESSION_OVER    0x3d   /* possession already happened and was ended */
#define QUEST_SEED_PUZZLE_SOLVED 0x44
#define QUEST_IRMGARDE_WALL_BROKEN 0x46

#endif
