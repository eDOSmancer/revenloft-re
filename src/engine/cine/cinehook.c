/* @modular CODE2 */
/* The cut-scene player's questions to the story (docs/REFACTOR.md 6.4, steps 3.12 and 3.9z).  The player (cine_play /
   cine_end, src/engine/cine/player.c) calls the four hooks of g_cine_story_ops at the places where it called the game
   by name in the original:
     may_play  cine_play, first: 0 if the scene is not to be played
     closed    cine_end, after the scene file is closed (the game runs the credits after the endings)
     effect    cine_end, after the screen is cleared and the cursor shown: the story effect of the scene; returns the
               music group cine_end goes on with
     redraw    cine_end, after the palette and the music are restored: the game screen is drawn again
   The table is the engine's; the game registers its hooks at start-up (cine_set_story_ops, from game_init through
   cine_story_register, src/game/story/cine_story.c), before anything can play a scene.  Unregistered, the player is a
   plain player: every scene may play, nothing happens when it is closed, no story effect (the music group stays as
   the player chose it), no redraw.  Made in phase 3: no original, no row in the symbol database. */
struct cine_story_ops { int (*may_play)(int scene); void (*closed)(int scene); int (*effect)(int scene, int group); void (*redraw)(void); };
static int cine_story_any(int scene) { (void)scene; return 1; }
static void cine_story_no_close(int scene) { (void)scene; }
static int cine_story_no_effect(int scene, int group) { (void)scene; return group; }
static void cine_story_no_redraw(void) { }
struct cine_story_ops g_cine_story_ops = { cine_story_any, cine_story_no_close, cine_story_no_effect, cine_story_no_redraw };

/* Registers the game's story hooks (the table is copied: the caller's may be temporary). */
void cine_set_story_ops(const struct cine_story_ops *ops) { g_cine_story_ops = *ops; }
