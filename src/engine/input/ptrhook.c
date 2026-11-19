/* @modular CODE2 */
/* The pointer's questions to the game (docs/REFACTOR.md 6.4, steps 3.12 and 3.9z).  The engine's cursor and mouse code
   calls the hooks of g_pointer_game_ops where it called the game by name in the original:
     target_at          cursor_show (src/engine/gfx/cursor.c), drawing the cursor at (row, col): what the pointer is
                        over in the 3D view (2 something to click or talk to: shape 1, 1 a hostile monster: shape 2, 0
                        nothing: the arrow or the carried item)
     held_click_ended   mouse_on_event (all buttons up) and mouse_get_clamped (a screen other than the view),
                        src/engine/input/mouse.c: a held movement-panel / view-border click has ended
   The table is the engine's; the game registers its hooks at start-up (pointer_set_game_ops, from game_init through
   pointer_register, src/game/ui/pointer.c), before sys_init installs the mouse handler.  Unregistered: the pointer is
   over nothing (the arrow) and the end of a held click needs nothing of the game.  Made in phase 3: no original. */
struct pointer_game_ops { int (*target_at)(int row, int col); void (*held_click_ended)(void); };
static int pointer_over_nothing(int row, int col) { (void)row; (void)col; return 0; }
static void pointer_no_held_end(void) { }
struct pointer_game_ops g_pointer_game_ops = { pointer_over_nothing, pointer_no_held_end };

/* Registers the game's pointer hooks (copied). */
void pointer_set_game_ops(const struct pointer_game_ops *ops) { g_pointer_game_ops = *ops; }
