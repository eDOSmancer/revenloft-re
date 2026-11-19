/* @fragment CODE1:m10010:1 */
/* BSS: the uninitialised data of this module (docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
#include "records.h"
int g_face_res_base;
unsigned char g_draw_page[4];
int g_cursor_res_base;
void *g_title_sprite;
int g_sfx_base;
void *g_chargen_item_types;
int g_stat_selected;
int g_item_type_count;
int g_hp_max;
int g_hp_min;
struct party_member g_chargen_party[4];   /* the four character records (file CHARS); the layout is that of CODE.2 (include/records.h) */
unsigned char g_palette[768];
unsigned char g_card_edge_colour[256];
unsigned char g_fade_tables[1024];
unsigned char g_grey_tables[1280];
unsigned char g_text_colour_map_hi[248];
char g_text_colour_map[8];
char g_chargen_text_buf[1024];
/* BSS end */
#include "codes.h"
#include "c1chgen.h"
#include "c1color.h"
#include "c1cursor.h"
#include "c1eng.h"
#include "c1gfx.h"
#include "c1lib.h"
#include "c1pf.h"
#include "c1res.h"
#include "c1snd.h"
#include "c1text.h"
#define g_chargen_party_flags (*(unsigned char (*)[1])((char *)&g_chargen_party + 16)) /* STANDIN: view, g_chargen_party + 0x10 */

/* Character creation (CODE.1 program, run after the title): the title animation, the nine-card creation screens for two
   new party members (sex, race, class, alignment, portrait, ability rolls, name), the rules that limit the choices and
   the rolls, and the writing of the CHARS file the game loads.  Main entry points: main, chargen_main_loop,
   chargen_init, the chargen_step_* screens and chargen_finish_and_exit.  A screen is a set of nine "cards"
   (g_card_pos / g_card_state); the column at SHEET_X is the character sheet, built up one panel per step.
   g_chargen_step is the current screen (CHARGEN_STEP_*), g_chargen_slot the member (0 or 1) being created. */

/* the screens of g_chargen_step (index into g_step_table) */
#define CHARGEN_STEP_SELECT_MEMBER 0
#define CHARGEN_STEP_CLASS 3
#define CHARGEN_STEP_PORTRAIT 5
#define CHARGEN_STEP_REVIEW 6
#define CHARGEN_STEP_DONE 7 /* one past the last screen: the main loop starts over */
/* results of chargen_hit_test */
#define HIT_NONE (-1)
#define HIT_BACK 0 /* the card at the bottom of the sheet column (back / leave) */
#define HIT_ACCEPT 0xff /* the extra card of the class and portrait screens (accept / next page) */
/* geometry of the cards (pixels, in the screen coordinates the drawing functions take) */
#define SHEET_X 0x114 /* first coordinate of the character sheet column */
#define CARD_WIDTH 0x7a
#define CARD_HEIGHT 0x30
#define SHEET_ROW_SEX 3 /* second coordinate of each sheet panel */
#define SHEET_ROW_RACE 0x38
#define SHEET_ROW_CLASS 0x6d
#define SHEET_ROW_ALIGNMENT 0xa2
#define SHEET_ROW_PORTRAIT 0xd7
#define SHEET_ROW_STATS 0x10c
/* resources (picture ids of the CODE.1 resource files) */
#define CARD_BLANK 0x15 /* sprite id of an empty card slot; also the card dropped by the flying sprite */
#define RES_CARD_BACK 0x1e /* + card index: the empty background of card slot k */
#define RES_CLASS_ICON 6 /* + class */
#define RES_SEX_ICON 0xc /* + sex */
#define RES_ALIGN_ICON 0xe /* + alignment */
#define FACES_PER_SEX 0x17
#define FACE_COUNT 0x2e /* both sexes: portrait resource ids g_face_res_base .. + 0x2d */
#define PORTRAITS_PER_PAGE 6
#define PORTRAITS_OFFERED 0x12 /* three pages */
/* texts of the file T */
#define TEXT_CLICK_ACCEPT 0x2b /* replaced by the built-in string g_msg_click_accept */
#define TEXT_STAT_LABEL 0x2f /* first of the labels of the stat panel (six abilities, age, armour class, level(s), hit points) */
#define CHARGEN_TEXT_XOR 0xdc /* the texts are stored xor-ed with this byte */
/* rules */
#define STARTING_XP 35004 /* experience points of a new character, shared by its classes */
#define XP_TABLE_UNIT 1000 /* g_class_xp_table holds thousands of experience points */
#define CLASS_LEVEL_COUNT 20 /* levels in a row of g_class_xp_table */
#define NAME_MAX_CHARS 15
#define NAME_FIELD_WIDTH 0x30 /* pixels */
#define GREY_RAMP_COUNT 0x1c /* palette entries 0..27 are the grey ramp the grey tables map to */
/* class combination indexes of chargen_order_classes (the same numbering as m15d90.c) */
/* exit codes of chargen_finish_and_exit */
#define CHARGEN_EXIT_PLAY 0xa /* both characters made: write CHARS and start the game */
#define CHARGEN_EXIT_PLAY_KEEP 0xb /* the same, but the devices and the text file stay open */

/* the first three messages are the first CONST bytes of this module (the compiler writes the literals of a data
   initialiser where it is defined); the rest of the module's data is at the end of the file */
char *g_msg_click_accept = "\"CLICK ON ATTRIBUTE CARD TO ACCEPT\"";
char *g_err_open_init = "Error opening INIT";
char *g_err_open_text = "Error opening T";
/* @modular CODE1 */
extern volatile int g_chargen_step; /* STANDIN: volatile module-wide for chargen_step_select_member's inc dword ptr; the other increments are written prefix (a volatile postfix reloads the value), the decrements go through a plain view at g_chargen_slot + 4 (a volatile decrement is add -1, not dec) */
extern void pf_file_seek(int, int, int), pf_file_read(void *, int, int); extern int g_chargen_text_fd;
extern void gfx_draw_res_remap(int, int, int, int, int, unsigned char *), mem_free(void *);
extern char *mem_alloc(int);
struct card_pos_entry { int x, y; }; extern struct card_pos_entry g_card_pos[]; 
extern int cursor_poll_buttons(void), pf_key_peek(void); extern int g_chargen_buttons; extern short g_cursor_drawn_x, g_cursor_drawn_y, g_cursor_drawn_buttons;
extern unsigned char g_chargen_made[], g_fade_tables[];
extern void gfx_draw_res_remap(int, int, int, int, int, unsigned char *);
struct card_slot { int old_sprite, next_sprite; };
extern struct card_pos_entry g_card_pos[];
extern struct card_slot g_card_state[];
extern int g_card_sprites[];
extern unsigned char g_grey_tables[], g_fade_tables[];
extern char g_chargen_text_buf[];
extern void gfx_draw_res_remap(int, int, int, int, int, unsigned char *);
#define g_card_pos ((struct card_pos_view *)g_card_pos)
#define g_card_state ((struct sprite_view *)g_card_state)
#define g_card_sprites ((void **)g_card_sprites)
#define g_card_sprite_name (*(void **)&g_card_sprite_name)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
void *memset(void *, int, unsigned);
extern void gfx_set_draw_page(int), gfx_draw_res_remap(int, int, int, int, int, unsigned char *);
extern void gfx_draw_sprite_scaled(int, int, int, int, int, void *, int, int), cursor_flip_page(int);
extern void *res_get(int, int);
#define g_card_edge_colour (*(unsigned char *)((char *)&g_card_edge_colour)) /* STANDIN: the first bytes of the object */
#define g_draw_page (*(unsigned char *)((char *)&g_draw_page)) /* STANDIN: the first bytes of the object */
extern unsigned char g_grey_tables[], g_fade_tables[];
extern char g_chargen_text_buf[];
struct card_pos_view { int x, y; };
struct sprite_view { int sprite, pad; };
#undef g_card_pos
#undef g_card_state
#undef g_card_sprites
#undef g_card_sprite_name
#undef gfx_draw_image
#define g_card_pos ((struct card_pos_view *)g_card_pos)
extern void *mem_alloc(int), *res_get(int, int);
extern void gfx_set_draw_page(int), cursor_flip_page(int);
extern void gfx_put_block(void *, int, int, int, int), gfx_get_block(void *, int, int, int, int), gfx_draw_image_clipped(int, int, int, void *), gfx_mirror_sprite(int, void *), mem_free(void *);
extern unsigned char g_flyer_frames[], g_flyer_flip[];
#undef g_card_pos
extern struct card_slot g_card_state[];
extern void *res_get(int, int);
#define g_card_pos ((struct card_pos_view *)g_card_pos)
#define g_card_sprites ((void **)g_card_sprites)
#define g_card_sprite_name (*(void **)&g_card_sprite_name)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern void *mem_alloc(int), *res_get(int, int);
extern void gfx_set_draw_page(int), gfx_draw_image_remap(int, int, int, void *, void *), gfx_draw_res_remap(int, int, int, int, int, unsigned char *), cursor_flip_page(int);
extern void gfx_get_block(void *, int, int, int, int), gfx_put_block(void *, int, int, int, int), mem_free(void *);
extern unsigned char g_fade_tables[], g_grey_tables[];
#undef g_card_pos
#undef g_card_sprites
#undef g_card_sprite_name
#undef gfx_draw_image
#define g_chargen_made (*(unsigned char *)&g_chargen_made)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern void res_sprite_free(void *), gfx_set_draw_page(int);
extern unsigned char g_fade_tables[];
extern char g_chargen_text_buf[];
#undef g_chargen_made
#undef gfx_draw_image
extern void gfx_set_draw_page(int);
extern int g_chargen_slot; extern unsigned char g_chargen_made[]; 
extern void res_sprite_free(void *); 
extern int g_chargen_slot; extern unsigned char g_chargen_made[], g_chargen_made_1;  extern void *g_member_card_0, *g_member_card_1;
void chargen_step_select_member(void);
#define gfx_get_block ((void (*)(unsigned char *, int, int, int, int))gfx_get_block)
void chargen_step_sex(void);
#undef gfx_get_block
#define gfx_draw_image_remap ((void (*)(int, int, int, int, int))gfx_draw_image_remap)
extern unsigned char *g_text_font; extern int g_text_colour, g_text_col, g_text_row, g_chargen_slot; 
extern unsigned char *res_get(int, int); extern void gfx_draw_image(int, int, int, int);
void chargen_step_race(void);
#undef gfx_draw_image_remap
void *memset(void *, int, unsigned);
extern signed char g_race_class_allowed[], g_race_class2_allowed[];
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern struct card_pos_entry g_card_pos[];
extern struct card_slot g_card_state[];
extern void gfx_set_draw_page(int), gfx_get_block(void *, int, int, int, int), gfx_put_block(void *, int, int, int, int), cursor_flip_page(int), mem_free(void *);
extern void *mem_alloc(int), *res_get(int, int);
#undef gfx_draw_image
#define g_card_state ((struct card_slot_view *)g_card_state)
struct card_slot_view { int old_sprite, next_sprite; };
extern void gfx_set_draw_page(int);
void chargen_step_class(void);
#undef g_card_state
void *memset(void *, int, unsigned); extern int g_chargen_slot; 
void chargen_step_alignment(void);
#define g_card_state ((struct card_slot_view *)g_card_state)
#define gfx_set_draw_page ((void (*)(unsigned char))gfx_set_draw_page)
extern int g_chargen_slot, g_face_res_base; extern short g_cursor_drawn_x, g_cursor_drawn_y;
extern unsigned char g_chargen_made[], g_grey_tables[];   
extern void gfx_draw_res_remap(int, int, int, int, int, unsigned char *);
void chargen_step_portrait(void);
#undef g_card_state
#undef gfx_set_draw_page
void *memset(void *, int, unsigned);
extern unsigned pf_ticks(void); extern void text_set_pos(int, int), gfx_set_draw_page(int), pf_video_fill_rect(int, int, int, int, int), cursor_flip_page_copy_rect(int, int, int, int, int), cursor_flip_page(int), text_draw_centred(int, int, int, char *, int);
#define g_card_sprite_name (*(void **)&g_card_sprite_name)
extern void gfx_set_draw_page(int), gfx_draw_res(int, int, int, int, int), cursor_flip_page(int), res_sprite_free(void *), text_draw_centred(int, int, int, char *, int); extern void *gfx_grab_sprite(int, int, int, int, int);   extern int g_chargen_slot; 
#undef g_card_sprite_name
extern int g_chargen_slot; extern unsigned char g_chargen_made[]; 
extern int g_chargen_slot;   extern unsigned short g_class_xp_table[];
 extern int g_chargen_slot; extern unsigned char g_age_base[], g_age_dice_count[], g_age_dice_sides[]; 
void *memset(void *, int, unsigned);  extern int g_chargen_slot;
extern unsigned char g_race_ability_min_max[], g_race_ability_max[], g_class_ability_min[];
extern signed char g_race_ability_adjust[], g_class_hit_die[];
extern signed char g_class_hit_die[];
extern char g_chargen_text_buf[], g_text_colour_map[];
#define g_text_colour_map_hi (*(unsigned char *)((char *)&g_text_colour_map_hi)) /* STANDIN: the first bytes of the object */
extern signed char g_dex_ac_adjust[];
#define g_card_sprites (*(void **)&g_card_sprites)
#define g_card_sprite_name (*(void **)&g_card_sprite_name)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern void gfx_set_draw_page(int), res_sprite_free(void *);
#undef g_card_sprites
#undef g_card_sprite_name
#undef gfx_draw_image
#define g_card_sprites (*(void **)&g_card_sprites)
#define g_card_sprite_name (*(void **)&g_card_sprite_name)
#define gfx_set_draw_page ((void (*)(unsigned char))gfx_set_draw_page)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern int g_stat_selected; extern char *g_msg_click_accept;
extern unsigned pf_ticks(void); void rng_seed(unsigned); extern void pf_video_fill_rect(int, int, int, int, int);
extern void res_sprite_free(void *);
extern void cursor_flip_page(int);
void chargen_step_review(void);
#undef g_card_sprites
#undef g_card_sprite_name
#undef gfx_set_draw_page
#undef gfx_draw_image
#define gfx_set_draw_page ((void (*)(unsigned char))gfx_set_draw_page)
#define gfx_draw_image ((void (*)(int, int, int, void *))gfx_draw_image)
extern void *res_get(int, int); extern void gfx_mirror_sprite(int, void *), gfx_draw_res_clip(int, int, int, int, int), gfx_draw_res(int, int, int, int, int);
extern void *res_get(int, int); extern void gfx_mirror_sprite(int, void *), gfx_draw_res_clip(int, int, int, int, int), gfx_draw_res(int, int, int, int, int);
 extern unsigned char g_palette[]; extern void *g_title_sprite; extern int g_sfx_base;
extern void snd_sfx_play(int), res_sprite_free(void *), res_release(int, int); extern void *gfx_grab_sprite(int, int, int, int, int);
#undef gfx_set_draw_page
#undef gfx_draw_image
#define g_chargen_made (*(unsigned char *)&g_chargen_made)
extern void pal_load_colours(unsigned char *, int, int, char *, int), cursor_show(void); extern int cursor_poll_buttons(void); extern void (*g_step_table[])(void); extern int g_chargen_slot; extern unsigned char g_palette[], g_cursor_save, g_chargen_made_1;
#undef g_chargen_made
#define g_fade_tables ((unsigned char (*)[0x100])g_fade_tables)
extern void colormatch_build(unsigned char *); extern unsigned char colormatch_nearest(unsigned char, unsigned char, unsigned char, int); extern unsigned char g_palette[];
#undef g_fade_tables
#define g_text_colour_map ((unsigned char *)g_text_colour_map)
#undef g_text_colour_map
extern void gfx_set_colour_map(unsigned char *); extern unsigned char g_palette[], g_grey_tables[];
extern void pf_file_seek(int, int, int); extern void pf_file_read(void *, int, int);
extern int pf_file_open_read(char *); extern void sys_fatal(char *), pf_file_close(int), snd_music_set_res_type(int), snd_sfx_set_res_type(int); extern char *g_err_open_init, *g_err_open_text; extern int g_cursor_res_base, g_face_res_base, g_sfx_base, g_chargen_text_fd;
#define pf_file_read ((int (*)(void *, int, int))pf_file_read)
extern int pf_file_open_read(char *); extern void *mem_alloc(int); extern void pf_file_close(int);  extern int g_item_type_count; extern void *g_chargen_item_types;
#undef pf_file_read
void *memset(void *, int, unsigned); extern void sys_init(void *, int), ui_set_msgbox_style(char *, int, int), gfx_set_mode(int), pal_load_colours(unsigned char *, int, int, char *, int), gfx_set_palette(unsigned char *), sys_quit_enable(void), gfx_set_draw_page(int), cursor_init(void);  extern unsigned char g_palette[]; 
void *memset(void *, int, unsigned); extern void pf_file_delete(char *), pf_file_close(int), pf_file_write(void *, int, int); extern int pf_file_create(char *), pf_file_open_rw(char *);  
#define g_chargen_made (*(unsigned char *)&g_chargen_made)
extern int g_chargen_text_fd; extern unsigned char g_chargen_made_1;
#undef g_chargen_made
#include <i86.h>
/* @fragment CODE1:m10010:5 */

/* ---- initialised data of the module ---- */

/* 1 once member 0 / member 1 has been created */
unsigned char g_chargen_made[1] = { 0 };
unsigned char g_chargen_made_1 = 0;
unsigned char g_pad_000304c6[2] = { 0x65, 0x66 };   /* STANDIN: two bytes the original has before the next object (alignment filler: leftover compiler buffer contents) */
/* handle of the text file T, or -1 */
int g_chargen_text_fd = -1;
/* the member (0 or 1) being created, or -1 when the member selection screen was left */
int g_chargen_slot = -1;
/* the current screen, CHARGEN_STEP_*; the word after g_chargen_slot */
volatile int g_chargen_step = 0;
/* mouse buttons of the last click on a card (bit 0 = left button); also entry 0 of CON_HP_TABLE, the table that follows */
int g_chargen_buttons = 0;
unsigned char g_con_hp_adjust[164] = { 0xfd, 0xff, 0xff, 0xff, 0xfe, 0xff, 0xff, 0xff, 0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 3, 0, 0, 0, 4, 0, 0, 0, 5, 0, 0, 0, 0xfd, 0xff, 0xff, 0xff, 0xfe, 0xff, 0xff, 0xff, 0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 2, 0, 0, 0, 1, 1, 1, 1, 1, 1, 2, 3, 1, 3, 1, 2 };   /* NOTE: g_chargen_buttons, the int before this table, is entry 0 of the same table: CON_HP_TABLE views both as 2 rows of 19 ints */
/* experience needed for each level in thousands of points: 20 levels per class, rows fighter, paladin, ranger, cleric, mage, thief */
unsigned short g_class_xp_table[120] = {
    0, 2, 4, 8, 0x10, 0x20, 0x40, 0x7d, 0xfa, 0x1f4, 0x2ee, 0x3e8, 0x4e2, 0x5dc, 0x6d6, 0x7d0,
    0x8ca, 0x9c4, 0xabe, 0xbb8, 0, 2, 4, 9, 0x12, 0x24, 0x4b, 0x96, 0x12c, 0x258, 0x384, 0x4b0,
    0x5dc, 0x708, 0x834, 0x960, 0xa8c, 0xbb8, 0xce4, 0xe10, 0, 2, 4, 9, 0x12, 0x24, 0x4b, 0x96,
    0x12c, 0x258, 0x384, 0x4b0, 0x5dc, 0x708, 0x834, 0x960, 0xa8c, 0xbb8, 0xce4, 0xe10, 0, 1, 3, 6,
    0xd, 0x1b, 0x37, 0x6e, 0xe1, 0x1c2, 0x2a3, 0x384, 0x465, 0x546, 0x627, 0x708, 0x7e9, 0x807, 0x9ab, 0xa8c,
    0, 2, 5, 10, 0x14, 0x28, 0x3c, 0x5a, 0x87, 0xfa, 0x177, 0x2ee, 0x465, 0x5dc, 0x753, 0x8ca,
    0xa41, 0xbb8, 0xd2f, 0xea6, 0, 1, 2, 5, 10, 0x14, 0x28, 0x46, 0x6e, 0xa0, 0xdc, 0x1b8,
    0x294, 0x370, 0x44c, 0x528, 0x604, 0x6e0, 0x7bc, 0x898
};
/* ability limits per race: pairs (minimum, maximum) for the six abilities, index race * 12 + ability * 2; g_race_ability_max is the same table
   one byte further on */
unsigned char g_race_ability_min_max[1] = { 3 };
unsigned char g_race_ability_max[71] = {
    0x12, 3, 0x12, 3, 0x12, 3, 0x12, 3, 0x12, 3, 0x12, 3, 0x12, 6, 0x12, 6,
    0x12, 4, 0x12, 3, 0x12, 3, 0x12, 7, 0x12, 7, 0x12, 10, 0x12, 6, 0x12, 3,
    0x11, 3, 0x12, 6, 0x12, 3, 0x12, 8, 0x12, 6, 0x12, 3, 0x12, 3, 0x12, 8,
    0x12, 3, 0x11, 0xb, 0x12, 3, 0x12, 3, 0x12, 3, 0x11, 3, 0x12, 6, 0x12, 7,
    0x12, 8, 0x12, 3, 0x12, 8, 0x12
};
/* racial adjustment of each ability, index race * 6 + ability */
signed char g_race_ability_adjust[36] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, -1, 1, 0, 0,
    0, 0, 0, 0, 0, 1, -1, 0, 0, 0, 1, 0, 0, -1, 0, 1,
    -1
};
/* classes a race may take, index race * 6 + class */
signed char g_race_class_allowed[36] = {
    1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 0, 0, 1,
    0, 1, 1, 0, 0, 1, 0, 1, 1, 0, 0, 1, 0, 1, 1, 0,
    1, 1, 1, 1
};
/* second classes allowed with a first class, index race * 36 + first class * 6 + second class */
signed char g_race_class2_allowed[216] = {
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 1, 0, 1, 0, 1, 0, 1, 0, 0, 1,
    0, 1, 1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1,
    0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0,
    0, 0, 0, 1, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0, 0,
    0, 1, 1, 0, 0, 0, 1
};
/* minimum ability score a class requires, index ability * 15 + class */
unsigned char g_class_ability_min[90] = {
    9, 0xc, 0xd, 0, 0, 0, 9, 9, 9, 0, 0xd, 0, 0, 9, 9, 0,
    0, 0xd, 0, 0, 9, 9, 0, 0, 9, 0xd, 0, 9, 9, 0, 0, 9,
    0xe, 0, 0, 0, 0, 0, 0, 0, 0xe, 0, 0, 0, 0, 0, 0, 0,
    0, 9, 0, 0, 0, 9, 0, 0, 9, 9, 9, 9, 0, 0xd, 0xe, 9,
    0, 0, 0, 9, 0, 9, 0xe, 9, 0, 0, 9, 0, 0x11
};
/* starting age per race, three bytes each (g_age_base, g_age_dice_count, g_age_dice_sides are one interleaved table):
   base age, number of dice, sides of the dice */
unsigned char g_age_base[1] = { 0xf };
unsigned char g_age_dice_count[1] = { 1 };
unsigned char g_age_dice_sides[15] = { 4, 0xf, 1, 6, 0x14, 3, 4, 0x3c, 3, 0xc, 0x28, 5, 6, 0x64, 5 };
/* armour class adjustment by dexterity score */
signed char g_dex_ac_adjust[20] = { 6, 5, 5, 4, 3, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, -1, -2, -3, -4, -4 };
/* hit die of each class (fighter, paladin, ranger, cleric, mage, thief) */
signed char g_class_hit_die[9] = { 10, 10, 10, 8, 4, 6 };
/* the creation screens in the order of g_chargen_step */
void (*g_step_table[8])(void) = { chargen_step_select_member, chargen_step_sex, chargen_step_race, chargen_step_class, chargen_step_alignment, chargen_step_portrait, chargen_step_review };
/* screen position of each card: the nine cards of a screen, then the six panels of the character sheet column (SHEET_X) */
struct card_pos_entry g_card_pos[15] = {
    0xd, 3,
    0x43, 0x38,
    0x5b, 0x6d,
    0x5b, 0xa2,
    0x43, 0xd7,
    0xd, 0x10c,
    0x5b, 0x53,
    0x5b, 0x88,
    0x5b, 0xbd,
    0x114, 3,
    0x114, 0x38,
    0x114, 0x6d,
    0x114, 0xa2,
    0x114, 0xd7,
    0x114, 0x10c
};
/* per card: sprite shown now, sprite to show next (-1 none); entries 9 and 10 hold the caption text indexes */
struct card_slot g_card_state[12] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
int g_card_sprites[1] = { 0 };
int g_card_sprite_name = 0;
void *g_member_card_0 = 0;
void *g_member_card_1 = 0;
/* animation of the sprite that deals the cards: sprite ids and whether each frame is mirrored */
unsigned char g_flyer_frames[12] = { 0x15, 0x27, 0x28, 0x29, 0x28, 0x27, 0x15, 0x27, 0x28, 0x29, 0x28, 0x27 };
unsigned char g_flyer_flip[12] = { 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 1, 1 };
/* ---- end of the data ---- */
#include "sizes.h"
