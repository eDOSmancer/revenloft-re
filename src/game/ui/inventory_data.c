/* @fragment CODE2:m1eee0:1 */
#include "farproc.h"
/* BSS: the uninitialised data of this module (docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
struct doll_hotspot *g_doll_hotspots;
/* BSS end */
/* @modular CODE2 */
#include "codes.h"
#include "c2amap.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2inv.h"
#include "c2items.h"
#include "c2lib.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2spbook.h"
#include "c2story.h"
#include "c2world.h"
#include "keys.h"
#include "spells.h"
#pragma pack(1)
#pragma pack()
#include "records.h"
extern struct container_type g_container_types[];
extern unsigned short g_encumbrance_limits[][5];
#include "world.h"
#include "chars.h"
#include "world.h"
#include "world.h"
#include "world.h"
 extern signed char g_dex_adj_and_slot_store[];   /* the table is indexed from 1: g_dex_adj_and_slot_store - 1 is the dexterity table */
#include "world.h"
extern void gfx_draw_res_remap(int, int, int, int, int, void *); extern void gfx_draw_res(int, int, int, int, int);
extern short g_detect_magic_count[]; /* STANDIN: declared as an array - under -oa the scalar is a zero-savings memory node that flips the item-offset tie; the element is none, same compare */ extern unsigned char g_status_tint_5[];
#include "world.h"
  extern struct container_type g_container_types[];
#include "world.h"
  extern struct container_type g_container_types[];
#include "chars.h"
#include "chars.h"
#include "world.h"
#define g_container_types ((unsigned char *)&g_container_types) /* STANDIN: cast view that reproduces the original declaration of the object */
#undef g_container_types
extern int text_width(char *, int); extern void gfx_draw_res(int, int, int, int, int), text_draw_centred(int, int, int, char *, int);
#include <string.h>
#include <stdlib.h>
#include "world.h"
#define g_container_types ((struct container_type *)&g_container_types) /* STANDIN: cast view that reproduces the original declaration of the object */
  extern char g_text_buf[], *g_charges_label; extern unsigned char g_desc_msg_active, g_item_charges[]; extern void *g_desc_bar_save; /* void * as in the module's other files (was int) */
extern void gfx_put_block(int, int, int, int, int), res_string_get(char *, int); extern char *str_int_to_dec(int), *str_long_to_dec(int);
#undef g_container_types
#pragma pack()
#include "world.h"
  extern unsigned short g_encumbrance_limits[][5];
#define text_draw_centred ((void (*)(int, int, int, void *, int))text_draw_centred) /* STANDIN: cast view that reproduces the original declaration of the object */
 extern void gfx_draw_res(int, int, int, int, int);  extern void *str_int_to_dec(int); 
#undef text_draw_centred
#define gfx_draw_res_remap ((void (*)(int, int, int, int, int, unsigned char *))gfx_draw_res_remap) /* STANDIN: cast view that reproduces the original declaration of the object */
extern void text_draw_centred(int, int, int, char *, int);
extern int g_panel_y, g_res_base_portraits;  extern unsigned char g_status_tint_0_2[];
#undef gfx_draw_res_remap
extern void gfx_page_show_with_item(int, short, unsigned char); extern int g_pending_story_event, g_draw_page;
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;
#include <stdio.h>
#include <string.h>
extern char g_text_buf[]; extern int g_panel_y; extern unsigned char g_desc_msg_active; extern unsigned short g_xp_table[][20];
extern void res_string_get(char *, int), text_draw_centred(int, int, int, char *, int), text_draw_at(int, int, char *, int);
extern void gfx_remap_picture(char *, int), text_draw_right(int, int, char *, int), text_set_colour(char *), text_draw_string(char *, int);
extern char *str_int_to_dec(int), *str_long_to_dec(int); extern int *res_get(int, int), text_width(char *, int);
#include "world.h"
#include "records.h"
#define g_container_types ((struct container_type *)&g_container_types) /* STANDIN: cast view that reproduces the original declaration of the object */
extern struct open_container g_open_container[];
#undef g_container_types
#include "world.h"
#define g_open_container ((signed char *)g_open_container) /* STANDIN: cast view that reproduces the original declaration of the object */
#define res_get ((unsigned char *(*)(int, int))res_get) /* STANDIN: cast view that reproduces the original declaration of the object */
struct panel_y_view { int value; };
#define g_panel_y (((struct panel_y_view *)((char *)&g_desc_bar_save + 4))->value) /* STANDIN: g_panel_y read through its neighbour g_desc_bar_save's address (same address and bytes): a record access is no -oa memory node */ /* STANDIN: g_res_base_item_icons declared as an array - under -oa its scalar is a zero-savings memory node; read as element 0 it is none */
#undef g_open_container
#undef res_get
#undef g_panel_y
#define g_open_container ((unsigned char *)g_open_container) /* STANDIN: cast view that reproduces the original declaration of the object */
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;
extern void *res_get(int, int); extern void gfx_set_draw_page(unsigned char), gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int);
extern unsigned char g_held_item_flag; extern short g_held_item; extern int g_draw_page, g_pending_story_event;
#undef g_open_container
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;
extern int g_draw_page, g_pending_story_event; extern short g_held_item; extern unsigned char g_held_item_flag;
#include "records.h"
#define g_open_container ((unsigned char *)g_open_container) /* STANDIN: cast view that reproduces the original declaration of the object */
#undef g_open_container
#include "world.h"
#include "chars.h"
extern int g_member_sheet_mode[];
extern void gfx_page_show_with_item(int, short, unsigned char); extern int g_pending_story_event, g_draw_page;
extern void gfx_get_block(void *, int, int, int, int), gfx_page_show_with_item(int, short, unsigned char);
extern int g_draw_page, g_panel_y, g_pending_story_event; extern void *g_desc_bar_save; extern short g_held_item; extern unsigned char g_held_item_flag, g_ui_screen[]; /* STANDIN: g_ui_screen declared as an array - under -oa its scalar is a zero-savings memory node that puts t6 ahead of t11 in their tie; the element is none */
#include "world.h"
#include "records.h"
#define g_container_types ((struct container_type *)&g_container_types) /* STANDIN: cast view that reproduces the original declaration of the object */
#undef g_container_types
#include <stdio.h>
#include <string.h>
#include "records.h"
extern void res_string_get(char *, int);
extern char g_text_buf[];
extern void gfx_page_show_with_item(int, short, unsigned char); extern int g_pending_story_event, g_draw_page;
#include "world.h"
#include "records.h"
extern void gfx_page_show_with_item(int, short, unsigned char);
extern int g_pending_story_event;
#include "records.h"
extern int g_member_sheet_mode[];
#include "world.h"
#include "records.h"
#define g_container_types ((struct container_type *)&g_container_types) /* STANDIN: cast view that reproduces the original declaration of the object */
extern struct open_container g_open_container[];
extern int g_member_sheet_mode[];
#undef g_container_types
 extern int g_member_sheet_mode[];
#include "chars.h"
#include "chars.h"
#include "world.h"
#pragma pack(1)
#pragma pack()
struct doll_hotspot { int slot, mask, x0, y0, x1, y1; };
extern struct doll_hotspot *g_doll_hotspots; extern int g_member_sheet_mode[]; extern short g_held_item;
#pragma pack()
#include "world.h"
#define g_open_container ((unsigned char (*)[4])g_open_container) /* STANDIN: cast view that reproduces the original declaration of the object */
extern void gfx_page_copy_region(int, int, int, int, int), eng_mem_free(void *), ui_click_flush(void); extern void gfx_set_draw_page(unsigned char);
extern int g_draw_page; extern unsigned char g_spellpanel_open, g_spellpanel_open_1;
extern int g_member_sheet_mode[];
extern short g_mouse_col;
#undef g_open_container
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;
extern void res_string_get(char *, int);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int);
extern void text_draw_centred(int, int, int, char *, int);
extern char *str_int_to_dec(int);
extern int g_panel_y, g_member_sheet_mode[]; extern unsigned char g_desc_msg_active;
extern char g_text_buf[]; extern int g_res_base_hud;
#include "records.h"
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;
extern void res_string_get(char *, int);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int);
extern void text_draw_centred(int, int, int, char *, int);
extern char *str_int_to_dec(int);
extern int g_panel_y, g_member_sheet_mode[]; extern unsigned char g_desc_msg_active;
#include "records.h"
extern char g_text_buf[];
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_pending_story_event, g_draw_page;
extern void res_string_get(char *, int);
extern void text_draw_at(int, int, char *, int), text_draw_right(int, int, char *, int);
extern void text_draw_centred(int, int, int, char *, int);
extern char *str_int_to_dec(int);
extern int g_panel_y, g_member_sheet_mode[]; extern unsigned char g_desc_msg_active;
extern char g_text_buf[]; extern int g_res_base_hud;
#include "records.h"
#define g_open_container ((signed char *)g_open_container) /* STANDIN: cast view that reproduces the original declaration of the object */
extern int g_panel_y; extern char g_doll_hotspots_small[], g_doll_hotspots_medium[];
extern struct doll_hotspot *g_doll_hotspots; extern void *g_desc_bar_save;
#undef g_open_container
extern int mouse_poll_buttons(void); extern void gfx_set_draw_page(unsigned char), gfx_page_copy_region(int, int, int, int, int), cursor_set_held_item(short, unsigned char);
extern short g_mouse_col; extern int g_item_type_count, g_draw_page;
extern unsigned g_desc_msg_until; extern unsigned char g_desc_msg_active, g_ui_screen[], g_held_item_flag; /* STANDIN: g_ui_screen as an array, as inventory_enter declares it (one declaration for the module) */ extern short g_held_item; extern int g_party_x, g_party_y;
/* @fragment CODE2:m1eee0:3 */

/* Initialised data of the module. */
/* Text pieces of the item description and the scribe messages. */
char *g_charges_label = "; CHARGES: ";
char *g_scribe_not_understood = "you do not understand this spell to scribe it.";
char *g_spell_scribed = " SPELL SCRIBED.";
char *g_spell_already_known = "that spell is already in your spell book.";
unsigned g_desc_msg_until = 0;
unsigned char g_desc_msg_active = 0;
unsigned char g_pad_00056dad[1] = { 0x2c };   /* STANDIN: one filler byte before the next name (alignment in the original: compiler buffer contents) */
short g_detect_magic_count[1] = { 0 };
/* Paper-doll hot spots, 10 records of struct doll_hotspot (ints: equipment slot, click mask, x0, y0, x1, y1) per race size. */
char g_doll_hotspots_medium[240] = {
    0x11, 0, 0, 0, 1, 0, 0, 0, -0x80, 0, 0, 0, 0x1e, 0, 0, 0,
    -0x67, 0, 0, 0, 0x31, 0, 0, 0, 0x12, 0, 0, 0, 1, 0, 0, 0,
    -0x66, 0, 0, 0, 0x22, 0, 0, 0, -0x56, 0, 0, 0, 0x2c, 0, 0, 0,
    0x10, 0, 0, 0, 1, 0, 0, 0, -0x66, 0, 0, 0, 0x1b, 0, 0, 0,
    0x23, 1, 0, 0, 0x34, 0, 0, 0, 0x13, 0, 0, 0, 1, 0, 0, 0,
    -0x7e, 0, 0, 0, 0x11, 0, 0, 0, -0x5d, 0, 0, 0, 0x1f, 0, 0, 0,
    0x14, 0, 0, 0, 1, 0, 0, 0, -0x4e, 0, 0, 0, 0x10, 0, 0, 0,
    -0x3d, 0, 0, 0, 0x1b, 0, 0, 0, 0x14, 0, 0, 0, 1, 0, 0, 0,
    -0x4e, 0, 0, 0, 0x34, 0, 0, 0, -0x3d, 0, 0, 0, 0x3f, 0, 0, 0,
    0xc, 0, 0, 0, 1, 0, 0, 0, -8, 0, 0, 0, 3, 0, 0, 0,
    0x17, 1, 0, 0, 0x12, 0, 0, 0, 0xd, 0, 0, 0, 1, 0, 0, 0,
    -8, 0, 0, 0, 0x3d, 0, 0, 0, 0x17, 1, 0, 0, 0x4c, 0, 0, 0,
    0xe, 0, 0, 0, 1, 0, 0, 0, 0x6e, 0, 0, 0, 3, 0, 0, 0,
    0x23, 1, 0, 0, 0x1a, 0, 0, 0, 0xf, 0, 0, 0, 1, 0, 0, 0,
    0x6e, 0, 0, 0, 0x35, 0, 0, 0, 0x23, 1, 0, 0, 0x4c
};
char g_doll_hotspots_small[240] = {
    0x11, 0, 0, 0, 1, 0, 0, 0, -0x6e, 0, 0, 0, 0x1e, 0, 0, 0,
    -0x55, 0, 0, 0, 0x31, 0, 0, 0, 0x12, 0, 0, 0, 1, 0, 0, 0,
    -0x54, 0, 0, 0, 0x22, 0, 0, 0, -0x44, 0, 0, 0, 0x2c, 0, 0, 0,
    0x10, 0, 0, 0, 1, 0, 0, 0, -0x54, 0, 0, 0, 0x1b, 0, 0, 0,
    0x23, 1, 0, 0, 0x34, 0, 0, 0, 0x13, 0, 0, 0, 1, 0, 0, 0,
    -0x6c, 0, 0, 0, 0x11, 0, 0, 0, -0x4b, 0, 0, 0, 0x1f, 0, 0, 0,
    0x14, 0, 0, 0, 1, 0, 0, 0, -0x3c, 0, 0, 0, 0x10, 0, 0, 0,
    -0x2b, 0, 0, 0, 0x1b, 0, 0, 0, 0x14, 0, 0, 0, 1, 0, 0, 0,
    -0x3c, 0, 0, 0, 0x34, 0, 0, 0, -0x2b, 0, 0, 0, 0x3f, 0, 0, 0,
    0xc, 0, 0, 0, 1, 0, 0, 0, -8, 0, 0, 0, 3, 0, 0, 0,
    0x17, 1, 0, 0, 0x12, 0, 0, 0, 0xd, 0, 0, 0, 1, 0, 0, 0,
    -8, 0, 0, 0, 0x3d, 0, 0, 0, 0x17, 1, 0, 0, 0x4c, 0, 0, 0,
    0xe, 0, 0, 0, 1, 0, 0, 0, -0x80, 0, 0, 0, 3, 0, 0, 0,
    0x23, 1, 0, 0, 0x1a, 0, 0, 0, 0xf, 0, 0, 0, 1, 0, 0, 0,
    -0x80, 0, 0, 0, 0x35, 0, 0, 0, 0x23, 1, 0, 0, 0x4c
};
/* Per member: 1 when the panel shows the character sheet, 0 for the pack grid (the four ints are one array). */
int g_member_sheet_mode[1] = { 0 };
int g_member_sheet_mode_1 = 0;   /* type from another module's declaration */
int g_member_sheet_mode_2 = 0;   /* type from another module's declaration */
int g_member_sheet_mode_3 = 0;   /* type from another module's declaration */
/* Per member: the open container window of the off hand (kind, type, state, item), all -1 when closed. */
struct open_container g_open_container[4] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
/* Dexterity armour class adjustments (indexed from 1), followed by the slot lists of the containers (shorts; g_container_types points into it). */
signed char g_dex_adj_and_slot_store[896] = {
    5, 5, 4, 3, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, -1, -2,
    -3, -4, -4, 0, 0x47, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, 0x46, 0, -1, -1, -1, -1, -1, -1, 0x45, 0, -1, -1,
    -1, -1, -1, -1, 0x46, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x5d, 0, -1, -1,
    -0x4b, 0, -0x4a, 0, -0x36, 0, -0x21, 0, -1, -1, -1, -1, 0x3c, 0, 0x3f, 0,
    0x41, 0, 0x41, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x2f, 0, 0x2f, 0,
    0x2f, 0, 0x2f, 0, 3, 0, 0x3f, 0, 0x3c, 0, 0x41, 0, 0x3f, 0, 0x3f, 0,
    0x3f, 0, 0x41, 0, -1, -1, -1, -1, -1, -1, -1, -1, 0xe, 0, 0x28, 0,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x5d, 0, 10, 0,
    0x12, 1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x42, 0, 0x3d, 0,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -0x2b, 0, -0x2a, 0,
    -0x29, 0, 0x5d, 0, -1, -1, -1, -1, -1, -1, -1, -1, 0x3c, 0, 0x3c, 0,
    0x1b, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x7c, 0, 0x44, 0,
    0x3e, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x5d, 0, 0x2b, 0,
    -0x24, 0, -0x3c, 0, 0x1d, 1, -1, -1, -1, -1, -1, -1, 0x1b, 0, 0x3f, 0,
    0x3f, 0, -0x24, 0, 0x3c, 0, 0x1a, 0, 0x2f, 0, 0x2f, 0, 0x42, 0, -0x27, 0,
    -0x20, 0, -0x25, 0, -1, -1, -1, -1, -1, -1, -1, -1, -0x3b, 0, 0x3f, 0,
    0x3c, 0, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x44, 0, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x56, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0,
    0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, 0x3a, 0, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -0x37, 0, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -0x2e, 0, -0x35, 0, -0x33, 0, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x58, 0, 0x58, 0, 0x58, 0, 0x58, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0, 0x39, 0,
    -0x5c, 0, -0x5c, 0, -0x5c, 0, -0x5c, 0, -0x5c, 0, -0x5c, 0, -0x5c, 0, -0x5c
};
/* Container types: capacity, slots per column, weight limit (half pounds, 0x7f none), first y, kind, slot list, identified mask. */
struct container_type g_container_types[62] = {
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 20, 0,
    8, 4, 0x1e, 5, 1, (char *)&g_dex_adj_and_slot_store + 92, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 188, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 396, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 524, 0,
    6, 3, 0x7f, 0xe, 5, (char *)&g_dex_adj_and_slot_store + 620, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 656, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 536, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 672, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 204, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 28, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 688, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 220, 0,
    6, 3, 0x7f, 0xe, 5, (char *)&g_dex_adj_and_slot_store + 632, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 236, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 36, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 252, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 44, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 268, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 412, 0,
    8, 4, 0xff, 5, 1, (char *)&g_dex_adj_and_slot_store + 880, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 284, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 300, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 316, 0,
    6, 3, 0x7f, 0xe, 5, (char *)&g_dex_adj_and_slot_store + 644, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 704, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 332, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 52, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 548, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 720, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 348, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 364, 0,
    8, 4, 0x1e, 5, 1, (char *)&g_dex_adj_and_slot_store + 108, 0,
    8, 4, 0x64, 5, 2, (char *)&g_dex_adj_and_slot_store + 380, 0,
    8, 4, 0x1e, 5, 1, (char *)&g_dex_adj_and_slot_store + 124, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 428, 0,
    8, 4, 0x1e, 5, 1, (char *)&g_dex_adj_and_slot_store + 140, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 736, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 60, 0,
    8, 4, 0x1e, 5, 1, (char *)&g_dex_adj_and_slot_store + 156, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 752, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 768, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 68, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 444, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 460, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 560, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 572, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 784, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 476, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 800, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 76, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 492, 0,
    8, 4, 0x1e, 5, 1, (char *)&g_dex_adj_and_slot_store + 172, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 816, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 584, 0,
    8, 4, 0x7f, 5, 3, (char *)&g_dex_adj_and_slot_store + 508, 0,
    4, 2, 8, 0xe, 0, (char *)&g_dex_adj_and_slot_store + 84, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 596, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 832, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 848, 0,
    6, 3, 0x7f, 0xe, 4, (char *)&g_dex_adj_and_slot_store + 608, 0,
    8, 4, 0x7f, 5, 6, (char *)&g_dex_adj_and_slot_store + 864
};
char g_text_buf[177] = { 0 };
unsigned char g_sprite_colour_a = 0;   /* type from another module's declaration */
unsigned char g_sprite_colour_gap[3] = { 0, 0, 0 };   /* no name in the sources */
unsigned char g_sprite_colour_b = 0;   /* type from another module's declaration */
unsigned char g_sprite_colour_tail[74] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
unsigned char g_automap_text_buf[1790] = { 0 };   /* only other modules name it: bytes */
unsigned char g_xp_table_head[2] = { 0 };   /* only other modules name it: bytes */
/* Experience points in thousands needed per level for each of six class tables. */
unsigned short g_xp_table[6][20] = {
    0, 2, 4, 8, 0x10, 0x20, 0x40, 0x7d, 0xfa, 0x1f4, 0x2ee, 0x3e8, 0x4e2, 0x5dc, 0x6d6, 0x7d0,
    0x8ca, 0x9c4, 0xabe, 0xbb8, 0, 2, 4, 9, 0x12, 0x24, 0x4b, 0x96, 0x12c, 0x258, 0x384, 0x4b0,
    0x5dc, 0x708, 0x834, 0x960, 0xa8c, 0xbb8, 0xce4, 0xe10, 0, 2, 4, 9, 0x12, 0x24, 0x4b, 0x96,
    0x12c, 0x258, 0x384, 0x4b0, 0x5dc, 0x708, 0x834, 0x960, 0xa8c, 0xbb8, 0xce4, 0xe10, 0, 1, 3, 6,
    0xd, 0x1b, 0x37, 0x6e, 0xe1, 0x1c2, 0x2a3, 0x384, 0x465, 0x546, 0x627, 0x708, 0x7e9, 0x807, 0x9ab, 0xa8c,
    0, 2, 5, 10, 0x14, 0x28, 0x3c, 0x5a, 0x87, 0xfa, 0x177, 0x2ee, 0x465, 0x5dc, 0x753, 0x8ca,
    0xa41, 0xbb8, 0xd2f, 0xea6, 0, 1, 2, 5, 10, 0x14, 0x28, 0x46, 0x6e, 0xa0, 0xdc, 0x1b8,
    0x294, 0x370, 0x44c, 0x528, 0x604, 0x6e0, 0x7bc, 0x898
};
/* Encumbrance limits (pounds) per strength row (strength 3 upwards, 18 split by percentile): the five bands. */
unsigned short g_encumbrance_limits[22][5] = {
    1, 2, 3, 4, 6, 5, 6, 7, 9, 10, 10, 0xd, 0x10, 0x13, 0x19, 10,
    0xd, 0x10, 0x13, 0x19, 0x14, 0x1d, 0x26, 0x2e, 0x37, 0x14, 0x1d, 0x26, 0x2e, 0x37, 0x23, 0x32,
    0x41, 0x50, 0x5a, 0x23, 0x32, 0x41, 0x50, 0x5a, 0x28, 0x3a, 0x4c, 0x60, 0x6e, 0x28, 0x3a, 0x4c,
    0x60, 0x6e, 0x2d, 0x45, 0x5d, 0x75, 0x8c, 0x2d, 0x45, 0x5d, 0x75, 0x8c, 0x37, 0x55, 0x73, 0x91,
    0xaa, 0x37, 0x55, 0x73, 0x91, 0xaa, 0x46, 0x64, 0x82, 0xa0, 0xc3, 0x55, 0x79, 0x9d, 0xc1, 0xdc,
    0x6e, 0x95, 0xbc, 0xe3, 0xff, 0x87, 0xae, 0xd5, 0xfc, 0x118, 0xa0, 0xc7, 0xee, 0x115, 0x131, 0xb9,
    0xe0, 0x107, 0x12e, 0x14a, 0xeb, 0x112, 0x139, 0x160, 0x17c, 0x14f, 0x176, 0x19d, 0x1c4, 0x1e0
};
void *g_desc_bar_save = 0;
int g_panel_y = 0;
int g_panel_selected = -1;
