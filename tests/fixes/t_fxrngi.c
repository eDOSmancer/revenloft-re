/* Fix test (phase 6, docs/fixes.md FIX_B1122), CODE.2: the item description bar, inventory_draw_title_bar and
   inventory_describe_item (src/game/ui/inventory.c), with the drawing generator.  The cases, the items and the logging
   fakes (tests/game/ui/f_inv.c) are those of inv1 (tests/game/ui/t_inv1.c, "title_bar" and "describe" lines): the seed
   inv1 gives srand before a title bar or a description goes to the drawing generator as well (a description while
   a message is shown draws the bar unseeded; otherwise inventory_describe_item seeds it with the item number itself).  Expected (written by hand, tests/expected-fix/code2/fx1122i.txt): the lines of inv1's expected
   file unchanged - the calls and the CRC of the drawing log are the default build's picture for the same seed
   (docs/REFACTOR.md 6.7, 6.C test 3) - but the game generator's next value: after a title bar ("game next") the
   first value of a generator freshly seeded with inv1's seed, after a description ("rand next", the low byte) that of
   srand(3), 83, for every item (the original reseeds the game's generator from the tick count there, inv1 shows 162):
   6.C test 1. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "fixes.h"
#include "records.h"
#include "t.h"
extern void inventory_draw_title_bar(char *), inventory_describe_item(int, int);
extern void rng_draw_seed(unsigned);
extern struct party_member g_party[4];
extern P32T(uchar) g_item_types;
extern char g_text_buf[256];
extern unsigned char g_desc_msg_active, g_item_charges[14], g_held_item_flag, g_ui_screen;
extern short g_detect_magic_count[1], g_held_item;
extern int g_panel_y, g_panel_selected, g_member_sheet_mode[4], g_draw_page, g_pending_story_event, g_res_base_item_icons[1], g_res_base_portraits;
extern signed char g_open_container[16];
extern P32T(void) g_desc_bar_save;
extern unsigned char t_stubdata_lo, t_stubdata_hi;
extern int fk_log, fk_maxlines, fk_ncalls, fk_usable[4][2], fk_icon[4], fk_ticks;
extern unsigned long fk_crc; extern unsigned char fk_alloc[];

#define NITEMS 200
#define ITSZ 0x41
static unsigned char itemtab[0x150 * ITSZ];   /* NITEMS synthetic items, the rest zero: the real container contents name item ids up
   to 0x14f (container weights read their records; past a 200-item table they read whatever lies behind it - step 3.10) */
static void make_items(void)
{
    int i, k; t_seed(77);
    for (i = 0; i < NITEMS; i++) {
        unsigned char *p = itemtab + i * ITSZ;
        for (k = 0; k < ITSZ; k++) p[k] = (unsigned char)t_rand();
        memset(p, 0, 0x2f); sprintf((char *)p, "ITEM %d", i);
        *(short *)(p + 0x2d) = (short)(i % 40 + 3);            /* sprite number (the end of the name field) */
        p[0x2f] = (unsigned char)(i % 13);                      /* class: 1 container, 2..4 armour, 9..11 weapons */
        p[0x30] = (unsigned char)(t_rand() % 60);               /* weight in half pounds */
        p[0x31] = p[0x2f] == 1 ? (unsigned char)(i % 62) : (unsigned char)(t_rand() % 14);
        p[0x37] = (unsigned char)(t_rand() % 4);                /* enchantment / armour bonus */
        p[0x34] = (unsigned char)(t_rand() % 6);
        if (i % 7 == 0) { p[0x37] = 0; *(short *)(p + 0x32) = 0; }
        if (i % 11 == 0) *(short *)(p + 0x32) = (short)(i + 1);
        p[0x38] = (unsigned char)(1 + t_rand() % 4); p[0x39] = (unsigned char)(1 + t_rand() % 8); p[0x3a] = (unsigned char)(t_rand() % 4);
        p[0x3b] = (unsigned char)(1 + t_rand() % 3); p[0x3c] = (unsigned char)(1 + t_rand() % 10); p[0x3d] = (unsigned char)(t_rand() % 3);
    }
}
static void reset(void)
{
    int i;
    fk_log = 1; fk_maxlines = 30; fk_ticks = 1000; g_draw_page = 0; g_pending_story_event = 0; g_desc_msg_active = 0; g_detect_magic_count[0] = 0; g_held_item = -1; g_held_item_flag = 0;
    g_panel_y = 80; g_panel_selected = 2; g_res_base_item_icons[0] = 1000; g_res_base_portraits = 2000; g_ui_screen = 0; P32_SET(g_desc_bar_save, 0);
    for (i = 0; i < 4; i++) { g_member_sheet_mode[i] = 0; fk_usable[i][0] = i & 1; fk_usable[i][1] = 1; fk_icon[i] = i % 3; }
    memset(g_open_container, 0xff, 16);
    for (i = 0; i < 14; i++) g_item_charges[i] = (unsigned char)(i * 3);
    P32_SET(g_item_types, itemtab); memset(g_text_buf, 0, 177);
}

int main(void)
{
    int i;
    t_check("fix.B1122 switch on", FIX_B1122, 1);
    make_items();
    for (i = 0; i <= 52; i++) {
        char s[64]; memset(s, 'x', sizeof s); s[i] = 0;
        reset(); srand(i + 5); rng_draw_seed(i + 5); fk_ncalls = 0; fk_crc = 0; fk_maxlines = (i == 0 || i == 20 || i == 52) ? 60 : 0;
        t_line("title_bar.%d length %d", i, i); inventory_draw_title_bar(s); t_line("  calls=%d crc=%08lx", fk_ncalls, fk_crc);
        t_line("  game next=%d", rand());
    }
    for (i = -2; i < NITEMS + 1; i++) {
        int it = i == -2 ? -1 : i == NITEMS ? 0x4a : i;
        reset(); P32_SET(g_desc_bar_save, fk_alloc); fk_ncalls = 0; fk_crc = 0; fk_maxlines = i == 5 || i == 10 ? 30 : 0;
        if (i == -1) { g_desc_msg_active = 1; strcpy(g_text_buf, "message active"); }
        srand(3); rng_draw_seed(3);
        inventory_describe_item(i == -1 ? 4 : it, (it & 1) || it == 0x4a);
        t_line("describe.%d item %d ident %d text=\"%s\" msg=%d calls=%d crc=%08lx rand next=%d", i, it, (it & 1) || it == 0x4a, g_text_buf, g_desc_msg_active, fk_ncalls, fk_crc, rand() & 255);
    }
    return t_done();
}
