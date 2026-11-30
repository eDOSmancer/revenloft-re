/* @fragment CODE2:m307e8:1 */
/* Uninitialised data of this module. */
/* none left here (lane 4.G3): the module's uninitialised objects are the state objects g_world (src/game/world/wstate.c),
   g_camera (src/engine/view/camera.c) and g_world_data (src/game/world/world_data.c), linked directly behind this file */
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
#include "c2svc.h"
#include "c2res.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
#include "story.h"
#include "world.h"
extern unsigned char g_opt_step_movement; extern int g_party_facing;  extern char *g_msg_stepping_on, *g_msg_stepping_off;
#include <stdlib.h>
#include "world.h"
#include "world.h"
#include "dice.h"
extern short g_held_item;
#include "world.h"
#include "world.h"
#include "records.h"
#pragma pack(1)
#pragma pack()
#pragma pack()
#include "records.h"
#include "world.h"
#include "world.h"
 extern short g_held_item;
#include "world.h"
#include "world.h"
extern int g_party_facing; extern unsigned char g_opt_step_movement;
extern unsigned char g_held_item_flag, g_mouse_toggle_request; extern int g_draw_page; extern short g_held_item, g_cursor_busy;
#include <string.h>
#include "world.h"
extern int g_draw_page;
#include "world.h"
extern short g_held_item; extern unsigned char g_held_item_flag, g_spellpanel_open_1;
#define ring_next(index) (((index) + 1) % CLICK_RING_SIZE) /* a macro, not a static function: in this one-file module the compiler would emit a static out of line; 10.0a C has no __inline */
/* @fragment CODE2:m307e8:3 */

#undef ring_next

/* Initialised data of the module. */
char *g_msg_stepping_on = "Stepping Mode On";
char *g_msg_stepping_off = "Stepping Mode Off";
struct inventory_messages g_msg_inventory_full = { "NOT ENOUGH SPACE IN INVENTORY.", "You pick up " };
unsigned char g_ui_screen = 0;
unsigned char g_spellpanel_open = 0;
unsigned char g_spellpanel_open_1 = 0;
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
