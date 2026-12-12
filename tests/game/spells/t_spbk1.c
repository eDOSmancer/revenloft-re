/* Class 3 unit test (call-log fakes), CODE.2 (docs/REFACTOR.md, section 5.5): the spell book screens of module m13a78 from the
   unmodified object build/CODE.2/cc/M13A78.OBJ.  Callees of other modules are the fakes of tests/unit/t_fk13a78.c (log of the
   calls; the hooks of this driver give the names of the spells, the numbers as text, the block allocator and the colour map
   CRC at the palette call); the module's own callees (spell_caster_slot, spellbook_slots_for_level and, below the menu, the
   list drawing, the count adjustment and the palette helpers) are real.  The party record (m2c0c0) is a data stub set by field.
   spellbook_leave_palette  the identity map, the 19 UI colour slots, the palette cleared
   spellbook_palette_peek / spellbook_palette_dim  the brightness flag toggles, the palette load only on the change
   spellbook_draw_list  the buttons of the casters, the six levels, the spell cells, the palette fade; the table of rows filled
   spellbook_adjust_count  clicks over the grid of cells of every level (outside, between, inside, minus / plus half, points used up)
   spellbook_menu  scripted mouse: idle edges, a click in the list, a click on a caster, on Done
   spellbook_screen_priest / spellbook_screen_mage  the loop over the casters of the party (a paladin, a ring of the mage)
   Per case "nothing else changed" is a CRC of the data and bss of the module and of all data stubs, without the objects the
   function may write. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world.h"
#include "records.h"
#include "codes.h"
#include "t.h"
/* branch-review: spellbook_draw_list CODE2 (4.S4)
 *   source: src/game/spells/book.c at phase3; case ids of tests/expected/code2/spbk1.txt (drawlist.v0..v2.ch0/ch1: three
 *           parties x both kinds; drawlist.text.*: the same calls with the labels and the colour map logged)
 *   loop#1  k < 256 (identity map): exit at the bound drawlist.text.v0.ch0 (map-at-colour); no early exit
 *   loop#2  k < 5 (buttons): exit at the bound drawlist.v0.ch0; no early exit
 *   if#1    k == 4 || spell_caster_slot(kind, k) >= 0: k == 4 drawlist.v0.ch0 (Done); caster drawlist.v0.ch0 (member 0
 *           cleric); neither drawlist.v0.ch0 (member 1, a mage, for the priest list)
 *   if#2    k == 4: taken drawlist.text.v0.ch0 (the Done label); not taken drawlist.text.v0.ch0 (member names)
 *   loop#3  level < 6: exit at the bound drawlist.v0.ch0; no early exit
 *   loop#4  spell < spells of [kind][level]: exit at the bound drawlist.v0.ch0 (priest counts), drawlist.v0.ch1 (kind 1:
 *           the mage counts behind the priest ones); no early exit (the continue only skips)
 *   if#3    memorised == SPELL_NOT_KNOWN: taken drawlist.v0.ch0 (0xf cells, one in seven); not taken drawlist.v0.ch0
 *   loop#5  k < 256 (identity map again, before the 19 remap entries): exit at the bound drawlist.v0.ch0 (map crc at
 *           pf_video_sprite_remap in the log), drawlist.text.v0.ch0 (map-after); no early exit
 *   mutate-branches: 8 of 9 killed (CONFIG=reference); survivors: +0x30d jl (loop#5 cut to its first pass: equivalent -
 *           loop#1 left the map the identity except entries 0 and 0x1b, the pass k = 0 restores entry 0 and the remap
 *           writes 0x1b = 0xf1 again; nothing between the loops writes the map)
 *   cases added: drawlist.text.* (4.S4)
 *   4.V4: the drawing calls gfx_sprite_remap -> gfx_image_remap (include/engdraw.h: the same platform call); the branches above unchanged; mutation run again (lane 4.V4)
 *   mutate-branches: 9 of 10 killed (CONFIG=modular, rule 2a: the code the 4.V4 change starts from, run on the working tree with the change taken out; survivor +0x319 jl: the survivor named above, at its modular offset)
 *   4.G3: g_res_base_hud is a member of g_world_data (gd->res_base_hud; include/c2state.h): no -oa memory node,
 *         other registers and addressing; the text is otherwise as lane 4.V4 left it, the branches are those above
 *         (rule 2a)
 *   mutate-branches: 9 of 10 killed (CONFIG=modular); survivors: +0x319 jl (loop#5 cut to its first pass, the
 *           equivalent mutant named above)
 */
/* branch-review: spellbook_leave_palette CODE2 (4.S4)
 *   source: src/game/spells/book.c at phase3; case ids of tests/expected/code2/spbk1.txt (leave: two maps and palettes)
 *   loop#1  k < 256 (identity before the remap): exit at the bound leave (map crc at pf_video_sprite_remap); no early exit
 *   loop#2  k < 256 (identity after): exit at the bound leave (map crc); no early exit
 *   mutate-branches: 2 of 2 killed (CONFIG=reference)
 *   4.V4: the drawing calls gfx_sprite_remap -> gfx_image_remap (include/engdraw.h: the same platform call); the branches above unchanged; mutation run again (lane 4.V4)
 *   mutate-branches: 2 of 2 killed (CONFIG=modular, rule 2a: the code the 4.V4 change starts from, run on the working tree with the change taken out)
 */
/* branch-review: spellbook_adjust_count CODE2 (4.S4)
 *   source: src/game/spells/book.c at phase3; case ids of tests/expected/code2/spbk1.txt (adjust.ch0 / adjust.ch1: clicks
 *           at 9 x 10 offsets, two column shifts, over the six lists, both kinds; the calls-crc / sk-crc / rows summary)
 *   loop#1  level < 6: exit at the bound adjust.ch0 (clicks outside every list); early exit (return) adjust.ch0 (drawn)
 *   if#1    click_x <= x + 0x2d || click_x >= x + 0xa5: left adjust.ch0 (dx 0x2d), right adjust.ch0 (dx 0xa5); inside
 *           adjust.ch0 (dx 0x2e .. 0xa4)
 *   if#2    y + 2 <= click_y <= y + 9 (minus): taken adjust.ch0 (dy 2, 9); not taken adjust.ch0 (dy 0, 1, 10)
 *   if#3    y + 0xd <= click_y <= y + 0x15 (plus): taken adjust.ch0 (dy 13, 21); not taken adjust.ch0 (dy 12, 22)
 *   if#4    delta == 0: taken adjust.ch0 (dy 10, 12, 40); not taken adjust.ch0
 *   if#5    the column's id == -1: taken adjust.ch0 (columns past the known spells); not taken adjust.ch0
 *   loop#2  column < spells of [kind][level]: exit at the bound adjust.ch0, adjust.ch1 (mage counts); no early exit
 *   if#6    id != -1: taken adjust.ch0; not taken adjust.ch0
 *   if#7    used + delta > level_points: taken adjust.ch0 (points 1..4 used up); not taken adjust.ch0
 *   if#8    delta == -1 && cnt == 0: both adjust.ch0 (minus on a zero count); minus on a count adjust.ch0, plus adjust.ch0
 *   if#9    level < 3: taken adjust.ch0 (left half of the picture); not taken adjust.ch0 (lev3 lines: right half)
 *   mutate-branches: 15 of 15 killed (CONFIG=reference)
 */
/* branch-review: spellbook_menu CODE2 (4.S4)
 *   source: src/game/spells/book.c at phase3; case ids of tests/expected/code2/spbk1.txt (menu.v0..v4: scripted mouse)
 *   loop#1  k < 6 (allocations): exit at the bound menu.v0; no early exit
 *   loop#2  for (;;): exit by break menu.v0 (Done when the script is used up), menu.v1 (a caster); no bound
 *   if#1    !mouse_poll_buttons(): taken menu.v0 (idle entries); not taken menu.v0 (presses)
 *   if#2    g_mouse_col == 0x13f || g_mouse == 0x18f: column menu.v3 (0x13f), row menu.v0 (0x18f); neither menu.v0 (0, 0)
 *   if#3    g_mouse < 0xf: taken menu.v1 (row 5); not taken menu.v0 (row 100: a click in the list)
 *   if#4    button_row >= 0 && button_row < 0x30 && clicked != selected: all menu.v0 (button 2); row < 0 menu.v4 (column 2);
 *           row >= 0x30 menu.v1 (5 + 0x42 + 0x30); clicked == selected menu.v1 (button 0)
 *   if#5    clicked == 4: taken menu.v0 (returned 4); not taken menu.v0 (button 2)
 *   if#6    spell_caster_slot(kind, clicked) >= 0: taken menu.v1 (member 3, returned 3); not taken menu.v0 (member 2, a
 *           paladin below level 9)
 *   loop#3  while (mouse_poll_buttons()): exit menu.v0 (release); repeat menu.v2 (pressed twice at the end of the script)
 *   loop#4  k < 6 (frees): exit at the bound menu.v0; no early exit
 *   mutate-branches: 12 of 12 killed (CONFIG=reference)
 *   cases added: menu.v4 (4.S4)
 */
/* covers: spellbook_leave_palette spellbook_palette_peek spellbook_palette_dim spellbook_draw_list spellbook_adjust_count spellbook_menu spellbook_screen_priest spellbook_screen_mage */
extern struct party_member g_party[4];
extern void spellbook_leave_palette(void), spellbook_palette_peek(int a, int b), spellbook_palette_dim(int f), spellbook_draw_list(int ch, int sel, int y, int pal, struct spell_cell *sk, unsigned char *mx, int nm),
            spellbook_adjust_count(int who, int x, int y, int font, struct spell_cell *base, unsigned char *pts, int names);
extern int spellbook_menu(int m, int cur, int a, int b, int c, int d, int e), spellbook_screen_priest(void), spellbook_screen_mage(void);
struct LBOX { int x, y; }; struct LSP { signed char id, cnt; };
extern P32S(LSP) g_spellbook_rows[6]; extern struct LBOX g_spellbook_list_pos[6]; extern unsigned char g_ui_colour_map[256], g_spellbook_palette_bright, g_spell_slots[2], g_spell_slots_l3;
extern unsigned char g_palette[769], g_held_item_flag, g_cursor_shapes[]; extern int g_draw_page, g_palette_set; extern short g_held_item; extern char g_text_buf[177]; extern int g_res_base_hud;
extern unsigned char g_mouse_col[2], g_mouse[2], g_mouse_buttons[2];
extern unsigned char t_stubdata_lo[], t_stubdata_hi[];
extern char fk_lg[]; extern int fk_len, fk_calls; extern unsigned long fk_crc; extern void fk_reset(void);
extern int (*fk_fn_res_string_get)(int, int, int, int, int, int), (*fk_fn_str_int_to_dec)(int, int, int, int, int, int), (*fk_fn_mem_alloc)(int, int, int, int, int, int),
           (*fk_fn_mem_free)(int, int, int, int, int, int), (*fk_fn_mouse_poll_buttons)(int, int, int, int, int, int), (*fk_fn_gfx_remap_sprite)(int, int, int, int, int, int),
           (*fk_fn_party_wears_ring)(int, int, int, int, int, int), (*fk_fn_res_get)(int, int, int, int, int, int);
extern void fk_L(const char *fmt, ...);
extern int (*fk_fn_text_draw_centred)(int, int, int, int, int, int), (*fk_fn_text_set_colour)(int, int, int, int, int, int);

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long snap(const t_span *ex, int n)
{ return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(blo, bhi, ex, n) ^ t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, n); }

static int h_names(int buf, int n, int c, int d, int e, int f) { sprintf((char *)buf, "S%d", n); return 0; }
static char decbuf[16];
static int h_dec(int a, int b, int c, int d, int e, int f) { sprintf(decbuf, "%d", a); return (int)decbuf; }
static char pool[8][32]; static int npool;
static int h_alloc(int n, int b, int c, int d, int e, int f) { return (int)pool[npool++ & 7]; }
static int h_free(int p, int b, int c, int d, int e, int f) { fk_L("[blk %d]", (int)((char *)p - pool[0]) / 32); return 0; }
static int h_remap(int a, int map, int sh, int d, int e, int f) { fk_L("[map crc %08lx]", t_crc(0, (void *)map, 256)); return 0; }
static int h_ring(int k, int item, int c, int d, int e, int f) { return k == 1; }
static int h_res(int a, int b, int c, int d, int e, int f) { return a * 16 + b; }

/* the strings of text_draw_centred and the colour map at text_set_colour (cases drawlist.text.*); text-crc is the CRC
   of each label's own characters (lane 5.B: it took 8 bytes whatever the length - behind a short label lay the
   compilers' literal pool) */
static unsigned long txcrc, mapcrc; static char txbuf[160];
static int h_centred(int a, int b, int c, int str, int e, int f)
{ if (strlen(txbuf) < 140) sprintf(txbuf + strlen(txbuf), "%.8s|", (char *)str); txcrc = t_crc(txcrc, (char *)str, strlen((char *)str)); return 0; }
static int h_colour(int map, int b, int c, int d, int e, int f)
{ if ((unsigned char *)map == g_ui_colour_map) mapcrc = t_crc(mapcrc, g_ui_colour_map, 256); return 0; }

typedef struct { int r, col, row; } ms_t;
static ms_t script[64]; static int nscript, pos, exh;
static int h_poll(int a, int b, int c, int d, int e, int f)
{
    ms_t *m;
    if (pos >= nscript) {                      /* the end of the script: alternately pressed on Done and released, so no loop can hang */
        exh++; *(short *)g_mouse = 5; *(short *)g_mouse_col = 5 + 0x42 * 4 + 1; return exh & 1;
    }
    m = &script[pos++]; *(short *)g_mouse = (short)m->row; *(short *)g_mouse_col = (short)m->col; return m->r;
}
static void ms(int r, int row, int col) { script[nscript].r = r; script[nscript].col = col; script[nscript++].row = row; }
static void ms_reset(void) { nscript = 0; pos = 0; exh = 0; npool = 0; }

static void rep(const char *tag)
{
    if (fk_len < 600) t_line("%s calls=%d log:%s", tag, fk_calls, fk_lg);
    else t_line("%s calls=%d crc=%08lx head:%.240s", tag, fk_calls, fk_crc, fk_lg);
}
static unsigned long rowscrc(void)
{
    unsigned long c = 0; int l;
    for (l = 0; l < 6; l++) c = t_crc(c, P32_GET(g_spellbook_rows[l]), 20);
    return c;
}
static void party(int variant)
{
    int i, l, n; memset(g_party, 0, sizeof g_party);
    for (i = 0; i < 4; i++) {
        g_party[i].cls[0] = g_party[i].cls[1] = g_party[i].cls[2] = -1; g_party[i].status = 0; g_party[i].level[0] = (short)(2 + i + variant);
        for (l = 0; l < 8; l++) for (n = 0; n < 10; n++) { g_party[i].priest_spell[l][n].memorised = (unsigned char)((i + l + n + variant) % 5 == 0 ? 0xf : (i + l * 3 + n) % 4); g_party[i].mage_spell[l][n].memorised = (unsigned char)((i + l * 2 + n) % 6 == 0 ? 0xf : (n + l) % 3); }
        g_party[i].name[0] = (char)('A' + i);
    }
    g_party[0].cls[0] = 3; g_party[1].cls[0] = 4; g_party[2].cls[0] = 1; g_party[2].level[0] = variant ? 9 : 5; g_party[3].cls[0] = 2; g_party[3].cls[1] = 3; g_party[3].level[1] = 4;
    if (variant == 2) g_party[0].status = 0x8000;
    g_party[1].ability[ABIL_INT][1] = 17; g_party[0].ability[ABIL_WIS][1] = 16; g_party[3].ability[ABIL_WIS][1] = 12;
}

static int page_v3;
int main(void)
{
    int bad = 0, i, k, v, lev, x, y, ch; unsigned long before, after, crc; t_span ex[10]; static struct spell_cell sk[80]; static unsigned char mx[8]; char s[120];
    t_check("region m13a78.data known", t_region("m13a78.data", &dlo, &dhi), 1);
    t_check("region m13a78.bss known", t_region("m13a78.bss", &blo, &bhi), 1);
    t_stub_counting = 1;
    g_res_base_hud = 1000; g_palette_set = 3;
    fk_fn_res_string_get = h_names; fk_fn_str_int_to_dec = h_dec; fk_fn_mem_alloc = h_alloc; fk_fn_mem_free = h_free; fk_fn_mouse_poll_buttons = h_poll; fk_fn_gfx_remap_sprite = h_remap;
    fk_fn_party_wears_ring = h_ring; fk_fn_res_get = h_res;
    ex[0].p = &g_draw_page; ex[0].n = 4; ex[1].p = g_ui_colour_map; ex[1].n = 256; ex[2].p = g_spellbook_rows; ex[2].n = sizeof g_spellbook_rows; ex[3].p = g_palette; ex[3].n = 769;
    ex[4].p = &g_spellbook_palette_bright; ex[4].n = 1; ex[5].p = g_text_buf; ex[5].n = 177; ex[6].p = g_spell_slots; ex[6].n = 2; ex[7].p = &g_spell_slots_l3; ex[7].n = 1; ex[8].p = g_mouse; ex[8].n = 2; ex[9].p = g_mouse_col; ex[9].n = 2;

    /* ---- spellbook_leave_palette */
    for (v = 0; v < 2; v++) {
        memset(g_palette, v ? 0x33 : 0, 769); for (i = 0; i < 256; i++) g_ui_colour_map[i] = (unsigned char)(i * 7 + v);
        fk_reset(); before = snap(ex, 10); spellbook_leave_palette(); after = snap(ex, 10); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        rep("leave"); t_line("  map crc=%08lx palette crc=%08lx", t_crc(0, g_ui_colour_map, 256), t_crc(0, g_palette, 769));
    }
    /* ---- the two palette helpers */
    for (v = 0; v < 4; v++) {
        g_spellbook_palette_bright = (unsigned char)(v & 1); g_draw_page = v >> 1; fk_reset(); before = snap(ex, 10);
        if (v % 2 == 0) spellbook_palette_peek(40 + v, 7 + v); else spellbook_palette_dim(9 + v);
        after = snap(ex, 10); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        rep(v % 2 == 0 ? "peek" : "dim"); t_line("  bright=%d page=%d", g_spellbook_palette_bright, g_draw_page);
        g_spellbook_palette_bright = (unsigned char)(v & 1); fk_reset(); g_held_item = (short)(v * 5); g_held_item_flag = (unsigned char)v;
        if (v % 2 == 0) spellbook_palette_dim(3 + v); else spellbook_palette_peek(50, 5 + v);
        rep(v % 2 == 0 ? "dim" : "peek"); t_line("  bright=%d page=%d", g_spellbook_palette_bright, g_draw_page);
    }
    g_held_item = 0; g_held_item_flag = 0;

    /* ---- spellbook_draw_list */
    for (v = 0; v < 3; v++) {
        party(v); t_seed(v + 5); for (i = 0; i < 80; i++) { sk[i].memorised = (unsigned char)(t_rand_n(7) == 0 ? 0xf : t_rand_n(4)); sk[i].left = 0; } for (i = 0; i < 8; i++) mx[i] = (unsigned char)t_rand_n(5);
        for (ch = 0; ch < 2; ch++) {
            for (i = 0; i < 6; i++) memset(pool[i], 0x55, 32);
            ms_reset(); for (i = 0; i < 6; i++) P32_SET(g_spellbook_rows[i], (struct LSP *)pool[i]); g_draw_page = v & 1; g_held_item = (short)v;
            fk_reset(); before = snap(ex, 10); spellbook_draw_list(ch, v + ch, 4 + 8 * v, 20 + v, sk, mx, 0x42 + 0x50 * ch); after = snap(ex, 10); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
            sprintf(s, "drawlist.v%d.ch%d", v, ch); rep(s); t_line("  rows crc=%08lx page=%d slot=%d,%d", rowscrc(), g_draw_page, g_spell_slots[0], g_spell_slots[1]);
        }
    }
    /* the same calls with the button labels and the colour map logged (4.S4: the map at text_set_colour, the map left behind,
       the Done label against the member names) */
    for (v = 0; v < 3; v++) {
        party(v); t_seed(v + 5); for (i = 0; i < 80; i++) { sk[i].memorised = (unsigned char)(t_rand_n(7) == 0 ? 0xf : t_rand_n(4)); sk[i].left = 0; } for (i = 0; i < 8; i++) mx[i] = (unsigned char)t_rand_n(5);
        for (ch = 0; ch < 2; ch++) {
            for (i = 0; i < 6; i++) memset(pool[i], 0x55, 32);
            ms_reset(); for (i = 0; i < 6; i++) P32_SET(g_spellbook_rows[i], (struct LSP *)pool[i]); g_draw_page = v & 1; g_held_item = (short)v;
            for (i = 0; i < 256; i++) g_ui_colour_map[i] = (unsigned char)(i * 5 + 3);
            fk_reset(); txcrc = mapcrc = 0; txbuf[0] = 0; fk_fn_text_draw_centred = h_centred; fk_fn_text_set_colour = h_colour;
            spellbook_draw_list(ch, v + ch, 4 + 8 * v, 20 + v, sk, mx, 0x42 + 0x50 * ch);
            fk_fn_text_draw_centred = 0; fk_fn_text_set_colour = 0;
            t_line("drawlist.text.v%d.ch%d labels=%s text-crc=%08lx map-at-colour=%08lx map-after=%08lx", v, ch, txbuf, txcrc, mapcrc, t_crc(0, g_ui_colour_map, 256));
        }
    }
    /* ---- spellbook_adjust_count: the cell grid of every level */
    for (ch = 0; ch < 2; ch++) {
        static const int dx[] = { 0x2d, 0x2e, 0x30, 0x3a, 0x3b, 0x47, 0x80, 0xa4, 0xa5 }, dy[] = { 0, 1, 2, 9, 10, 12, 13, 21, 22, 40 }; unsigned long cl = 0, cs = 0; int nl = 0, shown = 0;
        party(0); t_seed(33 + ch); for (i = 0; i < 80; i++) { sk[i].memorised = (unsigned char)(t_rand_n(5) == 0 ? 0xf : t_rand_n(3)); sk[i].left = 0; } for (i = 0; i < 8; i++) mx[i] = (unsigned char)(1 + t_rand_n(4));
        for (i = 0; i < 6; i++) memset(pool[i], 0x55, 32);
        ms_reset(); for (i = 0; i < 6; i++) P32_SET(g_spellbook_rows[i], (struct LSP *)pool[i]); fk_reset(); spellbook_draw_list(ch, 0, 0, 20, sk, mx, 0x42);
        for (lev = 0; lev < 6; lev++) for (k = 0; k < 2; k++) for (x = 0; x < 9; x++) for (y = 0; y < 10; y++) {
            int xx = g_spellbook_list_pos[lev].x + dx[x] + (k ? 12 * (x % 3) : 0), yy = g_spellbook_list_pos[lev].y + dy[y];
            fk_reset(); g_draw_page = (x + y) & 1; before = snap(ex, 10); spellbook_adjust_count(ch, xx, yy, 0x32, sk, mx, 0x42); after = snap(ex, 10);
            if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
            cl = t_crc_long(cl, (long)fk_crc ^ fk_calls); nl += fk_calls > 0; cs = t_crc(cs, sk, 80);
            if (fk_calls > 0 && shown < 14) { shown++; t_line("  adjust.ch%d lev%d (%d,%d) calls=%d log:%.200s", ch, lev, xx - g_spellbook_list_pos[lev].x, yy - g_spellbook_list_pos[lev].y, fk_calls, fk_lg); }
        }
        t_line("adjust.ch%d calls-crc=%08lx drawn=%d sk-crc=%08lx rows=%08lx", ch, cl, nl, cs, rowscrc());
    }
    /* ---- spellbook_menu: scripted mouse */
    for (v = 0; v < 5; v++) {
        if (v == 4) page_v3 = g_draw_page;                                   /* menu.v4 leaves the page as v3 did for the screens below */
        party(0); t_seed(v); for (i = 0; i < 80; i++) { sk[i].memorised = (unsigned char)t_rand_n(3); sk[i].left = 0; } for (i = 0; i < 8; i++) mx[i] = 3;
        ms_reset(); g_spellbook_palette_bright = (unsigned char)(v & 1); g_draw_page = 0;
        if (v == 0) { ms(0, 0, 0); ms(0, 0x18f, 20); ms(0, 5, 0x13f); ms(1, 100, g_spellbook_list_pos[0].y + 5); ms(0, 0, 0); ms(1, 5, 5 + 0x42 * 2 + 3); }    /* idle, peek edges, a click in the list, a caster */
        if (v == 1) { ms(1, 5, 5 + 3); ms(0, 0, 0); ms(1, 5, 5 + 0x42 * 1 + 0x30); ms(0, 0, 0); ms(1, 5, 5 + 0x42 * 3 + 4); ms(1, 5, 5 + 0x42 * 4); }  /* current entry, past the button, a non-caster (Done not used) */
        if (v == 2) { ms(1, 20, 20); ms(0, 0, 0); ms(1, 9999, 9999); }
        if (v == 3) { ms(0, 5, 0x13f); ms(0, 0, 0); ms(0, 0x18f, 0); }
        if (v == 4) { ms(1, 5, 2); ms(0, 0, 0); }                                    /* a press above the first button (4.S4) */
        fk_reset(); before = snap(ex, 10); i = spellbook_menu(0, 0, 4, 20, (int)sk, (int)mx, 0x42); after = snap(ex, 10); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        sprintf(s, "menu.v%d", v); rep(s); t_line("  returned %d script used %d of %d sk-crc=%08lx", i, pos, nscript, t_crc(0, sk, 80));
    }
    g_draw_page = page_v3;
    /* ---- the two screens */
    for (v = 0; v < 3; v++) for (k = 0; k < 2; k++) {
        party(v); t_seed(v * 2 + k); ms_reset(); g_spellbook_palette_bright = 0;
        ms(1, 5, 5 + 0x42 * 2 + 1); ms(0, 0, 0); ms(1, 5, 5 + 0x42 * (k ? 0 : 3) + 1); ms(0, 0, 0);
        fk_reset(); before = snap(ex, 10); i = k ? spellbook_screen_mage() : spellbook_screen_priest(); after = snap(ex, 10); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        sprintf(s, "screen.%s.v%d", k ? "mage" : "priest", v); rep(s); t_line("  returned %d script used %d of %d slots=%d,%d l3=%d party crc=%08lx", i, pos, nscript, g_spell_slots[0], g_spell_slots[1], g_spell_slots_l3, t_crc(0, &g_party, sizeof g_party));
    }
    t_stub_report();
    t_check("property failures", bad, 0);
    return t_done();
}
