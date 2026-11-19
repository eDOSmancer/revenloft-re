/* Class 3 unit test (call-log fakes), CODE.2 (docs/REFACTOR.md, section 5.5): the dialogues and the game menu of module
   m13a78 from the unmodified object build/CODE.2/cc/M13A78.OBJ.  Callees of other modules are the fakes of tests/unit/t_fk13a78.c
   (log of the calls); the mouse and the keyboard are scripted (an exhausted script reads as released / no key, the mouse position
   stays), the module's own callees are real (the spell screens, the options screen and the confirmation below the game menu).
   ui_msg_box_wait  two lines, wait for a click or a key, then release of both
   ui_msg_panel  the wrapped text panel
   ui_confirm_dialogue  the frame from rand(), the two buttons: positions on and around both edges, outside ignored
   game_menu  not open (mouse right of the menu); hover; a click on the automap, the spell screens, the options and quit entries
   (the load / save entries reach the files and the C library's chdir: not covered here)
   Per case "nothing else changed" is a CRC of the data and bss of the module and of all data stubs, without the objects the
   function may write. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world.h"
#include "records.h"
#include "codes.h"
#include "t.h"
/* covers: ui_msg_box_wait ui_msg_panel ui_confirm_dialogue game_menu */
extern struct party_member g_party[4];
extern void ui_msg_box_wait(char *a, char *b), ui_msg_panel(int a), game_menu(void); extern int ui_confirm_dialogue(char *msg);
extern int g_draw_page, g_palette_set; extern char *g_res_base_hud; extern short g_menu_request, g_pause_requested, g_held_item; extern unsigned char g_level_save_inhibit, g_ui_screen, g_frame_recapture, g_held_item_flag;
extern unsigned char g_spellbook_palette_bright, g_palette[769], g_ui_colour_map[256], g_spell_slots[2]; extern char g_text_buf[177]; struct LSP { signed char id, cnt; }; extern struct LSP *g_spellbook_rows[6]; extern void *g_ui_saved_strips[10];
extern unsigned char g_mouse_col[2], g_mouse[2], g_mouse_buttons[2]; extern unsigned g_level;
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
    int bad = 0, i, k, r; unsigned long before, after; t_span ex[16]; char s[100];
    t_check("region m13a78.data known", t_region("m13a78.data", &dlo, &dhi), 1);
    t_check("region m13a78.bss known", t_region("m13a78.bss", &blo, &bhi), 1);
    t_stub_counting = 1; g_res_base_hud = (char *)1000; g_palette_set = 3;
    fk_fn_mouse_poll_buttons = h_poll; fk_fn_pf_key_peek = h_key; fk_fn_gfx_grab_sprite = h_grab; fk_fn_mem_alloc = h_alloc; fk_fn_pf_file_open_rw = 0; fk_ret_pf_file_open_rw = 5;
    ex[0].p = &g_draw_page; ex[0].n = 4; ex[1].p = g_mouse; ex[1].n = 2; ex[2].p = g_mouse_col; ex[2].n = 2; ex[3].p = g_mouse_buttons; ex[3].n = 2;
    ex[4].p = &g_menu_request; ex[4].n = 2; ex[5].p = &g_pause_requested; ex[5].n = 2; ex[6].p = &g_level_save_inhibit; ex[6].n = 1; ex[7].p = &g_ui_screen; ex[7].n = 1;
    ex[8].p = &g_frame_recapture; ex[8].n = 1; ex[9].p = &g_spellbook_palette_bright; ex[9].n = 1;
    ex[10].p = g_palette; ex[10].n = 769; ex[11].p = g_ui_colour_map; ex[11].n = 256; ex[12].p = g_spellbook_rows; ex[12].n = sizeof g_spellbook_rows; ex[13].p = g_text_buf; ex[13].n = 177;
    ex[14].p = g_spell_slots; ex[14].n = 3; ex[15].p = g_ui_saved_strips; ex[15].n = sizeof(void *) * 10;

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
    t_stub_report();
    t_check("property failures", bad, 0);
    return t_done();
}
