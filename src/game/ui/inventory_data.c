/* @modular CODE2 */
#include "p32.h"   /* lane 5.U: the slot declarations below (P32) */
/* @fragment CODE2:m1eee0:1 */
/* Uninitialised data of this module. */
P32S(doll_hotspot) g_doll_hotspots;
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
#include "c2text.h"
#include "c2world.h"
#include "c2res.h"
#include "keys.h"
#include "spells.h"
#pragma pack(1)
#pragma pack()
#include "records.h"
#include "world.h"
#include "chars.h"
#include "world.h"
#include "world.h"
#include "world.h"
#include "world.h"
extern void gfx_draw_res(int, int, int, int, int);
#include "world.h"
#include "world.h"
#include "chars.h"
#include "chars.h"
#include "world.h"
extern void gfx_draw_res(int, int, int, int, int);
#include <string.h>
#include <stdlib.h>
#include "world.h"
  extern P32T(char) g_charges_label; extern unsigned char g_desc_msg_active; extern P32T(void) g_desc_bar_save; /* void * as in the module's other files (was int) */
extern char *str_long_to_dec(int);
#pragma pack()
#include "world.h"
 extern void gfx_draw_res(int, int, int, int, int);  
extern int g_panel_y;
 extern int g_draw_page;
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_draw_page;
#include <stdio.h>
#include <string.h>
 extern int g_panel_y; extern unsigned char g_desc_msg_active; 
extern char *str_long_to_dec(int); 
#include "world.h"
#include "records.h"
#include "world.h"
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_draw_page;
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int);
extern int g_draw_page;
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_draw_page;
extern int g_draw_page;
#include "records.h"
#include "world.h"
#include "chars.h"
 extern int g_draw_page;
extern int g_draw_page, g_panel_y; extern P32T(void) g_desc_bar_save;
#include "world.h"
#include "records.h"
#include <stdio.h>
#include <string.h>
#include "records.h"
 extern int g_draw_page;
#include "world.h"
#include "records.h"
#include "records.h"
#include "world.h"
#include "records.h"
#include "chars.h"
#include "chars.h"
#include "world.h"
#pragma pack(1)
#pragma pack()
#pragma pack()
#include "world.h"
extern void gfx_page_copy_region(int, int, int, int, int), ui_click_flush(void);
extern int g_draw_page;
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_draw_page;

extern int g_panel_y; extern unsigned char g_desc_msg_active;
#include "records.h"
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_draw_page;

extern int g_panel_y; extern unsigned char g_desc_msg_active;
#include "records.h"
extern void gfx_page_copy_region_with_item(int, short, unsigned char, int, int, int, int); extern int g_draw_page;

extern int g_panel_y; extern unsigned char g_desc_msg_active;
#include "records.h"
extern int g_panel_y; 
extern P32T(void) g_desc_bar_save;
extern int mouse_poll_buttons(void); extern void gfx_page_copy_region(int, int, int, int, int), cursor_set_held_item(short, unsigned char);
 extern int g_draw_page;
extern unsigned g_desc_msg_until; extern unsigned char g_desc_msg_active;
/* @fragment CODE2:m1eee0:3 */

/* Initialised data of the module. */
/* Text pieces of the item description and the scribe messages. */
P32T(char) g_charges_label = P32_INIT("; CHARGES: ");
P32T(char) g_scribe_not_understood = P32_INIT("you do not understand this spell to scribe it.");
P32T(char) g_spell_scribed = P32_INIT(" SPELL SCRIBED.");
P32T(char) g_spell_already_known = P32_INIT("that spell is already in your spell book.");
unsigned g_desc_msg_until = 0;
unsigned char g_desc_msg_active = 0;
short g_detect_magic_count = 0;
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
/* Per member: the open container window of the off hand (kind, type, state, item), all -1 when closed. */
struct open_container g_open_container[4] = { -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1 };
/* Dexterity armour class adjustments (indexed from 1: 18 entries and two unused bytes), and behind them the slot lists
   of the containers: the item type each slot accepts (-1 any; g_container_types points at each type's list).  One
   object as in the original: SLOT_LIST(n) is the list that starts at slot n of the store. */
struct dex_adj_and_slots g_dex_adj_and_slot_store = {
    { 5, 5, 4, 3, 2, 1, 0, 0, 0, 0, 0, 0, 0, 0, -1, -2, -3, -4, -4, 0 },
    {
        0x47, -1, -1, -1, -1, -1, -1, -1, 0x46, -1, -1, -1, 0x45, -1, -1, -1,
        0x46, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
        -1, -1, -1, -1, 0x5d, -1, 0xb5, 0xb6, 0xca, 0xdf, -1, -1, 0x3c, 0x3f, 0x41, 0x41,
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
        -1, -1, -1, -1, 0x2f, 0x2f, 0x2f, 0x2f, 3, 0x3f, 0x3c, 0x41, 0x3f, 0x3f, 0x3f, 0x41,
        -1, -1, -1, -1, 0xe, 0x28, -1, -1, -1, -1, -1, -1, 0x5d, 0xa, 0x112, -1,
        -1, -1, -1, -1, 0x42, 0x3d, -1, -1, -1, -1, -1, -1, 0xd5, 0xd6, 0xd7, 0x5d,
        -1, -1, -1, -1, 0x3c, 0x3c, 0x1b, -1, -1, -1, -1, -1, 0x7c, 0x44, 0x3e, -1,
        -1, -1, -1, -1, 0x5d, 0x2b, 0xdc, 0xc4, 0x11d, -1, -1, -1, 0x1b, 0x3f, 0x3f, 0xdc,
        0x3c, 0x1a, 0x2f, 0x2f, 0x42, 0xd9, 0xe0, 0xdb, -1, -1, -1, -1, 0xc5, 0x3f, 0x3c, -1,
        -1, -1, -1, -1, 0x44, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
        -1, -1, -1, -1, 0x3a, 0x3a, 0x3a, 0x56, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a,
        0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a,
        0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a,
        0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, 0x3a, -1, -1, -1, -1,
        -1, -1, 0xc9, -1, -1, -1, -1, -1, 0xd2, 0xcb, 0xcd, -1, -1, -1, -1, -1,
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1,
        -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, -1, 0x39, 0x39,
        0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x58, 0x58, 0x58, 0x58, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39,
        0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39,
        0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39,
        0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39,
        0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39,
        0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0x39, 0xa4, 0xa4,
        0xa4, 0xa4, 0xa4, 0xa4, 0xa4, 0xa4
    }
};
#define SLOT_LIST(n) (&g_dex_adj_and_slot_store.slots[n])
/* Container types: capacity, slots per column, weight limit (half pounds, 0x7f none), first y, kind, slot list, identified mask. */
struct container_type g_container_types[62] = {
    4, 2, 8, 0xe, 0, P32_INIT(SLOT_LIST(0)), 0,
    8, 4, 0x1e, 5, 1, P32_INIT(SLOT_LIST(36)), 0,
    8, 4, 0x64, 5, 2, P32_INIT(SLOT_LIST(84)), 0,
    8, 4, 0x7f, 5, 3, P32_INIT(SLOT_LIST(188)), 0,
    6, 3, 0x7f, 0xe, 4, P32_INIT(SLOT_LIST(252)), 0,
    6, 3, 0x7f, 0xe, 5, P32_INIT(SLOT_LIST(300)), 0,
    8, 4, 0x7f, 5, 6, P32_INIT(SLOT_LIST(318)), 0,
    6, 3, 0x7f, 0xe, 4, P32_INIT(SLOT_LIST(258)), 0,
    8, 4, 0x7f, 5, 6, P32_INIT(SLOT_LIST(326)), 0,
    8, 4, 0x64, 5, 2, P32_INIT(SLOT_LIST(92)), 0,
    4, 2, 8, 0xe, 0, P32_INIT(SLOT_LIST(4)), 0,
    8, 4, 0x7f, 5, 6, P32_INIT(SLOT_LIST(334)), 0,
    8, 4, 0x64, 5, 2, P32_INIT(SLOT_LIST(100)), 0,
    6, 3, 0x7f, 0xe, 5, P32_INIT(SLOT_LIST(306)), 0,
    8, 4, 0x64, 5, 2, P32_INIT(SLOT_LIST(108)), 0,
    4, 2, 8, 0xe, 0, P32_INIT(SLOT_LIST(8)), 0,
    8, 4, 0x64, 5, 2, P32_INIT(SLOT_LIST(116)), 0,
    4, 2, 8, 0xe, 0, P32_INIT(SLOT_LIST(12)), 0,
    8, 4, 0x64, 5, 2, P32_INIT(SLOT_LIST(124)), 0,
    8, 4, 0x7f, 5, 3, P32_INIT(SLOT_LIST(196)), 0,
    8, 4, 0xff, 5, 1, P32_INIT(SLOT_LIST(430)), 0,
    8, 4, 0x64, 5, 2, P32_INIT(SLOT_LIST(132)), 0,
    8, 4, 0x64, 5, 2, P32_INIT(SLOT_LIST(140)), 0,
    8, 4, 0x64, 5, 2, P32_INIT(SLOT_LIST(148)), 0,
    6, 3, 0x7f, 0xe, 5, P32_INIT(SLOT_LIST(312)), 0,
    8, 4, 0x7f, 5, 6, P32_INIT(SLOT_LIST(342)), 0,
    8, 4, 0x64, 5, 2, P32_INIT(SLOT_LIST(156)), 0,
    4, 2, 8, 0xe, 0, P32_INIT(SLOT_LIST(16)), 0,
    6, 3, 0x7f, 0xe, 4, P32_INIT(SLOT_LIST(264)), 0,
    8, 4, 0x7f, 5, 6, P32_INIT(SLOT_LIST(350)), 0,
    8, 4, 0x64, 5, 2, P32_INIT(SLOT_LIST(164)), 0,
    8, 4, 0x64, 5, 2, P32_INIT(SLOT_LIST(172)), 0,
    8, 4, 0x1e, 5, 1, P32_INIT(SLOT_LIST(44)), 0,
    8, 4, 0x64, 5, 2, P32_INIT(SLOT_LIST(180)), 0,
    8, 4, 0x1e, 5, 1, P32_INIT(SLOT_LIST(52)), 0,
    8, 4, 0x7f, 5, 3, P32_INIT(SLOT_LIST(204)), 0,
    8, 4, 0x1e, 5, 1, P32_INIT(SLOT_LIST(60)), 0,
    8, 4, 0x7f, 5, 6, P32_INIT(SLOT_LIST(358)), 0,
    4, 2, 8, 0xe, 0, P32_INIT(SLOT_LIST(20)), 0,
    8, 4, 0x1e, 5, 1, P32_INIT(SLOT_LIST(68)), 0,
    8, 4, 0x7f, 5, 6, P32_INIT(SLOT_LIST(366)), 0,
    8, 4, 0x7f, 5, 6, P32_INIT(SLOT_LIST(374)), 0,
    4, 2, 8, 0xe, 0, P32_INIT(SLOT_LIST(24)), 0,
    8, 4, 0x7f, 5, 3, P32_INIT(SLOT_LIST(212)), 0,
    8, 4, 0x7f, 5, 3, P32_INIT(SLOT_LIST(220)), 0,
    6, 3, 0x7f, 0xe, 4, P32_INIT(SLOT_LIST(270)), 0,
    6, 3, 0x7f, 0xe, 4, P32_INIT(SLOT_LIST(276)), 0,
    8, 4, 0x7f, 5, 6, P32_INIT(SLOT_LIST(382)), 0,
    8, 4, 0x7f, 5, 3, P32_INIT(SLOT_LIST(228)), 0,
    8, 4, 0x7f, 5, 6, P32_INIT(SLOT_LIST(390)), 0,
    4, 2, 8, 0xe, 0, P32_INIT(SLOT_LIST(28)), 0,
    8, 4, 0x7f, 5, 3, P32_INIT(SLOT_LIST(236)), 0,
    8, 4, 0x1e, 5, 1, P32_INIT(SLOT_LIST(76)), 0,
    8, 4, 0x7f, 5, 6, P32_INIT(SLOT_LIST(398)), 0,
    6, 3, 0x7f, 0xe, 4, P32_INIT(SLOT_LIST(282)), 0,
    8, 4, 0x7f, 5, 3, P32_INIT(SLOT_LIST(244)), 0,
    4, 2, 8, 0xe, 0, P32_INIT(SLOT_LIST(32)), 0,
    6, 3, 0x7f, 0xe, 4, P32_INIT(SLOT_LIST(288)), 0,
    8, 4, 0x7f, 5, 6, P32_INIT(SLOT_LIST(406)), 0,
    8, 4, 0x7f, 5, 6, P32_INIT(SLOT_LIST(414)), 0,
    6, 3, 0x7f, 0xe, 4, P32_INIT(SLOT_LIST(294)), 0,
    8, 4, 0x7f, 5, 6, P32_INIT(SLOT_LIST(422))
};
char g_text_buf[177] = { 0 };
unsigned char g_sprite_colour_a = 0;   /* type from another module's declaration */
unsigned char g_sprite_colour_gap[3] = { 0, 0, 0 };   /* no name in the sources */
unsigned char g_sprite_colour_b = 0;   /* type from another module's declaration */
unsigned char g_sprite_colour_tail[74] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
char g_automap_text_buf[1790] = { 0 };   /* only the automap names it (c2amap.h) */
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
P32T(void) g_desc_bar_save = P32_INIT(0);
int g_panel_y = 0;
int g_panel_selected = -1;
