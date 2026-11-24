/* @modular CODE2 */
/* The story side of the cut-scene player (docs/REFACTOR.md 6.4 step 3.12).  The player (cine_play / cine_end,
   src/engine/cine/player.c) plays a scene and restores the screen, the palette and the music; what a scene means to the
   game it asks of the game through g_cine_story_ops, at the places where it called the game by name before:
     may_play  cine_play, first: 0 if the scene is not to be played (scene 7, the story door, plays once: quest flag 0x25)
     closed    cine_end, after the scene file is closed: the endings (scenes 10, 11) are followed by the credits
     effect    cine_end, after the screen is cleared and the cursor shown: the story effect of the scene (quest flags,
               the party put on level 12 or 11, the item and the door of scene 7, the turn of scene 9); returns the
               music group cine_end goes on with (MUSIC_SCENE_OWN when the effect started the level's own music)
     redraw    cine_end, after the palette and the music are restored (not after the intro and the prologue): the game
               screen is drawn again (view_redraw_screen)
   The table is the engine's (src/engine/cine/cinehook.c); game_init registers these hooks first thing
   (cine_story_register; step 3.9z - in 3.12 the table was defined here, a stand-in in the code segment).  Made in
   phase 3: no original, no row in the symbol database. */
#include "c2front.h"
#include "c2eng.h"
#include "c2level.h"
#include "c2party.h"
#include "c2snd.h"
#include "c2story.h"
#include "c2world.h"
#include "story.h"
void level_remove_story_door(void);
#define MUSIC_SCENE_OWN        (-2)     /* scene started its own music (group value of cine_end) */
extern int g_party_x, g_party_y;        /* party position x (column), y (row), 16.16 */
#define PARTY_AT(cell, frac)   ((cell) << 16 | (frac))   /* a 16.16 position: cell and fraction */

int cine_story_may_play(int scene)
{
    if (scene == 7) { if (quest_flag_test(0x25) == 1) return 0; }
    return 1;
}

void cine_story_closed(int scene)
{
    if (scene == CINE_SCENE_ENDING || scene == CINE_SCENE_ENDING_DEAD) credits_run();
}

int cine_story_effect(int scene, int group)
{
    switch (scene) {
    case 1: quest_flag_set(0x2b); break;
    case 2: case 3: case 4: case 5:
        g_party_x = PARTY_AT(0x16, 0x8000); g_party_y = PARTY_AT(0xd, 0x8000); g_party_facing = 0;
        snd_music_wait_fade(); snd_music_stop(); group = MUSIC_SCENE_OWN; level_enter(0xc);
        break;
    case 6:
        g_party_x = PARTY_AT(0x17, 0x8000); g_party_y = PARTY_AT(0x17, 0x8000); g_party_facing = 0x10e;
        snd_music_wait_fade(); snd_music_stop(); group = MUSIC_SCENE_OWN; level_enter(0xc);
        break;
    case 7:
        g_party_x = PARTY_AT(2, 0x8000); g_party_y = PARTY_AT(0x41, 0x8000); g_party_facing = 0x10e;
        snd_music_wait_fade(); snd_music_stop(); level_enter(0xb); quest_flag_set(0x25); party_give_item(0x6e); group = MUSIC_SCENE_OWN; level_remove_story_door();
        break;
    case 9:
        g_party_x = PARTY_AT(0x15, g_party_x & 0xffff); g_party_y = PARTY_AT(0x2b, g_party_y & 0xffff); g_party_facing = 0xb4;   /* the cells only */
        break;
    }
    return group;
}

struct cine_story_ops { int (*may_play)(int scene); void (*closed)(int scene); int (*effect)(int scene, int group); void (*redraw)(void); };
static const struct cine_story_ops cine_story_ops = { cine_story_may_play, cine_story_closed, cine_story_effect, view_redraw_screen };
extern void cine_set_story_ops(const struct cine_story_ops *);
void cine_story_register(void) { cine_set_story_ops(&cine_story_ops); }
