/* Class 3 / 4 unit test (call-log fakes with hooks), CODE.2 (docs/REFACTOR.md, section 5.5): printing, saving, loading, clicking and scrolling of the
   automap in module m106c0 (unmodified build/CODE.2/cc/M106C0.OBJ; the printer module is NOT linked: pf_printer_ready is a driver fake with a
   settable answer, covered by t_amap5).  The fakes are those of t_amap1 (tests/game/ui/t_fk106c0.c); their hooks stand in for a file system:
   pf_file_open_* / create / read / seek / write / close work on in-memory images, mem_alloc / mem_free on the C heap, the mouse polls and the
   key reads are scripted.  automap_print and automap_print_note_list write through the real C library fputc / fflush into a DOS file of the
   test's own (PRNOUT.TMP), which is read back.
   automap_print_note_list   no notes; one note; a carriage return inside a note (starts a line); 30 notes (labels A..Z, then AA..); printer stream and file
   automap_print             printer not ready (beep, nothing written); ready with a map higher than 0x50 rows (condensed print byte) and not; file output;
                             cell classes 0xff / wall tiles (picked from the neighbours) / 0x20..0x33 glyphs / others; fixtures (type 0x3c..0x41: '*', others: block);
                             note labels over cells
   automap_save_file         levels 0, 7, 12, 123 (the digits of the name are written hundreds, units, tens: AUTO021.MAP for level 12); the file opens / does not open
   automap_load_level        the live level (notes saved, map rebuilt, notes restored); another level: file missing (0), found with no fixtures / with fixtures
                             (an earlier fixture copy freed), notes length below / at 0x7ff; the notes of the live level saved once only
   automap_click             every button of the table with the left button (add / delete note with notes shown and live / not; next and previous level
                             with wrap and levels whose file is missing; toggle notes; print (not ready); save to file (live and not); exit) and the right button
                             (scroll pages for buttons 0..3, exit for the others); a click outside every button
   automap_scroll            each of the 8 command bits and no command, from origins at the limits, for a small and a large map
   automap_screen            the whole screen: clock push / pop, text table, the live map built, the loop (scroll command while the button is held, released,
                             another screen selected), restore of the saved notes and the saved fixtures
   Not reached: automap_print with a ready printer to the real stdprn (a click on the print button with the printer fake ready would write to LPT1). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world.h"
#include "t.h"
/* covers: automap_print_note_list automap_print automap_save_file automap_load_level automap_click automap_scroll automap_screen */
extern void automap_print_note_list(FILE *fp, FILE *out, int tofile), automap_print(FILE *fp, FILE *out, int tofile), automap_save_file(int l), automap_click(int x, int y, int b), automap_scroll(void), automap_screen(int u);
extern int automap_load_level(int l);
extern char *automap_notes_tail(void);
extern unsigned char g_automap_cells[16384]; extern char g_automap_notes[2048]; extern volatile unsigned char g_automap_live; extern unsigned char g_automap_show_notes, g_automap_scroll_cmd, g_crlf[], g_text_buf[], g_ui_screen;
extern char g_automap_file_name[], g_level_work_path[], *g_automap_saved_fixtures; extern unsigned char g_automap_title[52];
extern short g_automap_width, g_automap_height, g_automap_saved_fixture_count, g_mouse, g_mouse_col, g_mouse_buttons, g_held_item, g_automap_buttons[], g_automap_note_btn_x0, g_automap_note_btn_y0, g_automap_del_btn_x0, g_automap_del_btn_y0;
extern int g_automap_level, g_level, g_draw_page, g_automap_origin_col, g_automap_origin_row, g_res_base_hud, g_party_x, g_party_y;
extern unsigned char g_fixtures[450 * 0x16], g_held_item_flag; extern struct automap_notes g_automap_saved_notes;
extern char fk_lg[]; extern int fk_len, fk_calls; extern unsigned long fk_crc; extern void fk_reset(void);
extern int (*fk_fn_pf_key_get)(int, int, int, int, int, int), (*fk_fn_mouse_poll_buttons)(int, int, int, int, int, int), (*fk_fn_mem_alloc)(int, int, int, int, int, int),
           (*fk_fn_pf_file_open_read)(int, int, int, int, int, int), (*fk_fn_pf_file_open_rw)(int, int, int, int, int, int), (*fk_fn_pf_file_create)(int, int, int, int, int, int),
           (*fk_fn_pf_file_read)(int, int, int, int, int, int), (*fk_fn_pf_file_seek)(int, int, int, int, int, int), (*fk_fn_pf_file_write)(int, int, int, int, int, int),
           (*fk_fn_ui_click_dispatch)(int, int, int, int, int, int), (*fk_fn_res_string_get)(int, int, int, int, int, int), (*fk_fn_res_get)(int, int, int, int, int, int), (*fk_fn_text_char_width)(int, int, int, int, int, int),
           (*fk_fn_level_find_cell_object)(int, int, int, int, int, int), (*fk_fn_level_door_open_state)(int, int, int, int, int, int);
extern int fk_ret_pf_file_open_rw, fk_ret_pf_file_create, fk_ret_pf_ticks;

static int ready;
int pf_printer_ready(void) { return ready; }

/* in-memory files */
static unsigned char cap[6000]; static int caplen;                 /* what pf_file_write was given */
static unsigned char fimg[400]; static int fpos; static char lastname[40]; static int missing[40];
static int h_alloc(int n, int b, int c, int d, int e, int f) { void *p = malloc((unsigned)n + 16); memset(p, 0, (unsigned)n + 16); return (int)p; }
static int h_write(int buf, int n, int fd, int d, int e, int f) { if (caplen + n < (int)sizeof cap) { memcpy(cap + caplen, (void *)buf, (unsigned)n); caplen += n; } return n; }
static int h_open(int name, int b, int c, int d, int e, int f)
{
    int lv; strncpy(lastname, (char *)name, 39); lastname[39] = 0; lv = (lastname[8] - '0') * 100 + (lastname[9] - '0') * 10 + (lastname[10] - '0');
    return lv >= 0 && lv < 40 && missing[lv] ? -1 : 7;
}
static int h_seek(int off, int whence, int fd, int d, int e, int f) { fpos = off; return off; }
static int h_read(int buf, int n, int fd, int d, int e, int f) { memcpy((void *)buf, fimg + fpos, (unsigned)n); fpos += n; return n; }
static int fontdata[2 + 64];
static int h_res(int a, int b, int c, int d, int e, int f) { return (int)fontdata; }   /* the font block: notes are drawn through *(int *)font (res_get must not return null) */
static int h_cw(int c, int font, int x, int d, int e, int f) { return 5; }
static int h_str(int buf, int n, int c, int d, int e, int f) { sprintf((char *)buf, "T%d", n); return 0; }
static int h_obj(int x, int y, int c, int d, int e, int f) { return (x + y) % 3 == 0; }
static int h_door(int pos, int b, int c, int d, int e, int f) { return pos % 2 ? 0x8000 : 1; }
static int polls[20][3], npolls, ppos, exh, mode_del;
static int h_poll(int a, int b, int c, int d, int e, int f)
{
    if (ppos >= npolls) { exh++; g_mouse = mode_del ? g_automap_del_btn_x0 : g_automap_note_btn_x0; g_mouse_col = mode_del ? g_automap_del_btn_y0 : g_automap_note_btn_y0; return 1; }
    g_mouse = (short)polls[ppos][1]; g_mouse_col = (short)polls[ppos][2]; return polls[ppos++][0];
}
static int h_key(int a, int b, int c, int d, int e, int f) { return 27; }
static int disp[10][3], ndisp, dpos;                                /* ui_click_dispatch actions: scroll cmd, buttons, screen */
static int h_disp(int a, int b, int c, int d, int e, int f)
{
    if (dpos < ndisp) { g_automap_scroll_cmd = (unsigned char)disp[dpos][0]; g_mouse_buttons = (short)disp[dpos][1]; g_ui_screen = (unsigned char)disp[dpos][2]; dpos++; } else g_ui_screen = 0;
    return 0;
}
static void esc(char *o, const unsigned char *p, int n)
{
    int i; for (i = 0; i < n && i < 360; i++) { if (p[i] >= 0x20 && p[i] < 0x7f) *o++ = (char)p[i]; else if (p[i] == '\r') { *o++ = '\\'; *o++ = 'r'; } else if (p[i] == '\n') { *o++ = '\\'; *o++ = 'n'; } else o += sprintf(o, "<%02x>", p[i]); }
    *o = 0;
}
static char big[3000];
static void out(const char *tag, const unsigned char *p, int n) { esc(big, p, n); t_line("%s bytes=%d crc=%08lx text:%s", tag, n, t_crc(0, p, (unsigned)n), big); }
static int total_exh;
static void rep(const char *tag)
{
    int used = (int)(automap_notes_tail() - g_automap_notes);
    total_exh += exh;
    if (fk_len < 600) t_line("%s calls=%d log:%s | origin=%d,%d page=%d live=%d level=%d notes crc=%08lx used=%d exh=%d", tag, fk_calls, fk_lg, g_automap_origin_col, g_automap_origin_row, g_draw_page, g_automap_live, g_automap_level, t_crc(0, g_automap_notes, 2048), used, exh);
    else t_line("%s calls=%d crc=%08lx head:%.160s | origin=%d,%d page=%d live=%d level=%d notes crc=%08lx used=%d exh=%d", tag, fk_calls, fk_crc, fk_lg, g_automap_origin_col, g_automap_origin_row, g_draw_page, g_automap_live, g_automap_level, t_crc(0, g_automap_notes, 2048), used, exh);
}
static void note(int x, int y, const char *t)
{
    char *p = automap_notes_tail(); int n = (int)strlen(t);
    *(short *)p = (short)x; *(short *)(p + 2) = (short)y; *(short *)(p + 4) = (short)n; memcpy(p + 6, t, (unsigned)n); *(short *)(p + 6 + n + 4) = 0;
}
static void clearnotes(void) { memset(g_automap_notes, 0, sizeof g_automap_notes); }
static unsigned char *readfile(const char *name, int *n)
{
    static unsigned char buf[4000]; FILE *f = fopen(name, "rb"); *n = 0; if (!f) return buf; *n = (int)fread(buf, 1, sizeof buf, f); fclose(f); return buf;
}
static void map(int w, int h, int fill)
{
    int i; g_automap_width = (short)w; g_automap_height = (short)h; memset(g_automap_cells, 0xff, 16384);
    for (i = 0; i < w * h; i++) g_automap_cells[i] = (unsigned char)fill;
}

int main(void)
{
    int i, j, k, n; char s[100]; unsigned char *d; FILE *fp;
    fontdata[0] = 0x777; fk_fn_res_get = h_res;
    t_stub_counting = 1; g_res_base_hud = 1000; g_crlf[0] = '\r'; g_crlf[1] = '\n'; strcpy(g_level_work_path, "WORK\\LEV000.DAT");
    fk_fn_mem_alloc = h_alloc; fk_fn_pf_file_write = h_write; fk_fn_pf_file_open_read = h_open; fk_fn_pf_file_seek = h_seek; fk_fn_pf_file_read = h_read; fk_fn_text_char_width = h_cw;
    fk_fn_res_string_get = h_str; fk_fn_mouse_poll_buttons = h_poll; fk_fn_pf_key_get = h_key; fk_fn_ui_click_dispatch = h_disp; fk_fn_level_find_cell_object = h_obj; fk_fn_level_door_open_state = h_door;

    /* ---- the note list */
    for (k = 0; k < 8; k++) {
        clearnotes();
        if (k == 1 || k == 5) note(10, 10, "hello");
        if (k == 2 || k == 6) { note(10, 10, "two\rlines"); note(20, 20, "\r\rx"); }
        if (k == 3 || k == 7) for (i = 0; i < 30; i++) { char t[4]; t[0] = (char)('a' + i % 26); t[1] = 0; note(i, i, t); }
        caplen = 0; fk_reset();
        if (k < 4) { fp = fopen("PRNOUT.TMP", "wb"); automap_print_note_list(fp, 0, 0); fclose(fp); d = readfile("PRNOUT.TMP", &n); sprintf(s, "notelist.%d printer", k); out(s, d, n); }
        else { automap_print_note_list(0, (FILE *)5, 1); sprintf(s, "notelist.%d file", k); out(s, cap, caplen); }
        t_line("  log:%.200s calls=%d", fk_lg, fk_calls);
    }
    /* ---- the map print */
    for (k = 0; k < 6; k++) {
        clearnotes(); memset(g_fixtures, 0, sizeof g_fixtures);
        map(4, 3, 1); g_automap_cells[1] = 0x20; g_automap_cells[2] = 0x33; g_automap_cells[3] = 0x34; g_automap_cells[5] = 0xff; g_automap_cells[6] = 2; g_automap_cells[7] = 0x2e; g_automap_cells[9] = 5; g_automap_cells[10] = 3;
        g_level_header.n_fixtures = 4; g_automap_live = 1;
        *(unsigned short *)(g_fixtures + 14) = 0x3c; *(short *)(g_fixtures + 6) = 1; *(short *)(g_fixtures + 2) = 1;
        *(unsigned short *)(g_fixtures + 0x16 + 14) = 0x41; *(short *)(g_fixtures + 0x16 + 6) = 2; *(short *)(g_fixtures + 0x16 + 2) = 1;
        *(unsigned short *)(g_fixtures + 0x2c + 14) = 0x42; *(short *)(g_fixtures + 0x2c + 6) = 3; *(short *)(g_fixtures + 0x2c + 2) = 1;
        *(unsigned short *)(g_fixtures + 0x42 + 14) = 0x3b; *(short *)(g_fixtures + 0x42 + 6) = 0; *(short *)(g_fixtures + 0x42 + 2) = 0;
        note(8, 5, "ab"); note(16, 10, "c\rd"); note(24, 0, "e");
        ready = k != 0; g_level_header.height = (short)(k == 2 || k == 5 ? 0x51 : k == 1 ? 0x50 : 3); caplen = 0; fk_reset();
        if (k < 4) { fp = fopen("PRNOUT.TMP", "wb"); automap_print(fp, 0, 0); fclose(fp); d = readfile("PRNOUT.TMP", &n); sprintf(s, "print.%d printer ready=%d height=%d", k, ready, g_level_header.height); out(s, d, n); }
        else { automap_print(0, (FILE *)5, 1); sprintf(s, "print.%d file", k); out(s, cap, caplen); }
        t_line("  log:%.300s calls=%d", fk_lg, fk_calls);
    }
    ready = 0;
    /* ---- save the map to a file */
    for (i = 0; i < 6; i++) {
        static const int lv[6] = { 0, 7, 12, 123, 31, 7 };
        map(2, 2, 1); clearnotes(); caplen = 0; fk_reset(); fk_ret_pf_file_create = 9; fk_ret_pf_file_open_rw = i == 5 ? -1 : 9; ready = 0;
        fk_fn_pf_file_open_rw = 0; automap_save_file(lv[i]);
        sprintf(s, "save.%d level=%d name=[%s]", i, lv[i], g_automap_file_name); t_line("%s calls=%d log:%.300s", s, fk_calls, fk_lg); out("  written", cap, caplen);
    }
    fk_ret_pf_file_open_rw = 0;
    /* ---- load a level */
    {
        int fixoff = 100, mapoff = 160; short *fx = (short *)(fimg + 100);
        memset(fimg, 0, sizeof fimg); *(int *)(fimg + 0x0d) = fixoff; *(int *)(fimg + 0x19) = mapoff;
        memset(missing, 0, sizeof missing); missing[11] = 1; missing[13] = 1;
        for (k = 0; k < 8; k++) {
            static const int lv[8] = { 3, 5, 5, 5, 11, 5, 5, 5 };
            clearnotes(); note(1, 2, "live note"); map(3, 3, 7); g_level = 3; g_level_header.width = 3; g_level_header.height = 3; g_level_header.n_fixtures = 0; g_party_x = 1 << 16; g_party_y = 1 << 16;
            memset(g_automap_title, 'x', 4); g_automap_title[4] = 0;
            *fx = (short)(k == 1 ? 0 : 2); memset(fimg + 102, 0x5a, 44);
            *(short *)(fimg + mapoff) = 4; *(short *)(fimg + mapoff + 2) = 2; memset(fimg + mapoff + 4, 0x11, 8); *(int *)(fimg + mapoff + 12) = k == 6 ? 0x7ff : k == 7 ? 0x7fe : 10; memcpy(fimg + mapoff + 16, "\x01\x00\x02\x00\x04\x00" "zzzz", 10);
            if (k == 3) { g_automap_saved_fixtures = (char *)malloc(10); g_automap_saved_fixture_count = 5; }
            else { g_automap_saved_fixtures = 0; g_automap_saved_fixture_count = 0; }
            if (k == 5) { g_automap_saved_notes.data = malloc(8); memcpy(g_automap_saved_notes.data, "SAVEDSV", 8); g_automap_saved_notes.size = 8; }
            else { g_automap_saved_notes.data = 0; g_automap_saved_notes.size = 0; }
            lastname[0] = 0; fk_reset(); n = automap_load_level(lv[k]);
            sprintf(s, "load.%d level=%d ret=%d name=[%s]", k, lv[k], n, lastname);
            t_line("%s calls=%d log:%.260s", s, fk_calls, fk_lg);
            t_line("  size=%dx%d cells crc=%08lx notes crc=%08lx fixtures=%s/%d savednotes=%s/%d title=[%s]", g_automap_width, g_automap_height, t_crc(0, g_automap_cells, 16384), t_crc(0, g_automap_notes, 2048),
                   g_automap_saved_fixtures ? "set" : "null", g_automap_saved_fixture_count, g_automap_saved_notes.data ? "set" : "null", g_automap_saved_notes.size, (char *)g_automap_title);
        }
        g_automap_saved_notes.data = 0; g_automap_saved_notes.size = 0; g_automap_saved_fixtures = 0; g_automap_saved_fixture_count = 0;
    }
    /* ---- the buttons */
    t_line("buttons:"); for (i = 0; g_automap_buttons[i * 4] != -1 && i < 20; i++) t_line("  %d: %d,%d - %d,%d", i, g_automap_buttons[i * 4], g_automap_buttons[i * 4 + 1], g_automap_buttons[i * 4 + 2], g_automap_buttons[i * 4 + 3]);
    {
        int nb = i, b, m, z;
        memset(missing, 0, sizeof missing); missing[2] = 1; missing[3] = 1; missing[31] = 1; fk_fn_pf_file_open_rw = 0; fk_ret_pf_file_open_rw = 9; fk_ret_pf_file_create = 9;
        for (b = 0; b < nb + 1; b++) for (m = 0; m < 3; m++) for (z = 0; z < 4; z++) {
            int x, y, live, shown;
            if (b == nb && (m != 0 || z != 0)) continue;
            if (b < 4 && z > 0) continue;
            live = z & 1; shown = (z >> 1) & 1;
            if (b < nb) { x = g_automap_buttons[b * 4]; y = g_automap_buttons[b * 4 + 1]; } else { x = 0; y = 0; }
            clearnotes(); note(3, 4, "n"); map(3, 3, 1); g_level = 1; g_automap_level = 1; g_automap_live = (unsigned char)live; g_automap_show_notes = (unsigned char)shown; g_automap_scroll_cmd = 0;
            g_automap_origin_col = 5; g_automap_origin_row = 6; g_draw_page = 0; g_party_x = 30 << 16; g_party_y = 2 << 16; ready = 0; srand(3);
            if (b == 6 && z == 1) g_automap_level = 30; if (b == 6 && z == 2) g_automap_level = 0; if (b == 6 && z == 3) g_automap_level = 31; if (b == 7 && z == 2) g_automap_level = 4; if (b == 7 && z == 3) g_automap_level = 0;
            npolls = 2; ppos = 0; polls[0][0] = 0; polls[1][0] = 1; polls[1][1] = g_automap_note_btn_x0; polls[1][2] = g_automap_note_btn_y0;
            mode_del = b == 5; if (b == 5) { polls[1][1] = g_automap_del_btn_x0; polls[1][2] = g_automap_del_btn_y0; }
            exh = 0; caplen = 0; fk_reset(); automap_click(x, y, m == 0 ? 1 : m == 1 ? 2 : 3);
            sprintf(s, "click.b%d %s live=%d notes=%d", b, m == 0 ? "left" : m == 1 ? "right" : "both", live, shown); rep(s); t_line("  scroll=%d show_notes=%d", g_automap_scroll_cmd, g_automap_show_notes);
        }
        for (b = 0; b < 4; b++) {
            static const int pt[4][3] = { { 5, 5, 0 }, { 3, 0x300, 1 }, { 0x300, 5, 3 }, { 0x300, 0x300, 2 } };
            clearnotes(); map(3, 3, 1); g_automap_live = 0; g_automap_scroll_cmd = 0; g_automap_level = 1; g_level = 1; exh = 0; fk_reset(); automap_click(pt[b][0], pt[b][1], pt[b][2]); sprintf(s, "click.outside buttons=%d", pt[b][2]); rep(s);
        }
    }
    /* ---- scroll */
    {
        static const int cmd[9] = { 0, 1, 2, 4, 8, 0x10, 0x20, 0x40, 0x80 }, org[7] = { -0x28, -0x27, -4, -3, 0, 10, 100 }, size[2][2] = { { 20, 15 }, { 150, 120 } };
        for (k = 0; k < 2; k++) for (i = 0; i < 9; i++) {
            char w[400]; w[0] = 0;
            for (j = 0; j < 7; j++) {
                map(1, 1, 1); g_automap_width = (short)size[k][0]; g_automap_height = (short)size[k][1]; g_automap_origin_col = org[j]; g_automap_origin_row = org[6 - j]; g_automap_scroll_cmd = (unsigned char)cmd[i]; g_draw_page = 0; fk_reset();
                automap_scroll(); sprintf(w + strlen(w), " (%d,%d)>(%d,%d)", org[j], org[6 - j], g_automap_origin_col, g_automap_origin_row);
            }
            t_line("scroll size=%dx%d cmd=%02x:%s page=%d calls=%d", size[k][0], size[k][1], cmd[i], w, g_draw_page, fk_calls);
        }
        g_automap_scroll_cmd = 3; g_automap_origin_col = 0; g_automap_origin_row = 0; g_draw_page = 1; fk_reset(); automap_scroll(); t_line("scroll two bits: origin=%d,%d (the lowest bit wins) page=%d", g_automap_origin_col, g_automap_origin_row, g_draw_page);
    }
    /* ---- the screen */
    for (k = 0; k < 4; k++) {
        clearnotes(); note(5, 5, "live"); map(2, 2, 3); g_level = 2; g_level_header.width = 4; g_level_header.height = 3; g_party_x = (6 << 16); g_party_y = (50 << 16); g_held_item = (short)(k - 1); g_held_item_flag = (unsigned char)k;
        memset(g_text_buf, 0xee, 256); g_automap_scroll_cmd = 0; g_draw_page = (k & 1);
        g_automap_saved_notes.data = 0; g_automap_saved_notes.size = 0; g_automap_saved_fixtures = 0; g_automap_saved_fixture_count = 0;
        if (k & 1) { g_automap_saved_notes.data = malloc(20); memset(g_automap_saved_notes.data, 0, 20); *(short *)((char *)g_automap_saved_notes.data + 4) = 3; memcpy((char *)g_automap_saved_notes.data + 6, "old", 3); g_automap_saved_notes.size = 20; }
        if (k & 2) { g_automap_saved_fixtures = (char *)malloc(10); g_automap_saved_fixture_count = 4; }
        ndisp = 3; dpos = 0; disp[0][0] = 2; disp[0][1] = 1; disp[0][2] = 4; disp[1][0] = 4; disp[1][1] = 0; disp[1][2] = 4; disp[2][0] = 8; disp[2][1] = 1; disp[2][2] = 5;
        if (k == 3) { ndisp = 0; }
        fk_reset(); automap_screen(k);
        sprintf(s, "screen.%d", k); rep(s);
        t_line("  size=%dx%d level=%d live=%d scroll=%d text_buf crc=%08lx title0=%d saved notes=%s fixtures=%s/%d dispatches=%d screen=%d", g_automap_width, g_automap_height, g_automap_level, g_automap_live, g_automap_scroll_cmd,
               t_crc(0, g_text_buf, 256), g_automap_title[0], g_automap_saved_notes.data ? "set" : "null", g_automap_saved_fixtures ? "set" : "null", g_automap_saved_fixture_count, dpos, g_ui_screen);
    }
    t_stub_report();
    t_check("scripted input ran out", total_exh, 0);
    return t_done();
}
