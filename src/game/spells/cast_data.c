/* @fragment CODE2:m186c4:1 */
#include "farproc.h"
/* BSS: the uninitialised data of this module (docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
int g_ui_saved_panel_right;
int g_ui_saved_panel_left;
/* BSS end */
#include "c2state.h"
/* @modular CODE2 */
#include "codes.h"
#include "keys.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spell.h"
#include "c2view.h"
#include "c2world.h"
#include "chars.h"
#include "spells.h"
extern short g_spell_item_ids[];
#include <string.h>
#include <stdio.h>
#define PARTY_BASE ((struct member_effects_view *)&g->party)
#pragma pack(1)
struct member_effects_view { char name[0x35]; unsigned char dex_cur; char pad_36[0xed]; int strength_boost; unsigned char dex_boost; char pad_128[0xa]; int effects; int effect_timer[0x22]; int giant_strength_saved; char pad_1c2[0x28]; int absorb_extra; char pad_1ee[4]; int unk_1f2; char rest[0x52]; };
#pragma pack()
 extern char g_text_buf[], *g_effect_possessive_fmt, *g_effect_wears_off; extern unsigned char g_portrait_dirty; /* STANDIN: g_portrait_dirty (the four portrait-redraw flags) is declared as a scalar byte and indexed as (&g_portrait_dirty)[k]: under -oa a function that stores it only as a scalar (ui_hide_side_panels, ui_restore_side_panels, ...) gets its zero-savings memory node, one that takes its address gets none - as with the old per-file array / scalar declarations */
extern int g_light_boost, g_see_illusions_count; extern short g_detect_undead_count, g_detect_enemies_count, g_detect_magic_count;
extern void res_string_get(char *, int), hud_msg_post(char *), member_add_strength(int, int);
#undef PARTY_BASE
#pragma pack()
#include "dice.h"
#define PARTY_BASE ((char *)&g->party)
extern int clock_game_ticks(void), member_base_strength(int); extern void member_add_strength(int, int);
#undef PARTY_BASE
#include <stdlib.h>
#include "world.h"
#define PARTY_BASE ((struct missile_caster_view *)&g->party)
union fixed16 { int value; struct { unsigned short frac; short whole; } parts; };
#pragma pack(1)
struct missile_view { int row, col, dir; unsigned short cell, type; short timer, unk_12; unsigned short unk_bit0 : 1, st : 2, face : 3, frame : 4, unk_bit10 : 1, owner : 3, unk_bit14 : 2; };
struct missile_caster_view { char pad_0[0x132]; unsigned short effects_lo; char pad_134[0x16]; int invis_timer; char pad_14e[0xc]; int invis_undead_timer; char rest[0xea]; };
#pragma pack()
extern int g_missile_count, g_party_x, g_party_y, g_snd_base_combat; extern unsigned char g_world_active, g_portrait_dirty; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */
extern void snd_sfx_queue(char *, int, int, int), missile_step(struct missile_view *, int);
void missile_launch(int type, int dir, int caster, union fixed16 row, union fixed16 col);
#undef PARTY_BASE
extern char *g_missile_unload_error; extern int g_missile_count;
#include "world.h"
  extern unsigned char *g_monster_types;
#include "records.h"
#define PARTY_BASE ((struct party_member *)&g->party)
#undef PARTY_BASE
#include "world.h"
#include "dice.h"
#define PARTY_BASE ((char *)&g->party)
#undef PARTY_BASE
#define PARTY_BASE ((struct party_member *)&g->party)
#undef PARTY_BASE
int abs(int);
#pragma intrinsic(abs)
extern void hud_msg_post(char *), hud_msg_draw(void), gfx_page_show_back(void), hud_msg_expire(void), ui_click_flush(void); extern int mouse_poll_buttons(void);
extern unsigned char g_opt_step_movement; extern char *g_cast_where_prompt; extern short g_mouse, g_mouse_col; extern int g_party_facing;
extern unsigned short g_view_draw_list;
extern int g_draw_page; extern unsigned short g_view_draw_count[], g_view_draw_list;
extern void hud_msg_post(char *), gfx_page_show_back(void);
extern int g_draw_page; extern unsigned short g_view_draw_count[];  struct mouse_pos_view { short x, y, buttons; };
#include "chars.h"
extern int g_party_x, g_party_y;
#define PARTY_BASE ((struct party_member *)&g->party)
#undef PARTY_BASE
#pragma pack(1)
struct spell_fx_anim { int image, x, y; unsigned char frame_count, frames[20]; };
#pragma pack()
extern struct spell_fx_anim g_spell_fx_anims[]; extern unsigned char g_portrait_dirty;  extern int g_res_base_hud, g_draw_page; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */
#define PARTY_BASE ((struct party_heal_view *)&g->party)
extern void hud_msg_post(char *);
#pragma pack(1)
struct party_heal_view { char name[0x10]; unsigned short status; char pad_12[2]; unsigned char race; char pad_15[7]; short hp, hp_max, level[3]; char pad_26[0x10]; unsigned char con_rolled, con_cur; char pad_38[0xfa]; unsigned int effects; char rest[MEMBER_SIZE - 0x136]; };
#pragma pack()
extern char g_text_buf[];
extern unsigned char g_portrait_dirty; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */
#undef PARTY_BASE
extern void hud_msg_post(char *);
#include "dice.h"
#define PARTY_BASE ((struct party_member *)&g->party)
#define snd_sfx_queue ((void (*)(int, int, int, int))snd_sfx_queue)
extern int clock_game_ticks(void);
extern unsigned char g_portrait_dirty, g_spellpanel_open; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */
extern char g_click_boxes[];
#define g_click_boxes ((short (*)[4])g_click_boxes)
#undef PARTY_BASE
#undef snd_sfx_queue
#undef g_click_boxes
extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right; extern void hud_draw_party_panels(int);
extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right; extern void hud_draw_party_panels(int);
extern void snd_sfx_queue(char *, int, int, int), hud_draw_party_panels(int); extern int party_class_level(int, int), clock_game_ticks(void);
extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right;
#include "chars.h"
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)
extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right;
#undef snd_sfx_queue
#define member_add_strength ((int (*)(int, int))member_add_strength)
extern void snd_sfx_queue(char *, int, int, int), hud_draw_party_panels(int); extern int party_class_level(int, int), clock_game_ticks(void);
extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right;
#undef member_add_strength
extern void snd_sfx_queue(char *, int, int, int), hud_draw_party_panels(int); extern int party_class_level(int, int), clock_game_ticks(void);
extern unsigned char g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern int g_ui_saved_panel_left, g_ui_saved_panel_right;
#include "world.h"
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)
#include "records.h"
#undef snd_sfx_queue
#include "world.h"
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)
#undef snd_sfx_queue
 extern unsigned char g_portrait_dirty; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)
extern int g_party_x, g_party_y;
#undef snd_sfx_queue
#include "world.h"
#define MONSTERS_VIEW ((struct monster_death_view *)g->monsters)
#pragma pack(1)
struct monster_death_view { int row, col; unsigned lo : 24, fb0 : 1, absent : 1, fb2 : 2, st : 2, fb6 : 2;
    unsigned short cell, type; short timer, hp; unsigned short unk_14; };
#pragma pack()
  extern unsigned char *g_monster_types;
#undef MONSTERS_VIEW
#pragma pack(1)
struct fan_monster_view { int row, col; int flags; unsigned short cell, type; short timer, hp; unsigned short unk_14; };
#pragma pack()
#define MONSTERS_VIEW ((struct fan_monster_view *)g->monsters)
#undef MONSTERS_VIEW
#include "dice.h"
#define g_monster_types ((char *)g_monster_types)
#define snd_sfx_queue ((void (*)(void *, int, int, int))snd_sfx_queue)
#undef g_monster_types
#undef snd_sfx_queue
#include <stdlib.h>
#include "dice.h"
#include "world.h"
#define MONSTERS_VIEW ((char *)g->monsters)
#define PARTY_BASE ((char *)&g->party)
#define g_monster_types ((char *)g_monster_types)
  extern int g_party_y, g_party_x; extern signed char g_turn_undead_table[];
#undef MONSTERS_VIEW
#undef PARTY_BASE
#undef g_monster_types
#pragma pack(1)
struct turn_monster_view { int row, col; int flags; unsigned short cell, type; short timer, hp; unsigned short unk_14; };
struct turn_monster_type_view { char name[0x16]; unsigned short radius; char p18[5]; unsigned char hd; char p1e[0x13]; int f31; char p35[5]; int flags; char p3e[7]; };
#pragma pack()
#define MONSTERS_VIEW ((struct turn_monster_view *)g->monsters)
#define g_monster_types ((struct turn_monster_type_view *)g_monster_types)
#define PARTY_BASE ((struct party_member *)&g->party)
#undef MONSTERS_VIEW
#undef PARTY_BASE
#undef g_monster_types
#pragma pack(1)
struct mark_monster_view { int row, col; int flags; unsigned short cell, type; short timer, hp; unsigned short unk_14; };
#pragma pack()
#define MONSTERS_VIEW ((struct mark_monster_view *)g->monsters)
#undef MONSTERS_VIEW
extern void missile_launch(int type, int dir, int caster, union fixed16 row, union fixed16 col);
extern int g_party_x, g_party_y;
extern unsigned char g_world_active, g_portrait_dirty, g_portrait_dirty_1, g_portrait_dirty_2, g_portrait_dirty_3, g_spellpanel_open, g_spellpanel_open_1; extern short g_detect_undead_count, g_detect_magic_count; /* STANDIN: scalar declaration of g_portrait_dirty, see the first one (module head) */
#include "dice.h"
#define g_monster_types ((char *)g_monster_types)
#define missile_launch ((void (*)(int, int, int, int, int))missile_launch)
#define snd_sfx_queue ((void (*)(int, int, int, int))snd_sfx_queue)
extern int clock_game_ticks(void);
#undef MONSTERS_VIEW
#undef PARTY_BASE
#undef g_monster_types
#define PARTY_BASE ((struct party_member *)&g->party)
#define MONSTERS_VIEW ((struct mark_monster_view *)g->monsters)
#define MTF(t, o) (*(int *)(g_monster_types + MONSTERS_VIEW[t].type * MONSTER_TYPE_SIZE + (o)))
#define PF ((unsigned char *)g_click_boxes - 0x72a) /* STANDIN: the portrait flags g_portrait_dirty[] addressed through the neighbouring array g_click_boxes, so that this function takes no address of g_portrait_dirty: the scalar store of the inlined ui_restore_side_panels keeps its -oa memory node */
/* @fragment CODE2:m186c4:5 */

#undef PF
#undef MTF
#undef MONSTERS_VIEW
#undef MONSTERS_VIEW
#undef PARTY_BASE
#undef g_monster_types
#undef missile_launch
#undef snd_sfx_queue
#undef MTF

/* Data of these modules: message formats, missile dice (count, sides, add, multiply by level), spell animations, turning table, spell item numbers. */
char *g_effect_possessive_fmt = "%s's ";
char *g_effect_wears_off = " wears off.";
char *g_missile_unload_error = "error unloading spell.";
char *g_cast_where_prompt = "where do you wish to cast the spell?";
char *g_cast_no_monsters = "no visible creatures upon which to cast this spell.";
char *g_cast_pick_monster = "upon which creature is the spell to be cast? (esc aborts)";
char *g_member_resurrected = "%s is resurrected.";
char *g_member_not_resurrectable = "%s cannot be resurrected.";
char *g_no_resurrect_elf = "you cannot resurrect an elf.";
char *g_cast_pick_member = "cast spell on which character?";
char *g_member_still_alive = "%s is still alive.";
struct missile_dice g_missile_dice[MISSILE_TYPES] = { { 1, 6, 0, 1 }, { 1, 6, 0, 1 }, { 2, 4, 0, 0 }, { 1, 4, 1, 1 }, { 4, 6, 0, 0 }, { 1, 4, 0, 1 }, { 1, 4, 0, 1 }, { 1, 4, 0, 1 }, { 1, 2, 0, 0 } };
struct spell_fx_anim g_spell_fx_anims[6] = {
    0x42, 0x138, 4, 0xf, 0, 1, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 3, 1, 5, 0, 0, 0, 0, 0,
    0x43, 0x138, 4, 0x11, 0, 1, 2, 3, 2, 4, 2, 3, 2, 4, 2, 3, 2, 4, 2, 1, 0, 0, 0, 0,
    0x44, 0x138, 4, 0x11, 0, 1, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 1, 0, 0, 0, 0,
    0x45, 0x138, 4, 0x11, 0, 1, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 1, 0, 0, 0, 0,
    0x46, 0x138, 4, 0x11, 0, 1, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 3, 4, 2, 1, 0, 0, 0, 0,
    0x47, 0x114, 4, 8, 0, 1, 2, 3, 4, 5, 6, 7
};
signed char g_turn_undead_table[24] = {
    0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x15, 0x14, 0x13, 0x10, 0xd, 10, 7, 4, 0,
    0, -1, -1, -2, -2, -2, -2, -2
};
short g_spell_item_ids[9] = { 0x7e, 0x7f, 0x80, 0x81, 0x82, 0x83, 0x84, 0x85, 0x86 };
