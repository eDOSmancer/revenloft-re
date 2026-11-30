/* Class 3 unit test (call-log fakes), CODE.2 (docs/REFACTOR.md, section 5.5): the dialogues and the game menu of module
   m13a78 from the unmodified object build/CODE.2/cc/M13A78.OBJ.  Callees of other modules are the fakes of tests/unit/t_fk13a78.c
   (log of the calls); the mouse and the keyboard are scripted (an exhausted script reads as released / no key, the mouse position
   stays), the module's own callees are real (the spell screens, the options screen and the confirmation below the game menu).
   ui_msg_box_wait  two lines, wait for a click or a key, then release of both
   ui_msg_panel  the wrapped text panel
   ui_confirm_dialogue  the frame from rand(), the two buttons: positions on and around both edges, outside ignored
   game_menu  not open (mouse right of the menu); hover; a click on the automap, the spell screens, the options and quit entries;
   the load and save entries (lane 4.S12): the real screens of the module left with the right button (2), the load screen
   failing on the work directory (a name chdir does not find: 1, the message panel), the save screen with the name edit
   cancelled (0) and with SAVE.DAT not opened for writing (1, the message panel), the rest entry (rest_party blocked: the message), pray and memorize with no caster in the party (no screen: 0)
   Per case "nothing else changed" is a CRC of the data and bss of the module and of all data stubs, without the objects the
   function may write. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world.h"
#include "records.h"
#include "codes.h"
#include "t.h"
/* branch-review: game_menu CODE2 (4.S12)
 *   source: src/game/ui/menu.c at phase3; case ids of tests/expected/code2/ui1.txt
 *   if#1    g_mouse >= 0x40 (not open): taken gamemenu.0; not taken gamemenu.1
 *   loop#1  while (g_mouse < 0x40): exit (the mouse leaves) gamemenu.1 gamemenu.load.1 (the slot click at row 0x5a); body gamemenu.2
 *   if#2    redraw: taken gamemenu.1 (first pass) gamemenu.2 (after the automap); not taken gamemenu.rest.5 (rest leaves redraw 0)
 *   loop#2  for entry < 8: exit at the bound gamemenu.1; no early exit
 *   loop#3  while (!mouse_poll_buttons() && g_mouse < 0x40): click operand ends it gamemenu.2; leave operand ends it gamemenu.1; body gamemenu.1 (hover)
 *   if#3    hover_entry == highlighted (continue): taken gamemenu.1 (row 45 twice); not taken gamemenu.1 (row 90) gamemenu.rest.5 (released over entry 2)
 *   if#4    !mouse_poll_buttons() (continue): taken gamemenu.1 (no click when the mouse left); not taken gamemenu.2
 *   case#1  MENU_REST: gamemenu.rest.5 (rest_party blocked, the button still held once)
 *   loop#4  while (mouse_poll_buttons()) after rest_party: body and exit gamemenu.rest.5
 *   case#2  MENU_PRAY: gamemenu.3 gamemenu.pray.6
 *   if#5    spellbook_screen_priest(): taken gamemenu.3 (redraw, palette); not taken gamemenu.pray.6 (no caster)
 *   case#3  MENU_MEMORIZE: gamemenu.4 gamemenu.memorize.7
 *   if#6    spellbook_screen_mage(): taken gamemenu.4; not taken gamemenu.memorize.7
 *   case#4  MENU_AUTOMAP: gamemenu.2
 *   case#5  MENU_LOAD: gamemenu.load.0 gamemenu.load.1
 *   if#7    save_screen_load() == 1: taken gamemenu.load.1 (the work directory not found: the panel); not taken gamemenu.load.0 (right button: 2)
 *   case#6  MENU_SAVE: gamemenu.save.2 gamemenu.save.3 gamemenu.save.4
 *   if#8    save_screen_save() == 1: taken gamemenu.save.4 (SAVE.DAT not opened: the panel); not taken gamemenu.save.2 (2) gamemenu.save.3 (name edit cancelled: 0)
 *   case#7  MENU_QUIT: gamemenu.5 gamemenu.6
 *   if#9    ui_confirm_dialogue(g_quit_prompt): taken gamemenu.6 (game_exit is a fake that returns: break); not taken gamemenu.5
 *   case#8  MENU_OPTIONS: gamemenu.7
 *   mutate-branches: 15 of 15 killed (CONFIG=reference)
 *   cases added: gamemenu.load.0 gamemenu.load.1 gamemenu.save.2 gamemenu.save.3 gamemenu.save.4 gamemenu.rest.5 gamemenu.pray.6 gamemenu.memorize.7 (4.S12)
 *   4.G3: g_res_base_hud is a member of g_world_data (gd->res_base_hud; include/c2state.h): no -oa memory node,
 *         other registers and addressing; the text is otherwise as lane 4.S12 left it, the branches are those above
 *         (rule 2a)
 *   mutate-branches: 16 of 16 killed (CONFIG=modular)
 *   4.A1: pnt->mouse.x, pnt->mouse.y, pnt->cursor.held_item, pnt->cursor.held_identified: members of g_pointer
 *         (include/c2state.h; the original's g_mouse, g_mouse_col, g_held_item, g_held_item_flag), no -oa memory
 *         nodes: other registers and addressing; the text is otherwise as the earlier lanes left it, the branches
 *         are those above (rule 2a)
 *   mutate-branches: 16 of 16 killed (CONFIG=modular)
 */
/* branch-review: ui_msg_box_wait CODE2 (4.V2)
 *   source: src/game/ui/menu.c at phase3; case ids of tests/expected/code2/ui1.txt
 *   loop#1  while (mouse_poll_buttons()): exit at once msgbox.0 msgbox.1 msgbox.3; body msgbox.2 (the button held at the start); exit after the release msgbox.2
 *   loop#2  while (!mouse_poll_buttons() && !eng_key_peek()): body msgbox.2 msgbox.3; the mouse operand ends it msgbox.0 msgbox.2; the key operand ends it msgbox.1 msgbox.3
 *   loop#3  while (mouse_poll_buttons() || eng_key_peek()): the mouse operand keeps it msgbox.2 msgbox.3; the key operand keeps it msgbox.1 msgbox.3; exit (both false) msgbox.0 msgbox.1 msgbox.2 msgbox.3
 *   mutate-branches: 5 of 5 killed (CONFIG=reference)
 */
/* branch-review: ui_confirm_dialogue CODE2 (4.G3)
 *   source: src/game/ui/menu.c at phase3; case ids of tests/expected/code2/ui1.txt (confirm.x<pointer row>.c<pointer column>: the first
 *   click; a second click on the upper button ends the loop when the first misses, `used 4`)
 *   loop#1  x < 0xf0 (the fill, columns): exit at the bound confirm.xc8.c60 (calls=, crc= of the drawing log); no early exit
 *   loop#2  y < 0x120 (the fill, rows): exit at the bound confirm.xc8.c60; no early exit
 *   loop#3  y < 0x118 (the left and right edge): exit at the bound confirm.xc8.c60; no early exit
 *   loop#4  x < 0xe0 (the top and bottom edge): exit at the bound confirm.xc8.c60; no early exit
 *   loop#5  for (;;): left by a return at the first click confirm.xc8.c60 (used 2); repeated confirm.xc7.c60 confirm.xc8.c5f (used 4)
 *   loop#6  while (mouse_poll_buttons()): ends at its first poll confirm.xc8.c60 (the button is up); no case holds the
 *           button over a poll - the inverted jump is killed (it waits for the press here and for the release below: other polls used)
 *   loop#7  while (!mouse_poll_buttons()): ends at its first poll confirm.xc8.c60 (pressed); the same remark
 *   if#1    g_mouse < 0xc8 || g_mouse > 0xe0: left confirm.xc7.c60; right confirm.xe1.c60; inside confirm.xc8.c60 confirm.xe0.c60
 *   if#2    column >= 0x60 && < 0x90 (the upper button, 0): taken confirm.xc8.c60 confirm.xc8.c8f; not taken confirm.xc8.c5f confirm.xc8.c90
 *   if#3    column >= 0xb0 && < 0xe0 (the lower button, 1): taken confirm.xc8.cb0 confirm.xc8.cdf; not taken confirm.xc8.caf confirm.xc8.ce0
 *   mutate-branches: 12 of 12 killed (CONFIG=reference)
 *   4.A1: pnt->mouse.x, pnt->mouse.y: members of g_pointer (include/c2state.h; the original's g_mouse, g_mouse_col),
 *         no -oa memory nodes: other registers and addressing; the text is otherwise as the earlier lanes left it,
 *         the branches are those above (rule 2a)
 *   mutate-branches: 12 of 12 killed (CONFIG=modular)
 */
/* covers: ui_msg_box_wait ui_msg_panel ui_confirm_dialogue game_menu */
extern struct party_member g_party[4];
extern void ui_msg_box_wait(char *a, char *b), ui_msg_panel(int a), game_menu(void); extern int ui_confirm_dialogue(char *msg);
extern int g_draw_page, g_palette_set; extern char *g_res_base_hud; extern short g_menu_request, g_pause_requested, g_held_item; extern unsigned char g_level_save_inhibit, g_ui_screen, g_frame_recapture, g_held_item_flag;
extern unsigned char g_spellbook_palette_bright, g_palette[769], g_ui_colour_map[256], g_spell_slots[2]; extern char g_text_buf[177]; struct LSP { signed char id, cnt; }; extern struct LSP *g_spellbook_rows[6]; extern void *g_ui_saved_strips[10];
extern unsigned char g_mouse_col[2], g_mouse[2], g_mouse_buttons[2]; extern unsigned g_level;
extern char g_save_slot_names[551], g_save_dir_template[16], g_save_path[160], g_save_name_edit[80]; extern unsigned char g_dir_work[5];
extern int (*fk_fn_pf_key_get)(int, int, int, int, int, int); extern int g_party_x;
extern unsigned char t_stubdata_lo[], t_stubdata_hi[];
extern char fk_lg[]; extern int fk_len, fk_calls; extern unsigned long fk_crc; extern void fk_reset(void);
extern int (*fk_fn_mouse_poll_buttons)(int, int, int, int, int, int), (*fk_fn_pf_key_peek)(int, int, int, int, int, int), (*fk_fn_gfx_grab_sprite)(int, int, int, int, int, int),
           (*fk_fn_mem_alloc)(int, int, int, int, int, int), (*fk_fn_ui_msgbox)(int, int, int, int, int, int), (*fk_fn_pf_file_open_rw)(int, int, int, int, int, int);
extern long fk_ret_pf_file_open_rw;
extern void fk_L(const char *fmt, ...);

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long snap(const t_span *ex, int n)
{ return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(blo, bhi, ex, n) ^ t_crc_except(t_stubdata_lo, t_stubdata_hi, ex, n); }

typedef struct { int r, row, col, btn; } ms_t;
static ms_t script[64]; static int nscript, pos;
static int keys[16], nkeys, kpos;
static int h_poll(int a, int b, int c, int d, int e, int f)
{
    ms_t *m; if (pos >= nscript) return 0;
    m = &script[pos++]; *(short *)g_mouse = (short)m->row; *(short *)g_mouse_col = (short)m->col; *(short *)g_mouse_buttons = (short)m->btn; return m->r;
}
static int h_key(int a, int b, int c, int d, int e, int f) { return kpos < nkeys ? keys[kpos++] : 0; }
static int getkey; static int h_getkey(int a, int b, int c, int d, int e, int f) { return getkey; }
static int gcount; static int h_grab(int x, int y, int w, int h, int k, int f) { return 0x1000 + ++gcount; }
static char pool[8][32]; static int npool;
static int h_alloc(int n, int b, int c, int d, int e, int f) { return (int)pool[npool++ & 7]; }
static void ms(int r, int row, int col, int btn) { script[nscript].r = r; script[nscript].row = row; script[nscript].col = col; script[nscript++].btn = btn; }
static void reset(void) { nscript = 0; pos = 0; nkeys = 0; kpos = 0; gcount = 0; npool = 0; }
static void rep(const char *tag)
{
    if (fk_len < 600) t_line("%s calls=%d log:%s", tag, fk_calls, fk_lg);
    else t_line("%s calls=%d crc=%08lx head:%.240s", tag, fk_calls, fk_crc, fk_lg);
}

int main(void)
{
    int bad = 0, i, k, r; unsigned long before, after; t_span ex[20]; char s[100];
    t_check("region m13a78.data known", t_region("m13a78.data", &dlo, &dhi), 1);
    t_check("region m13a78.bss known", t_region("m13a78.bss", &blo, &bhi), 1);
    t_stub_counting = 1; g_res_base_hud = (char *)1000; g_palette_set = 3;
    fk_fn_mouse_poll_buttons = h_poll; fk_fn_pf_key_peek = h_key; fk_fn_gfx_grab_sprite = h_grab; fk_fn_mem_alloc = h_alloc; fk_fn_pf_file_open_rw = 0; fk_ret_pf_file_open_rw = 5;
    ex[0].p = &g_draw_page; ex[0].n = 4; ex[1].p = g_mouse; ex[1].n = 2; ex[2].p = g_mouse_col; ex[2].n = 2; ex[3].p = g_mouse_buttons; ex[3].n = 2;
    ex[4].p = &g_menu_request; ex[4].n = 2; ex[5].p = &g_pause_requested; ex[5].n = 2; ex[6].p = &g_level_save_inhibit; ex[6].n = 1; ex[7].p = &g_ui_screen; ex[7].n = 1;
    ex[8].p = &g_frame_recapture; ex[8].n = 1; ex[9].p = &g_spellbook_palette_bright; ex[9].n = 1;
    ex[10].p = g_palette; ex[10].n = 769; ex[11].p = g_ui_colour_map; ex[11].n = 256; ex[12].p = g_spellbook_rows; ex[12].n = sizeof g_spellbook_rows; ex[13].p = g_text_buf; ex[13].n = 177;
    ex[14].p = g_spell_slots; ex[14].n = 3; ex[15].p = g_ui_saved_strips; ex[15].n = sizeof(void *) * 10;
    ex[16].p = g_save_slot_names; ex[16].n = 551; ex[17].p = g_save_dir_template; ex[17].n = 16; ex[18].p = g_save_path; ex[18].n = 160; ex[19].p = g_save_name_edit; ex[19].n = 80;

    /* ---- ui_msg_box_wait */
    for (k = 0; k < 4; k++) {
        reset(); g_draw_page = k & 1; g_held_item = (short)(k * 3); g_held_item_flag = (unsigned char)k;
        if (k == 0) { ms(0, 0, 0, 0); ms(1, 0, 0, 0); ms(0, 0, 0, 0); }                         /* click, then released */
        if (k == 1) { ms(0, 0, 0, 0); ms(0, 0, 0, 0); ms(0, 0, 0, 0); keys[0] = 1; keys[1] = 1; keys[2] = 0; nkeys = 3; }  /* a key: peeked at the wait and once more at the release */
        if (k == 2) { ms(1, 0, 0, 0); ms(0, 0, 0, 0); ms(0, 0, 0, 0); ms(1, 0, 0, 0); ms(1, 0, 0, 0); ms(0, 0, 0, 0); keys[0] = 0; keys[1] = 0; keys[2] = 0; nkeys = 3; }    /* the button held at the start */
        if (k == 3) { ms(0, 0, 0, 0); ms(0, 0, 0, 0); ms(0, 0, 0, 0); ms(0, 0, 0, 0); ms(1, 0, 0, 0); ms(0, 0, 0, 0); keys[0] = 0; keys[1] = 0; keys[2] = 1; keys[3] = 1; keys[4] = 0; nkeys = 5; }
        fk_reset(); before = snap(ex, 16); ui_msg_box_wait("line one", "line two"); after = snap(ex, 16); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        sprintf(s, "msgbox.%d", k); rep(s); t_line("  page=%d script used %d of %d keys used %d", g_draw_page, pos, nscript, kpos);
    }
    /* ---- ui_msg_panel */
    for (k = 0; k < 2; k++) { g_draw_page = k; fk_reset(); before = snap(ex, 16); ui_msg_panel(100 + k); after = snap(ex, 16); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); } sprintf(s, "panel.%d", k); rep(s); t_line("  page=%d", g_draw_page); }
    /* ---- ui_confirm_dialogue: clicks at positions around the edges of both buttons */
    {
        static const int xs[] = { 0xc7, 0xc8, 0xd0, 0xe0, 0xe1 }, cs[] = { 0x5f, 0x60, 0x8f, 0x90, 0xaf, 0xb0, 0xdf, 0xe0 };
        int a, b;
        for (a = 0; a < 5; a++) for (b = 0; b < 8; b++) {
            reset(); g_draw_page = (a + b) & 1; srand(1000 + a); ms(0, 0, 0, 0); ms(1, xs[a], cs[b], 0); ms(0, 0, 0, 0); ms(1, 0xd0, 0x70, 0);   /* a second, valid click ends the loop when the first misses */
            fk_reset(); before = snap(ex, 16); r = ui_confirm_dialogue("quit?"); after = snap(ex, 16); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
            if (a == 0 || a == 2) { sprintf(s, "confirm.x%02x.c%02x", xs[a], cs[b]); rep(s); t_line("  returned %d page=%d used %d of %d", r, g_draw_page, pos, nscript); }
            else t_line("confirm.x%02x.c%02x returned %d calls=%d crc=%08lx used %d", xs[a], cs[b], r, fk_calls, fk_crc, pos);
        }
    }
    /* ---- game_menu */
    memset(g_party, 0, sizeof g_party); for (i = 0; i < 4; i++) { g_party[i].cls[0] = g_party[i].cls[1] = g_party[i].cls[2] = -1; g_party[i].level[0] = 3; }
    g_party[0].cls[0] = 3; g_party[1].cls[0] = 4;
    for (k = 0; k < 8; k++) {
        reset(); g_draw_page = 0; g_ui_screen = 7; g_level = 5; g_held_item = 9; g_held_item_flag = 1; g_menu_request = 1; g_pause_requested = 1; *(short *)g_mouse = k == 0 ? 0x40 : 10; *(short *)g_mouse_col = 0;
        if (k == 1) { ms(0, 10, 45, 0); ms(0, 10, 45, 0); ms(0, 10, 90, 0); ms(0, 10, 320, 0); ms(0, 10, 12, 0); ms(0, 0x50, 0, 0); }         /* hover over entries 1, 2 and 7, back to 0, leave to the right */
        if (k == 2) { ms(1, 10, 3 * 40 + 5, 0); ms(1, 10, 3 * 40 + 5, 0); ms(0, 0x50, 0, 0); }                                              /* the automap */
        if (k == 3) { ms(1, 10, 1 * 40 + 5, 0); ms(1, 10, 1 * 40 + 5, 0); ms(1, 5, 5 + 0x42 * 4 + 1, 0); ms(0, 0x50, 0, 0); }            /* the priest screen: Done at once; ok = 1: the redraw */
        if (k == 4) { ms(1, 10, 2 * 40 + 5, 0); ms(1, 10, 2 * 40 + 5, 0); ms(1, 5, 5 + 0x42 * 4 + 1, 0); ms(0, 0x50, 0, 0); }            /* the mage screen */
        if (k == 5) { ms(1, 10, 6 * 40 + 5, 0); ms(1, 10, 6 * 40 + 5, 0); ms(0, 0, 0, 0); ms(1, 0xd0, 0x70, 0); ms(0, 0x50, 0, 0); }     /* quit: answer no, then leave */
        if (k == 6) { ms(1, 10, 6 * 40 + 5, 0); ms(1, 10, 6 * 40 + 5, 0); ms(0, 0, 0, 0); ms(1, 0xd0, 0xb0, 0); ms(0, 0x50, 0, 0); }     /* quit: answer yes (game_exit is a fake) */
        if (k == 7) { ms(1, 10, 7 * 40 + 5, 0); ms(1, 10, 7 * 40 + 5, 0); ms(0, 0, 0, 0); ms(1, 0, 0, 2); ms(0, 0x50, 0, 0); }          /* the options screen, left with the right button */
        fk_reset(); before = snap(ex, 16); game_menu(); after = snap(ex, 16); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        sprintf(s, "gamemenu.%d", k); rep(s); t_line("  used %d of %d request=%d pause=%d inhibit=%d screen=%d page=%d", pos, nscript, g_menu_request, g_pause_requested, g_level_save_inhibit, g_ui_screen, g_draw_page);
    }
    /* ---- game_menu: the load and save entries (the screens of the module are real; lane 4.S12) */
    fk_fn_pf_key_get = h_getkey; memcpy(g_dir_work, "ZQXW", 5);
    for (k = 0; k < 8; k++) {
        reset(); srand(77 + k); g_draw_page = 0; g_ui_screen = 7; g_level = 5; g_held_item = 9; g_held_item_flag = 1; g_menu_request = 1; g_pause_requested = 1; *(short *)g_mouse = 10; *(short *)g_mouse_col = 0;
        strcpy(g_save_dir_template, "SAVE??\\SAVE.DAT"); fk_ret_pf_file_open_rw = 5; getkey = 0x1b;
        if (k < 2) { ms(1, 10, 4 * 40 + 5, 0); ms(1, 10, 4 * 40 + 5, 0); } else if (k < 5) { ms(1, 10, 5 * 40 + 5, 0); ms(1, 10, 5 * 40 + 5, 0); }
        else if (k == 5) { ms(1, 10, 5, 0); ms(1, 10, 5, 0); ms(1, 10, 5, 0); g_level = 0x1d; g_party_x = 0x500000; }
        else { ms(1, 10, (k - 5) * 40 + 5, 0); ms(1, 10, (k - 5) * 40 + 5, 0); for (i = 0; i < 4; i++) g_party[i].cls[0] = -1; }   /* pray / memorize with no caster: the screen not shown (0) */   /* rest: blocked (level 0x1d east of column 0x41), the button still held once */
        if (k == 5) ms(0, 10, 0x60, 0); else ms(0, 0, 0, 0);                   /* rest: released over entry 2 */
        if (k == 0 || k == 2) ms(1, 0, 0, 2);                                       /* the right button: 2 */
        else if (k < 5) ms(1, 0x15 + 0x25 * 2 + 3, 0x30, 0);                        /* slot 3 */
        if (k == 4) { getkey = 0xd; fk_ret_pf_file_open_rw = -1; }                   /* Enter: save_write cannot open SAVE.DAT */
        ms(0, 0x50, 0, 0);
        fk_reset(); before = snap(ex, 20); game_menu(); after = snap(ex, 20); if (before != after) { bad++; t_line("STATE CHANGED line %d", __LINE__); }
        sprintf(s, "gamemenu.%s.%d", k < 2 ? "load" : k < 5 ? "save" : k == 5 ? "rest" : k == 6 ? "pray" : "memorize", k); rep(s); g_party_x = 0;
        t_line("  used %d of %d request=%d pause=%d inhibit=%d screen=%d page=%d template=%s", pos, nscript, g_menu_request, g_pause_requested, g_level_save_inhibit, g_ui_screen, g_draw_page, g_save_dir_template);
    }
    fk_fn_pf_key_get = 0; fk_ret_pf_file_open_rw = 5;
    t_stub_report();
    t_check("property failures", bad, 0);
    return t_done();
}
