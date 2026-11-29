/* Class 1 / 2 unit test, CODE.2: the small clock and mouse-zone functions of m29c80 (unmodified object): the clock hook
   clock_tick_hook (deferred double click, game clock), clock_game_ticks, the clock run-state stack clock_state_push /
   clock_state_pop (14 entries), mouse_get_clamped (clamping of the mouse position to the move panel / view zone),
   mouse_begin_view_click and mouse_click_move (hit test over the game's own zone tables g_move_panel_zones and
   g_view_click_zones, set from the exact image's data).  Fakes that record their arguments: pf_ticks, ui_click_push,
   move_set_limit, move_reset_limits, pf_mouse_set_pos.  The module's data and bss are CRC'd before and after each case
   without the objects the function may write ("nothing else changed"), as are the data stubs of other modules. */
#include <stdio.h>
#include <string.h>
#include "t.h"
/* branch-review: mouse_click_move CODE2 (4.G3)
 *   source: src/game/ui/movepanel.c at phase3; case ids of tests/expected/code2/clock1.txt (click.mode<k>: a sweep over the screen,
 *   k: 0 panel mode, 1 view mode, 2 view mode with a leftover zone value, 3 panel mode again on another raster - per point the two
 *   flags, the intent and the log in the CRC; `panel zone i` / `view zone i`: the corners and the centre of each zone)
 *   if#1    !g_view_zone_active && the panel rectangle (four bounds): taken click.mode0 panel; a point outside click.mode0; view active click.mode1
 *   loop#1  i < 7: early exit (the zone found) panel (zones 0 .. 6); exit at the bound click.mode0 (a point of the rectangle in no zone)
 *   if#2    the zone's four bounds: all hold panel (zone i at its corner); one fails click.mode0 click.mode3
 *   if#3    g_view_zone_active && the view rectangle (four bounds): taken click.mode1 click.mode2 view; a point outside click.mode1; inactive click.mode0
 *   loop#2  i < 8: early exit (the zone found) view (zones 0 .. 7); exit at the bound click.mode1 (a point of the view in no zone)
 *   if#4    the zone's four bounds: all hold view (both corners and the centre of each zone); one fails click.mode1 click.mode2
 *   case#1  0: view (zone 0: lim(0,..) lim(1,..))
 *   case#2  1: view (zone 1: lim(0,..))
 *   case#3  2: view (zone 2: lim(0,..) lim(1,..) from the lower edge)
 *   case#4  3: view (zone 3: lim(1,..))
 *   case#5  4: view (zone 4: lim(1,..) from the lower edge)
 *   case#6  5: view (zone 5: lim(2,..))
 *   case#7  6: view (zone 6: lim(0,..) from the right edge)
 *   case#8  7: view (zone 7: lim(2,..) from the lower edge)
 *   mutate-branches: 21 of 21 killed (CONFIG=reference)
 */
/* covers: clock_tick_hook clock_game_ticks clock_state_push clock_state_pop mouse_get_clamped mouse_begin_view_click mouse_click_move */
extern void clock_tick_hook(void), clock_state_push(int), clock_state_pop(void), mouse_begin_view_click(void), mouse_click_move(int, int);
extern int clock_game_ticks(void), mouse_get_clamped(short *, short *, short *);
extern unsigned char g_click_defer_pending, g_clock_state_depth, g_clock_state_stack[16];
extern unsigned g_click_defer_deadline;
extern int g_click_defer_row, g_click_defer_col, g_clock_running, g_game_clock;
extern short g_move_panel_active, g_view_zone_active, g_mouse_cb_row, g_mouse_cb_col, g_mouse_cb_buttons, g_move_intent_a, g_move_intent_b;
extern unsigned char g_ui_screen;
struct R { short x0, y0, x1, y1, dx, dy; };
extern struct R g_move_panel_zones[7], g_view_click_zones[8];

static unsigned ticks; static char lg[300];
unsigned pf_ticks(void) { return ticks; }
void ui_click_push(int a, int b, int c) { sprintf(lg + strlen(lg), " push(%d,%d,%d)", a, b, c); }
void move_set_limit(int i, int v) { sprintf(lg + strlen(lg), " lim(%d,%d)", i, v); }
void move_reset_limits(void) { strcat(lg, " reset"); }
void pf_mouse_set_pos(int a, int b) { sprintf(lg + strlen(lg), " pos(%d,%d)", a, b); }

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long snap(const t_span *ex, int n)
{
    return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(blo, bhi, ex, n) ^ t_crc(0, 0, 0) ^ t_crc_stubdata();
}
#define SP(o) { (const void *)&(o), sizeof(o) }

extern void pointer_register(void);   /* step 3.9z (modular build only) */
int main(void)
{
    int bad = 0, i, j, k, x, y, r, area; unsigned long b, a; t_span ex[10]; short px, py, pb; unsigned char c;
#ifdef TEST_MODULAR
    pointer_register();   /* step 3.9z: the game registers its hooks with the engine at start-up (the reference has them built in) */
#endif
    t_check("m29c80.data", t_region("m29c80.data", &dlo, &dhi), 1);
    t_check("m29c80.bss", t_region("m29c80.bss", &blo, &bhi), 1);

    /* clock_tick_hook: pending click x deadline x ticks x running */
    for (i = 0; i < 2; i++) for (j = 0; j < 3; j++) for (k = 0; k < 2; k++) {
        static const unsigned tk[3] = { 99, 100, 101 };
        g_click_defer_pending = (unsigned char)i; g_click_defer_deadline = 100; g_click_defer_row = 77; g_click_defer_col = 88;
        ticks = tk[j]; g_clock_running = k; g_game_clock = 1000; lg[0] = 0;
        ex[0].p = &g_click_defer_pending; ex[0].n = 1; ex[1].p = &g_game_clock; ex[1].n = 4;
        b = snap(ex, 2); clock_tick_hook(); { int gc = g_game_clock; g_game_clock = 1000; a = snap(ex, 2); g_game_clock = gc; } if (a != b) bad++;
        t_line("tick pend=%d now=%u run=%d -> pend=%d clock=%d log:%s", i, tk[j], k, g_click_defer_pending, g_game_clock, lg);
    }
    ticks = 0xfffffff0u; g_click_defer_pending = 1; g_click_defer_deadline = 5; g_clock_running = 1; lg[0] = 0; g_game_clock = 0x7fffffff;
    clock_tick_hook(); t_line("tick unsigned compare: pending=%d clock=%d log:%s", g_click_defer_pending, g_game_clock, lg);
    g_game_clock = -4; t_line("game_ticks %d", clock_game_ticks()); g_game_clock = 123456; t_line("game_ticks %d", clock_game_ticks());

    /* clock state stack: push 16 values (the 15th and 16th are refused), pop 16 times */
    g_clock_state_depth = 0; g_clock_running = 1; memset(g_clock_state_stack, 0xee, 16);
    for (i = 0; i < 16; i++) {
        ex[0].p = g_clock_state_stack; ex[0].n = 16; ex[1].p = &g_clock_state_depth; ex[1].n = 1; ex[2].p = &g_clock_running; ex[2].n = 4;
        b = snap(ex, 3); clock_state_push(i * 3 + 100); a = snap(ex, 3); if (a != b) bad++;
        t_line("push %d depth=%d running=%d top=%02x", i, g_clock_state_depth, g_clock_running, g_clock_state_stack[g_clock_state_depth ? g_clock_state_depth - 1 : 0]);
    }
    t_hex("stack", g_clock_state_stack, 16);
    for (i = 0; i < 16; i++) {
        b = snap(ex, 3); clock_state_pop(); a = snap(ex, 3); if (a != b) bad++;
        t_line("pop %d depth=%d running=%d", i, g_clock_state_depth, g_clock_running);
    }
    g_clock_state_depth = 3; g_clock_state_stack[0] = 0x101 & 0xff; g_clock_state_stack[1] = 7; g_clock_state_stack[2] = 0xfe; clock_state_pop();
    t_line("pop byte widening running=%d depth=%d", g_clock_running, g_clock_state_depth);

    /* mouse_get_clamped: both zones, screen type */
    ex[0].p = &g_mouse_cb_row; ex[0].n = 2; ex[1].p = &g_mouse_cb_col; ex[1].n = 2; ex[2].p = &g_move_panel_active; ex[2].n = 2; ex[3].p = &g_view_zone_active; ex[3].n = 2;
    for (area = 0; area < 4; area++) {
        static const int vals[] = { -5, 0, 3, 4, 0x11, 0x7d, 0x7e, 0xc3, 0xc4, 0x103, 0x104, 0x11f, 0x120, 0x123, 0x124, 0x187, 0x188, 0x300 };
        unsigned long crc = 0; int n = 0;
        for (x = 0; x < 18; x++) for (y = 0; y < 18; y++) for (c = 0; c < 2; c++) {
            g_ui_screen = c; g_move_panel_active = (short)(area & 1); g_view_zone_active = (short)(area >> 1);
            g_mouse_cb_row = (short)vals[x]; g_mouse_cb_col = (short)vals[y]; g_mouse_cb_buttons = (short)(x * 18 + y); lg[0] = 0;
            b = snap(ex, 4); r = mouse_get_clamped(&px, &py, &pb); a = snap(ex, 4); if (a != b) bad++;
            crc = t_crc_long(crc, r); crc = t_crc_long(crc, px); crc = t_crc_long(crc, py); crc = t_crc_long(crc, pb);
            crc = t_crc_long(crc, g_mouse_cb_row); crc = t_crc_long(crc, g_mouse_cb_col); crc = t_crc_long(crc, g_move_panel_active * 3 + g_view_zone_active);
            crc = t_crc(crc, lg, strlen(lg)); n++;
        }
        t_line("clamped panel=%d view=%d cases=%d crc=%08lx", area & 1, area >> 1, n, crc);
    }
    g_ui_screen = 0; g_move_panel_active = 1; g_view_zone_active = 0; g_mouse_cb_row = 0; g_mouse_cb_col = 0x1000; lg[0] = 0;
    r = mouse_get_clamped(&px, &py, &pb); t_line("clamped sample r=%d (%d,%d) log:%s", r, px, py, lg);
    g_view_zone_active = 1; g_move_panel_active = 0; g_mouse_cb_row = 0x200; g_mouse_cb_col = 1; lg[0] = 0;
    r = mouse_get_clamped(&px, &py, &pb); t_line("clamped sample r=%d (%d,%d) log:%s", r, px, py, lg);
    g_ui_screen = 3; lg[0] = 0; r = mouse_get_clamped(&px, &py, &pb); t_line("screen 3 r=%d panel=%d view=%d log:%s", r, g_move_panel_active, g_view_zone_active, lg);

    /* mouse_begin_view_click */
    g_view_zone_active = 0; mouse_begin_view_click(); t_check("begin view click", g_view_zone_active, 1);

    /* mouse_click_move: every zone, centre and the four corners, one step outside, in both modes (panel / view) */
    ex[0].p = &g_move_panel_active; ex[0].n = 2; ex[1].p = &g_view_zone_active; ex[1].n = 2; ex[2].p = &g_move_intent_a; ex[2].n = 2; ex[3].p = &g_move_intent_b; ex[3].n = 2;
    { static const int ex_dx[] = { 0, 0, 0, -1, 1, 0, 0, -1, 1 }; (void)ex_dx; }
    for (k = 0; k < 4; k++) {
        unsigned long crc = 0; int n = 0;
        /* k: 0 panel mode, 1 view mode (flag 1), 2 view mode with a leftover value 5, 3 panel mode with the view flag clear but intent preset */
        for (x = 0; x < 0x1a0; x += (k & 1 ? 3 : 2)) for (y = 0; y < 0x130; y += (k & 1 ? 5 : 3)) {
            g_view_zone_active = (short)(k == 0 || k == 3 ? 0 : k == 1 ? 1 : 5); g_move_panel_active = 0; g_move_intent_a = 0x55; g_move_intent_b = 0x66; lg[0] = 0;
            b = snap(ex, 4); mouse_click_move(x, y); { short ia = g_move_intent_a, ib = g_move_intent_b; g_move_intent_a = 0x55; g_move_intent_b = 0x66; a = snap(ex, 4); g_move_intent_a = ia; g_move_intent_b = ib; } if (a != b) bad++;
            crc = t_crc_long(crc, g_move_panel_active); crc = t_crc_long(crc, g_view_zone_active);
            crc = t_crc_long(crc, g_move_intent_a); crc = t_crc_long(crc, g_move_intent_b); crc = t_crc(crc, lg, strlen(lg)); n++;
        }
        t_line("click.mode%d cases=%d crc=%08lx", k, n, crc);
    }
    for (i = 0; i < 7; i++) {
        struct R *z = &g_move_panel_zones[i];
        g_view_zone_active = 0; g_move_panel_active = 0; g_move_intent_a = 0x55; g_move_intent_b = 0x66; lg[0] = 0;
        mouse_click_move(z->x0, z->y0);
        t_line("panel zone %d (%d,%d)-(%d,%d) d=(%d,%d): corner -> panel=%d intent=%d,%d", i, z->x0, z->y0, z->x1, z->y1, z->dx, z->dy, g_move_panel_active, g_move_intent_a, g_move_intent_b);
    }
    for (i = 0; i < 8; i++) {
        struct R *z = &g_view_click_zones[i];
        for (j = 0; j < 3; j++) {
            x = j == 0 ? z->x0 : j == 1 ? z->x1 : (z->x0 + z->x1) / 2; y = j == 0 ? z->y0 : j == 1 ? z->y1 : (z->y0 + z->y1) / 2;
            g_view_zone_active = 1; g_move_intent_a = 0x55; g_move_intent_b = 0x66; lg[0] = 0;
            mouse_click_move(x, y);
            t_line("view zone %d (%d,%d)-(%d,%d) d=(%d,%d) at (%d,%d): active=%d intent=%d,%d log:%s", i, z->x0, z->y0, z->x1, z->y1, z->dx, z->dy, x, y, g_view_zone_active, g_move_intent_a, g_move_intent_b, lg);
        }
    }
    t_check("property failures", bad, 0);
    return t_done();
}
