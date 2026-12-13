/* engpad.h - the game pad on the game's own screens (phase 6, lane 6.O; the switch of register entry B1131, native builds
   only; docs/gamepad.md 9, docs/fixes.md "B1131", sixth slice).

   The game's screens are loops of their own that wait for the mouse or a key (mouse_poll_buttons, the key readers); the
   engine's input layer (src/engine/input/events.c) gives them the pad as the mouse and the keyboard they wait for:
     - in every wait for a mouse button (mouse_poll_buttons; CODE.1's cursor_poll_buttons) the pad's A is the left
       button and B the right one - the "click to continue" of a message, a page of speech, a picture, a status screen;
     - a screen that clicks at places pushes its description (epad_push): its targets - the places its own click acts on
       (the click point, a frame for the highlight) - come from the screen's function at every step; the D-pad or the
       left stick moves the highlight to the nearest target in that direction, the pointer the screen reads is put on it
       (no cursor is drawn for the pad: CODE.2's cursor_set_suppressed), A is the left button there (EPAD_CLICKS: the
       button the screen polls; EPAD_QUEUE: a click queued as the mouse callback queues it), B is the screen's own way
       out (the right button, a target clicked, the pointer moved off a strip, the Esc key);
     - a screen that waits for keys (EPAD_KEYS: films, the rest, the intro) gets the key of the button (B / Start: Esc),
       a text entry (EPAD_TEXT) a grid of letters drawn through the overlay whose cells type their key - pressed as the
       keyboard presses it (pf_host_key: make at the press, break at the release).
   The engine reads the pad itself at each wait's poll (sys_poll_quit, mouse_poll_buttons); the game knows no platform
   header: it describes its screens with the numbers of this file.  Nothing here is SDL. */
#ifndef ENGPAD_H
#define ENGPAD_H

#define EPAD_CLICKS     1               /* a screen's kinds: targets, A = the left button polled at the target */
#define EPAD_QUEUE      2               /* targets, A = a left click queued at the target (the click ring: the automap) */
#define EPAD_KEYS       3               /* no targets: the buttons are keys (a_scan, b_scan; Start = B) */
#define EPAD_TEXT       4               /* a text entry: the letter grid (A types the cell, X Backspace, Y space, Start
                                           Enter, B Esc) */
#define EPAD_POINT      6               /* a screen that follows the pointer and ends at a button (the magnifying glass): the
                                           D-pad moves a free point (free_dr ..), A / B are the left / right button as the
                                           pointer record shows them (mouse_pad_buttons), stepped by sys_poll_quit */
#define EPAD_PLAIN      5               /* a click to continue over a screen (A the left button, B the right one), the
                                           screen below (its highlight) left alone: a page of speech over the answers */

#define EPAD_BACK_NONE  0               /* B: nothing (the screen has no way out but a target) */
#define EPAD_BACK_RIGHT 1               /* B: the right button (EPAD_QUEUE: a right click queued at back_row, back_col) */
#define EPAD_BACK_TARGET 2              /* B: the target with id back_id clicked (as A there) */
#define EPAD_BACK_AWAY  3               /* B: the pointer put at (back_row, back_col), no button (the menu bar's strip left) */
#define EPAD_BACK_KEY   4               /* B: the key b_scan */

/* a target: EPAD_TINTS ints - id (the screen's own number, kept by the highlight across rebuilds), row, col, h, w (the
   frame, in the game's picture: row 0 .. 399, column 0 .. 319; lane 6.S: the visible extent of what the player sees as the
   entry - the highlight is drawn just outside it, include/padui.h PADOVL_ROUND -, which may be smaller than the place the
   screen's own click takes: the click point must lie in the latter), click row, click column, flags */
#define EPAD_TINTS      8
#define EPAD_T_DIM      0x01            /* the frame dim (a place without anything to click: an empty slot) */
#define EPAD_T_DRAG     0x02            /* A held: left / right move the pointer along the frame's columns by drag_step
                                           (a slider the screen drags while its button is held; lane 6.S: along the columns
                                           the screen's `drag` gives, when it has one) */
#define EPAD_T_REPEAT   0x04            /* EPAD_QUEUE: A held clicks again as a held stick repeats (the automap's arrows) */
#define EPAD_T_BUTTON(b) ((b) << 8)     /* a pad button (EPAD_LB ..) that clicks this target at once wherever the highlight is */
#define EPAD_T_BUTTONS(f) (((unsigned)(f) >> 8) & 0xfffu)
#define EPAD_T_STEP(n)  ((n) << 24)     /* EPAD_T_DRAG: the columns per step of the D-pad (1 .. 127; 0: the screen's drag_step) */
#define EPAD_TMAX       64

/* the screen's description (copied by epad_push) */
struct epad_screen {
    int kind;                           /* EPAD_CLICKS .. EPAD_TEXT */
    int back, back_id, back_row, back_col;   /* B: EPAD_BACK_* and its target id / point */
    int start_id;                       /* the target the highlight starts on (-1: the first) */
    int a_scan, b_scan;                 /* EPAD_KEYS: the scan codes of A and B (0: none); EPAD_BACK_KEY: b_scan; EPAD_TEXT: not
                                           0 - the key of B and of the grid's ESC cell (where Esc would do harm) */
    int start_back;                     /* Start does what B does */
    int drag_step;                      /* EPAD_T_DRAG: columns per step of the D-pad */
    int list;                           /* 1: up / down go to the previous / next target in the screen's order (a column of
                                           rows of different widths: the options); 2: left / right do (a row: the menu bar);
                                           0: the nearest target in the pushed direction (epad_nav) */
    int grid_row;                       /* EPAD_TEXT: the first row of the letter grid (-1: the lower half) */
    int free_dr, free_dc;               /* not 0: the D-pad moves a free point (the place of a click anywhere: a map note) by
                                           these rows / columns a step, within free_row0 .. free_row1, free_col0 .. free_col1;
                                           A is the left button there, the targets are only for B and their own buttons */
    int free_row0, free_row1, free_col0, free_col1;
    int (*targets)(int *out, int max);  /* EPAD_CLICKS / EPAD_QUEUE: the targets now (EPAD_TINTS ints each); returns n */
    int (*extra)(unsigned pressed, int id);   /* the buttons pressed this step that the engine left (Y, X ...; id: the
                                           highlighted target's); returns 1 when it took them (0 may be) */
    int (*overlay)(int *out, int max);  /* more overlay items (include/padui.h PADOVL_INTS each: frames, fills, stars) */
    void (*drag)(int id, int *lo, int *hi);   /* lane 6.S: EPAD_T_DRAG target id's columns for the pointer (*lo .. *hi, given
                                           as the frame's: a slider's frame is the whole slider, the handle's way is shorter);
                                           0: the frame's */
};
/* the pad's buttons as the screens see them (the user's bindings of RAVENLOFT.INI applied: A the interact button, X the
   attack button, Y the use button, LB / RB the focus buttons, Start the menu button; B and Back fixed) */
#define EPAD_A          0x001u
#define EPAD_B          0x002u
#define EPAD_START      0x004u
#define EPAD_X          0x008u
#define EPAD_Y          0x010u
#define EPAD_LB         0x020u
#define EPAD_RB         0x040u
#define EPAD_RS_UP      0x080u          /* the right stick pushed past half way (its larger axis) */
#define EPAD_RS_DOWN    0x100u
#define EPAD_RS_LEFT    0x200u
#define EPAD_RS_RIGHT   0x400u
#define EPAD_BACK       0x800u          /* Back: as B on a screen */

void epad_push(const struct epad_screen *s);   /* a screen of the game opens (the buttons held now are used up) */
void epad_pop(void);                    /* ... and closes (the overlay taken away when none is left) */
int epad_key(int scan, int down);       /* a key pressed / let go as the keyboard does (pf_host_key); returns 1 */
int epad_current(int *id);
void epad_msgbox_push(int mode);        /* the engine's message box: mode 1 - A is Y, B is N; mode 0 - A / B are space */
/* the screens push and pop through these pointers (src/engine/input/events.c sets them; a test that links a screen without
   events.c gets them 0 - tools/fixes.py NATIVE_ONLY's zeroed data -, and the screen runs as the original) */
extern void (*g_epad_push_hook)(const struct epad_screen *s), (*g_epad_pop_hook)(void), (*g_epad_msgbox_hook)(int mode);
#define EPAD_PUSH(s)    do { if (g_epad_push_hook) g_epad_push_hook(s); } while (0)
#define EPAD_POP()      do { if (g_epad_pop_hook) g_epad_pop_hook(); } while (0)
#define EPAD_MSGBOX(m)  do { if (g_epad_msgbox_hook) g_epad_msgbox_hook(m); } while (0)              /* the screen open (its kind, 0: none) and the highlighted target's id */
/* the waits (the engine calls them): */
void epad_service(void);                /* sys_poll_quit: a step of the pad while a screen is open */
int epad_mouse_buttons(int polled);     /* mouse_poll_buttons: a step; the pad's buttons as the mouse's (1 left, 2 right) */
extern void (*g_epad_service_hook)(void);   /* epad_service (0: not linked - a test without the pad) */
extern int (*g_epad_buttons_hook)(int);     /* epad_mouse_buttons */
extern int g_epad_waited;               /* a wait read the pad since the main loop's last step (the main loop then uses up
                                           the buttons held: src/app/code2/main.c) */
extern int g_epad_overlay_reset;        /* the overlay was set here: the main loop's copy of the last one is old */
extern int g_epad_off;                  /* 1: the waits leave the pad alone (a test's fake that models only the main loop's pad) */

/* pure (unit-tested): the highlight's move among n targets (centres rows[], cols[]) from cur by (dx, dy): the nearest
   target whose centre lies that way within a cone of twice the distance along (a column counting as two rows); none: cur */
int epad_nav(const int *rows, const int *cols, int n, int cur, int dx, int dy);
/* pure: the letter grid of a text entry - the cell count, cell k's label (its key's character, or "SPACE", "DEL", "OK",
   "ESC") and scan code, the grid's place (row, col of cell k for the grid's first row) */
#define EPAD_GRID_COLS  10
int epad_grid_cells(void);
const char *epad_grid_label(int k);
int epad_grid_scan(int k, const int *code_table, int ncodes);
void epad_grid_place(int k, int grid_row, int *row, int *col, int *h, int *w);

#endif
