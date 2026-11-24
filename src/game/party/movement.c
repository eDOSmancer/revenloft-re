/* @modular CODE2 */
#include "c2state.h"
#include "bssalign.h"
#include "records.h"
/* @fragment CODE2:m2c0c0:2 */
#include "codes.h"
#include "c2clock.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2front.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2svc.h"
#include "c2res.h"
#include "c2save.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"

/* The game's core module: quest flags, the message line, dice, story events and party remarks, the in-game
   clock with poison / disease / healing ticks, the 3D view frame and party panels, movement limits, the main
   game loop (game_main_loop), game start-up (game_init, main) and shut-down (game_exit). */
extern unsigned char g_opt_step_movement; extern int g_party_facing;
/* Sets the facing angle in degrees; in step movement mode snaps it to one of the four compass directions. */
void view_set_facing(int degrees)
{
    if (g_opt_step_movement) g_party_facing = (((degrees / 45 + 1) % 8) / 2) * 90;
    else g_party_facing = degrees;
}
/* @modular CODE2 */
#include <string.h>
/* @fragment CODE2:m2c0c0:23 */

/* Clamps the velocity of movement axis i to plus or minus its limit. */
void move_clamp_axis(int i)
{
    if (g_move_vel[i] > (&g_move_limit)[i]) g_move_vel[i] = (&g_move_limit)[i];
    else if (g_move_vel[i] < -(&g_move_limit)[i]) g_move_vel[i] = -(&g_move_limit)[i];
}


/* Stores the speed limit of movement axis i. */
void move_set_limit(int i, int v) { (&g_move_limit)[i] = v; }

/* Clears the 12-byte movement velocity block. */
void move_clear_velocity(void) { memset(g_move_vel, 0, sizeof(g_move_vel)); }

/* Resets the six movement axis speed limits to their defaults and clears nothing else. */
void move_reset_limits(void)
{
    g_move_limit = 0xa0; g_move_limit_1 = 0x50; g_move_limit_2 = 0xa0;
    g_move_limit_3 = 0xa0; g_move_limit_4 = 0x50; g_move_limit_5 = 0x50;
}
