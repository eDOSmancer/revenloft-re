/* Fix test (phase 6, lane 6.J; docs/fixes.md FIX_B1131), CODE.2: the game pad's second slice, the pure parts.
   - Step movement's repeat (src/game/ui/movepanel.c pad_step_due, pad_move_map): a stick held acts at its edge, again
     after `delay` world steps, then every `repeat` steps (repeat < 1 as 1; delay 0: never again until it came back).
   - The cursor rule (pad_cursor_next): mouse input shows the cursor, else pad input hides it, else it stays.
   - The focus rule (src/game/world/interact.c pad_focus_pick): none, one, several candidates - the one nearest the
     view's centre (0xa0, 0x84; a column counted twice); stepping left / right in the order by column, then row, then
     index, with wrap at both ends.
   - The buttons (pad_ui_map): a tap acts when released; held `hold` steps on a floor item it opens the chooser, on
     anything else it is a tap at the release; in the chooser a member's direction chooses, A released or B pressed
     cancels, the press is used up until A is let go; LB / RB act on their press only, never while the chooser is open.
   - The aim (lane 6.R, pad_aim_cut): the view columns where a switch or a door is seen cut to the band within the
     tolerance of the view's two middle columns 0x7f, 0x80; none aimed: -1 and the columns kept; else the column of the
     cut range nearest the middle.  The spans are measured on the game's data (docs/REFACTOR.md 6.7 "Status: 6.R"): a
     switch on the facing wall one cell ahead 115 .. 154, one at the texture's left 40 .. 75, a quarter left 76 .. 110,
     the left one two cells ahead 87 .. 103, a side wall while walking past 173 .. 250 or 0 .. 82, a door 24 .. 232.
   - The overlay's platform side (include/pf_overlay.h): the cut to the picture and to the bottom band (rows 0x104 ..),
     glyphs whole or not at all, bad kinds / colours / glyphs / sizes dropped; the point in window pixels.
   Native builds only (manifest option native).  Expected values written by hand (tests/expected-fix/code2/fx1131u.txt).
   covers: pad_step_due pad_cursor_next pad_focus_pick pad_ui_map pad_aim_cut */
#include <stdio.h>
#include "fixes.h"
#include "t.h"
#include "pf_overlay.h"
#include "padui.h"
extern int pad_step_due(int *held, int delay, int repeat);
extern int pad_move_map(int *st, int lx, int ly, int rx, int step, int fwd, int turn, int strafe, int delay, int repeat, int *out);
extern int pad_cursor_next(int hidden, int pad_input, int mouse_input);
extern int pad_focus_pick(const int *cols, const int *rows, int n, int cur, int step);
extern int pad_ui_map(int *st, unsigned bits, int hold, int item, int *member);
extern int pad_aim_cut(int *c0, int *c1, int tol);

static void aim(const char *what, int c0, int c1, int tol)
{
    int a = c0, b = c1, r = pad_aim_cut(&a, &b, tol);
    t_line("aim %-12s %3d .. %3d tol %3d: %4d, columns %3d .. %3d", what, c0, c1, tol, r, a, b);
}

static void due(const char *what, int delay, int repeat, int n)
{
    int held = 0, k; char s[64];
    for (k = 0; k < n && k < 63; k++) s[k] = pad_step_due(&held, delay, repeat) ? 'x' : '.';
    s[k] = 0;
    t_line("due %-10s delay %d repeat %d: %s (counter %d)", what, delay, repeat, s, held);
}

static const char *const act_name[] = { "-", "TAP", "PREV", "NEXT", "CHOOSE", "MEMBER", "CANCEL" };
static int ui[4];
static void bt(const char *what, unsigned bits, int item)
{
    int m = -1, a = pad_ui_map(ui, bits, 4, item, &m);
    t_line("ui %-16s bits %02x item %d: %-6s member %2d (held %2d chooser %d)", what, bits, item, a >= 0 && a <= 6 ? act_name[a] : "?", m, ui[0], ui[1]);
}

static void clip(const char *what, int kind, int glyph, int colour, int col, int row, int w, int h)
{
    struct pf_overlay_item it; int r;
    it.kind = kind; it.glyph = glyph; it.colour = colour; it.col = col; it.row = row; it.w = w; it.h = h;
    r = pf_overlay_clip(&it);
    t_line("clip %-14s -> %d at %d %d size %d %d", what, r, it.col, it.row, it.w, it.h);
}

int main(void)
{
    int k, st[3] = { 0, 0, 0 }, out[3], x, y;
    static const int c3[] = { 0xb4, 0xa0, 0xaa }, r3[] = { 0x84, 0xa2, 0x84 };   /* d = 1600, 900, 400 */
    static const int c5[] = { 0x60, 0xd0, 0x60, 0x20, 0x11f }, r5[] = { 0x84, 0x84, 0x40, 0x84, 0x84 };   /* order by column, then row: 3, 2, 0, 1, 4 */
    t_check("fix.B1131 switch on", FIX_B1131, 1);
    due("keyboard", 5, 1, 12);
    due("slow", 3, 2, 12);
    due("none", 0, 1, 6);
    due("repeat0", 2, 0, 6);
    due("delay1", 1, 1, 4);
    /* the repeat in pad_move_map: the left stick held ahead for 8 steps, then the right one for 4 (step movement) */
    for (k = 0; k < 8; k++) {
        pad_move_map(st, 0, -1024, 0, 1, 120, 160, 160, 3, 2, out);
        t_line("map.step held %d: fwd %4d turn %4d strafe %4d", k, out[0], out[1], out[2]);
    }
    pad_move_map(st, 0, 0, 0, 1, 120, 160, 160, 3, 2, out);
    t_line("map.step centre: fwd %4d turn %4d strafe %4d", out[0], out[1], out[2]);
    for (k = 0; k < 4; k++) {
        pad_move_map(st, 0, 0, -700, 1, 120, 160, 160, 3, 2, out);
        t_line("map.step turn %d: fwd %4d turn %4d strafe %4d", k, out[0], out[1], out[2]);
    }
    for (k = 0; k < 3; k++) {               /* outside step movement the value is given every step, the counter runs */
        pad_move_map(st, 0, -512, 0, 0, 120, 160, 160, 3, 2, out);
        t_line("map.free %d: fwd %4d turn %4d strafe %4d", k, out[0], out[1], out[2]);
    }
    for (k = 0; k < 8; k++) t_line("cursor hidden %d pad %d mouse %d -> %d", k >> 2, (k >> 1) & 1, k & 1, pad_cursor_next(k >> 2, (k >> 1) & 1, k & 1));
    t_line("focus none: %d", pad_focus_pick(c3, r3, 0, -1, 0));
    t_line("focus one: %d, one left: %d, one right: %d", pad_focus_pick(c3, r3, 1, -1, 0), pad_focus_pick(c3, r3, 1, 0, -1), pad_focus_pick(c3, r3, 1, 0, 1));
    t_line("focus nearest of three: %d; of the first two: %d", pad_focus_pick(c3, r3, 3, -1, 0), pad_focus_pick(c3, r3, 2, -1, 0));
    t_line("focus keep 0: %d; out of range 7: %d", pad_focus_pick(c3, r3, 3, 0, 0), pad_focus_pick(c3, r3, 3, 7, 0));
    for (k = 0, x = 3; k < 6; k++) { x = pad_focus_pick(c5, r5, 5, x, 1); t_line("focus right %d: %d", k, x); }
    for (k = 0, x = 3; k < 6; k++) { x = pad_focus_pick(c5, r5, 5, x, -1); t_line("focus left %d: %d", k, x); }
    t_line("focus right from none: %d; left from none: %d", pad_focus_pick(c5, r5, 5, -1, 1), pad_focus_pick(c5, r5, 5, -1, -1));
    aim("ahead", 115, 154, 28);
    aim("tex.left", 40, 75, 28);
    aim("quarter", 76, 110, 28);
    aim("left.two", 87, 103, 28);
    aim("side.right", 173, 250, 28);
    aim("side.left", 0, 82, 28);
    aim("edge.out.r", 157, 200, 28);
    aim("edge.in.r", 156, 200, 28);
    aim("edge.out.l", 0, 98, 28);
    aim("edge.in.l", 0, 99, 28);
    aim("right.of", 130, 140, 28);
    aim("tol0.left", 0, 127, 0);
    aim("tol0.right", 128, 200, 0);
    aim("tol0.out.r", 129, 200, 0);
    aim("tol0.out.l", 0, 126, 0);
    aim("tol.neg", 100, 127, -5);
    aim("tol.all", 0, 255, 128);
    aim("door.tol0", 24, 232, 0);
    bt("idle", 0, 1);
    bt("a.down", PADUI_INTERACT, 1);
    bt("a.held", PADUI_INTERACT, 1);
    bt("a.up.tap", 0, 1);
    bt("a.down", PADUI_INTERACT, 1);
    bt("a.held", PADUI_INTERACT, 1);
    bt("a.held", PADUI_INTERACT, 1);
    bt("a.hold.chooser", PADUI_INTERACT, 1);
    bt("chooser.wait", PADUI_INTERACT, 1);
    bt("chooser.lb", PADUI_INTERACT | PADUI_PREV, 1);
    bt("chooser.member2", PADUI_INTERACT | PADUI_MEMBER(2), 1);
    bt("used.up", PADUI_INTERACT, 1);
    bt("a.up.nothing", 0, 1);
    for (k = 0; k < 4; k++) bt("a.hold", PADUI_INTERACT, 1);
    bt("chooser.a.up", 0, 1);
    for (k = 0; k < 4; k++) bt("a.hold", PADUI_INTERACT, 1);
    bt("chooser.b", PADUI_INTERACT | PADUI_CANCEL, 1);
    bt("a.after.b", PADUI_INTERACT, 1);
    bt("a.up", 0, 1);
    for (k = 0; k < 4; k++) bt("a.hold.noitem", PADUI_INTERACT, 0);
    bt("a.hold.long", PADUI_INTERACT, 0);
    bt("a.up.tap", 0, 0);
    bt("lb", PADUI_PREV, 1);
    bt("lb.held", PADUI_PREV, 1);
    bt("rb.too", PADUI_PREV | PADUI_NEXT, 1);
    bt("none", 0, 1);
    bt("member.alone", PADUI_MEMBER(0), 1);
    { int m = -1, a; ui[0] = ui[1] = ui[2] = 0; a = pad_ui_map(ui, PADUI_INTERACT, 0, 1, &m);
      t_line("ui hold0: %s (chooser %d)", act_name[a], ui[1]); ui[0] = ui[1] = ui[2] = 0; }
    clip("band", PF_OVL_FRAME, 0, PF_OVL_HIGHLIGHT, 4, 0x112, 0x34, 0x78);
    clip("over.view", PF_OVL_FRAME, 0, PF_OVL_WHITE, 10, 0xf0, 20, 0x30);
    clip("in.view", PF_OVL_FILL, 0, PF_OVL_DIM, 10, 0x20, 20, 0x30);
    clip("edges", PF_OVL_FILL, 0, PF_OVL_HIGHLIGHT, -8, 0x180, 340, 0x30);
    clip("glyph", PF_OVL_GLYPH, PF_OVL_ARROW_UP, PF_OVL_HIGHLIGHT, 0x11, 0x151, 0x0e, 0x1c);
    clip("glyph.half", PF_OVL_GLYPH, PF_OVL_DIGIT_0 + 3, PF_OVL_HIGHLIGHT, 0x11, 0xfc, 0x0e, 0x1c);
    clip("glyph.bad", PF_OVL_GLYPH, PF_OVL_DIGIT_0 + 10, PF_OVL_HIGHLIGHT, 0x11, 0x151, 0x0e, 0x1c);
    clip("kind.bad", PF_OVL_MARK + 1, 0, PF_OVL_HIGHLIGHT, 4, 0x112, 0x34, 0x78);   /* lane 6.K: kinds 4, 5 are the image and the text; lane 6.L: 6 the mark */
    clip("colour.bad", PF_OVL_FRAME, 0, PF_OVL_COLOURS, 4, 0x112, 0x34, 0x78);
    clip("empty", PF_OVL_FRAME, 0, PF_OVL_WHITE, 4, 0x112, 0, 0x78);
    pf_overlay_to_window(160, 200, 0, 0, 1280, 800, &x, &y); t_line("window 160 200 in 1280 x 800: %d %d", x, y);
    pf_overlay_to_window(0x10c, 0x112, 80, 0, 1440, 1080, &x, &y); t_line("window 0x10c 0x112 in 1440 x 1080 at 80: %d %d", x, y);
    return t_done();
}
