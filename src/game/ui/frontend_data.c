/* @fragment CODE2:m28d90:1 */
#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
int g_saved_opt_sound;
int g_saved_opt_music;
/* BSS end */
/* @modular CODE2 */
#include "c2eng.h"
#include "c2front.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2menu.h"
#include "c2svc.h"
#include "c2res.h"
#include "c2save.h"
#include "c2snd.h"
#include "c2text.h"
#include "codes.h"
#include "keys.h"
#include "pfcodes.h"
#include "rescodes.h"
#include <string.h>
#include <stdio.h>
#include <ctype.h>
struct manual_question { int page; char *heading, *ordinal, *answer; };
struct front_config { char unknown_0[0x72]; unsigned char asked; };
extern struct manual_question g_manual_quiz[]; extern struct front_config *g_cfg; extern int g_draw_page; extern unsigned char g_palette[];
extern int g_res_base_hud; extern char g_text_buf[];
int abs(int);
#pragma intrinsic(abs)
struct title_point { int x, y; };
extern struct title_point g_title_logo_start[4], g_title_logo_end[4], g_title_logo_dir[4], g_title_logo_cur[4]; extern int g_draw_page, g_res_base_hud;
extern int g_draw_page, g_res_base_hud; extern char g_game_version_text[];
#define g_text_buf ((unsigned char *)g_text_buf)   /* STANDIN: byte view of the text buffer; reproduces the original access code */
extern unsigned char g_cursor_shapes[];
#undef g_text_buf
#define g_cursor_shapes ((char *)g_cursor_shapes)   /* STANDIN: char view of the shape table; reproduces the original call code */
void *memmove(void *, const void *, unsigned); extern void *res_get(int, int); extern int g_res_base_hud; 
#undef g_cursor_shapes
void *memset(void *, int, unsigned); void *memmove(void *, const void *, unsigned);
struct title_menu_item { int x, y, right_edge; };
extern struct title_menu_item g_title_menu_items[4];
extern int mouse_poll_buttons(void), cine_play(int), save_screen_load(void); extern void *res_get(int, int);
extern unsigned char g_palette[], g_cursor_shapes[], g_cursor_page, g_opt_music, g_opt_sound; extern int g_saved_opt_music, g_saved_opt_sound;
extern int g_draw_page, g_res_base_hud; extern short g_mouse, g_mouse_col; 
extern unsigned clock_ticks(void); extern int eng_key_peek(void); extern unsigned char *res_get(int, int);
extern int g_draw_page, g_res_base_hud; extern unsigned char g_palette[];
#define g_cfg ((unsigned char *)g_cfg)                          /* STANDIN: byte view of the config pointer */
#define gfx_set_draw_page ((void (*)(int))gfx_set_draw_page)   /* STANDIN: prototype cast, reproduces the original call code */
#define gfx_set_show_page ((void (*)(int))gfx_set_show_page)   /* STANDIN: prototype cast, reproduces the original call code */
void *memset(void *, int, unsigned);
extern int cine_play(int);
extern unsigned clock_ticks(void);
extern unsigned char g_palette[];
extern int g_res_base_hud;
/* @fragment CODE2:m28d90:3 */

#undef g_cfg
#undef gfx_set_draw_page
#undef gfx_set_show_page

/* Module data: title logo positions, menu hit boxes, version text and the manual questions */
struct title_point g_title_logo_start[4] = { -0x46, 0x55, 0x4f, -0xf0, 0x190, 0, 0x155, 0x140 };
struct title_point g_title_logo_end[4] = { 7, 0x55, 0x4f, 0, 0xc8, 0, 0x155, 0x8f };
struct title_point g_title_logo_dir[4] = { 1, 0, 0, 1, -1, 0, 0, -1 };
struct title_point g_title_logo_cur[4] = { -0x46, 0x55, 0x4f, -0xf0, 0x190, 0, 0x155, 0x140 };
struct title_menu_item g_title_menu_items[4] = { 0x10e, 0x21, 0x11d, 0x11f, 0x2f, 0x12c, 0x12e, 0x27, 0x13d, 0x13f, 0x40, 0x18f };
char g_game_version_text[12] = { 0x56, 0x65, 0x72, 0x20, 0x31, 0x2e, 0x32, 0x61, 0, -1, -1, -1 };
struct manual_question g_manual_quiz[51] = {
    4, "BASIC TRAINING", "FIRST", "WANDERING",
    4, "BASIC TRAINING", "TWELFTH", "WOLF",
    7, "APPRENTICE INSTRUCTIONS", "EIGHTH", "ENCOUNTER",
    10, "MOVEMENT", "THIRTEENTH", "SIMPLE",
    0xc, "STEP MOVEMENT", "FOURTH", "POSSIBLE",
    0xc, "NPC ENCOUNTERS", "FOURTH", "FIREBALLS",
    0xd, "NPC DIALOG", "SEVENTH", "CONVERSE",
    0x13, "SAVE", "FOURTEENTH", "ADVENTURE",
    0x14, "INVENTORY SCREEN", "NINTH", "OVER",
    0x17, "AUTOMAPPING", "NINTH", "LABYRINTHS",
    0x19, "COMBAT MECHANICS", "FIRST", "UNDERSTANDING",
    0x1a, "DAMAGE", "FOURTH", "HIT",
    0x1a, "COMBAT STRATEGIES", "FOURTH", "THROWN",
    0x1a, "MOVING AND FIGHTING", "FIFTH", "COMPASS",
    0x1b, "HINTS", "FIRST", "HERE",
    0x1e, "GENERATING CHARACTERS", "SIXTH", "PROVIDES",
    0x1e, "GENERATING CHARACTERS", "EIGHTH", "UNIQUE",
    0x21, "CHARACTER BASICS", "THIRD", "INHABIT",
    0x22, "DWARVES", "SEVENTH", "GAME",
    0x23, "ELVES", "NINTH", "CAREFREE",
    0x23, "GNOMES", "SEVENTH", "PRACTICAL",
    0x25, "CLASSES", "THIRD", "LEARN",
    0x26, "MAGES", "THIRD", "POWERFUL",
    0x27, "PALADINS", "FOURTH", "AURA",
    0x28, "ALIGNMENTS", "THIRD", "SIX",
    0x29, "ABILITY SCORES", "SEVENTH", "NATURAL",
    0x2c, "RACIAL ADVANTAGES", "THIRD", "WONDERING",
    0x2d, "SPELLS", "FOURTH", "PERILOUS",
    0x43, "STRATEGIES FOR USING SPELLS", "THIRD", "HOSTILE",
    0x46, "BAT, SKELETAL", "THIRD", "ANIMATED",
    0x46, "BRIGANDS", "EIGHTH", "COMMON",
    0x46, "BROKEN ONES", "FIFTH", "TRAGIC",
    0x48, "GARGOYLE", "THIRD", "FEROCIOUS",
    0x49, "GHOUL/GHAST", "FIRST", "ONCE",
    0x4a, "GOLEM, BONE", "FIFTH", "ARTIFICIAL",
    0x4c, "HELL HOUND", "THIRD", "MONSTROUS",
    0x4c, "LIVING WALL", "FOURTH", "APPEAR",
    0x4d, "LYCANTHROPE, WEREBAT", "THIRD", "THEMSELVES",
    0x4e, "LYCANTHROPE, WEREWOLF", "ELEVENTH", "TRANSFORM",
    0x4f, "INQUISITOR", "THIRTEENTH", "TORTURING",
    0x4f, "PYRE ELEMENTAL", "EIGHTH", "INTELLIGENT",
    0x50, "REVENANT", "SIXTH", "SPIRITS",
    0x50, "SHADOW FIEND", "TENTH", "MISTAKEN",
    0x51, "SPECTRE", "THIRD", "POWERFUL",
    0x51, "STRAHD SKELETON", "SECOND", "MAGICALLY",
    0x52, "STRAHD ZOMBIE", "FOURTH", "SKELETONS",
    0x52, "TREANT, EVIL", "SIXTH", "KNOWN",
    0x53, "VAMPIRE, FEMALE", "SIXTH", "CREATURES",
    0x53, "WIGHT", "FOURTH", "WORD",
    0x54, "WORG", "FOURTH", "CARNIVORES",
    0x54, "ZOMBIE LORD", "NINTH", "HANGS"
};
