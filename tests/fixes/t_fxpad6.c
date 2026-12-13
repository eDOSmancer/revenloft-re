/* Fix test (phase 6, lane 6.O; docs/fixes.md FIX_B1131), CODE.2: the game pad's sixth slice, the pure parts of the engine's
   pad on the game's own screens (src/engine/input/events.c, include/engpad.h).
   - The highlight's move among a screen's targets (epad_nav): the nearest target whose click point lies in the pushed
     direction within a cone of twice the distance along (along plus twice across; a column counts as two rows), one axis
     only (the horizontal one when both are pushed), none: where it was; no targets: -1; a bad current one: the first.
   - The letter grid of a text entry: 40 cells of the keys the game takes and four wide ones (space, Backspace, Enter, Esc),
     each cell's label, the scan code whose code in the key table is its character (the key the cell presses), the cells'
     places for a grid at a given row.
   - (lane 6.P) The machinery of a wait (epad_push / epad_pop, epad_mouse_buttons - a poll of mouse_poll_buttons -,
     epad_service - a poll of sys_poll_quit -, epad_msgbox_push, epad_current) against a scripted pad (this file's reader of
     include/pf_pad.h) with the platform's and the program's ends recorded (pf_host_key, mouse_pad_place - logged when the
     point changes -, mouse_pad_queue, mouse_pad_buttons, pf_overlay_set; clock_ticks this file's counter): one line per
     step - what the poll returned, the screen's kind and highlighted id, what the step did.  Sections: keys (a key pressed
     at the button's press and let go at its release, again at a second press, Start as B, A's key, let go at a pop; the
     engine's message box), list (a vertical list moves on up / down only, a horizontal one on left / right only - the
     other axis does nothing), click (the buttons held at a push used up; A the left button at the highlight while held,
     the pointer back at the release; B the right one; a direction to the nearest target; B as a target clicked, as a key,
     a target's own button, the buttons left to the screen), drag (a slider while A is held, kept inside its frame),
     repeat (a held direction: at its edge, then after the delay and every repeat, never before eight steps), stick (the
     left stick past half way), queue (A a queued click, held: again at the repeat; B a right click at the screen's
     point), ids (the highlight found again by its id when the screen's targets change their order, and kept while it is
     missing for a moment - the start one meanwhile), free (a free point moved inside its area, A there, B a target), text (the letter grid: moves,
     wraps, the wide row, A types the cell, X / Y / Start / B, a screen's own Esc key), point (the lens: the pointer moved,
     A in the pointer record), plain (no screen: A / B / Back as the mouse buttons; a new wait uses up what is held; the
     waits off), service (a screen that polls the mouse is not stepped by sys_poll_quit; the poll's own sys_poll_quit
     skipped), mouse (lane 6.P: an idle pad leaves the pointer where the mouse put it - on a screen of targets, a free point,
     the lens - until the pad's next input), nopad (the pad gone: its keys let go, the overlay taken away).
   Native builds only (manifest option native).  Expected values written by hand (tests/expected-fix/code2/fx1131s.txt).
   covers: epad_nav epad_grid_cells epad_grid_label epad_grid_scan epad_grid_place epad_push epad_pop epad_mouse_buttons epad_service epad_msgbox_push epad_current epad_key */
#include <stdio.h>
#include <string.h>
#include "fixes.h"
#include "t.h"
#include <stdarg.h>
#include "engpad.h"
#include "pf_pad.h"
#include "pf_overlay.h"
#include "padui.h"

/* the game's key table (src/engine/input/keystate_data.c g_kbd_code_table), copied: scan code -> code (the engine's
   letter grid reads it under its own name) */
int g_kbd_code_table[89] = {
    0, 0x1b, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x30, 0x2d, 0x3d, 8, 9,
    0x51, 0x57, 0x45, 0x52, 0x54, 0x59, 0x55, 0x49, 0x4f, 0x50, 0x5b, 0x5d, 0xd, 0x11d, 0x41, 0x53,
    0x44, 0x46, 0x47, 0x48, 0x4a, 0x4b, 0x4c, 0x3b, 0x27, 0x60, 0x12a, 0x5c, 0x5a, 0x58, 0x43, 0x56,
    0x42, 0x4e, 0x4d, 0x2c, 0x2e, 0x2f, 0x136, 0x2a, 0x138, 0x20, 0x13a, 0x13b, 0x13c, 0x13d, 0x13e, 0x13f,
    0x140, 0x141, 0x142, 0x143, 0x144, 0x145, 0x146, 0x147, 0x148, 0x149, 0x14a, 0x14b, 0x14c, 0x14d, 0x14e, 0x14f,
    0x150, 0x151, 0x152, 0x153, 0, 0x154, 0, 0x157, 0x158 };
#define codes g_kbd_code_table
/* two rows of three targets: (10,10) (10,50) (10,90) / (30,10) (30,50) (30,90) */
static const int rows[6] = { 10, 10, 10, 30, 30, 30 }, cols[6] = { 10, 50, 90, 10, 50, 90 };
static const int crow[2] = { 0, 100 }, ccol[2] = { 0, 10 };
static void nav(const char *what, int cur, int dx, int dy) { t_line("nav %-14s %d -> %d", what, cur, epad_nav(rows, cols, 6, cur, dx, dy)); }
static void cell(int k)
{
    int r, c, h, w;
    epad_grid_place(k, 100, &r, &c, &h, &w);
    t_line("cell %2d %-5s scan %2d at %3d %3d size %2d %2d", k, epad_grid_label(k), epad_grid_scan(k, codes, 89), r, c, h, w);
}

/* ------------------------------------------------------------------ the machinery (lane 6.P) */
static struct pf_pad padst; static int pad_on = 1;
static int rd(struct pf_pad *p) { if (!pad_on) return 0; *p = padst; p->present = 1; return 1; }
int (*pf_pad_read)(struct pf_pad *pad) = rd;
static char evb[600]; static int prow = -1, pcol = -1;
static void ev(const char *fmt, ...)
{
    va_list a; size_t l = strlen(evb);
    if (l > sizeof evb - 80) return;
    va_start(a, fmt); vsprintf(evb + l, fmt, a); va_end(a);
}
void pf_host_key(int scan) { ev(" key %02x", scan); }
void mouse_pad_place(int row, int col) { if (row != prow || col != pcol) ev(" at %d %d", row, col); prow = row; pcol = col; }
void mouse_pad_queue(int row, int col, int buttons) { ev(" queue %d %d %d", row, col, buttons); }
void mouse_pad_buttons(int buttons) { if (buttons) ev(" record %d", buttons); }
void mouse_pad_idle(void) { }
static unsigned tick = 1000, tick_step;
unsigned clock_ticks(void) { return tick; }
static int ovl_n = -1; static struct pf_overlay_item ovl[PF_OVERLAY_MAX];
static void ovl_set(const struct pf_overlay_item *it, int n)
{
    int k, stars = 0, fills = 0, texts = 0, frames = 0, scr = 0;
    ovl_n = n; if (n > 0) memcpy(ovl, it, sizeof it[0] * (size_t)(n < PF_OVERLAY_MAX ? n : PF_OVERLAY_MAX));
    for (k = 0; k < n; k++) {
        if (it[k].kind == PF_OVL_GLYPH && it[k].glyph == PF_OVL_STAR) stars++;
        if (it[k].kind == PF_OVL_FILL) fills++;
        if (it[k].kind == PF_OVL_TEXT) texts++;
        if (it[k].kind == PF_OVL_FRAME) frames++;
        scr += it[k].screen;
    }
    ev(" ovl %d", n);
    if (n > 0) ev(" (%d frames %d fills %d texts %d stars, %d screen; first kind %d colour %d at %d %d size %d %d", frames, fills, texts, stars, scr,
                  it[0].kind, it[0].colour, it[0].col, it[0].row, it[0].w, it[0].h);
    if (n > 1) ev("; last kind %d colour %d at %d %d size %d %d", it[n - 1].kind, it[n - 1].colour, it[n - 1].col, it[n - 1].row, it[n - 1].w, it[n - 1].h);
    for (k = 0; k < n; k++)                 /* lane 6.S: the letter grid's highlight - the cell's text framed */
        if (it[k].kind == PF_OVL_TEXT && it[k].glyph == PF_OVL_TEXT_FRAMED) ev("; framed '%s' colour %d at %d %d size %d %d", it[k].text, it[k].colour, it[k].col, it[k].row, it[k].w, it[k].h);
    if (n > 0) ev(")");
}
void (*pf_overlay_set)(const struct pf_overlay_item *items, int n) = ovl_set;

/* the pad's program: a step's buttons by letters - . none, a A, B B, s Start, x X, y Y, l LB, r RB, k Back, L U D R the D-pad,
   j the left stick to the right past half way (600), J short of it (400); mode m: a poll of mouse_poll_buttons, v: one of
   sys_poll_quit */
static const char *sect = "";
static void st(const char *spec, int service)
{
    unsigned b = 0; int lx = 0, r = 0, id, kind; const char *c;
    for (c = spec; *c; c++) switch (*c) {
        case 'a': b |= PF_PAD_A; break; case 'B': b |= PF_PAD_B; break; case 's': b |= PF_PAD_START; break;
        case 'x': b |= PF_PAD_X; break; case 'y': b |= PF_PAD_Y; break; case 'l': b |= PF_PAD_LB; break;
        case 'r': b |= PF_PAD_RB; break; case 'k': b |= PF_PAD_BACK; break; case 'L': b |= PF_PAD_LEFT; break;
        case 'U': b |= PF_PAD_UP; break; case 'D': b |= PF_PAD_DOWN; break; case 'R': b |= PF_PAD_RIGHT; break;
        case 'j': lx = 600; break; case 'J': lx = 400; break;
    }
    padst.buttons = b; padst.axis[PF_PAD_LX] = lx; evb[0] = 0;
    tick += tick_step;
    if (service) epad_service(); else r = epad_mouse_buttons(1);
    kind = epad_current(&id);
    t_line("%-7s %c %-4s ret %d kind %d id %d%s", sect, service ? 'v' : 'm', spec, r, kind, id, evb);
}
static void m(const char *spec) { st(spec, 0); }
static void v(const char *spec) { st(spec, 1); }
static void push(const struct epad_screen *s) { evb[0] = 0; epad_push(s); t_line("%-7s push kind %d%s", sect, s->kind, evb); }
static void pop(void) { evb[0] = 0; epad_pop(); t_line("%-7s pop%s", sect, evb); }
#define T8(o, n, id_, r, c, h, w, cr, cc, fl) do { int *e_ = (o) + EPAD_TINTS * (n); e_[0] = id_; e_[1] = r; e_[2] = c; e_[3] = h; e_[4] = w; e_[5] = cr; e_[6] = cc; e_[7] = fl; } while (0)
/* a column of three (the list's and the clicks' screen): 10 (20,100), 11 (50,140), 12 (80,100) */
static int tg_col(int *o, int max) { (void)max; T8(o, 0, 10, 10, 80, 20, 40, 20, 100, 0); T8(o, 1, 11, 40, 120, 20, 40, 50, 140, 0); T8(o, 2, 12, 70, 80, 20, 40, 80, 100, EPAD_T_DIM); return 3; }
/* a row of three and one below the middle: 0 (20,20), 1 (20,60), 2 (20,100), 3 (60,60) */
static int tg_row(int *o, int max) { (void)max; T8(o, 0, 0, 10, 10, 20, 20, 20, 20, 0); T8(o, 1, 1, 10, 50, 20, 20, 20, 60, 0); T8(o, 2, 2, 10, 90, 20, 20, 20, 100, 0); T8(o, 3, 3, 50, 50, 20, 20, 60, 60, 0); return 4; }
static int ov_row(int *o, int max) { int *e = o; (void)max; e[0] = PADOVL_STAR; e[1] = 0; e[2] = PF_OVL_HIGHLIGHT; e[3] = 5; e[4] = 6; e[5] = 7; e[6] = 8; e += PADOVL_INTS;
    e[0] = PADOVL_FILL; e[1] = 0; e[2] = PF_OVL_DIM; e[3] = 1; e[4] = 2; e[5] = 3; e[6] = 4; return 2; }
/* the clicks' screen with a target of its own button (LB) and a slider (dragged by 8 columns, frame columns 100 .. 139) */
static int tg_btn(int *o, int max) { (void)max; T8(o, 0, 20, 100, 10, 10, 10, 105, 15, EPAD_T_BUTTON(EPAD_LB)); T8(o, 1, 21, 120, 100, 20, 40, 130, 110, EPAD_T_DRAG | EPAD_T_STEP(8)); return 2; }
/* five in a row (the repeat) */
static int tg_five(int *o, int max) { int k; (void)max; for (k = 0; k < 5; k++) T8(o, k, k, 10, 10 + 40 * k, 20, 20, 20, 20 + 40 * k, 0); return 5; }
/* the queue: 30 repeats (100,200), 31 does not (100,250) */
static int tg_q(int *o, int max) { (void)max; T8(o, 0, 30, 95, 195, 10, 10, 100, 200, EPAD_T_REPEAT); T8(o, 1, 31, 95, 245, 10, 10, 100, 250, 0); return 2; }
/* the ids: 40 41 42 in a row, reversed (flip 1), without 41 (flip 2) */
static int flip;
static int tg_ids(int *o, int max)
{
    static const int cc[3] = { 20, 60, 100 }; int ids[3] = { 40, 41, 42 }, k, n = 0; (void)max;
    if (flip == 1) { ids[0] = 42; ids[2] = 40; }
    for (k = 0; k < 3; k++) { if (flip == 2 && ids[k] == 41) continue; T8(o, n, ids[k], 10, cc[n] - 10, 20, 20, 20, cc[n], 0); n++; }
    return n;
}
/* a free point's screen: its cancel target 1000 */
static int tg_free(int *o, int max) { (void)max; T8(o, 0, 1000, 0, 0, 10, 10, 5, 5, 0); return 1; }
static int extra_got(unsigned pressed, int id) { ev(" extra %03x id %d", pressed, id); return 1; }

static void machinery(void)
{
    const struct epad_screen keys = { .kind = EPAD_KEYS, .a_scan = 0x1c, .b_scan = 0x01, .start_back = 1, .grid_row = -1 };
    const struct epad_screen vlist = { .kind = EPAD_CLICKS, .list = 1, .back = EPAD_BACK_RIGHT, .start_id = -1, .grid_row = -1, .targets = tg_col };
    const struct epad_screen hlist = { .kind = EPAD_CLICKS, .list = 2, .back = EPAD_BACK_AWAY, .back_row = 0x80, .back_col = 0xa0, .start_back = 1, .start_id = -1, .grid_row = -1, .targets = tg_row, .overlay = ov_row };
    const struct epad_screen clicks = { .kind = EPAD_CLICKS, .back = EPAD_BACK_RIGHT, .start_id = 11, .grid_row = -1, .targets = tg_col, .extra = extra_got };
    const struct epad_screen btarget = { .kind = EPAD_CLICKS, .back = EPAD_BACK_TARGET, .back_id = 12, .start_id = -1, .grid_row = -1, .targets = tg_col };
    const struct epad_screen bkey = { .kind = EPAD_CLICKS, .back = EPAD_BACK_KEY, .b_scan = 0x10, .start_id = -1, .grid_row = -1, .targets = tg_col };
    const struct epad_screen btn = { .kind = EPAD_CLICKS, .back = EPAD_BACK_NONE, .start_id = 21, .drag_step = 3, .grid_row = -1, .targets = tg_btn };
    const struct epad_screen five = { .kind = EPAD_CLICKS, .back = EPAD_BACK_NONE, .start_id = -1, .grid_row = -1, .targets = tg_five };
    const struct epad_screen queue = { .kind = EPAD_QUEUE, .back = EPAD_BACK_RIGHT, .back_row = 0x60, .back_col = 0x60, .start_id = -1, .grid_row = -1, .targets = tg_q };
    const struct epad_screen ids = { .kind = EPAD_CLICKS, .back = EPAD_BACK_NONE, .start_id = 42, .grid_row = -1, .targets = tg_ids };
    const struct epad_screen freep = { .kind = EPAD_CLICKS, .back = EPAD_BACK_TARGET, .back_id = 1000, .start_id = -1, .grid_row = -1, .targets = tg_free,
                                       .free_dr = 4, .free_dc = 6, .free_row0 = 10, .free_row1 = 90, .free_col0 = 20, .free_col1 = 100 };
    const struct epad_screen text = { .kind = EPAD_TEXT, .grid_row = 0x100 };
    const struct epad_screen textb = { .kind = EPAD_TEXT, .b_scan = 0x0e, .grid_row = -1 };
    const struct epad_screen plain_ = { .kind = EPAD_PLAIN, .grid_row = -1 };
    const struct epad_screen lens = { .kind = EPAD_POINT, .grid_row = -1, .free_dr = 8, .free_dc = 4, .free_row0 = 0, .free_row1 = 0x18f, .free_col0 = 0, .free_col1 = 0x13f };
    int k, id;
    padst.step_delay = 5; padst.step_repeat = 1;         /* the defaults: the delay 10 ticks, the repeat 2 */
    sect = "keys";                                       /* gap a of lane 6.O: a key the pad presses is let go */
    push(&keys);
    v("B"); v("B"); v("."); v("B"); v("B"); v("."); v("B"); v("."); v("s"); v("."); v("a"); v("."); v("B");
    pop();
    epad_msgbox_push(1); t_line("keys    msgbox 1 (A held as it opens)");
    v("a"); v("."); v("a"); v("."); v("B"); v("."); v("s"); v(".");
    pop();
    epad_msgbox_push(0); t_line("keys    msgbox 0");
    v("."); v("a"); v("."); v("B"); v(".");
    pop();
    sect = "list";                                       /* gap b: the other axis does nothing */
    push(&vlist);
    m("."); m("R"); m("."); m("D"); m("."); m("D"); m("."); m("D"); m("."); m("U"); m("."); m("L"); m("."); m("j"); m(".");
    pop();
    push(&hlist);
    m("."); m("R"); m("."); m("D"); m("."); m("R"); m("."); m("R"); m("."); m("L"); m("."); m("U"); m(".");
    m("B"); m("B"); m("."); m("R"); m("."); m("s"); m("s"); m("."); m("a"); m(".");
    pop();
    sect = "click";
    push(&clicks);
    m("a"); m("a"); m("."); m("a"); m("a"); m("."); m("B"); m("B"); m("."); m("L"); m("."); m("y"); m("."); m("x"); m(".");
    pop();
    push(&btarget);
    m("."); m("B"); m("B"); m("."); m("D"); m("."); m("D"); m(".");
    pop();
    push(&bkey);
    m("."); m("B"); m("."); m("k"); m(".");
    pop();
    push(&btn);
    m("."); m("l"); m("l"); m("."); m("a"); m(".");
    sect = "drag";
    m("a"); m("aR"); m("a"); m("aR"); m("a"); m("aR"); m("a"); m("aR"); m("a"); m("aL"); m("."); m("R"); m(".");
    pop();
    sect = "repeat";
    push(&five);
    m(".");
    for (k = 0; k < 13; k++) { tick++; padst.buttons = PF_PAD_RIGHT; evb[0] = 0; epad_mouse_buttons(1); epad_current(&id); t_line("repeat  m R held %2d (tick +%d) id %d", k, k + 1, id); }
    m(".");
    tick_step = 5;                                       /* a fast clock (lock step): still eight steps */
    for (k = 0; k < 9; k++) { padst.buttons = PF_PAD_LEFT; evb[0] = 0; tick += 5; epad_mouse_buttons(1); epad_current(&id); t_line("repeat  m L held %2d (tick +%d) id %d", k, 5 * (k + 1), id); }
    tick_step = 0;
    m(".");
    sect = "stick";
    m("J"); m("."); m("j"); m("j"); m("."); m("j"); m(".");
    pop();
    sect = "queue";
    push(&queue);
    m("."); m("a");
    for (k = 0; k < 6; k++) { tick += 4; m("a"); }
    m("."); m("R"); m("."); m("a"); tick += 30; m("a"); m("."); m("B"); m(".");
    pop();
    sect = "ids";
    push(&ids);
    m("."); m("L"); m(".");
    flip = 1; m("."); flip = 2; m("."); flip = 0; m("."); flip = 1; m("L"); m("."); flip = 0;
    pop();
    sect = "free";
    push(&freep);
    m("."); m("R"); m("."); m("U"); m(".");
    for (k = 0; k < 12; k++) { m("U"); m("."); }
    m("a"); m("."); m("B"); m(".");
    pop();
    sect = "text";
    push(&text);
    m("."); m("a"); m("."); m("R"); m("."); m("a"); m("."); m("L"); m("."); m("L"); m("."); m("a"); m("."); m("U"); m("."); m("a"); m(".");
    m("D"); m("."); m("x"); m("."); m("y"); m("."); m("s"); m("."); m("B"); m("."); m("D"); m("."); m("D"); m("."); m("D"); m("."); m("D"); m("."); m("R"); m(".");
    pop();
    push(&textb);
    m("."); m("B"); m("."); m("U"); m("."); m("R"); m("."); m("R"); m("."); m("R"); m("."); m("a"); m(".");
    pop();
    sect = "point";
    push(&lens);
    v("."); v("R"); v("."); v("D"); v("."); v("a"); v("."); v("B"); v(".");
    pop();
    sect = "plain";
    g_epad_waited = 0; m("a"); m("."); m("a"); m("."); m("B"); m("."); m("k"); m("."); m("aB"); m(".");
    g_epad_waited = 0; m("B"); m("B"); m(".");
    g_epad_off = 1; m("a"); m("."); g_epad_off = 0;
    push(&vlist); m("."); t_line("plain   (a page of speech over the list)");
    push(&plain_);
    m("."); m("a"); m("."); pop(); m(".");
    push(&plain_); m("."); m("a"); pop(); t_line("plain   (popped with A held: the list below does not take it)"); m("a"); m("."); pop();
    push(&plain_); m("."); m("a"); pop(); t_line("plain   (popped with A held, no screen below: A is not the left button until let go)"); m("a"); m("."); m("a"); m(".");
    sect = "service";
    push(&vlist);
    m("."); v("D"); v("."); v("D"); m("."); m("D"); v("."); v("."); v("U"); v(".");
    pop();
    push(&keys);
    m("."); v("B"); v("B"); v(".");
    pop();
    sect = "mouse";                                      /* lane 6.P: an idle pad leaves the pointer to the mouse */
    push(&vlist); m("."); prow = pcol = -1; t_line("mouse   (the mouse moved the pointer)"); m("."); m("."); m("D"); m("."); prow = pcol = -1; m("a"); m("."); pop();
    push(&freep); m("."); prow = pcol = -1; t_line("mouse   (the mouse moved the pointer)"); m("."); m("R"); m("."); m("a"); m("."); pop();
    push(&lens); v("."); v("."); prow = pcol = -1; t_line("mouse   (the mouse moved the pointer)"); v("."); v("U"); v("."); pop();
    sect = "nopad";
    push(&keys);
    v("."); v("B"); pad_on = 0; v("B"); pad_on = 1; v("."); pop();
    push(&vlist); m("."); pad_on = 0; m("."); pad_on = 1; m("."); pop();
}

int main(void)
{
    t_check("fix.B1131 switch on", FIX_B1131, 1);
    nav("0 right", 0, 1, 0);
    nav("0 down", 0, 0, 1);
    nav("1 left", 1, -1, 0);
    nav("2 right", 2, 1, 0);
    nav("4 up", 4, 0, -1);
    nav("3 right+up", 3, 1, -1);
    nav("4 none", 4, 0, 0);
    nav("bad cur", 7, 1, 0);
    t_line("nav no targets -> %d", epad_nav(rows, cols, 0, 0, 1, 0));
    t_line("nav cone right -> %d", epad_nav(crow, ccol, 2, 0, 1, 0));
    t_line("nav cone down -> %d", epad_nav(crow, ccol, 2, 0, 0, 1));
    t_line("grid cells %d", epad_grid_cells());
    cell(0); cell(13); cell(25); cell(26); cell(36); cell(39); cell(40); cell(41); cell(42); cell(43);
    t_line("cell 44 label '%s' scan %d; cell -1 label '%s'", epad_grid_label(44), epad_grid_scan(44, codes, 89), epad_grid_label(-1));
    t_line("cell 0 scan in a short table %d", epad_grid_scan(0, codes, 20));
    machinery();
    return t_done();
}
