/* @modular CODE2 */
#include "c2state.h"
#include "c2clock.h"
#include "c2eng.h"
#include "c2gfx.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2svc.h"
#include "c2view.h"
#include "c2world.h"
#include "codes.h"
#include "keys.h"
#include "pfcodes.h"
#include "rescodes.h"
#define MOVE_PANEL_ROW0 0x124           /* the movement panel (compass): rows 0x124..0x187, columns 0x7e..0xc3 */
#define MOVE_PANEL_ROW1 0x187
#define MOVE_PANEL_COL0 0x7e
#define MOVE_PANEL_COL1 0xc3
#include "records.h"
#include "world.h"
/* @fragment CODE2:m29c80:10 */

/* A click started on the border of the 3D view: set the view-zone flag (refined by mouse_click_move). */

void mouse_begin_view_click(void) { g_view_zone_active = 1; }

/* The left button is held at (x, y) (row, column): on the movement panel (compass) the zone under the pointer
   sets the movement intent (g_move_intent_a / _b, from the zone table); on one of the 8 zones around the 3D view
   it sets the intent and the speed limit of the movement axes, scaled by the distance from the view edge, and
   remembers the zone (g_view_zone_active = 3 + index) so the pointer is kept inside it.  The intent requested by the
   keyboard handler is applied (input_drain, step 3.2b) right before the click writes it. */


void mouse_click_move(int x, int y)
{
    int i;
    if (!g_view_zone_active && x >= MOVE_PANEL_ROW0 && x <= MOVE_PANEL_ROW1 && y >= MOVE_PANEL_COL0 && y <= MOVE_PANEL_COL1) {
        g_move_panel_active = 1;
        for (i = 0; i < 7; i++) {
            if (x >= g_move_panel_zones[i].x0 && x <= g_move_panel_zones[i].x1 && y >= g_move_panel_zones[i].y0 && y <= g_move_panel_zones[i].y1) {
                input_drain();      /* step 3.2b: a key's request is applied before the click overwrites it, as before */
                gd->move_intent_a = g_move_panel_zones[i].intent_a;
                gd->move_intent_b = g_move_panel_zones[i].intent_b;
                return;
            }
        }
    } else if (g_view_zone_active && x >= 4 && x < 0x104 && y >= 0x11 && y < 0x120) {
        g_view_zone_active = 1;
        for (i = 0; i < 8; i++) {
            if (x >= g_view_click_zones[i].x0 && x <= g_view_click_zones[i].x1 && y >= g_view_click_zones[i].y0 && y <= g_view_click_zones[i].y1) {
                input_drain();
                gd->move_intent_a = g_view_click_zones[i].intent_a;
                gd->move_intent_b = g_view_click_zones[i].intent_b;
                switch (i) {
                case 0: move_set_limit(0, 0x56 - (x - 4)); move_set_limit(1, 0x56 - (y - 0x20)); break;
                case 1: move_set_limit(0, 0x56 - (x - 4)); break;
                case 2: move_set_limit(0, 0x56 - (x - 4)); move_set_limit(1, 0x56 - (0x120 - y)); break;
                case 3: move_set_limit(1, 0x56 - (y - 0x20)); break;
                case 4: move_set_limit(1, 0x56 - (0x120 - y)); break;
                case 5: move_set_limit(2, 0x56 - y + 0x20); break;
                case 6: move_set_limit(0, 0x56 - (0x104 - x)); break;
                case 7: move_set_limit(2, 0x56 - (0x120 - y)); break;
                }
                g_view_zone_active = i + 3;
                return;
            }
        }
    }
}

/* Read the mouse as movement input for this frame (sets g_move_forward, g_move_turn, g_move_strafe).  The
   button state goes to g_mouse.buttons.  In captured mouse-look mode the motion counters of the mouse
   (eng_mouse_get_motion) give the forward speed (vertical motion) and the turn speed (horizontal motion); holding the right button
   turns the forward axis into a growing drag value (-8 per frame), clamped to +-0xa0.  In pointer mode there is no
   motion; the left button runs mouse_click_move, releasing both buttons ends the held zones.  Without a mouse all three are 0. */
#include "c2svc.h"
void mouse_poll_move_input(void)
{
    int forward, turn;
    if (pnt->cursor.enabled) {
        sys_poll_quit();
        if (pnt->cursor.enabled) pnt->mouse.buttons = *(short *)eng_mouse_read_status();   /* the first word of the driver's status record */
        if (!g_mouse_pointer_mode) {
            eng_mouse_get_motion(&forward, &turn);
            g_move_forward = forward;
            g_move_turn = turn;
            g_move_strafe = 0;
            if (pnt->mouse.buttons & 2) {
                if (!g_mouse_turn_accum) g_mouse_turn_accum = g_move_forward;
                g_mouse_turn_accum -= 8;
                g_move_forward = g_mouse_turn_accum;
            } else g_mouse_turn_accum = 0;
            if (g_move_forward < -0xa0) g_move_forward = -0xa0;
            if (g_move_forward > 0xa0) g_move_forward = 0xa0;
            return;
        }
        g_move_turn = 0;
        g_move_forward = 0;
        g_move_strafe = 0;
        if (pnt->mouse.buttons) {
            if (pnt->mouse.buttons & 1) mouse_click_move(pnt->mouse.x, pnt->mouse.y);
        } else {
            g_move_panel_active = 0;
            if (g_view_zone_active) {
                g_view_zone_active = 0;
                move_reset_limits();
            }
        }
        return;
    }
    g_move_turn = 0;
    g_move_forward = 0;
    g_move_strafe = 0;
}

#include "fixes.h"
#if FIX_B1131 && !defined(__WATCOMC__)
/* FIX_B1131 (docs/fixes.md "B1131"; lane 6.H): the game pad's sticks as movement input.  The values are those of the
   platform's include/pf_pad.h - a full deflection PAD_ONE, 0 inside the dead zone, x to the right, y down - but the game
   includes no platform header: the main loop (src/app/code2/main.c) reads the pad and hands the numbers over. */
#define PAD_ONE     1024                /* include/pf_pad.h PF_PAD_ONE */
#define PAD_HYST    (PAD_ONE / 8)       /* the left stick's other axis must lead by this much to take over */
static int pad_clamp(int v) { return v > PAD_ONE ? PAD_ONE : v < -PAD_ONE ? -PAD_ONE : v; }

/* The stick mapping (pure).  The left stick walks (y: forward / back) or sidesteps (x) - one of the two, because a
   sidestep replaces the forward speed in party_motion_update (the original rule): the dominant axis, chosen when the
   stick leaves its centre (the larger deflection; forward on a tie) and given to the other axis only when that one
   leads by PAD_HYST (hysteresis: a stick held near the diagonal does not flicker between the two); the right stick's x
   turns.  Outside step movement the speeds are proportional: forward = ly * fwd / PAD_ONE (negative: ahead, the
   game's sign), strafe = lx * strafe / PAD_ONE, turn = rx * turn / PAD_ONE (positive: to the right, as the keypad's 9 and
   the movement panel's right arrow); the values saturate at PAD_ONE.  In step movement any non-zero value is a whole
   cell or 90 degrees, so a stick acts once when it leaves its centre (the edge); held, it acts again after `delay` world
   steps and from then on every `repeat` steps (lane 6.J: what a held key does - pad_step_due; delay 0: never again
   until it came back): the value given is then the full speed with the stick's sign.  st: three ints the caller keeps
   (0 at the start): the left stick's axis (0 none, 1 forward, 2 strafe), the steps the left and the right stick have
   been held (the edge's and the repeat's memory).
   out[0] forward, out[1] turn, out[2] strafe (the main loop's mouse-look units, before its scaling).  Returns 1 when a
   stick is out of its centre (even where step movement gives no value), else 0. */
/* Lane 6.J: does a stick held for *held steps act in this step (pure but for the counter)?  At the edge (*held 0)
   always; with delay > 0 again when it has been held `delay` steps, then every `repeat` steps (repeat < 1 counts as 1).
   The counter goes up by one (it cycles inside delay .. delay + repeat - 1 so that it never grows without bound). */
int pad_step_due(int *held, int delay, int repeat)
{
    int due;
    if (repeat < 1) repeat = 1;
    due = *held == 0 || (delay > 0 && *held >= delay && (*held - delay) % repeat == 0);
    ++*held;
    if (delay > 0 && *held >= delay + repeat) *held = delay;
    else if (delay <= 0 && *held > 1) *held = 1;
    return due;
}

int pad_move_map(int *st, int lx, int ly, int rx, int step, int fwd, int turn, int strafe, int delay, int repeat, int *out)
{
    int due;
    int ax, ay, on = 0;
    lx = pad_clamp(lx); ly = pad_clamp(ly); rx = pad_clamp(rx);
    ax = lx < 0 ? -lx : lx; ay = ly < 0 ? -ly : ly;
    out[0] = out[1] = out[2] = 0;
    if (!lx && !ly) { st[0] = 0; st[1] = 0; }
    else {
        on = 1;
        if (st[0] == 0) st[0] = ax > ay ? 2 : 1;
        else if (st[0] == 1 && ax > ay + PAD_HYST) st[0] = 2;
        else if (st[0] == 2 && ay > ax + PAD_HYST) st[0] = 1;
        due = pad_step_due(&st[1], delay, repeat);
        if (!step) {
            if (st[0] == 1) out[0] = ly * fwd / PAD_ONE;
            else out[2] = lx * strafe / PAD_ONE;
        } else if (due) {
            if (st[0] == 1) out[0] = ly < 0 ? -fwd : fwd;
            else out[2] = lx < 0 ? -strafe : strafe;
        }
    }
    if (!rx) st[2] = 0;
    else {
        on = 1;
        due = pad_step_due(&st[2], delay, repeat);
        if (!step) out[1] = rx * turn / PAD_ONE;
        else if (due) out[1] = rx < 0 ? -turn : turn;
    }
    return on;
}

int g_pad_move_state[3];                /* pad_move_map's memory of the main loop's pad */
/* The main loop's pad input of this step (after mouse_poll_move_input): the sticks' values merged into the movement
   globals in the mouse look's units - the forward speed added to the mouse's and kept within its +-0xa0, the turn
   added, the sidestep set (the mouse gives none).  A value the stick does not give leaves the global alone, so the
   keypad's velocities take over (the main loop's `else` branch) whenever all three are 0 - while a stick is out of
   its centre its values replace the keypad's for that step.  delay / repeat: step movement's repeat of a held stick
   (lane 6.J).  Returns pad_move_map's answer. */
int pad_move_input(int lx, int ly, int rx, int fwd, int turn, int strafe, int delay, int repeat)
{
    int out[3], on;
    on = pad_move_map(g_pad_move_state, lx, ly, rx, g_opt_step_movement, fwd, turn, strafe, delay, repeat, out);
    if (out[0]) {
        g_move_forward += out[0];
        if (g_move_forward < -0xa0) g_move_forward = -0xa0;
        if (g_move_forward > 0xa0) g_move_forward = 0xa0;
    }
    if (out[1]) g_move_turn += out[1];
    if (out[2]) g_move_strafe = out[2];
    return on;
}

/* Lane 6.J (docs/gamepad.md 6; the owner's decision A of 2026-12-11): the mouse cursor and the pad.  At the first pad
   input the game's cursor is hidden, at new mouse input it is shown again, at the next pad input hidden again.  Pad
   input: a stick out of its dead zone or any button; mouse input: the mouse moved or a button changed.  Both in one
   step: the mouse wins (the cursor is shown; a stick held while the mouse moves hides it again in the next step without
   mouse input).  The pure rule: */
int pad_cursor_next(int hidden, int pad_input, int mouse_input) { return mouse_input ? 0 : pad_input ? 1 : hidden; }

extern short g_mouse_cb_row, g_mouse_cb_col, g_mouse_cb_buttons;
extern void cursor_set_suppressed(int on);
int g_pad_cursor_hidden;                /* the cursor is hidden for the pad (with pad-marker 1 the focus marker is shown instead) */
static short pad_seen_row = -1, pad_seen_col = -1, pad_seen_buttons = -1;
/* The main loop, once per world step right after the mouse look is read (mouse_poll_move_input: the movement globals
   hold the mouse's alone) and before the pad's sticks are merged: mouse input is a change of the mouse callback's
   position or buttons since the last step, or motion of the captured mouse look; the cursor is then hidden or shown
   by the engine (cursor_set_suppressed: it is not drawn, but everything the game does with the mouse position - the
   clicks, the shape test, the menu bar at the top edge, the held zones - is unchanged; the menu bar opens only on a
   mouse event at row 0, which a hidden cursor never makes).  A carried item is drawn as the cursor and is hidden with
   it (it stays carried).  Returns the new state. */
int pad_cursor_update(int pad_input)
{
    int mouse_input;
    mouse_input = pad_seen_buttons != -1 && (g_mouse_cb_row != pad_seen_row || g_mouse_cb_col != pad_seen_col || g_mouse_cb_buttons != pad_seen_buttons);
    if (!g_mouse_pointer_mode && (g_move_forward || g_move_turn)) mouse_input = 1;
    pad_seen_row = g_mouse_cb_row; pad_seen_col = g_mouse_cb_col; pad_seen_buttons = g_mouse_cb_buttons;
    g_pad_cursor_hidden = pad_cursor_next(g_pad_cursor_hidden, pad_input, mouse_input);
    cursor_set_suppressed(g_pad_cursor_hidden);
    return g_pad_cursor_hidden;
}
/* lane 6.O: the pad put the pointer itself (a screen's highlight, the menu bar opened by Start: the engine's
   mouse_pad_place) - where it is now is no mouse input */
void pad_cursor_seen(void)
{
    pad_seen_row = g_mouse_cb_row; pad_seen_col = g_mouse_cb_col; pad_seen_buttons = g_mouse_cb_buttons;
    g_pad_cursor_hidden = 1;
}
#endif
