/* Fix test (phase 6, lane 6.N; docs/fixes.md FIX_B1131), CODE.2: the game pad's fifth slice, the pure parts.
   - The inventory screen's targets of a member's column (src/game/ui/inventory.c pad_inv_layout): the name bar, the ten
     hot spots of the paper doll at the points the click gives to each (the click's own tables g_doll_hotspots_medium /
     _small; a point in a box before it in the table, or in the open container window, is not that hot spot's), the open
     container window's slots, the twelve pack slots; the sheet: the name bar alone.
   - The highlight's move (pad_inv_nav): the nearest target in the pushed direction (along plus twice across, a column
     counting two rows), none: where it was; the fixed order of the paper doll (up / down by rank, past the ends the
     nearest target that is not his paper doll).
   - The overlay of a screen without a 3D view (include/pf_overlay.h `screen`): anywhere on the picture, no mark; the
     star glyph.
   Native builds only (manifest option native).  Expected values written by hand (tests/expected-fix/code2/fx1131q.txt).
   covers: pad_inv_layout pad_inv_nav */
#include <stdio.h>
#include <string.h>
#include "fixes.h"
#include "t.h"
#include "pf_overlay.h"
#include "padui.h"
extern int pad_inv_layout(int m, int medium, int sheet, int box_cap, int box_per_col, int box_y0, int *out, int max);
extern int pad_inv_nav(const int *rows, const int *cols, const int *member, const int *rank, int n, int cur, int dx, int dy, int order);

#define NI 9
static int lay[64 * NI], nlay, rows[64], cols[64], mem[64], rank[64];
static const int doll_rank[10] = { 0, 1, 2, 3, 4, 4, 7, 8, 5, 6 };
static const char *const kname[] = { "?", "pack", "doll", "box", "name", "icon" };
static void layout(const char *what, int m, int medium, int sheet, int cap, int per, int y0, int all)
{
    int k, n = pad_inv_layout(m, medium, sheet, cap, per, y0, lay, 64);
    const int *e;
    t_line("layout %-10s: %d targets", what, n);
    for (k = 0; k < n; k++) {
        e = lay + NI * k;
        if (!all && e[0] == 1 && e[2] != 0 && e[2] != 5 && e[2] != 11) continue;   /* pack slots 0, 5, 11 shown */
        t_line("  %-4s %d %2d rect %3d %3d size %3d %3d click %3d %3d", kname[e[0]], e[1], e[2], e[3], e[4], e[5], e[6], e[7], e[8]);
    }
}
/* members 0 and 1 side by side (medium, no window), as the screen builds them */
static void two_members(void)
{
    int k, n;
    int j;
    nlay = pad_inv_layout(0, 1, 0, 0, 0, 0, lay, 64);
    nlay += pad_inv_layout(1, 1, 0, 0, 0, 0, lay + NI * nlay, 64 - nlay);
    for (k = j = 0; k < nlay; k++) if (lay[NI * k] != 5) memmove(lay + NI * j++, lay + NI * k, sizeof lay[0] * NI);   /* lane 6.O: the
                                               status icons left out of the moves of lane 6.N's cases (fx1131s, fx1131r: theirs) */
    nlay = j;
    for (k = 0, n = nlay; k < n; k++) {
        rows[k] = lay[NI * k + 7]; cols[k] = lay[NI * k + 8]; mem[k] = lay[NI * k + 1];
        rank[k] = lay[NI * k] == 2 ? doll_rank[lay[NI * k + 2]] : -1;
    }
}
static void nav(const char *what, int cur, int dx, int dy, int order)
{
    int r = pad_inv_nav(rows, cols, mem, rank, nlay, cur, dx, dy, order);
    t_line("nav %-16s %2d (%s %d %2d) -> %2d (%s %d %2d)", what, cur, kname[lay[NI * cur]], lay[NI * cur + 1], lay[NI * cur + 2], r,
           r >= 0 ? kname[lay[NI * r]] : "-", r >= 0 ? lay[NI * r + 1] : -1, r >= 0 ? lay[NI * r + 2] : -1);
}
static void clip(const char *what, int kind, int glyph, int colour, int col, int row, int w, int h, int screen)
{
    struct pf_overlay_item it; int r;
    memset(&it, 0, sizeof it);
    it.kind = kind; it.glyph = glyph; it.colour = colour; it.col = col; it.row = row; it.w = w; it.h = h; it.screen = screen;
    r = pf_overlay_clip(&it);
    t_line("clip %-12s -> %d at %d %d size %d %d", what, r, it.col, it.row, it.w, it.h);
}

int main(void)
{
    int r; static const int sr[3] = { 0, 10, 20 }, sc[3] = { 0, 0, 0 }, sm[3] = { 0, 0, 0 }, sk[3] = { -1, -1, -1 };
    t_check("fix.B1131 switch on", FIX_B1131, 1);
    layout("medium", 0, 1, 0, 0, 0, 0, 0);
    layout("window", 0, 1, 0, 6, 2, 0x10, 0);
    layout("small", 1, 0, 0, 0, 0, 0, 0);
    layout("sheet", 2, 1, 1, 6, 2, 0x10, 1);
    two_members();
    nav("pack3 right", 14, 1, 0, 0);
    nav("pack0 up", 11, 0, -1, 0);
    nav("pack1 up", 12, 0, -1, 0);
    nav("ring0 up", 7, 0, -1, 0);
    nav("hand0 right", 9, 1, 0, 0);
    nav("name up", 0, 0, -1, 0);
    nav("name down", 0, 0, 1, 0);
    nav("pack0 left", 11, -1, 0, 0);
    nav("both axes", 11, 1, -1, 0);
    nav("no direction", 11, 0, 0, 0);
    nav("order head down", 1, 0, 1, 1);
    nav("order ring1 down", 8, 0, 1, 1);
    nav("order head up", 1, 0, -1, 1);
    nav("order hand1 down", 10, 0, 1, 1);
    nav("order hand1 right", 10, 1, 0, 1);
    nav("order pack0 up", 11, 0, -1, 1);
    r = pad_inv_nav(rows, cols, mem, rank, 0, 0, 1, 0, 0); t_line("nav empty -> %d", r);
    r = pad_inv_nav(rows, cols, mem, rank, nlay, 99, 1, 0, 0); t_line("nav bad cur -> %d", r);
    r = pad_inv_nav(sr, sc, sm, sk, 3, 0, 0, 1, 0); t_line("nav column of three down -> %d", r);
    /* the screen without a 3D view */
    clip("screen frame", PF_OVL_FRAME, 0, PF_OVL_HIGHLIGHT, 0x10, 0x00, 0x50, 0x10, 1);
    clip("screen cut", PF_OVL_FRAME, 0, PF_OVL_HIGHLIGHT, 0x120, 0x180, 0x50, 0x40, 1);
    clip("screen star", PF_OVL_GLYPH, PF_OVL_STAR, PF_OVL_HIGHLIGHT, 0x30, 0x20, 6, 10, 1);
    clip("screen text", PF_OVL_TEXT, 0, PF_OVL_WHITE, 4, 0x63, 312, 14, 1);
    clip("screen mark", PF_OVL_MARK, 0, PF_OVL_HIGHLIGHT, 0x60, 0x40, 0x20, 0x30, 1);
    clip("view star", PF_OVL_GLYPH, PF_OVL_STAR, PF_OVL_HIGHLIGHT, 0x30, 0x20, 6, 10, 0);
    clip("band star", PF_OVL_GLYPH, PF_OVL_STAR, PF_OVL_HIGHLIGHT, 0x30, 0x120, 6, 10, 0);
    clip("glyph 10", PF_OVL_GLYPH, PF_OVL_DIGIT_0 + 10, PF_OVL_HIGHLIGHT, 0x30, 0x120, 6, 10, 1);
    return t_done();
}
