/* Fix test (phase 6, lane 6.O; docs/fixes.md FIX_B1131), CODE.2: the game pad's sixth slice, the pure parts of the engine's
   pad on the game's own screens (src/engine/input/events.c, include/engpad.h).
   - The highlight's move among a screen's targets (epad_nav): the nearest target whose click point lies in the pushed
     direction within a cone of twice the distance along (along plus twice across; a column counts as two rows), one axis
     only (the horizontal one when both are pushed), none: where it was; no targets: -1; a bad current one: the first.
   - The letter grid of a text entry: 40 cells of the keys the game takes and four wide ones (space, Backspace, Enter, Esc),
     each cell's label, the scan code whose code in the key table is its character (the key the cell presses), the cells'
     places for a grid at a given row.
   Native builds only (manifest option native).  Expected values written by hand (tests/expected-fix/code2/fx1131s.txt).
   covers: epad_nav epad_grid_cells epad_grid_label epad_grid_scan epad_grid_place */
#include <stdio.h>
#include <string.h>
#include "fixes.h"
#include "t.h"
#include "engpad.h"

/* the game's key table (src/engine/input/keystate_data.c g_kbd_code_table), copied: scan code -> code */
static const int codes[89] = {
    0, 0x1b, 0x31, 0x32, 0x33, 0x34, 0x35, 0x36, 0x37, 0x38, 0x39, 0x30, 0x2d, 0x3d, 8, 9,
    0x51, 0x57, 0x45, 0x52, 0x54, 0x59, 0x55, 0x49, 0x4f, 0x50, 0x5b, 0x5d, 0xd, 0x11d, 0x41, 0x53,
    0x44, 0x46, 0x47, 0x48, 0x4a, 0x4b, 0x4c, 0x3b, 0x27, 0x60, 0x12a, 0x5c, 0x5a, 0x58, 0x43, 0x56,
    0x42, 0x4e, 0x4d, 0x2c, 0x2e, 0x2f, 0x136, 0x2a, 0x138, 0x20, 0x13a, 0x13b, 0x13c, 0x13d, 0x13e, 0x13f,
    0x140, 0x141, 0x142, 0x143, 0x144, 0x145, 0x146, 0x147, 0x148, 0x149, 0x14a, 0x14b, 0x14c, 0x14d, 0x14e, 0x14f,
    0x150, 0x151, 0x152, 0x153, 0, 0x154, 0, 0x157, 0x158 };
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
    return t_done();
}
