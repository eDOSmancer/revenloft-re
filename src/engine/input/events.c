/* @modular CODE1 CODE2 */
/* The engine's input events for the game and the engine's own wait loops (include/engevent.h; docs/REFACTOR.md 4.4
   eng_next_event, 4.1 rule 2; phase 4, lane 4.V2).  The keys come from the platform's event source (pf_input_poll:
   the key readers of src/engine/input/keyread.c through src/engine/input/keyev.c, or the fake backend's script); a peek leaves the current
   key where it is, a wait takes it.  The pass-throughs eng_key_peek / eng_key_get (inputsvc.c) lost their last callers
   with lane 4.V4 and were deleted by lane 4.V5.  Made in phase 4: no original. */
#include "pf_input.h"
#include "engevent.h"

int eng_next_event(struct eng_event *ev, int how)
{
    struct pf_event pe;
    pf_input_poll(&pe, how == ENG_EVENT_WAIT ? PF_INPUT_WAIT : PF_INPUT_PEEK);
    ev->type = pe.type == PF_EVENT_KEY ? ENG_EVENT_KEY : ENG_EVENT_NONE;
    ev->code = pe.code;
    return ev->type;
}

#include "fixes.h"
#if FIX_B1131 && !defined(__WATCOMC__)
/* ------------------------------------------------------------------------------------------------------------------
   FIX_B1131, lane 6.O (docs/gamepad.md 9; docs/fixes.md "B1131", sixth slice; include/engpad.h): the game pad on the
   game's own screens - the loops that wait for the mouse or a key.  The pad is read at the waits' polls (sys_poll_quit
   while a screen is open, mouse_poll_buttons always) and acts as the mouse and the keyboard those loops wait for:
     no screen open (a "click to continue": a message, a page of speech, a picture, a status screen) - A is the left
       button, B (and Back) the right one, as mouse_poll_buttons reports them;
     a screen with targets (EPAD_CLICKS, EPAD_QUEUE) - the D-pad or the left stick past half way moves the highlight to
       the nearest target that way (held: repeated as a held stick repeats in step movement), the pointer the screen reads
       is put on it (mouse_pad_place: the screen's own hover feedback follows; the cursor is not drawn), A is the left
       button there (polled, or queued as the mouse callback queues a click), B the screen's way out (EPAD_BACK_*), a
       target's own button clicks it at once, the buttons left go to the screen (extra: the spellbook's Y);
     a screen of keys (EPAD_KEYS) - A and B (Start as B) are its keys, pressed while held as the keyboard presses them;
     a text entry (EPAD_TEXT) - a grid of the keys the game takes (letters, digits, the punctuation of its key table, space,
       Backspace, Enter, Esc) drawn through the overlay; the D-pad moves in it, A types the highlighted cell's key, X is
       Backspace, Y space, Start Enter, B Esc.
   The buttons held when a screen opens, or when a wait begins after the main loop's step, are used up until let go (the
   press that opened it is not also its first click).  The highlight is a frame of the platform's overlay (include/
   pf_overlay.h, a screen of its own: `screen`); nothing is drawn into the game's picture. */
#include <string.h>
#include "pf_pad.h"
#include "pf_overlay.h"
#include "pf_host.h"
#include "padui.h"
#include "engpad.h"
extern unsigned clock_ticks(void);
extern int g_kbd_code_table[89];
extern void mouse_pad_place(int row, int col), mouse_pad_queue(int row, int col, int buttons);   /* per program: src/engine/input/mouse.c */
extern void mouse_pad_buttons(int buttons), mouse_pad_idle(void);

#define EPAD_DEPTH 8
void (*g_epad_service_hook)(void) = epad_service;
int (*g_epad_buttons_hook)(int) = epad_mouse_buttons;
void (*g_epad_push_hook)(const struct epad_screen *s) = epad_push;
void (*g_epad_pop_hook)(void) = epad_pop;
void (*g_epad_msgbox_hook)(int mode) = epad_msgbox_push;
int g_epad_waited, g_epad_overlay_reset;
int g_epad_off;                                 /* 1: the waits do not read the pad (the integration tests' fakes of lanes 6.H - 6.N,
                                                   whose readers model the main loop's and the inventory's pad only) */

static struct epad_screen ep_st[EPAD_DEPTH];
static int ep_id[EPAD_DEPTH], ep_depth, ep_fresh, ep_busy, ep_skip_service;
static unsigned ep_prev, ep_used;
static int ep_stick_used;              /* 2026-12-23: the left stick was out when the wait or screen began (a wheel's item
                                           used with the stick still pointing opened it): it moves nothing until centred */
static unsigned ep_src;                         /* the button that holds the pointer's button down (0: none) */
static int ep_vbits, ep_src_row, ep_src_col;    /* ... the buttons it holds, the point */
static int ep_drag_lo, ep_drag_hi, ep_drag_step, ep_drag;   /* a slider dragged while A is held */
static int ep_kscan[12];                        /* the key each button pressed (bit index of EPAD_*), 0: none */
static int ep_ndx, ep_ndy, ep_nsteps; static unsigned ep_nnext;   /* the direction held, the steps since its edge or last
                                                   repeat and the tick of its next repeat */
static unsigned ep_rnext;                       /* EPAD_QUEUE: the next repeat of a held click */
static int ep_cell;                             /* EPAD_TEXT: the highlighted cell */
static int ep_free_row, ep_free_col;            /* a screen's free point (free_dr) */
static int ep_away;                             /* EPAD_BACK_AWAY done: the pointer stays off the targets until a move or A */
static int ep_novl = -1; static struct pf_overlay_item ep_ovl[PF_OVERLAY_MAX];

/* the highlight's move (pure): as src/game/ui/inventory.c pad_inv_nav without the doll order */
int epad_nav(const int *rows, const int *cols, int n, int cur, int dx, int dy)
{
    int k, best = -1, bd = 0, along, across, d;
    if (n <= 0) return -1;
    if (cur < 0 || cur >= n) return 0;
    if (!dx && !dy) return cur;
    if (dx && dy) dy = 0;
    for (k = 0; k < n; k++) {
        if (k == cur) continue;
        if (dx) { along = 2 * (cols[k] - cols[cur]) * dx; across = rows[k] - rows[cur]; }
        else { along = (rows[k] - rows[cur]) * dy; across = 2 * (cols[k] - cols[cur]); }
        if (along <= 0) continue;
        if (across < 0) across = -across;
        if (across > 2 * along) continue;
        d = along + 2 * across;
        if (best < 0 || d < bd) { best = k; bd = d; }
    }
    return best >= 0 ? best : cur;
}

/* the letter grid (pure): 40 cells of ten columns - letters, digits and the punctuation the game's key table has - then a
   row of four wide cells: space, Backspace, Enter, Esc */
static const char ep_chars[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789-.,'";
static const char *const ep_special[4] = { "SPACE", "DEL", "OK", "ESC" };
static const int ep_special_code[4] = { ' ', 8, 0xd, 0x1b };
int epad_grid_cells(void) { return 40 + 4; }
const char *epad_grid_label(int k)
{
    static char one[2];
    if (k < 0 || k >= 44) return "";
    if (k >= 40) return ep_special[k - 40];
    one[0] = ep_chars[k]; one[1] = 0;
    return one;
}
/* the scan code whose code (code_table: the key state's table, keys.h's codes) is cell k's character; 0: none */
int epad_grid_scan(int k, const int *code_table, int ncodes)
{
    int code, s;
    if (k < 0 || k >= 44) return 0;
    code = k >= 40 ? ep_special_code[k - 40] : ep_chars[k];
    for (s = 1; s < ncodes; s++) if (code_table[s] == code) return s;
    return 0;
}
/* cell k's frame for a grid whose first row (its line of help) is grid_row: cells 24 columns x 16 rows from column 40 */
void epad_grid_place(int k, int grid_row, int *row, int *col, int *h, int *w)
{
    if (k >= 40) { *row = grid_row + 12 + 4 * 16; *col = 40 + (k - 40) * 60; *h = 16; *w = 60; return; }
    *row = grid_row + 12 + k / EPAD_GRID_COLS * 16; *col = 40 + k % EPAD_GRID_COLS * 24; *h = 16; *w = 24;
}

/* the pad's buttons as the screens see them (the bindings applied) */
static unsigned ep_bits(const struct pf_pad *p)
{
    unsigned b = 0; int rx = p->axis[PF_PAD_RX], ry = p->axis[PF_PAD_RY], ax = rx < 0 ? -rx : rx, ay = ry < 0 ? -ry : ry;
    if (p->buttons & (p->interact ? p->interact : PF_PAD_A)) b |= EPAD_A;
    if (p->buttons & PF_PAD_B) b |= EPAD_B;
    if (p->buttons & (p->menu ? p->menu : PF_PAD_START)) b |= EPAD_START;
    if (p->buttons & (p->attack ? p->attack : PF_PAD_X)) b |= EPAD_X;
    if (p->buttons & (p->use ? p->use : PF_PAD_USE)) b |= EPAD_Y;
    if (p->buttons & (p->prev ? p->prev : PF_PAD_LB)) b |= EPAD_LB;
    if (p->buttons & (p->next ? p->next : PF_PAD_RB)) b |= EPAD_RB;
    if (p->buttons & PF_PAD_BACK) b |= EPAD_BACK;
    if (ax >= PF_PAD_ONE / 2 && ax >= ay) b |= rx < 0 ? EPAD_RS_LEFT : EPAD_RS_RIGHT;
    else if (ay >= PF_PAD_ONE / 2) b |= ry < 0 ? EPAD_RS_UP : EPAD_RS_DOWN;
    return b;
}
static int ep_bit_index(unsigned bit) { int k = 0; while (bit > 1 && k < 11) { bit >>= 1; k++; } return k; }

int epad_key(int scan, int down)
{
    pf_host_key(down ? scan : scan | 0x80);
    return 1;
}
/* the key of button `bit` pressed (kept until the button is let go) */
static void ep_key_down(unsigned bit, int scan)
{
    int k = ep_bit_index(bit);
    if (scan <= 0 || ep_kscan[k]) return;
    ep_kscan[k] = scan;
    epad_key(scan, 1);
}
static void ep_keys_up(unsigned held)
{
    int k;
    for (k = 0; k < 12; k++) if (ep_kscan[k] && !(held & (1u << k))) { epad_key(ep_kscan[k], 0); ep_kscan[k] = 0; }
}

/* the overlay handed over when it changed */
static void ep_overlay(struct pf_overlay_item *it, int n)
{
    if (!pf_overlay_set) return;
    if (n == ep_novl && !memcmp(it, ep_ovl, sizeof it[0] * (size_t)n)) return;
    pf_overlay_set(it, n);
    memcpy(ep_ovl, it, sizeof it[0] * (size_t)n); ep_novl = n;
    g_epad_overlay_reset = 1;
}
static int ep_put(struct pf_overlay_item *it, int n, int kind, int glyph, int colour, int col, int row, int w, int h, const char *text)
{
    if (n >= PF_OVERLAY_MAX) return n;
    memset(&it[n], 0, sizeof it[n]);
    it[n].kind = kind; it[n].glyph = glyph; it[n].colour = colour; it[n].col = col; it[n].row = row; it[n].w = w; it[n].h = h; it[n].screen = 1;
    if (text) { strncpy(it[n].text, text, PF_OVL_TEXT_MAX - 1); it[n].text[PF_OVL_TEXT_MAX - 1] = 0; }
    return n + 1;
}

/* the screen's targets now; the highlighted one found again by its id (else the start one, else the first) */
static int ep_t[EPAD_TMAX * EPAD_TINTS], ep_n, ep_k;
static void ep_targets(void)
{
    struct epad_screen *s = &ep_st[ep_depth - 1]; int k;
    ep_n = s->targets ? s->targets(ep_t, EPAD_TMAX) : 0;
    if (ep_n < 0) ep_n = 0;
    if (ep_n > EPAD_TMAX) ep_n = EPAD_TMAX;
    for (ep_k = -1, k = 0; k < ep_n; k++) if (ep_t[k * EPAD_TINTS] == ep_id[ep_depth - 1]) ep_k = k;
    if (ep_k < 0) for (k = 0; k < ep_n; k++) if (ep_t[k * EPAD_TINTS] == s->start_id) ep_k = k;
    if (ep_k < 0 && ep_n) ep_k = 0;             /* (the highlight's own id stays wanted: a screen changing its cards for a
                                                   moment does not move it for good) */
}
static const int *ep_target(int k) { return k >= 0 && k < ep_n ? ep_t + k * EPAD_TINTS : 0; }
static int ep_find(int id) { int k; for (k = 0; k < ep_n; k++) if (ep_t[k * EPAD_TINTS] == id) return k; return -1; }

/* a direction due this step: at its edge, then after the delay and every repeat (ticks) while held - and never before a few
   steps of the pad have passed (a wait polls the pad far more often than the clock ticks: in lock step, where every read of
   the clock is a tick, a short press must not repeat) */
static int ep_dir_due(int dx, int dy, int delay, int repeat)
{
    unsigned now = clock_ticks();
    if (!dx && !dy) { ep_ndx = ep_ndy = 0; return 0; }
    if (dx != ep_ndx || dy != ep_ndy) { ep_ndx = dx; ep_ndy = dy; ep_nsteps = 0; ep_nnext = now + (unsigned)(delay > 0 ? delay : 1000000); return 1; }
    ep_nsteps++;
    if ((int)(now - ep_nnext) >= 0 && ep_nsteps >= 8) { ep_nnext = now + (unsigned)(repeat > 0 ? repeat : 1); ep_nsteps = 6; return delay > 0; }
    return 0;
}

/* button `bit` acts on target k as the left button / a queued left click there (vbits 1), or as the right one (2) */
static void ep_click(unsigned bit, const int *t, int vbits)
{
    struct epad_screen *s = &ep_st[ep_depth - 1];
    if (!t) return;
    if (s->kind == EPAD_QUEUE) {
        mouse_pad_queue(t[5], t[6], vbits);
        if (vbits == 1 && (t[7] & EPAD_T_REPEAT)) { ep_src = bit; ep_vbits = 0; ep_src_row = t[5]; ep_src_col = t[6]; ep_rnext = clock_ticks() + 10; }
        return;
    }
    ep_src = bit; ep_vbits = vbits; ep_src_row = t[5]; ep_src_col = t[6];
    ep_drag = vbits == 1 && (t[7] & EPAD_T_DRAG) && bit == EPAD_A;
    if (ep_drag) {
        ep_drag_lo = t[2]; ep_drag_hi = t[2] + t[4] - 1;
        if (s->drag) s->drag(t[0], &ep_drag_lo, &ep_drag_hi);   /* lane 6.S: a range of its own (the frame: what is seen) */
        ep_drag_step = (t[7] >> 24) & 0x7f; if (!ep_drag_step) ep_drag_step = s->drag_step > 0 ? s->drag_step : 1;
    }
    mouse_pad_place(ep_src_row, ep_src_col);
}

/* the free point kept inside its area, as a target (its frame: a cell round it) */
static void ep_free_point(const struct epad_screen *s, int *t)
{
    if (ep_free_row < s->free_row0) ep_free_row = s->free_row0;
    if (ep_free_row > s->free_row1) ep_free_row = s->free_row1;
    if (ep_free_col < s->free_col0) ep_free_col = s->free_col0;
    if (ep_free_col > s->free_col1) ep_free_col = s->free_col1;
    t[1] = ep_free_row - s->free_dr / 2; t[2] = ep_free_col - s->free_dc / 2; t[3] = s->free_dr; t[4] = s->free_dc;
    t[5] = ep_free_row; t[6] = ep_free_col;
}

/* one step of the pad in a wait; polled: from mouse_poll_buttons.  Returns the pad's mouse buttons. */
static int ep_step(int polled)
{
    struct pf_pad pad; struct epad_screen *s; struct pf_overlay_item it[PF_OVERLAY_MAX];
    unsigned bits, pressed, b; int dx = 0, dy = 0, lx, ly, k, n = 0, vb = 0, rows[EPAD_TMAX], cols[EPAD_TMAX], delay, repeat, row, col, h, w;
    const int *t; int free_t[EPAD_TINTS] = { -1, 0, 0, 1, 1, 0, 0, 0 }, place;
    if (!pf_pad_read || !pf_pad_read(&pad)) {     /* no pad: nothing held, no key, no overlay */
        ep_keys_up(0); ep_src = 0; ep_prev = 0;
        if (ep_novl > 0) ep_overlay(it, 0);
        return 0;
    }
    bits = ep_bits(&pad);
    /* lane 6.P: the pointer is the pad's only at the screen's first step and while the pad is used (a button, a stick out
       of its dead zone): an idle pad leaves it where the mouse put it (docs/gamepad.md: the mouse keeps working next to the
       pad) */
    place = !g_epad_waited || ep_fresh || pad.buttons || pad.axis[PF_PAD_LX] || pad.axis[PF_PAD_LY] || pad.axis[PF_PAD_RX]
            || pad.axis[PF_PAD_RY] || pad.axis[PF_PAD_LTRIG] || pad.axis[PF_PAD_RTRIG];
    if (!place) mouse_pad_idle();               /* the mouse moved the pointer meanwhile: its cursor drawn again */
    if (!g_epad_waited || ep_fresh) {           /* a new wait or screen: what is held now opened it */
        ep_used = bits; ep_stick_used = pad.axis[PF_PAD_LX] || pad.axis[PF_PAD_LY]; g_epad_waited = 1; ep_fresh = 0;
    }
    ep_used &= bits;
    pressed = bits & ~ep_prev & ~ep_used;
    ep_prev = bits;
    bits &= ~ep_used;
    ep_keys_up(bits);
    if (pad.buttons & PF_PAD_LEFT) dx = -1;
    else if (pad.buttons & PF_PAD_RIGHT) dx = 1;
    else if (pad.buttons & PF_PAD_UP) dy = -1;
    else if (pad.buttons & PF_PAD_DOWN) dy = 1;
    else if (ep_stick_used && !pad.axis[PF_PAD_LX] && !pad.axis[PF_PAD_LY]) ep_stick_used = 0;   /* back in the middle */
    else if (!ep_stick_used) {
        lx = pad.axis[PF_PAD_LX]; ly = pad.axis[PF_PAD_LY];
        if ((lx < 0 ? -lx : lx) >= PF_PAD_ONE / 2 && (lx < 0 ? -lx : lx) >= (ly < 0 ? -ly : ly)) dx = lx < 0 ? -1 : 1;
        else if ((ly < 0 ? -ly : ly) >= PF_PAD_ONE / 2) dy = ly < 0 ? -1 : 1;
    }
    delay = pad.step_delay * 2; repeat = (pad.step_repeat > 0 ? pad.step_repeat : 1) * 2;
    if (!ep_depth || ep_st[ep_depth - 1].kind == EPAD_PLAIN) {   /* a click to continue */
        if (ep_novl > 0) ep_overlay(it, 0);
        return ((bits & EPAD_A) ? 1 : 0) | ((bits & (EPAD_B | EPAD_BACK)) ? 2 : 0);
    }
    s = &ep_st[ep_depth - 1];
    if (s->kind == EPAD_KEYS) {
        if (polled) {                           /* a wait for the mouse inside a screen of keys: as above */
            if (ep_novl > 0) ep_overlay(it, 0);
            return ((bits & EPAD_A) ? 1 : 0) | ((bits & (EPAD_B | EPAD_BACK)) ? 2 : 0);
        }
        if (pressed & EPAD_A) ep_key_down(EPAD_A, s->a_scan);
        if (pressed & (EPAD_B | EPAD_BACK)) ep_key_down(pressed & EPAD_B ? EPAD_B : EPAD_BACK, s->b_scan);
        if ((pressed & EPAD_START) && s->start_back) ep_key_down(EPAD_START, s->b_scan);
        if (ep_novl > 0) ep_overlay(it, 0);
        return 0;
    }
    if (s->kind == EPAD_TEXT) {
        int gr = s->grid_row >= 0 ? s->grid_row : 0x120, c = ep_cell;
        if (ep_dir_due(dx, dy, delay, repeat)) {
            if (c >= 40) {                      /* the wide row */
                if (dx) c = 40 + ((c - 40 + dx) % 4 + 4) % 4;
                else if (dy < 0) c = 30 + (c - 40) * 5 / 2;
                else c = (c - 40) * 5 / 2;
            } else if (dx) c = c / EPAD_GRID_COLS * EPAD_GRID_COLS + ((c % EPAD_GRID_COLS + dx) % EPAD_GRID_COLS + EPAD_GRID_COLS) % EPAD_GRID_COLS;
            else if (dy > 0) c = c >= 30 ? 40 + (c % EPAD_GRID_COLS) * 2 / 5 : c + EPAD_GRID_COLS;
            else c = c < EPAD_GRID_COLS ? 40 + (c % EPAD_GRID_COLS) * 2 / 5 : c - EPAD_GRID_COLS;
            ep_cell = c;
        }
        if (pressed & EPAD_A) ep_key_down(EPAD_A, ep_cell == 43 && s->b_scan ? s->b_scan : epad_grid_scan(ep_cell, g_kbd_code_table, 89));
        if (pressed & EPAD_X) ep_key_down(EPAD_X, epad_grid_scan(41, g_kbd_code_table, 89));
        if (pressed & EPAD_Y) ep_key_down(EPAD_Y, epad_grid_scan(40, g_kbd_code_table, 89));
        if (pressed & EPAD_START) ep_key_down(EPAD_START, epad_grid_scan(42, g_kbd_code_table, 89));
        if (pressed & (EPAD_B | EPAD_BACK)) ep_key_down(pressed & EPAD_B ? EPAD_B : EPAD_BACK, s->b_scan ? s->b_scan : epad_grid_scan(43, g_kbd_code_table, 89));
        n = ep_put(it, n, PF_OVL_FILL, 0, PF_OVL_DIM, 36, gr - 2, 248, 12 + 5 * 16 + 6, 0);
        n = ep_put(it, n, PF_OVL_TEXT, 0, PF_OVL_WHITE, 40, gr, 240, 10, "A TYPE X DEL Y SPACE START OK B ESC");
        for (k = 0; k < epad_grid_cells(); k++) {     /* lane 6.S: the highlighted cell's letters framed (the frame round
                                                   what is drawn, not round the cell: a letter is narrower than its cell) */
            epad_grid_place(k, gr, &row, &col, &h, &w);
            n = ep_put(it, n, PF_OVL_TEXT, k == ep_cell ? PF_OVL_TEXT_FRAMED : 0, k == ep_cell ? PF_OVL_HIGHLIGHT : PF_OVL_WHITE, col + 2, row + 2, w - 4, h - 4, epad_grid_label(k));
        }
        ep_overlay(it, n);
        return 0;
    }
    if (s->kind == EPAD_POINT) {                /* a free point and the pointer record's buttons */
        int ft[EPAD_TINTS] = { -1, 0, 0, 1, 1, 0, 0, 0 };
        if (ep_dir_due(dx, dy, delay, repeat)) { ep_free_row += dy * s->free_dr; ep_free_col += dx * s->free_dc; }
        ep_free_point(s, ft);
        if (place) mouse_pad_place(ep_free_row, ep_free_col);
        vb = ((bits & EPAD_A) ? 1 : 0) | ((bits & (EPAD_B | EPAD_BACK)) ? 2 : 0);
        mouse_pad_buttons(vb);
        if (ep_novl > 0) ep_overlay(it, 0);
        return vb;
    }
    /* a screen with targets */
    ep_targets();
    if (s->free_dr) ep_free_point(s, free_t);
    if (ep_src && !(bits & ep_src)) {           /* the button that held the click let go: the pointer back on the highlight */
        ep_src = 0; ep_vbits = 0; ep_drag = 0;
        if ((t = s->free_dr ? free_t : ep_target(ep_k))) mouse_pad_place(t[5], t[6]);   /* lane 6.P: a free point's own place */
    }
    if (ep_src) {
        if (ep_drag && ep_dir_due(dx, 0, delay, repeat) && dx) {     /* a slider: the pointer along it */
            ep_src_col += dx * ep_drag_step;
            if (ep_src_col < ep_drag_lo) ep_src_col = ep_drag_lo;
            if (ep_src_col > ep_drag_hi) ep_src_col = ep_drag_hi;
        }
        if (s->kind == EPAD_QUEUE && (int)(clock_ticks() - ep_rnext) >= 0) { mouse_pad_queue(ep_src_row, ep_src_col, 1); ep_rnext = clock_ticks() + (unsigned)repeat; }
        if (s->kind != EPAD_QUEUE) mouse_pad_place(ep_src_row, ep_src_col);
        vb = ep_vbits;
    } else {
        if (s->free_dr) {                       /* a free point */
            if (ep_dir_due(dx, dy, delay, repeat)) { ep_free_row += dy * s->free_dr; ep_free_col += dx * s->free_dc; }
            ep_free_point(s, free_t);
            if (place) mouse_pad_place(ep_free_row, ep_free_col);
        } else {
            if (ep_dir_due(dx, dy, delay, repeat) && ep_k >= 0) {
                for (k = 0; k < ep_n; k++) { t = ep_target(k); rows[k] = t[5]; cols[k] = t[6]; }
                if (s->list == 1 && dy) { if (ep_k + dy >= 0 && ep_k + dy < ep_n) ep_k += dy; }
                else if (s->list == 2 && dx) { if (ep_k + dx >= 0 && ep_k + dx < ep_n) ep_k += dx; }
                else if (!s->list) ep_k = epad_nav(rows, cols, ep_n, ep_k, dx, dy);
                if (ep_k >= 0) ep_id[ep_depth - 1] = ep_t[ep_k * EPAD_TINTS];
                ep_away = 0;
            }
            if (pressed & EPAD_A) ep_away = 0;
            if ((t = ep_target(ep_k)) && !ep_away && place) mouse_pad_place(t[5], t[6]);
        }
        b = pressed;
        if (b & EPAD_A) { ep_click(EPAD_A, s->free_dr ? free_t : ep_target(ep_k), 1); b &= ~EPAD_A; }
        else if (b & (EPAD_B | EPAD_BACK | (s->start_back ? EPAD_START : 0))) {
            unsigned which = b & EPAD_B ? EPAD_B : b & EPAD_BACK ? EPAD_BACK : EPAD_START;
            b &= ~(EPAD_B | EPAD_BACK | EPAD_START);
            switch (s->back) {
            case EPAD_BACK_RIGHT:
                if (s->kind == EPAD_QUEUE) mouse_pad_queue(s->back_row, s->back_col, 2);
                else { ep_src = which; ep_vbits = 2; ep_src_row = (t = ep_target(ep_k)) ? t[5] : s->back_row; ep_src_col = t ? t[6] : s->back_col; }
                break;
            case EPAD_BACK_TARGET: ep_click(which, ep_target(ep_find(s->back_id)), 1); break;
            case EPAD_BACK_AWAY: mouse_pad_place(s->back_row, s->back_col); ep_away = 1; break;
            case EPAD_BACK_KEY: ep_key_down(which, s->b_scan); break;
            }
        }
        for (k = 0; k < ep_n && b && !ep_src; k++) {   /* a target's own button */
            t = ep_target(k);
            if (EPAD_T_BUTTONS(t[7]) & b) { ep_click(EPAD_T_BUTTONS(t[7]) & b, t, 1); b = 0; }
        }
        if (b && s->extra) s->extra(b, ep_k >= 0 ? ep_t[ep_k * EPAD_TINTS] : -1);
        vb = ep_src ? ep_vbits : 0;
        ep_targets();                           /* what the screen's buttons changed */
    }
    if ((t = s->free_dr ? free_t : ep_target(ep_k))) {   /* lane 6.S: the frame just outside the target's frame (padui.h) */
        int f[4];
        PADOVL_ROUND(t[1], t[2], t[3], t[4], f);
        n = ep_put(it, n, PF_OVL_FRAME, 0, (t[7] & EPAD_T_DIM) ? PF_OVL_DIM : PF_OVL_HIGHLIGHT, f[0], f[1], f[2], f[3], 0);
    }
    if (s->overlay) {                           /* the screen's own items (PADOVL_INTS each) */
        int d[64 * PADOVL_INTS], m = s->overlay(d, 64), j;
        for (j = 0; j < m; j++) {
            const int *e = d + j * PADOVL_INTS;
            n = ep_put(it, n, e[0] == PADOVL_STAR ? PF_OVL_GLYPH : e[0] == PADOVL_FILL ? PF_OVL_FILL : PF_OVL_FRAME, e[0] == PADOVL_STAR ? PF_OVL_STAR : 0,
                       e[2], e[3], e[4], e[5], e[6], 0);
        }
    }
    ep_overlay(it, n);
    return vb;
}

void epad_service(void)
{
    if (ep_skip_service) { ep_skip_service = 0; return; }
    if (!ep_depth || ep_busy || g_epad_off) return;
    /* a screen that polls the mouse (its clicks, a click to continue) is stepped by its polls only: a press read while it
       does something else (a level written, a picture loaded) would be lost */
    if (ep_st[ep_depth - 1].kind == EPAD_CLICKS || ep_st[ep_depth - 1].kind == EPAD_PLAIN) return;
    ep_busy = 1; ep_step(0); ep_busy = 0;
}
int epad_mouse_buttons(int polled)
{
    int vb;
    if (ep_busy || g_epad_off) return 0;
    ep_busy = 1; vb = ep_step(polled); ep_busy = 0;
    ep_skip_service = 1;                        /* the poll's sys_poll_quit right after: this step was it */
    return vb;
}
void epad_push(const struct epad_screen *s)
{
    if (ep_depth >= EPAD_DEPTH) return;
    ep_st[ep_depth] = *s; ep_id[ep_depth] = s->start_id; ep_depth++;
    ep_fresh = 1; ep_src = 0; ep_vbits = 0; ep_drag = 0; ep_cell = 0; ep_ndx = ep_ndy = 0; ep_away = 0;
    if (s->free_dr) { ep_free_row = (s->free_row0 + s->free_row1) / 2; ep_free_col = (s->free_col0 + s->free_col1) / 2; }
}
void epad_pop(void)
{
    struct pf_overlay_item none;
    if (ep_depth <= 0) return;
    ep_depth--;
    ep_keys_up(0); ep_src = 0; ep_vbits = 0; ep_drag = 0; ep_fresh = 1; ep_away = 0;
    if (!ep_depth && ep_novl > 0) ep_overlay(&none, 0);
}
/* the engine's message box (ui_msgbox): mode 1 asks Y / N - A is Y, B (and Start) N; mode 0 waits for a key - A, B and
   Start are space */
void epad_msgbox_push(int mode)
{
    struct epad_screen t;
    memset(&t, 0, sizeof t);
    t.kind = EPAD_KEYS; t.grid_row = -1; t.start_back = 1;
    t.a_scan = mode == 1 ? 0x15 : 0x39; t.b_scan = mode == 1 ? 0x31 : 0x39;
    epad_push(&t);
}
int epad_current(int *id) { if (id) *id = ep_depth && ep_k >= 0 && ep_k < ep_n ? ep_t[ep_k * EPAD_TINTS] : -1; return ep_depth ? ep_st[ep_depth - 1].kind : 0; }
#endif
