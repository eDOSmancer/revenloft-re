/* Class 3 characterisation test of the inventory module m1eee0 of CODE.2 (docs/REFACTOR.md, section 5.7), part 1: the screen
   drawing functions: inventory_draw_item_icon, inventory_draw_title_bar, inventory_describe_item, inventory_draw_ac_badge,
   inventory_draw_portrait_box, inventory_show_item_cursor(_rect), inventory_draw_character_sheet, inventory_draw_open_container,
   inventory_draw_paper_doll, inventory_open_container_anim, inventory_close_container_anim, inventory_draw_pack_grid,
   inventory_redraw_member, inventory_enter.  From the unmodified object build/CODE2/cc/M1EEE0.OBJ with the logging fakes of
   tests/unit/f_inv.c (drawing, text, clock: no game logic; the string conversions are sprintf).  The state is a synthetic item
   table and party made by the seeded generator (no game data); the module's own rule functions (armour class, encumbrance, key
   test, container weight) are real, and so are its data and bss.  Output per case: the changed state, the ordered log of the calls
   (the first lines; all counted and chained into a CRC) and the property "nothing else changed" (CRC of all data stubs and of
   the module's data / bss without the objects the function may write).
   Notes (not asserted):
   - inventory_draw_character_sheet writes g_text_buf[0..255] although the object is named with 177 bytes (it is followed by the two
     sprite colours and the start of the automap text buffer: the columns of the remap tables overwrite g_sprite_colour_a / _b);
   - inventory_draw_portrait_box and the character sheet divide by the member's maximum hit points: a record with 0 would trap. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "records.h"
#include "t.h"
/* branch-review: inventory_draw_item_icon CODE2 (4.T3b)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv1.txt
 *   if#1   g_detect_magic_count[0]: taken item_icon.1.*; not taken item_icon.0.*
 *   if#2   enchant byte || word at +0x32: byte item_icon.1.13; word (byte 0) item_icon.1.0 item_icon.1.11; neither item_icon.1.1
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* branch-review: inventory_describe_item CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv1.txt (item n has class n % 13)
 *   if#1    g_desc_msg_active: taken describe.-1; not taken describe.0
 *   if#2    item == -1: taken describe.-2; not taken describe.0
 *   if#3    enchantment && identified: taken describe.1; no enchantment describe.7; not identified describe.2
 *   case#1  ITEM_CLASS_BLUNT: describe.9
 *   case#2  ITEM_CLASS_EDGED: describe.10
 *   case#3  ITEM_CLASS_THROWN: describe.11
 *   case#4  ITEM_CLASS_SHIELD: describe.2
 *   case#5  ITEM_CLASS_HELM: describe.3
 *   case#6  ITEM_CLASS_ARMOUR: describe.4; no label (other classes) describe.0
 *   if#4    class == ITEM_CLASS_CONTAINER (weight): taken describe.1; not taken describe.0
 *   if#5    weight & 1: taken describe.1 (70.5); not taken describe.0
 *   if#6    class == ITEM_CLASS_CONTAINER (limit): taken describe.1; not taken describe.0
 *   if#7    max_weight != 0x7f: taken describe.1; not taken describe.40
 *   if#8    (sub || item == 0x4a) && identified: sub describe.3; item 0x4a describe.200; sub 0 describe.55; not identified describe.0
 *   mutate-branches: 31 of 52 killed (CONFIG=reference); survivors: +0xf0 jne, +0x1ad je, +0x1bd jne, +0x1dd je, +0x1ed jne, +0x204 je, +0x214 jne, +0x241 jne, +0x280 je, +0x290 jne, +0x2b0 je, +0x2c0 jne, +0x2d7 je, +0x2e7 jne, +0x32e je, +0x33e jne, +0x383 jne, +0x3aa jne, +0x4d2 jne, +0x509 je, +0x519 jne
 *           (inlined strcat copy loops of wcc -oi, not branches of the text: the appended strings are one or two characters or one-digit numbers, so the inverted exit either stops after the first byte with the zero byte of the cleared buffer already behind it, or copies on past the source terminator into bytes behind the new terminator - no visible difference on the test buffers; the same loops with longer strings are killed)
 *   4.G3: g_item_types is a member of g_world (gw->item_types; include/c2state.h): no -oa memory node, other
 *         registers and addressing; the text is otherwise as the earlier lanes left it, the branches are those above
 *         (rule 2a)
 *   mutate-branches: 31 of 52 killed (CONFIG=modular); survivors: +0xe7 jne (an inlined strcat copy loop, as above),
 *           +0x17f je (an inlined strcat copy loop, as above), +0x18f jne (an inlined strcat copy loop, as above),
 *           +0x1ac je (an inlined strcat copy loop, as above), +0x1bc jne (an inlined strcat copy loop, as above),
 *           +0x1d3 je (an inlined strcat copy loop, as above), +0x1e3 jne (an inlined strcat copy loop, as above),
 *           +0x213 jne (an inlined strcat copy loop, as above), +0x23e je (an inlined strcat copy loop, as above),
 *           +0x24e jne (an inlined strcat copy loop, as above), +0x26f je (an inlined strcat copy loop, as above),
 *           +0x27f jne (an inlined strcat copy loop, as above), +0x296 je (an inlined strcat copy loop, as above),
 *           +0x2a6 jne (an inlined strcat copy loop, as above), +0x2e8 je (an inlined strcat copy loop, as above),
 *           +0x2f8 jne (an inlined strcat copy loop, as above), +0x32b jne (an inlined strcat copy loop, as above),
 *           +0x352 jne (an inlined strcat copy loop, as above), +0x45b jne (an inlined strcat copy loop, as above),
 *           +0x492 je (an inlined strcat copy loop, as above), +0x4a2 jne (an inlined strcat copy loop, as above)
 *   4.X1: today's code (the record carries its code key since lane 4.X1, phase4-rules section 2 step 4; run again on
 *          the build of 2026-12-01): mutate-branches: 31 of 52 killed (CONFIG=modular); survivors: the 21 of the
 *          modular line above, two of them at other offsets - +0x242 je and +0x252 jne (the pair listed as +0x23e /
 *          +0x24e: an inlined strcat copy loop, as above; checked in the object: mov [edi], al / cmp al, 0 / je and
 *          add edi, 2 / cmp al, 0 / jne)
 */
/* branch-review: inventory_draw_ac_badge CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv1.txt
 *   none:   straight-line code (ac_badge.0.0 .. ac_badge.5.3)
 *   mutate-branches: 0 of 0 killed (CONFIG=reference; no conditional jump)
 */
/* branch-review: inventory_draw_portrait_box CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv1.txt
 *   if#1    possessed: taken portrait_box.3.3 (0100); not taken portrait_box.0.2 (0001)
 *   if#2    not dead: taken portrait_box.0.0; not taken portrait_box.0.3 (4100), portrait_box.4.3 (4000)
 *   if#3    bar > 0x50: taken portrait_box.0.0 (59/11); not taken portrait_box.0.1
 *   if#4    else bar > 0x14: taken portrait_box.0.1 (18/58); not taken portrait_box.3.3 (5/29)
 *   if#5    effect bits: taken portrait_box.0.0; not taken portrait_box.* (+mutation)
 *   if#6    ailment bits: taken portrait_box.0.1 (1f00); not taken portrait_box.0.2
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 *   4.V4: the drawing calls gfx_fill_rect -> gfx_rect_fill (include/engdraw.h: the same platform call); the branches above unchanged; mutation run again (lane 4.V4)
 *   mutate-branches: 6 of 6 killed (CONFIG=modular, rule 2a: the code the 4.V4 change starts from, run on the working tree with the change taken out)
 */
/* branch-review: inventory_draw_character_sheet CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv1.txt (make_party: second class when (m + seed) is
 *           even, third when divisible by 3; the percentiles likewise)
 *   if#1    second class >= 0: taken character_sheet.1.0; not taken character_sheet.0.0
 *   if#2    third class >= 0: taken character_sheet.1.0; not taken character_sheet.0.0
 *   if#3    second level > 0: taken character_sheet.1.0; not taken character_sheet.0.0
 *   if#4    third level > 0: taken character_sheet.1.0; not taken character_sheet.0.0
 *   loop#1  titles 0x2f .. 0x34: exit at the bound character_sheet.0.0 (no early exit)
 *   loop#2  remap table 0..0xff: exit at the bound character_sheet.0.0
 *   loop#3  current scores 0..5: exit at the bound character_sheet.0.0
 *   if#5    k == 0 && strength 18 && percentile: taken character_sheet.* (18/nn; +mutation); k != 0 / strength != 18 / percentile 0 character_sheet.0.0
 *   loop#4  remap table 0..0xff: exit at the bound character_sheet.0.0
 *   loop#5  rolled scores 0..5: exit at the bound character_sheet.0.0
 *   if#6    k == 0 && rolled percentile: taken character_sheet.1.0; not taken character_sheet.0.0
 *   loop#6  remap table 0..0xff: exit at the bound character_sheet.0.0
 *   if#7    bar > 0x50: taken character_sheet.* (hp > max); not taken character_sheet.0.0
 *   loop#7  classes 0..2: exit at the bound character_sheet.0.0
 *   if#8    class >= 0: taken character_sheet.0.0; not taken character_sheet.0.0 (one class)
 *   loop#8  class_count lines: exit at the bound character_sheet.0.0
 *   mutate-branches: 44 of 52 killed (CONFIG=reference); survivors: +0xcf jne, +0x130 jne, +0x215 jne, +0x287 jne, +0x357 jne, +0x59e jne, +0x684 jne, +0x709 jne
 *           (inlined strcat copy loops of wcc -oi, not branches of the text: the appended strings are one or two characters or one-digit numbers, so the inverted exit either stops after the first byte with the zero byte of the cleared buffer already behind it, or copies on past the source terminator into bytes behind the new terminator - no visible difference on the test buffers; the same loops with longer strings are killed)
 */
/* branch-review: inventory_draw_open_container CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv1.txt
 *   case#1  1: open_container.0.1
 *   case#2  2: open_container.0.2
 *   case#3  3: open_container.0.3; no label (part 4) open_container.0.4
 *   loop#1  slots 0..capacity: exit at the bound open_container.0.3 (no early exit)
 *   if#1    slot != -1: taken open_container.1.3; not taken open_container.* (empty slots, +mutation)
 *   mutate-branches: 5 of 5 killed (CONFIG=reference)
 *   4.V4: the drawing calls gfx_fill_rect -> gfx_rect_fill (include/engdraw.h: the same platform call); the branches above unchanged; mutation run again (lane 4.V4)
 *   mutate-branches: 6 of 6 killed (CONFIG=modular, rule 2a: the code the 4.V4 change starts from, run on the working tree with the change taken out)
 */
/* branch-review: inventory_draw_paper_doll CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv1.txt (seed % 3 == 1: no key slot item, keys in
 *           both hands; seed % 3 == 2: the spell book in the off hand; pack_grid.* draws the doll with the container closed)
 *   if#1    key slot >= 0: taken paper_doll.0.0; not taken paper_doll.2.0 (seed 13)
 *   if#2    body >= 0: taken paper_doll.0.0; not taken paper_doll.* (+mutation)
 *   if#3    amulet >= 0: taken paper_doll.0.0; not taken paper_doll.* (+mutation)
 *   if#4    head >= 0: taken paper_doll.0.0; not taken paper_doll.* (+mutation)
 *   if#5    glove slot >= 0: taken paper_doll.0.0; not taken paper_doll.* (+mutation)
 *   if#6    ring 0 >= 0: taken paper_doll.0.0; not taken paper_doll.* (+mutation)
 *   if#7    ring 1 >= 0: taken paper_doll.0.0; not taken paper_doll.* (+mutation)
 *   if#8    main hand >= 0: taken paper_doll.0.0; not taken paper_doll.* (+mutation)
 *   if#9    main hand is a key: taken paper_doll.2.0; not taken paper_doll.0.0
 *   if#10   off hand >= 0: taken paper_doll.0.0; not taken paper_doll.* (+mutation)
 *   if#11   container open: taken paper_doll.0.0; not taken paper_doll.3.0, pack_grid.0.0
 *   if#12   off hand is a key: taken pack_grid.2.0; not taken paper_doll.3.0
 *   mutate-branches: 12 of 12 killed (CONFIG=reference)
 *   4.V4: the drawing calls gfx_fill_rect, gfx_sprite_mirror -> gfx_rect_fill, gfx_image_mirror (include/engdraw.h: the same platform call); the branches above unchanged; mutation run again (lane 4.V4)
 *   mutate-branches: 12 of 12 killed (CONFIG=modular, rule 2a: the code the 4.V4 change starts from, run on the working tree with the change taken out)
 *   4.G3: g_item_types is a member of g_world (gw->item_types; include/c2state.h): no -oa memory node, other
 *         registers and addressing; the text is otherwise as the earlier lanes left it, the branches are those above
 *         (rule 2a)
 *   mutate-branches: 12 of 12 killed (CONFIG=modular)
 */
/* branch-review: inventory_open_container_anim CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv1.txt
 *   loop#1  frames 0..3: exit at the bound open_anim.0 (no early exit)
 *   loop#2  states 0..3: exit at the bound open_anim.0 (no early exit)
 *   inlined inventory_show_item_cursor_rect (mage scroll test, jb / ja): held 196 open_anim.1.event=58; 96 open_anim.0.event=0; 296 open_anim.2.event=0
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 *   cases added: open_anim.0.event=0 .. open_anim.2.event=0 (4.S1)
 */
/* branch-review: inventory_close_container_anim CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv1.txt
 *   loop#1  states 3..0 (do-while): exit at the bound close_anim.0 (no early exit)
 *   inlined inventory_show_item_cursor_rect (mage scroll test, jb / ja): held 196 close_anim.1.event=58; 96 close_anim.0.event=0; 296 close_anim.2.event=0
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 *   cases added: close_anim.0.event=0 .. close_anim.2.event=0 (4.S1)
 *   4.A1: pnt->cursor.held_item, pnt->cursor.held_identified: members of g_pointer (include/c2state.h; the
 *         original's g_held_item, g_held_item_flag), no -oa memory nodes: other registers and addressing; the text
 *         is otherwise as the earlier lanes left it, the branches are those above (rule 2a)
 *   mutate-branches: 3 of 3 killed (CONFIG=modular)
 */
/* branch-review: inventory_draw_pack_grid CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv1.txt
 *   loop#1  slots 0..11: exit at the bound pack_grid.0.0 (no early exit)
 *   if#1    slot != -1: taken pack_grid.0.0; not taken pack_grid.* (+mutation)
 *   if#2    the spell book: taken pack_grid.0.0 (seed 11: slots 0, 1); not taken pack_grid.1.0
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* branch-review: inventory_redraw_member CODE2 (4.S1)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv1.txt
 *   if#1    member gone: taken redraw_member.2.3; not taken redraw_member.0.0
 *   if#2    sheet mode: taken redraw_member.0.1; not taken redraw_member.0.0
 *   if#3    member == g_panel_selected: taken redraw_member.0.0; not taken redraw_member.0.1
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* branch-review: inventory_enter CODE2 (4.S2)
 *   source: src/game/ui/inventory.c at phase3; case ids of tests/expected/code2/inv1.txt
 *   loop#1  members 0..3: exit at the bound enter.0 (no early exit)
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 */
/* covers: inventory_draw_item_icon inventory_draw_title_bar inventory_describe_item inventory_draw_ac_badge inventory_draw_portrait_box inventory_show_item_cursor inventory_show_item_cursor_rect inventory_draw_character_sheet inventory_draw_open_container inventory_draw_paper_doll inventory_open_container_anim inventory_close_container_anim inventory_draw_pack_grid inventory_redraw_member inventory_enter party_armour_class */
extern void inventory_draw_item_icon(int, int, int, int), inventory_draw_title_bar(char *), inventory_describe_item(int, int), inventory_draw_ac_badge(int),
    inventory_draw_portrait_box(int), inventory_show_item_cursor(unsigned, unsigned), inventory_show_item_cursor_rect(unsigned, unsigned, int, int, int, int),
    inventory_draw_character_sheet(int), inventory_draw_open_container(int, int), inventory_draw_paper_doll(int), inventory_open_container_anim(int, int, int, int),
    inventory_close_container_anim(int), inventory_draw_pack_grid(int), inventory_redraw_member(int), inventory_enter(void);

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
static unsigned char *dlo, *dhi, *blo, *bhi;
static t_span ex[16]; static int nex, bad;
#define EX(ptr, len) do { ex[nex].p = (ptr); ex[nex].n = (len); nex++; } while (0)
static unsigned long snap(void)
{
    return t_crc_except(&t_stubdata_lo, &t_stubdata_hi, ex, nex) ^ (t_crc_except(blo, bhi, ex, nex) * 3) ^ (t_crc_except(dlo, dhi, ex, nex) * 5);
}
#define RUN(label, stmt) do { unsigned long b_ = snap(); stmt; if (snap() != b_) { bad++; t_line("  !! %s wrote outside its declared set", label); } } while (0)
static void logreset(void) { fk_ncalls = 0; fk_crc = 0; }
static void calls(void) { t_line("  calls=%d crc=%08lx", fk_ncalls, fk_crc); }
/* what the drawing functions may write: the text buffer, the message flag, the page toggle and the pending event */
static void ex_draw(void) { nex = 0; EX(g_text_buf, 256); EX(&g_desc_msg_active, 1); EX(&g_draw_page, 4); EX(&g_pending_story_event, 4); }

#define P8(m, o, v) (*(unsigned char *)((unsigned char *)&g_party[m] + (o)) = (unsigned char)(v))
#define P16(m, o, v) (*(short *)((unsigned char *)&g_party[m] + (o)) = (short)(v))
#define P32(m, o, v) (*(int *)((unsigned char *)&g_party[m] + (o)) = (int)(v))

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
static void make_party(unsigned seed)
{
    static const unsigned short st[] = { 0, 0x100, 0x4000, 0x8000, 0x1f00, 0x0001, 0x4100, 0x0200 };
    int m, k; t_seed(seed);
    for (m = 0; m < 4; m++) {
        unsigned char *r = (unsigned char *)&g_party[m];
        for (k = 0; k < 0x248; k++) r[k] = (unsigned char)t_rand();
        sprintf(g_party[m].name, "HERO%d", m);
        P16(m, 0x10, st[(m + seed) % 8]); P8(m, 0x12, (t_rand() % 20)); P8(m, 0x13, t_rand() % 2); P8(m, 0x14, t_rand() % 6);
        P8(m, 0x15, t_rand() % 6); P8(m, 0x16, (m + seed) % 2 ? 0xff : t_rand() % 6); P8(m, 0x17, (m + seed) % 3 ? 0xff : t_rand() % 6);
        P8(m, 0x1a, t_rand() % 9); P8(m, 0x1b, 10 - (int)(t_rand() % 4));
        P16(m, 0x1c, 1 + t_rand() % 70); P16(m, 0x1e, 10 + t_rand() % 60);
        P16(m, 0x20, 1 + t_rand() % 18); P16(m, 0x22, (m + seed) % 2 ? 0 : 1 + t_rand() % 18); P16(m, 0x24, (m + seed) % 3 ? 0 : 1 + t_rand() % 18);
        for (k = 0; k < 6; k++) { P8(m, 0x32 + 2 * k, 3 + t_rand() % 16); P8(m, 0x33 + 2 * k, 3 + t_rand() % 16); }
        P8(m, 0x3e, (m + seed) % 2 ? 0 : t_rand() % 101); P8(m, 0x3f, (m + seed) % 3 ? 0 : t_rand() % 101);
        P32(m, 0x26, t_rand() % 100000); P32(m, 0x2a, t_rand() % 100000); P32(m, 0x2e, t_rand() % 100000);
        P32(m, 0x1ea, (m + seed) % 3 ? 0 : t_rand() % 10); P32(m, 0x113, (m + seed) % 4 ? 0 : t_rand() % 10); P32(m, 0x132, t_rand() % 256);
        for (k = 0; k < 21; k++) P16(m, 0x40 + 2 * k, t_rand() % 3 == 0 ? -1 : (int)(t_rand() % NITEMS));
        if (seed % 3 == 1) { P16(m, 0x66, -1); P16(m, 0x5c, 6); P16(m, 0x5e, 6); }
        if (seed % 3 == 2) { P16(m, 0x5e, 0xa6); P16(m, 0x40, 0xa6); P16(m, 0x42, 0xa6); }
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
    int i, j, k, m;
    t_check("region m1eee0.bss known", t_region("m1eee0.bss", &blo, &bhi), 1);
    t_check("region m1eee0.data known", t_region("m1eee0.data", &dlo, &dhi), 1);
    make_items();

    /* ================= inventory_draw_item_icon: the plain icon or the detect-magic tint ================= */
    for (i = 0; i < 2; i++) for (j = 0; j < 14; j++) {
        int it = j * 7 + (j == 13 ? 1 : 0);   /* items 0 / 7 / 14 ... have no bonus, items 0 / 11 / 22 ... a word at +0x32 */
        reset(); g_detect_magic_count[0] = (short)i; nex = 0; logreset(); fk_maxlines = 3;
        t_line("item_icon.%d.%d item %d bonus byte %d word %d", i, j, it, itemtab[it * ITSZ + 0x37], *(short *)(itemtab + it * ITSZ + 0x32));
        RUN("inventory_draw_item_icon", inventory_draw_item_icon(10 + j, 20 + i, 30 + j, it));
    }

    /* ================= inventory_draw_title_bar: every text length (the two corrections of the start column), three printed in full ================= */
    for (i = 0; i <= 52; i++) {
        char s[64]; memset(s, 'x', sizeof s); s[i] = 0;
        reset(); nex = 0; EX(&g_text_buf, 0); srand(i + 5); logreset(); fk_maxlines = (i == 0 || i == 20 || i == 52) ? 60 : 0;
        t_line("title_bar.%d length %d", i, i); RUN("inventory_draw_title_bar", inventory_draw_title_bar(s)); calls();
    }

    /* ================= inventory_describe_item: every item, identified or not; the message-active and no-item cases ================= */
    reset(); P32_SET(g_desc_bar_save, fk_ncalls ? 0 : (void *)itemtab);
    for (i = -2; i < NITEMS + 1; i++) {
        int it = i == -2 ? -1 : i == NITEMS ? 0x4a : i;
        reset(); P32_SET(g_desc_bar_save, fk_alloc); ex_draw(); logreset(); fk_maxlines = i == 5 || i == 10 ? 30 : 0;
        if (i == -1) { g_desc_msg_active = 1; strcpy(g_text_buf, "message active"); }
        srand(3);
        RUN("inventory_describe_item", inventory_describe_item(i == -1 ? 4 : it, (it & 1) || it == 0x4a));
        t_line("describe.%d item %d ident %d text=\"%s\" msg=%d calls=%d crc=%08lx rand next=%d", i, it, (it & 1) || it == 0x4a, g_text_buf, g_desc_msg_active, fk_ncalls, fk_crc, rand() & 255);
    }

    /* ================= inventory_draw_ac_badge, portrait box, character sheet, paper doll, pack grid: party fixtures ================= */
    for (k = 0; k < 6; k++) {
        make_party(11 + k); reset(); g_panel_y = (k % 4) * 80;
        for (m = 0; m < 4; m++) {
            ex_draw(); logreset(); fk_maxlines = k == 0 && m < 2 ? 40 : 0;
            t_line("ac_badge.%d.%d status %04x", k, m, g_party[m].status); RUN("inventory_draw_ac_badge", inventory_draw_ac_badge(m)); calls();
            ex_draw(); logreset(); fk_maxlines = k == 0 && m < 2 ? 40 : 0;
            t_line("portrait_box.%d.%d status %04x hp %d/%d", k, m, g_party[m].status, g_party[m].hp, g_party[m].hp_max); RUN("inventory_draw_portrait_box", inventory_draw_portrait_box(m)); calls();
            ex_draw(); logreset(); fk_maxlines = k == 0 && m == 0 ? 80 : 0;
            t_line("character_sheet.%d.%d", k, m); RUN("inventory_draw_character_sheet", inventory_draw_character_sheet(m));
            t_line("  textbuf crc=%08lx", t_crc(0, g_text_buf, 256)); calls();
            ex_draw(); logreset(); fk_maxlines = k == 0 && m < 2 ? 60 : 0; g_open_container[m * 4] = (signed char)(k == 3 ? -1 : 0);
            t_line("paper_doll.%d.%d race medium %d", k, m, g_party[m].race); RUN("inventory_draw_paper_doll", inventory_draw_paper_doll(m)); calls();
            ex_draw(); logreset(); fk_maxlines = k == 0 && m < 1 ? 60 : 0; g_open_container[m * 4] = (signed char)-1;
            t_line("pack_grid.%d.%d", k, m); RUN("inventory_draw_pack_grid", inventory_draw_pack_grid(m)); calls();
        }
    }

    /* ================= inventory_show_item_cursor / _rect: the story event for the scroll sprites ================= */
    for (i = 0; i < 8; i++) {
        static const unsigned SP[8] = { 0, 0xa6, 0xa7, 0xb0, 0xc9, 0xca, 0xffffffff, 5 };
        reset(); g_draw_page = i & 1; nex = 0; EX(&g_draw_page, 4); EX(&g_pending_story_event, 4); logreset();
        t_line("show_item_cursor.%d sprite %u flag %d page %d", i, SP[i], i * 3, g_draw_page); RUN("inventory_show_item_cursor", inventory_show_item_cursor(SP[i], i * 3));
        t_line("  event=%d page=%d", g_pending_story_event, g_draw_page); calls();
        reset(); g_draw_page = i & 1; nex = 0; EX(&g_draw_page, 4); EX(&g_pending_story_event, 4); logreset();
        t_line("show_item_cursor_rect.%d sprite %u", i, SP[i]); RUN("inventory_show_item_cursor_rect", inventory_show_item_cursor_rect(SP[i], i * 3, 10 + i, 20, 30, 40 + i));
        t_line("  event=%d page=%d", g_pending_story_event, g_draw_page); calls();
    }

    /* ================= inventory_draw_open_container: states 1, 2, 3 for several container types ================= */
    {
        static const int KD[6] = { 0, 1, 2, 3, 1, 0 }, TY[6] = { 0, 5, 20, 33, 61, 12 };
        for (i = 0; i < 6; i++) for (j = 1; j <= 4; j++) {
            make_party(30 + i); reset(); g_panel_y = 160; g_open_container[8] = (signed char)KD[i]; g_open_container[9] = (signed char)TY[i]; g_open_container[10] = 1; g_open_container[11] = 3;
            ex_draw(); logreset(); fk_maxlines = i == 0 || (i == 1 && j == 3) ? 50 : 0;
            t_line("open_container.%d.%d kind %d type %d state %d", i, j, KD[i], TY[i], j); RUN("inventory_draw_open_container", inventory_draw_open_container(2, j)); calls();
        }
    }

    /* ================= open / close container animation ================= */
    for (i = 0; i < 3; i++) {
        make_party(50 + i); reset(); g_panel_y = 80; g_held_item = (short)(i * 100 + 0x60); g_held_item_flag = (unsigned char)i;
        nex = 0; EX(g_open_container, 16); EX(&g_draw_page, 4); EX(&g_pending_story_event, 4); EX(g_text_buf, 256); EX(&g_desc_msg_active, 1); logreset(); fk_maxlines = i == 0 ? 80 : 0;
        t_line("open_anim.%d slot %d face %d type %d item %d", i, i, i + 1, i * 7, i + 40); RUN("inventory_open_container_anim", inventory_open_container_anim(i, i + 1, i * 7, i + 40));
        t_line("  open container: %02x %02x %02x %02x | %02x %02x %02x %02x", (unsigned char)g_open_container[0], (unsigned char)g_open_container[1], (unsigned char)g_open_container[2],
               (unsigned char)g_open_container[3], (unsigned char)g_open_container[4], (unsigned char)g_open_container[5], (unsigned char)g_open_container[6], (unsigned char)g_open_container[7]);
        calls();
        t_line("open_anim.%d.event=%d", i, g_pending_story_event); g_pending_story_event = 0;   /* the mage scroll test of the cursor refresh (held 196 = 0xc4) */
        logreset(); fk_maxlines = i == 0 ? 80 : 0;
        t_line("close_anim.%d", i); RUN("inventory_close_container_anim", inventory_close_container_anim(i));
        t_line("  open container: %02x %02x %02x %02x", (unsigned char)g_open_container[i * 4], (unsigned char)g_open_container[i * 4 + 1], (unsigned char)g_open_container[i * 4 + 2],
               (unsigned char)g_open_container[i * 4 + 3]); calls();
        t_line("close_anim.%d.event=%d", i, g_pending_story_event);
    }

    /* ================= inventory_redraw_member / inventory_enter ================= */
    for (k = 0; k < 4; k++) {
        make_party(70 + k); reset();
        for (m = 0; m < 4; m++) {
            g_member_sheet_mode[m] = (m + k) & 1; g_panel_y = m * 80; g_panel_selected = k;
            ex_draw(); logreset(); fk_maxlines = k == 0 ? 30 : 0;
            t_line("redraw_member.%d.%d status %04x sheet %d selected %d", k, m, g_party[m].status, g_member_sheet_mode[m], g_panel_selected); RUN("inventory_redraw_member", inventory_redraw_member(m)); calls();
        }
    }
    for (k = 0; k < 3; k++) {
        make_party(90 + k); reset(); g_held_item = (short)(k == 0 ? -1 : k == 1 ? 12 : 0xb0); g_held_item_flag = (unsigned char)k; g_ui_screen = 7; g_member_sheet_mode[1] = 1; g_panel_selected = 1;
        ex_draw(); EX(&g_panel_y, 4); EX(&g_desc_bar_save, 4); EX(&g_ui_screen, 1); logreset(); fk_maxlines = k == 0 ? 120 : 0; srand(2);
        t_line("enter.%d held %d flag %d", k, g_held_item, g_held_item_flag); RUN("inventory_enter", inventory_enter());
        t_line("  ui=%d panel_y=%d event=%d page=%d bar=%s", g_ui_screen, g_panel_y, g_pending_story_event, g_draw_page, P32_GET(g_desc_bar_save) ? "set" : "null"); calls();
    }
    t_check("writes outside the declared sets", bad, 0);
    return t_done();
}
