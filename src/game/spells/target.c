/* @modular CODE2 */
#include "c2state.h"
#include "fixes.h"
/* Spell target rules (docs/REFACTOR.md 6.4 step 3.11): what a click means for the two spell target pickers of
   cast.c.  spell_pick_direction and spell_pick_monster keep the prompt, the wait for the mouse button and the Escape
   key; they hand each click to these functions and stop at the first one that gives a target.  Made in phase 3: no
   original, no row in the symbol database. */
#include "codes.h"
#include "c2rules.h"
#include "c2view.h"
#define CLICK_AREA_X0       4           /* mouse area of the 3D view: x 4 .. 0x103, y 0x20 .. 0x11f (as in cast.c) */
#define CLICK_AREA_X1       0x104
#define CLICK_AREA_Y0       0x20
#define CLICK_AREA_Y1       0x120
#define CLICK_AREA_MID_Y    0xa0
#define IN_VIEW(x, y) ((x) >= CLICK_AREA_X0 && (x) < CLICK_AREA_X1 && (y) >= CLICK_AREA_Y0 && (y) < CLICK_AREA_Y1)
extern int g_draw_page;
#include "records.h"
extern int spell_monster_at_point(int, int);

/* The direction a click at (click_x, click_y) gives: -1 when the click is outside the view (the picker waits for the
   next one); mode 1 a bearing in degrees 0..359 (the party facing minus the second coordinate's offset from the view
   middle, 3 units per degree), mode 0 the view column 0..255 (second coordinate - 0x20). */
int spell_direction_of_click(int mode, int click_x, int click_y)
{
    int bearing;
    if (!IN_VIEW(click_x, click_y)) return -1;
    if (mode) {
        bearing = gvr->party_facing - (click_y - CLICK_AREA_MID_Y) / 3;
        if (bearing < 0) bearing += DEG_360;
        if (bearing >= DEG_360) bearing -= DEG_360;
    } else bearing = click_y - CLICK_AREA_Y0;
    return bearing;
}

/* The direction when step movement is on and nothing is asked: the party facing (mode 1) or the middle column 0x80
   (mode 0). */
int spell_direction_default(int mode)
{
    return mode ? gvr->party_facing : 0x80;
}

/* Is there a monster to pick?  Scans the previous frame's draw list for a monster sprite entry (kind 0) and returns 0
   when the scan stops exactly at the entry count ("no visible creatures").
   NOTE (original behaviour): the scan runs one entry past the end of the list, so a list without any monster entry
   whose entry behind the end is not a monster either counts as "has a monster" (the scan stops at count + 1). */
int spell_view_has_monster(void)
{
    int entry, page = g_draw_page ^ 1;
#if FIX_B050
    for (entry = 0; entry < g_view_draw_count[page]; entry++) {       /* FIX_B050 (docs/fixes.md) */
#else
    for (entry = 0; entry <= g_view_draw_count[page]; entry++) {
#endif
        if (g_view_draw_list[page][entry].kind == 0) break;
    }
    return entry != g_view_draw_count[page];
}

/* The monster a click at (click_x, click_y) picks: the hostile monster drawn under it (spell_monster_at_point, in view
   coordinates), or -1 when the click is outside the view or hits none. */
int spell_monster_at_click(int click_x, int click_y)
{
    if (!IN_VIEW(click_x, click_y)) return -1;
    return spell_monster_at_point(click_x, click_y - CLICK_AREA_Y0);
}
