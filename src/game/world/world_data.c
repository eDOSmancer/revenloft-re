/* @modular CODE2 */
/* The BSS of the original module m307e8 behind the camera (0x75614 - 0x75900; lane 4.G3): the level header, the
   resource and sound bases of INIT, the type counts and the movement intent - globals of the game, in the declaration
   order of src/game/world/interact_data.c (wcc386 emits them last declared first: from the highest address down,
   docs/BSS.md).  The file is linked directly behind src/engine/view/camera.c, which is linked directly behind
   interact_data.c (link/modular/CODE2/order.txt), so the three lie as the original's one module did; no far type
   here (include/farproc.h would align the segment to a paragraph and open a gap behind the camera). */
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
int g_res_base_hud;
int g_res_base_item_icons[1];
int g_snd_base_combat;
int g_snd_base_ui;
int g_res_base_dialogue;
int g_snd_base_script;
unsigned short *g_shade_table;
int g_snd_base_monster;
int g_snd_base_world;
struct level_header g_level_header;
int g_snd_base_dialogue;
/* BSS end */
#include "world.h"     /* struct level_header, completed behind the definitions (a declaration ahead of them would change the order
                          in which wcc386 emits them, docs/BSS.md) */
