/* @modular CODE2 */
/* The game's side of the mouse pointer (docs/REFACTOR.md 6.4 step 3.12).  The engine's cursor and mouse code
   (src/engine/gfx/cursor.c, src/engine/input/mouse.c) asks the game through g_pointer_game_ops where it called the
   game by name before:
     target_at          cursor_show, when it draws the cursor at (row, col): what the pointer is over in the 3D view
                        (view_target_at_cursor: 2 something to click or talk to, 1 a hostile monster, 0 nothing), which
                        picks the shape (2: the talk / click shape 1, 1: the attack shape 2, else the arrow or the item)
     held_click_ended   mouse_on_event when all buttons are up, mouse_get_clamped on a screen other than the view: a
                        held movement-panel / view-border click has ended, the engine clears its held zones and the game
                        resets the movement speed limits (move_reset_limits)
   The table is the engine's (src/engine/input/ptrhook.c); game_init registers these hooks first thing, before
   sys_init installs the mouse handler (pointer_register; step 3.9z - in 3.12 the table was defined here, a stand-in in
   the code segment).  Made in phase 3: no original. */
extern int view_target_at_cursor(int row, int col);
extern void move_reset_limits(void);
struct pointer_game_ops { int (*target_at)(int row, int col); void (*held_click_ended)(void); };
static const struct pointer_game_ops pointer_game_ops = { view_target_at_cursor, move_reset_limits };
extern void pointer_set_game_ops(const struct pointer_game_ops *);
void pointer_register(void) { pointer_set_game_ops(&pointer_game_ops); }
