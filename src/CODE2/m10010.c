#include "farproc.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2items.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2story.h"
#include "c2world.h"
#include "codes.h"
/* Trigger scripts and the story events they start.
   Entry points: script_run_trigger (runs one 26-byte trigger script of the level), script_open_door_fixture,
   story_strahd_returns, story_possess_member, story_irmgarde_breaks_wall.

   A trigger script is 1 count byte followed by up to 5 operations of 5 bytes; operation k occupies bytes
   [5k+1 .. 5k+5] of the script: opcode, row, column, argument, second argument. */

#define TRIGGER_SCRIPT_SIZE 0x1a        /* bytes per trigger script */
#define TRIGGER_OP_SIZE     5           /* bytes per operation */
#define FIXTURE_RECORD_SIZE 0x16        /* bytes per fixture (door) record */
#define FIXTURE_TYPE_SECRET_DOOR   0x54        /* fixture type of a secret door (the doors the "open" trigger operation acts on) */
#define MONSTER_TYPE_STRAHD 8           /* monster type revived by story_strahd_returns */

/* quest flags (file-local; the numbers are the bit indices of the 256 quest flags) */
#define QUEST_STRAHD_RETURNED       0x3a
#define QUEST_POSSESSION_ACTIVE     0x3c    /* a party member is currently possessed */
#define QUEST_POSSESSION_OVER       0x3d    /* possession already happened and was ended */
#define QUEST_IRMGARDE_WALL_BROKEN  0x46

/* trigger opcodes (operation byte 1) */
#define TRIG_OPEN           0
#define TRIG_CLOSE          1
#define TRIG_TOGGLE         2
#define TRIG_LAUNCH_MISSILE 3
#define TRIG_SET_DECORATION 4
#define TRIG_SOUND_EFFECT   5
#define TRIG_MUSIC          6
#define TRIG_SHOW_TEXT      7
#define TRIG_QUEST_SET      8
#define TRIG_QUEST_CLEAR    9
#define TRIG_QUEST_TOGGLE   10
#define TRIG_STORY          11
#define TRIG_STORY_EVENT    12

/* arguments of TRIG_STORY; any other value is the number of a cinematic */
#define STORY_STRAHD_RETURNS    11
#define STORY_POSSESS_MEMBER    12
#define STORY_IRMGARDE_WALL     13

#include "world.h"
#define g_fixture0_type (*(unsigned short *)((char *)&g_fixtures + 14)) /* STANDIN: view of the type field of fixture 0, exists only to reproduce the original code generation */
#define g_fixture0_state (*(unsigned short *)((char *)&g_fixtures + 20)) /* STANDIN: view of the state field of fixture 0, exists only to reproduce the original code generation */
extern unsigned char g_fixtures[];
#define g_fixture0_row (*(short *)((char *)&g_fixtures + 2)) /* STANDIN: view of the row field of fixture 0, exists only to reproduce the original code generation */
#define g_fixture0_col (*(short *)((char *)&g_fixtures + 6)) /* STANDIN: view of the column field of fixture 0, exists only to reproduce the original code generation */

#define FIXTURE_TYPE(i)  (*(unsigned short *)((char *)&g_fixture0_type + (i) * FIXTURE_RECORD_SIZE))
#define FIXTURE_COL(i)   (*(short *)((char *)&g_fixture0_col + (i) * FIXTURE_RECORD_SIZE))
#define FIXTURE_ROW(i)   (*(short *)((char *)&g_fixture0_row + (i) * FIXTURE_RECORD_SIZE))
#define FIXTURE_STATE(i) (*(unsigned short *)((char *)&g_fixture0_state + (i) * FIXTURE_RECORD_SIZE))

/* Trigger operation "open" on a map square that holds a door fixture rather than a cell object: finds the
   first door fixture at (col, row) and sets bits 6-8 of its state word to the value 1 (the "open" state).
   Does nothing when there is no such fixture. */
void script_open_door_fixture(int col, int row)
{
    int i;
    for (i = 0; i < B00075618_b1.n_fixtures; i++) {
        if (FIXTURE_TYPE(i) == FIXTURE_TYPE_SECRET_DOOR && FIXTURE_COL(i) == col && FIXTURE_ROW(i) == row) {
            FIXTURE_STATE(i) &= 0xfe3f;
            FIXTURE_STATE(i) |= 0x40;
            return;
        }
    }
}

#undef FIXTURE_TYPE
#undef FIXTURE_COL
#undef FIXTURE_ROW
#undef FIXTURE_STATE

#include "world.h"
struct monster_view { unsigned char flags; char pad[2]; unsigned short type; char pad2[17]; };   /* 22-byte monster record seen from its flag byte (+0x0b) */
extern unsigned char g_monsters[];
#define g_monster_flags ((struct monster_view *)((char *)&g_monsters + 11)) /* STANDIN: view of the monster table starting at the flag byte, exists only to reproduce the original code generation */

extern void dialogue_start_encounter(int); extern void quest_flag_set(int); extern void view_render_frame(void);
/* Story event "Strahd returns": plays dialogue encounter 0x1c, sets the quest flag, clears the dead bit (flag 2)
   of every monster of type 8 (Strahd) on the level, and redraws the view. */
void story_strahd_returns(void)
{
    int i;
    dialogue_start_encounter(0x1c);
    quest_flag_set(QUEST_STRAHD_RETURNED);
    for (i = 0; i < B00075618_b1.n_monsters; i++)
        if (g_monster_flags[i].type == MONSTER_TYPE_STRAHD) g_monster_flags[i].flags &= ~2;
    view_render_frame();
}

#include "chars.h"
#define PARTY_BASE ((char *)&g_party)
int strcmp(const char *, const char *);
extern int quest_flag_test(int); extern void dialogue_start_encounter(int), quest_flag_set(int), quest_flag_clear(int);
#define g_member0_flags (g_party[0].status)
 extern unsigned char g_portrait_dirty; 
/* Strahd's possession of a party member.
   Once the possession is over (QUEST_POSSESSION_OVER) nothing happens.  If the quest flag 0x20 is set, the
   possession is ended: dialogue encounter 9 is played, QUEST_POSSESSION_OVER is set, QUEST_POSSESSION_ACTIVE
   is cleared and the possessed and 0x40 status bits of all four members are cleared.
   Otherwise (and when no member is possessed yet) the first member that is neither gone, dead nor unable to
   act, and not a guest NPC, is chosen; if all four are such, the first living member that is not Irmgarde,
   Vladislav or Tatian.  Encounter 9 is played, the member gets MEMBER_POSSESSED, its portrait is marked for
   redraw and QUEST_POSSESSION_ACTIVE is set.
   Note on code generation: the else-branch loops over the member index only; an explicit byte offset there
   makes the compiler build an extra induction register. */
void story_possess_member(void)
{
    int member, off; char *name;
    if (quest_flag_test(QUEST_POSSESSION_OVER) == 1) return;
    if (quest_flag_test(0x20)) {
        dialogue_start_encounter(9);
        quest_flag_set(QUEST_POSSESSION_OVER);
        quest_flag_clear(QUEST_POSSESSION_ACTIVE);
        member = 0;
        off = 0;
        while (1) {
            (&g_portrait_dirty)[member] = 1;
            *(unsigned short *)((char *)&g_member0_flags + off) &= 0xfebf;   /* clear MEMBER_POSSESSED and MEMBER_STATE_0040 */
            off += MEMBER_SIZE;
            member++;
            if (member >= 4) break;
        }
    } else {
        if (quest_flag_test(QUEST_POSSESSION_ACTIVE)) return;
        for (member = 0; member < 4; member++) {
            if (!(*(unsigned short *)((char *)&g_member0_flags + member * MEMBER_SIZE) & (MEMBER_GONE | MEMBER_DEAD | MEMBER_STATE_2000)) && !(*(unsigned short *)((char *)&g_member0_flags + member * MEMBER_SIZE) & MEMBER_GUEST)) break;
        }
        if (member == 4) {
            for (member = 0; member < 4; member++) {
                if (!(*(unsigned short *)((char *)&g_member0_flags + member * MEMBER_SIZE) & (MEMBER_GONE | MEMBER_DEAD | MEMBER_STATE_2000))) {
                    name = PARTY_BASE + member * MEMBER_SIZE;
                    if (strcmp(name, "IRMGARDE") && strcmp(name, "VLADISLAV") && strcmp(name, "TATIAN")) break;
                }
            }
        }
        dialogue_start_encounter(9);
        *(unsigned short *)((char *)&g_member0_flags + member * MEMBER_SIZE) |= MEMBER_POSSESSED;
        (&g_portrait_dirty)[member] = 1;
        quest_flag_set(QUEST_POSSESSION_ACTIVE);
    }
}

#undef PARTY_BASE
#include "chars.h"
#include "world.h"
extern int quest_flag_test(int), party_find_npc(char *); extern void quest_flag_set(int);
extern struct CELL g_level_map[];
#define g_map_cell_54 (*(unsigned short *)((char *)&g_level_map + 108)) /* STANDIN: view of map cell (column 54, row 0), exists only to reproduce the original code generation */
 extern int g_pending_story_event;

/* Story event "Irmgarde breaks the wall": if the wall has not been broken yet and Irmgarde is in the party,
   alive and not paralysed, clears the wall decoration of the map cell at column 54, row 18, sets the quest
   flag and queues story event 0x33; returns 1.  If Irmgarde is not in the party, queues story event 0x4a
   and returns 0.  Returns 0 in every other case. */
int story_irmgarde_breaks_wall(void)
{
    int member, row_start;
    if (quest_flag_test(QUEST_IRMGARDE_WALL_BROKEN) == 0) {
        member = party_find_npc("IRMGARDE");
        if (member == -1) { g_pending_story_event = 0x4a; return 0; }
        if ((*(unsigned short *)(CHAR_REC(member) + 0x10) & (MEMBER_PARALYSED | MEMBER_DEAD)) == 0) {
            row_start = B00075618_b1.width * 0x12;
            ((unsigned short *)&g_map_cell_54)[row_start] &= 0xffc0;
            quest_flag_set(QUEST_IRMGARDE_WALL_BROKEN);
            g_pending_story_event = 0x33;
            return 1;
        }
    }
    return 0;
}

#include "world.h"
/* cell object (door or similar) as returned by level_find_cell_object; kind 1 = door, kind 6 = a switchable object; "open" is the open bit */
struct OBJ { unsigned char kind; unsigned char f0 : 2, open : 1, f3 : 3, b6 : 1, b7 : 1; signed char c2; unsigned char p3, p4, p5, c6; };
union POS { int v; struct { unsigned short f; short i; } s; };   /* 16.16 map position: i = cell index, f = fraction (0x8000 = centre of the cell) */
struct CELL { unsigned short deco : 6, rest : 10; };   /* deco: wall decoration number */
extern unsigned char *g_level_trigger_scripts, g_text_buf[]; extern struct CELL g_level_map[]; extern short g_held_item; extern unsigned char g_held_item_flag;
extern int g_pending_story_event;
extern struct OBJ *level_find_cell_object(int, int); extern int door_try_toggle(int, int, struct OBJ *), cine_play(int), mouse_poll_buttons(void);
extern void missile_launch(int, int, int, int, int), snd_sfx_queue(int, int, int, int);
extern void pf_video_copy_page(int), res_string_get(unsigned char *, int);
extern int gfx_draw_text_wrapped(int, int, int, int, int, unsigned char *, int); extern void gfx_page_show(int); extern void gfx_page_show_with_item(int, short, unsigned char);
/* Runs trigger script script_id of the current level (-1 = none).  Each operation has a row, a column and
   arguments (see the header of this file); an operation is one of
     open / close / toggle the door or object at the cell (doors go through door_try_toggle; the
     "open" bit of the object is forced to 1 around that call and restored afterwards),
     set the wall decoration of a cell, launch a missile from a cell in a direction,
     queue a sound effect, change the music, show a picture/text page and wait for a click,
     set / clear / toggle a quest flag, start a story event (Strahd returns, possession, Irmgarde breaks
     the wall) or play a cinematic (which ends the script), or set the pending story event. */
void script_run_trigger(int script_id)
{
    unsigned char *script, *op; union POS y_pos, x_pos; int saved_open; volatile int stop; /* STANDIN: volatile keeps stop a memory variable with its frame slot below saved_open (non-volatile: it is enregistered and the saved_open webs take EBX in case 0); a volatile store keeps its place among the memory accesses, see the block below */ int op_index, missile_type; struct OBJ *obj;
    if (script_id == -1) return;
    { /* STANDIN: script = g_level_trigger_scripts + script_id * 0x1a split so that both memory reads (script_id, g_level_trigger_scripts) come before the volatile stop = 0 and the add after it, as in the original */
        int script_off = script_id * TRIGGER_SCRIPT_SIZE; /* STANDIN: copy-propagated; orders the read of script_id before stop = 0 */
        unsigned char *b = g_level_trigger_scripts; /* STANDIN: copy-propagated; orders the read of g_level_trigger_scripts before stop = 0 */
        stop = 0;
        script = b + script_off; /* STANDIN: the add after stop = 0 */
    }
    for (op_index = 0, op = script; op_index < script[0]; op += TRIGGER_OP_SIZE, op_index++) {
        obj = level_find_cell_object(op[3], op[2]);
        switch (op[1]) {
        case TRIG_OPEN:
            if (obj) {
                if (obj->kind == 1) {
                    if (!obj->c6) break;
                    saved_open = obj->open;
                    obj->open = 1;
                    door_try_toggle(op[3], op[2], obj);
                    obj->open = saved_open;
                } else obj->open = 1;
            } else script_open_door_fixture(op[3], op[2]);
            break;
        case TRIG_CLOSE:
            if (!obj) break;
            if (obj->kind == 1) {
                if (obj->c6) break;
                saved_open = obj->open;
                obj->open = 1;
                door_try_toggle(op[3], op[2], obj);
                obj->open = saved_open;
            } else obj->open = 0;
            break;
        case TRIG_TOGGLE:
            if (!obj) break;
            if (obj->kind == 1) {
                saved_open = obj->open;
                obj->open = 1;
                door_try_toggle(op[3], op[2], obj);
                obj->open = saved_open;
            } else if (obj->kind == 6) obj->open ^= 1;
            else obj->f0 ^= 1;
            break;
        case TRIG_SET_DECORATION:
            saved_open = op[2] * B00075618_b1.width + op[3]; /* STANDIN: product first (row * width + column); keeps the original evaluation order */
            g_level_map[saved_open].deco = op[4];
            break;
        case TRIG_LAUNCH_MISSILE:
            missile_type = op[4];
            x_pos.s.i = op[3];
            y_pos.s.i = op[2];
            x_pos.s.f = 0x8000;
            y_pos.s.f = 0x8000;
            missile_launch(missile_type, (8 - op[5]) % 8 * 45, 4, y_pos.v, x_pos.v);
            break;
        case TRIG_STORY:
            if (op[4] == STORY_STRAHD_RETURNS) story_strahd_returns();
            else if (op[4] == STORY_POSSESS_MEMBER) story_possess_member();
            else if (op[4] == STORY_IRMGARDE_WALL) { if (story_irmgarde_breaks_wall() && obj) obj->open = 0; }
            else { cine_play(op[4]); stop = 1; }
            break;
        case TRIG_SOUND_EFFECT: snd_sfx_queue(*(int *)(op + 4), 0xff, 0, 0); break;
        case TRIG_MUSIC: snd_music_fade_out(0x9c4); snd_music_wait_fade(); snd_music_play(*(int *)(op + 4), 1); break;
        case TRIG_QUEST_SET: quest_flag_set(op[4]); break;
        case TRIG_QUEST_CLEAR: quest_flag_clear(op[4]); break;
        case TRIG_QUEST_TOGGLE: quest_flag_toggle(op[4]); break;
        case TRIG_SHOW_TEXT:
            gfx_set_draw_page(g_draw_page ^ 1);
            cursor_hide();
            pf_video_copy_page(g_draw_page);
            cursor_show();
            gfx_set_draw_page(g_draw_page);
            ui_draw_stone_frame(g_draw_page, 0x10, 0x30, 0xc8, 0xc8);
            res_string_get(g_text_buf, op[4]);
            gfx_draw_text_wrapped(0, 0x10, 0x30, 10, 0xc8, g_text_buf, 1);
            gfx_page_show(g_draw_page);
            g_draw_page ^= 1;
            while (mouse_poll_buttons()) ;
            while (!mouse_poll_buttons()) ;
            while (mouse_poll_buttons()) ;
            gfx_page_show_with_item(g_draw_page, g_held_item, g_held_item_flag);
            g_draw_page ^= 1;
            break;
        case TRIG_STORY_EVENT: g_pending_story_event = op[4]; break;
        }
        if (stop) break;
    }
}

