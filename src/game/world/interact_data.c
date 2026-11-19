/* @fragment CODE2:m307e8:1 */
#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
#include "records.h"
short g_move_intent_b;
short g_move_intent_a;
int g_res_base_textures;
int g_monster_type_count;
int g_missile_type_count;
int g_res_base_view_pics;
int g_item_type_count;
int g_res_base_portraits;
int g_fixture_type_count;
char *g_res_base_hud;
int g_res_base_item_icons[1];
int g_snd_base_combat;
char *g_snd_base_ui;
int g_res_base_dialogue;
int g_snd_base_script;
char *g_shade_table;
int g_snd_base_monster;
int g_snd_base_world;
struct level_header g_level_header;
int g_snd_base_dialogue;
int g_ray_aux_offset;
int g_view_scale;
int g_ray_step_c;
int g_ray_step_b;
int g_ray_step_a;
int g_view_sin;
int g_view_cos;
int g_ray_origin_x;
int g_ray_y;
int g_ray_origin_y;
int g_ray_x;
int g_ray_column_base;
int g_view_param_a;
unsigned char *g_fixture_types;
struct IT *g_item_types;
unsigned char g_party_y[4];
unsigned char g_party_x[4];
struct placed_object g_missiles[150];
int g_ray_aux_y;
int g_ray_aux_x;
struct placed_object g_fixtures[450];   /* doors and fixtures; 0x7223a ... 0x7224c are members of record 0 (docs/TYPES.md) */
void *g_missile_types;
char *g_monster_types;
int g_msgline_saved_rect;
int g_unused_72228;   /* no code references it */
int g_text_fd;
int g_ray_max_depth;
/* BSS end */
/* @modular CODE2 */
#include "codes.h"
#include "c2amap.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2inv.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
extern unsigned char g_party_y[4];
extern unsigned char g_party_x[4];
#include "story.h"
#include "world.h"
#define g_party_x (*(short *)((char *)&g_party_x)) /* STANDIN: the first bytes of the object */
#define g_party_y (*(short *)((char *)&g_party_y)) /* STANDIN: the first bytes of the object */
extern unsigned char g_opt_step_movement; extern int g_party_facing;  extern char *g_msg_stepping_on, *g_msg_stepping_off;
#include <stdlib.h>
#include "world.h"
extern short g_door_sound_table[]; extern unsigned short g_level_map[]; extern int g_snd_base_world;
#include "world.h"
#include "dice.h"
extern short g_held_item, g_lock_wall_types[]; extern int g_pending_story_event, g_snd_base_world;
#include "world.h"
extern unsigned short g_switch_hit_table; extern unsigned char g_switch_hit_v0, g_switch_hit_v1, g_switch_hit_u0, g_switch_hit_u1; extern short g_switch_sound_table, g_switch_sound_table_e0; extern unsigned short g_level_map[]; extern int g_snd_base_world;
#include "world.h"
#include "records.h"
#pragma pack(1)
#pragma pack()
extern unsigned char g_spellpanel_open[];
struct inventory_messages { char *inventory_full; char *you_pick_up; }; extern struct inventory_messages g_msg_inventory_full; /* STANDIN: the message pointer as a record member - only reproduces the original register allocation (removes its -oa memory node) */
#pragma pack()
#include "records.h"
#include "world.h"
#include "world.h"
struct floor_item_rec { char pad[0xe]; short item_type; char pad2[4]; unsigned short low_bits : 10, identified : 1, rest : 5; };
extern struct floor_item_rec g_floor_items[]; extern short g_held_item; extern int g_pending_story_event;
#include "world.h"
#include "world.h"
extern int g_party_facing; extern unsigned char g_opt_step_movement;
extern unsigned char g_ui_screen, g_text_buf[], g_held_item_flag, g_mouse_toggle_request; extern int g_draw_page; extern short g_held_item, g_cursor_busy;
extern char *g_snd_base_ui, *g_res_base_hud;
#include <string.h>
#include "world.h"
#define g_text_buf ((char *)g_text_buf)
extern unsigned short g_view_draw_list;
extern int g_draw_page, g_pending_story_event; extern unsigned short g_view_draw_count[], g_view_draw_list;
#undef g_text_buf
#include "world.h"
struct click_box { short x0, y0, x1, y1; };
extern struct click_box g_click_boxes[];
extern short g_held_item; extern unsigned char g_held_item_flag, g_spellpanel_open[], g_spellpanel_open_1;
#define CLICK_RING_SIZE 20
struct click_event { short x, y, flags; };
struct click_ring { unsigned char tail, head; struct click_event q[CLICK_RING_SIZE]; };
extern unsigned char g_ui_screen; extern struct click_ring g_click_queue;
#define ring_next(index) (((index) + 1) % CLICK_RING_SIZE) /* a macro, not a static function: in this one-file module the compiler would emit a static out of line; 10.0a C has no __inline */
extern unsigned char g_ui_screen; extern struct click_ring g_click_queue;
extern unsigned char g_ui_screen; extern struct click_ring g_click_queue;
/* @fragment CODE2:m307e8:3 */

#undef ring_next

/* Initialised data of the module. */
char *g_msg_stepping_on = "Stepping Mode On";
char *g_msg_stepping_off = "Stepping Mode Off";
struct inventory_messages g_msg_inventory_full = { "NOT ENOUGH SPACE IN INVENTORY.", "You pick up " };
unsigned char g_ui_screen = 0;
unsigned char g_spellpanel_open[1] = { 0 };
unsigned char g_spellpanel_open_1 = 0;
unsigned char g_pad_5d683[1] = { 0x6e };   /* STANDIN: alignment filler: bytes between two names of the original image (the compiler's buffer contents) */
/* Click boxes (x0, y0, x1, y1) in game screen coordinates; the index is the case number of interact_click; ends with -1. */
struct click_box g_click_boxes[22] = {
    4, 0x20, 0x103, 0x11f,
    0x114, 4, 0x133, 0x13,
    0x114, 0x15, 0x133, 0x23,
    0x114, 0x25, 0x133, 0x34,
    0x138, 4, 0x187, 0x33,
    0x114, 0x39, 0x133, 0x48,
    0x114, 0x4a, 0x133, 0x58,
    0x114, 0x5a, 0x133, 0x69,
    0x138, 0x39, 0x187, 0x68,
    0x114, 0xd7, 0x133, 0xe6,
    0x114, 0xe8, 0x133, 0xf6,
    0x114, 0xf8, 0x133, 0x107,
    0x138, 0xd7, 0x187, 0x106,
    0x114, 0x10c, 0x133, 0x11b,
    0x114, 0x11d, 0x133, 0x12b,
    0x114, 0x12d, 0x133, 0x13c,
    0x138, 0x10c, 0x187, 0x13b,
    0x138, 0x34, 0x187, 0x38,
    0x138, 0x107, 0x187, 0x10b,
    0x113, 0x8c, 0x121, 0xb3,
    0x124, 0x7e, 0x187, 0xc3,
    -1, -1, -1, -1
};
/* Wall switch hit table: 6-byte entries (texture id, then the hit rectangle), ended by 0xffff. */
unsigned short g_switch_hit_table = 0x64;
unsigned char g_switch_hit_u0 = 0x1c;
unsigned char g_switch_hit_v0 = 0x1a;
unsigned char g_switch_hit_u1 = 0x27;
unsigned char g_switch_hit_v1 = 0x25;
unsigned char g_switch_hit_table_rest[102] = { 0xd1, 0, 0x10, 0x2d, 0x1a, 0x45, 0xd7, 0, 0, 0x54, 8, 0x68, 0x42, 1, 0x1c, 0x1a, 0x27, 0x25, 0x49, 1, 0x1c, 0x1a, 0x27, 0x25, 0x4d, 1, 0x1c, 0x1b, 0x25, 0x26, 0x53, 1, 0x1c, 0x1a, 0x27, 0x25, 0x55, 1, 4, 0x28, 0x10, 0x3c, 0x57, 1, 0x1c, 0x14, 0x26, 0x51, 0x69, 1, 0x1c, 0x4b, 0x26, 0x5f, 0x6b, 1, 0x1c, 0x1a, 0x27, 0x25, 0x7e, 1, 5, 0x40, 0xf, 0x58, 0x80, 1, 0x1c, 0x1a, 0x27, 0x25, 0x89, 1, 0x1c, 0x1a, 0x27, 0x3a, 0x8e, 1, 0, 0x4e, 0xa, 0x67, 0xbd, 1, 0x1d, 0x1d, 0x27, 0x45, 0x40, 2, 0x10, 0x46, 0x1c, 0x55, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };   /* no name in the sources */
/* Door sound table: (wall type, sound) pairs, DOOR_SOUND_ENTRIES of them. */
short g_door_sound_table[68] = {
    0x195, 0xe, 0x20, 0xf, 0x9c, 0xf, 0x119, 0x10, 0x130, 0x10, 0x2e, 0x11, 0x3c, 0x11, 0xb5, 0x11,
    0xb7, 0x11, 0xeb, 0x11, 0xf0, 0x11, 0x1cc, 0x11, 0x122, 0x11, 0x193, 0x11, 0x1c2, 0x11, 0x1c4, 0x11,
    0x1c6, 0x11, 0x1c8, 0x11, 0x1ca, 0x11, 0x134, 0x12, 0x167, 0x12, 0x1a2, 0x12, 0x24, 0x13, 0x83, 0x13,
    0x87, 0x13, 0xcf, 0x13, 0x109, 0x13, 0x10b, 0x13, 0x13f, 0x13, 0x191, 0x13, 0xb9, 0x15, 0xbb, 0x15,
    0xd5, 0x15, 0xfd, 0x15
};
/* Wall texture types that carry a lock, ended by -1. */
short g_lock_wall_types[24] = {
    0x14b, 0x14c, 0x152, 0x160, 0x161, 0x162, 0x163, 0x176, 0x177, 0x17a, 0x17b, 0x17c, 0x17d, 0x18c, 0x1a1, 0x1d6,
    0x1d7, 0x1d8, 0x1d9, 0x1da, 0x1db, 0x1dc, 0x1dd, -1
};
/* Switch sound table: (wall type, sound) pairs, SWITCH_SOUND_ENTRIES of them. */
short g_switch_sound_table = 0x64;
short g_switch_sound_table_e0 = 3;
unsigned char g_switch_sound_table_rest[64] = { 0xd7, 0, 3, 0, 0x42, 1, 3, 0, 0x49, 1, 3, 0, 0x4d, 1, 3, 0, 0x53, 1, 3, 0, 0x55, 1, 3, 0, 0x6b, 1, 3, 0, 0x80, 1, 3, 0, 0x8e, 1, 3, 0, 0xd1, 0, 4, 0, 0x69, 1, 4, 0, 0x40, 2, 4, 0, 0x57, 1, 5, 0, 0x7e, 1, 5, 0, 0x89, 1, 5, 0, 0xbd, 1, 5, 0 };   /* no name in the sources */
