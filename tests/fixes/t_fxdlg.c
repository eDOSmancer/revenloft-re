/* Fix test (phase 6, docs/fixes.md FIX_B068), CODE.2: story_dissolve_fixture_4e (src/game/script/dialogue.c), the story
   effect that removes the first fixture of type 0x4e and drops five effect items at its place.  The original moves
   n - k + 1 records up (two more than lie behind the removed one: the records n and n + 1 behind the list are read) and
   keeps the count, so the list ends in a copy of record n, a fixture that was never placed.  With FIX_B068 the n - k - 1
   records behind it move up and the count goes down by one.  Expected values written by hand (tests/expected-fix/). */
#include <stdio.h>
#include <string.h>
#include "fixes.h"
#include "records.h"
#include "world.h"
#include "t.h"
extern void story_dissolve_fixture_4e(void);
extern struct placed_object g_fixtures[450];
static char drops[80]; static int ndrop;
void floor_item_drop(int screen_col, int item, int ident, int ocol, int orow, int thrown, int redraw)
{
    if (ndrop < 6) sprintf(drops + strlen(drops), " %x@%x,%x", item, ocol >> 16, orow >> 16);
    ndrop++; (void)screen_col; (void)ident; (void)thrown; (void)redraw;
}

int main(void)
{
    static const unsigned short types[6] = { 0x10, 0x4e, 0x11, 0x12, 0x77, 0x78 };
    int k;
    t_check("fix.B068 switch on", FIX_B068, 1);
    memset(&g_level_header, 0, sizeof g_level_header); memset(g_fixtures, 0, 8 * sizeof g_fixtures[0]);
    for (k = 0; k < 6; k++) { g_fixtures[k].type = types[k]; g_fixtures[k].col = (3 + k) << 16; g_fixtures[k].row = (9 - k) << 16; }
    g_level_header.n_fixtures = 4;      /* 0x77 and 0x78 lie behind the list */
    story_dissolve_fixture_4e();
    t_line("effect items:%s", drops);
    t_check("fixtures", g_level_header.n_fixtures, 3);
    t_line("types %x %x %x; behind the list %x %x", g_fixtures[0].type, g_fixtures[1].type, g_fixtures[2].type, g_fixtures[4].type, g_fixtures[5].type);
    return t_done();
}
