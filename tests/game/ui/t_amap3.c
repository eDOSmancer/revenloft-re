/* Class 3 unit test (call-log fakes with hooks), CODE.2 (docs/REFACTOR.md, section 5.5): the automap screens of module m106c0 that wait
   on the mouse and the keyboard, from the unmodified object build/CODE.2/cc/M106C0.OBJ.  Same fakes as t_amap1 / t_amap2
   (tests/game/ui/t_fk106c0.c); the mouse polls and the key reads are scripted through their hooks, so the loops that wait on input terminate.
   automap_draw_screen_frame   the whole frame in two (draw page 0 / 1) with the level sky set 0xff (the indoor-only legend entry shown) and another (skipped);
                               the time seeds g_automap_floor_seed / g_automap_border_seed come from pf_ticks (fake value), rand reseeded by the driver
   automap_redraw_page         with_title 0 / 1, draw page 0 / 1: border pieces from rand, the window, the page flip
   automap_edit_note           room check (note chain at 0x7ee: nothing done); Escape at once (empty note removed, record zeroed); letters, digits,
                               punctuation, space; Backspace on an empty and a filled note; Enter within the line limit and at it (ends the input);
                               a key that is not text (ignored); the width limit (0xe3); the buffer limit (letters stop, Enter ignored)
   automap_note_mode           release wait; click on the button at once; click in the window with room for 4 lines / 2 lines / no room
                               (g_mouse >= 0x17c: pop and show only); clicks outside the window (ignored); the poll answers are scripted
   automap_delete_note_mode    click on the button at once; clicks outside the window; a click that hits no note; a click on the first, the last and an
                               overlapping pair of notes (the later one wins); the chain moves up and the freed bytes are cleared
   Not reached: a scripted key in automap_edit_note beyond the 1-byte range is not tried (isalnum on it is outside the C library's table).
   The state line after each case: origin, draw page, notes (CRC of the whole buffer and the used length), the call log. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "world.h"
#include "t.h"
/* branch-review: automap_note_mode CODE2 (4.V4)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap3.txt (notemode.<tag>: the scripts sc[] of t_amap3.c, the note button at
 *   x 168 .. 228, y 248 .. 280 ("button rects"), the window x 8 .. 0x188, y 4 .. 0xce)
 *   loop#1  while (mouse_poll_buttons()) (the release): body notemode.release; exit at once notemode.button
 *   loop#2  for (;;): left by the break at the button notemode.button notemode.release notemode.click, notemode.clicks notemode.window notemode2.column; no other exit
 *   loop#3  while (!mouse_poll_buttons()) (the press): body notemode2.column (a second poll 0); exit at once notemode.button
 *   if#1    the button (x >= x0 && x < x1 && y >= y0 && y < y1): taken (break) notemode.button; x < x0 notemode.release (100, 50) notemode.clicks (7, 60);
 *           x >= x1 notemode.click, (0x170, 60); y < y0 notemode2.column (200, 60); y >= y1 notemode2.column (200, 290)
 *   if#2    the window (x >= 8 && x <= 0x188 && y >= 4 && y <= 0xce): taken notemode.release (100, 50) notemode.window (8, 4; 0x188, 0xce); x < 8 notemode.clicks (7, 60);
 *           x > 0x188 notemode.clicks (0x189, 60); y < 4 notemode.clicks (100, 3); y > 0xce notemode.clicks (100, 0xcf) notemode2.column (200, 290)
 *   if#3    max_lines == 0 (no room for a line): taken notemode.click, (0x183, 0x188: 1 line, then none); not taken notemode.release
 *   if#4    max_lines > 4: taken notemode.release (100: 24 lines, 4 kept); not taken notemode.click, (0x170: 2 lines)
 *   mutate-branches: 12 of 12 killed (CONFIG=reference)
 *   cases added: notemode2.column (4.V4)
 *   4.A1c: reviewed on the text as lane 4.V4 left it: loop#1 .. loop#3 and if#1 .. if#4 above, with the same cases.  The
 *           note button's rectangle (if#1) is read from the automap's button table, record AUTOMAP_BTN_ADD_NOTE of
 *           amt->buttons (include/c2state.h), where the original image names its four words g_automap_note_btn_*: the
 *           same four comparisons with the same values (the line "button rects" of the expected file), other registers;
 *           mutation run on the code before the change (rule 2a)
 *   mutate-branches: 12 of 12 killed (CONFIG=modular, rule 2a: the code as lane 4.V4 left it, before the 4.A1c change)
 *   merge of the passes 4.A1b and 4.A1c: the pointer position is pnt->mouse.x / .y (pass 4.A1b's g_pointer; code-neutral
 *           on the code of that pass's base, so no line of list 4.A1.txt) and the rectangle amt->buttons[] (above): the
 *           two together give a third allocation (one register of the window test against pass 4.A1b's build, the
 *           column's rounding in another register against pass 4.A1c's); the branches and cases are those above,
 *           mutation run again on the merged code
 *   mutate-branches: 12 of 12 killed (CONFIG=modular: the merged code)
 */
/* branch-review: automap_edit_note CODE2 (4.S8)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap3.txt
 *   if#1    first record's length != 0 (the inline walk to the tail): taken edit.after edit.buffer edit.no; not taken edit.esc edit.text
 *   loop#1  do-while to the zero-length record: two records edit.after; one edit.buffer
 *   if#2    chain < 0x7ee bytes: taken edit.esc edit.text; not taken edit.no (0x7ee bytes used: nothing done)
 *   if#3    key != KEY_ESCAPE: taken edit.esc edit.text (key is 0 here); unreached: not taken - key was set to 0 just before, the test cannot be false
 *   loop#2  do-while key != KEY_ESCAPE: Escape ends it edit.esc edit.text; Enter at the line limit ends it edit.enter (at limit ends)
 *   if#4    redraw: taken edit.esc (first pass) edit.text; not taken edit.non (keys that change nothing)
 *   if#5    key == 8 (Backspace): taken edit.backspace; not taken edit.text
 *   if#6    note->len != 0: taken edit.backspace (after x y); not taken edit.backspace (first key, empty note)
 *   if#7    key == 0xd (Enter): taken edit.enter edit.buffer; not taken edit.text
 *   if#8    chain < 0x7ee at Enter: taken edit.enter; not taken edit.buffer (Enter ignored at the full buffer)
 *   if#9    lines < max_lines - 1: taken edit.enter (in limit); not taken edit.enter (at limit ends: the third Enter ends the input)
 *   if#10   (isalnum || ispunct || ' ') && chain < 0x7ee && width + y < 0xe3: letter, digit edit.text; punctuation '.' edit.text; space edit.text; none of the
 *           three edit.non (7, 0x7f, 1, 0x1f); buffer full edit.buffer; width limit edit.width
 *   if#11   note->len == 0 (empty note removed): taken edit.esc edit.backspace; not taken edit.text edit.enter
 *   mutate-branches: 17 of 17 killed (CONFIG=reference)
 *   4.V2: the key read as an engine event (eng_next_event with ENG_EVENT_WAIT, key = ev.code; no branch at the
 *           call).  The text as 4.S8 left it (the walks to the tail in automap_notes_tail, if#3 deleted) has if#2
 *           (the early return), loop#2 and if#4 .. if#11 above, with the same cases; 4.V2 added or removed none
 *           (reviewed after the change, on 2026-11-25: link/modular/transition-2a.txt)
 *   mutate-branches: 18 of 18 killed (CONFIG=modular, 4.V2's code)
 *   4.V4: the drawing calls gfx_blit -> gfx_image_blit (include/engdraw.h: the same platform call); the branches above unchanged; mutation run again (lane 4.V4)
 *   mutate-branches: 18 of 18 killed (CONFIG=modular, rule 2a: the code the 4.V4 change starts from, run on the working tree with the change taken out)
 *   4.U4: reviewed on the text as 4.S8 / 4.V2 / 4.V4 left it: if#2, loop#2, if#4 .. if#11 above, with the same cases; the
 *           start of the note (if#2), the room tests (if#8, the second operand of if#10) and the removal of an empty note
 *           (if#11) go to automap_note_start / automap_notes_have_room / automap_note_end (src/game/level/amnotes.c), the
 *           keys and the drawing stay; mutation run again on that code (rule 2a)
 *   mutate-branches: 18 of 18 killed (CONFIG=modular, rule 2a: the code as the earlier lanes left it, before the 4.U4 change)
 *   4.X1: today's code (the record carries its code key since lane 4.X1, phase4-rules section 2 step 4; run again on
 *          the build of 2026-12-01): mutate-branches: 13 of 13 killed (CONFIG=modular)
 */
/* branch-review: automap_delete_note_mode CODE2 (4.S8)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap3.txt (each script ends with a click on the delete button)
 *   loop#1  while (mouse_poll_buttons()) release wait: exit at once delmode.button (first answer 0)
 *   loop#2  for (;;): left by the button click delmode.button delmode.outside delmode.two
 *   loop#3  while (!mouse_poll_buttons()): one poll each click delmode.outside
 *   if#1    click on the delete button (x0 <= x < x1 && y0 <= y < y1): taken delmode.button (every script's last click); not taken delmode.outside delmode.hit
 *   if#2    click inside 0x20..0x16f x 0x10..0xe3: taken delmode.hit delmode.first; not taken delmode.outside (x 0x1f, x 0x170, y 0xf)
 *   loop#4  while (1) over the notes: break at the zero-length record delmode.hit delmode.first
 *   if#3    note[2] == 0: taken (end of chain) delmode.hit; not taken delmode.hit (three notes)
 *   if#4    x and y inside the note's text box: taken delmode.first delmode.last delmode.overlap; not taken delmode.hit delmode.overlap (edges 100,55 / 111,55 / 110,50 / 110,59)
 *   if#5    found: taken delmode.first delmode.last delmode.two; not taken delmode.hit
 *   mutate-branches: 16 of 16 killed (CONFIG=reference)
 *   4.U4: reviewed on the text as 4.S8 left it (the same text as at tag phase3): loop#1 .. loop#4, if#1 .. if#5 above, with
 *           the same cases; the cut of the note found (if#5 taken) goes to automap_note_remove (src/game/level/amnotes.c),
 *           the hit test and the drawing stay; mutation run (rule 2a)
 *   mutate-branches: 18 of 18 killed (CONFIG=modular, rule 2a: the code as the earlier lanes left it, before the 4.U4 change)
 *   4.A1: pnt->mouse.x, pnt->mouse.y: members of g_pointer (include/c2state.h; the original's g_mouse, g_mouse_col),
 *         no -oa memory nodes: other registers and addressing; the text is otherwise as the earlier lanes left it,
 *         the branches are those above (rule 2a)
 *   mutate-branches: 16 of 16 killed (CONFIG=modular: the code as lane 4.U4 left it, run on 2026-11-30 before the 4.A1 change)
 *   4.A1c: reviewed on the text as lane 4.U4 left it: loop#1 .. loop#4 and if#1 .. if#5 above, with the same cases.  The
 *           delete button's rectangle (if#1) is read from the automap's button table, record AUTOMAP_BTN_DELETE_NOTE of
 *           amt->buttons (include/c2state.h), where the original image names its four words g_automap_del_btn_*: the
 *           same four comparisons with the same values ("button rects"), in another order of the registers; mutation
 *           run on the code before the change (rule 2a)
 *   mutate-branches: 16 of 16 killed (CONFIG=modular, rule 2a: the code as lane 4.U4 left it, before the 4.A1c change)
 *   merge of the passes 4.A1b and 4.A1c: with both changes the function's code is that of either pass's build (compared
 *           through the state maps: no difference), so one list line stands for it (4.A1.txt; the line of 4.A1c.txt
 *           left with the merge: two entries on parallel lines of history cannot both stand, rule 2a point 3);
 *           mutation run again on the merged code
 *   mutate-branches: 16 of 16 killed (CONFIG=modular: the merged code)
 */
/* covers: automap_draw_screen_frame automap_redraw_page automap_edit_note automap_note_mode automap_delete_note_mode */
extern void automap_draw_screen_frame(void), automap_redraw_page(int t), automap_edit_note(int x, int y, int ml, void *img), automap_note_mode(void), automap_delete_note_mode(void);
extern char *automap_notes_tail(void);
extern unsigned char g_automap_cells[16384]; extern char g_automap_notes[2048]; extern volatile unsigned char g_automap_live, g_automap_show_notes;
extern short g_automap_width, g_automap_height, g_automap_note_btn_x0, g_automap_note_btn_x1, g_automap_note_btn_y0, g_automap_note_btn_y1, g_automap_del_btn_x0, g_automap_del_btn_x1, g_automap_del_btn_y0, g_automap_del_btn_y1;
extern int g_automap_level, g_draw_page, g_automap_origin_col, g_automap_origin_row, g_automap_floor_seed, g_automap_border_seed, g_res_base_hud;
extern short g_mouse, g_mouse_col; extern unsigned char g_gfx_show_page;
extern char fk_lg[]; extern int fk_len, fk_calls; extern unsigned long fk_crc; extern void fk_reset(void);
extern int (*fk_fn_pf_key_get)(int, int, int, int, int, int), (*fk_fn_mouse_poll_buttons)(int, int, int, int, int, int), (*fk_fn_text_char_width)(int, int, int, int, int, int),
           (*fk_fn_text_width_n)(int, int, int, int, int, int), (*fk_fn_res_string_get)(int, int, int, int, int, int), (*fk_fn_res_get)(int, int, int, int, int, int), (*fk_fn_gfx_grab_sprite)(int, int, int, int, int, int);
extern int fk_ret_pf_ticks, fk_ret_gfx_grab_sprite;

static int keys[40], nkeys, kpos; static short polls[40][3]; static int npolls, ppos, exhausted;
static int h_key(int a, int b, int c, int d, int e, int f) { return kpos < nkeys ? keys[kpos++] : (exhausted++, 27); }
static int h_poll(int a, int b, int c, int d, int e, int f)
{
    if (ppos >= npolls) { exhausted++; g_mouse = g_automap_note_btn_x0; g_mouse_col = g_automap_note_btn_y0; return 1; }
    g_mouse = polls[ppos][1]; g_mouse_col = polls[ppos][2]; return polls[ppos++][0];
}
static int fontdata[2 + 64];
static int h_res(int a, int b, int c, int d, int e, int f) { return (int)fontdata; }   /* the font block: notes are drawn through *(int *)font (res_get must not return null) */
static int h_cw(int c, int font, int x, int d, int e, int f) { return 10; }
static int h_tw(int s, int font, int n, int d, int e, int f) { return n * 5; }
static int h_str(int buf, int n, int c, int d, int e, int f) { sprintf((char *)buf, "S%d", n); return 0; }
static int h_grab(int x, int y, int w, int h, int k, int f) { return 0x1234; }
static int total_exh;
static void rep(const char *tag)
{
    int used = (int)(automap_notes_tail() - g_automap_notes);
    total_exh += exhausted;
    if (fk_len < 700) t_line("%s calls=%d log:%s | origin=%d,%d page=%d notes crc=%08lx used=%d exh=%d", tag, fk_calls, fk_lg, g_automap_origin_col, g_automap_origin_row, g_draw_page, t_crc(0, g_automap_notes, 2048), used, exhausted);
    else t_line("%s calls=%d crc=%08lx head:%.200s | origin=%d,%d page=%d notes crc=%08lx used=%d exh=%d", tag, fk_calls, fk_crc, fk_lg, g_automap_origin_col, g_automap_origin_row, g_draw_page, t_crc(0, g_automap_notes, 2048), used, exhausted);
}
static void note(int x, int y, const char *t)
{
    char *p = automap_notes_tail(); int n = (int)strlen(t);
    *(short *)p = (short)x; *(short *)(p + 2) = (short)y; *(short *)(p + 4) = (short)n; memcpy(p + 6, t, (unsigned)n); *(short *)(p + 6 + n + 4) = 0;
}
static void clearnotes(void) { memset(g_automap_notes, 0, sizeof g_automap_notes); }

int main(void)
{
    int i, k; char s[80]; unsigned char img[8]; int bx, by, dx, dy;
    fontdata[0] = 0x777; fk_fn_res_get = h_res;
    t_stub_counting = 1; g_res_base_hud = 1000;
    fk_fn_pf_key_get = h_key; fk_fn_mouse_poll_buttons = h_poll; fk_fn_text_char_width = h_cw; fk_fn_text_width_n = h_tw; fk_fn_res_string_get = h_str; fk_fn_gfx_grab_sprite = h_grab;
    t_line("button rects note %d..%d x %d..%d, delete %d..%d x %d..%d", g_automap_note_btn_x0, g_automap_note_btn_x1, g_automap_note_btn_y0, g_automap_note_btn_y1,
           g_automap_del_btn_x0, g_automap_del_btn_x1, g_automap_del_btn_y0, g_automap_del_btn_y1);
    bx = g_automap_note_btn_x0; by = g_automap_note_btn_y0; dx = g_automap_del_btn_x0; dy = g_automap_del_btn_y0;

    /* ---- the screen frame */
    for (k = 0; k < 4; k++) {
        g_draw_page = k & 1; g_level_header.sky_set = (unsigned char)(k < 2 ? 0xff : 5); g_automap_show_notes = (unsigned char)(k & 1); fk_ret_pf_ticks = 12345 + k;
        srand(77 + k); fk_reset(); automap_draw_screen_frame();
        sprintf(s, "frame.%d sky=%02x", k, g_level_header.sky_set); rep(s); t_line("  seeds floor=%d border=%d rand next=%d", g_automap_floor_seed, g_automap_border_seed, rand());
    }
    /* ---- the page */
    g_automap_width = 5; g_automap_height = 4; memset(g_automap_cells, 1, 20); g_automap_cells[7] = 0xff; g_automap_show_notes = 1; g_automap_live = 0; g_automap_origin_col = -2; g_automap_origin_row = 1; g_automap_level = 4;
    memset(g_automap_cells + 20, 0xff, 100);
    for (k = 0; k < 4; k++) {
        g_draw_page = k & 1; g_automap_border_seed = 500 + k; srand(5 + k); fk_reset(); automap_redraw_page(k >> 1);
        sprintf(s, "page.%d title=%d", k, k >> 1); rep(s);
    }
    /* ---- note editing */
    {
        struct { const char *tag; int pre; int x, y, ml; int nk; int k[12]; } sc[] = {
            { "esc at once", 0, 20, 30, 3, 1, { 27 } },
            { "text", 0, 20, 30, 3, 7, { 'a', 'B', '5', '.', ' ', 'z', 27 } },
            { "backspace", 0, 20, 30, 3, 6, { 8, 'x', 'y', 8, 8, 27 } },
            { "enter in limit", 0, 20, 30, 3, 6, { 'a', 13, 'b', 13, 'c', 27 } },
            { "enter at limit ends", 0, 20, 30, 3, 8, { 'a', 13, 'b', 13, 'c', 13, 'd', 'e' } },
            { "non text keys", 0, 20, 30, 3, 6, { 7, 0x7f, 'q', 1, 0x1f, 27 } },
            { "width limit", 0, 20, 0xd0, 3, 6, { 'a', 'b', 'c', 'd', 'e', 27 } },
            { "after other notes", 1, 20, 30, 3, 3, { 'k', 'l', 27 } },
            { "buffer limit", 2, 20, 30, 3, 6, { 'a', 'b', 'c', 13, 'd', 27 } },
            { "no room", 3, 20, 30, 3, 2, { 'a', 27 } },
        };
        g_automap_origin_col = 3; g_automap_origin_row = 2; g_automap_width = 0; g_automap_height = 0; g_draw_page = 0;
        for (i = 0; i < (int)(sizeof sc / sizeof sc[0]); i++) {
            clearnotes();
            if (sc[i].pre == 1) { note(10, 11, "one"); note(30, 40, "two"); }
            if (sc[i].pre == 2) { char *p = g_automap_notes; *(short *)p = 1; *(short *)(p + 2) = 2; *(short *)(p + 4) = 0x7e0; memset(p + 6, 'z', 0x7e0); }
            if (sc[i].pre == 3) { char *p = g_automap_notes; *(short *)p = 1; *(short *)(p + 2) = 2; *(short *)(p + 4) = 0x7e8; memset(p + 6, 'z', 0x7e8); }
            nkeys = sc[i].nk; kpos = 0; { int j; for (j = 0; j < sc[i].nk; j++) keys[j] = sc[i].k[j]; }
            exhausted = 0; fk_reset(); automap_edit_note(sc[i].x, sc[i].y, sc[i].ml, img);
            sprintf(s, "edit.%s keys=%d", sc[i].tag, kpos); rep(s);
            { char *t = g_automap_notes; int n = 0; t_line("  chain:"); while (*(short *)(t + 4) && n < 4) { t_line("   rec x=%d y=%d len=%d text-crc=%08lx first=%02x", *(short *)t, *(short *)(t + 2), *(short *)(t + 4), t_crc(0, t + 6, *(short *)(t + 4) > 40 ? 40 : *(short *)(t + 4)), (unsigned char)t[6]); t += 6 + *(short *)(t + 4); n++; } }
        }
    }
    /* ---- the note mode: each script is a list of (buttons, x, y) answers of mouse_poll_buttons */
    {
        struct { const char *tag; int np; int p[8][3]; int nk; int k[4]; } sc[] = {
            { "button at once", 2, { { 0, 0, 0 }, { 1, -1, -1 } }, 0, { 0 } },
            { "release wait, click in window, 4 lines", 4, { { 1, 0, 0 }, { 0, 0, 0 }, { 1, 100, 50 }, { 1, -1, -1 } }, 2, { 'x', 27 } },
            { "click, 2 lines", 3, { { 0, 0, 0 }, { 1, 0x170, 60 }, { 1, -1, -1 } }, 1, { 27 } },
            { "click, 1 line, then none", 5, { { 0, 0, 0 }, { 1, 0x17c, 70 }, { 1, 0x183, 70 }, { 1, 0x188, 60 }, { 1, -1, -1 } }, 1, { 27 } },
            { "clicks outside", 6, { { 0, 0, 0 }, { 1, 7, 60 }, { 1, 0x189, 60 }, { 1, 100, 3 }, { 1, 100, 0xcf }, { 1, -1, -1 } }, 0, { 0 } },
            { "window edges", 4, { { 0, 0, 0 }, { 1, 8, 4 }, { 1, 0x188, 0xce }, { 1, -1, -1 } }, 2, { 27, 27 } },
        };
        for (i = 0; i < (int)(sizeof sc / sizeof sc[0]); i++) {
            int j; clearnotes(); note(40, 20, "old"); g_automap_origin_col = 0; g_automap_origin_row = 0; g_draw_page = 0; g_gfx_show_page = 1;
            npolls = sc[i].np; ppos = 0; for (j = 0; j < npolls; j++) { polls[j][0] = (short)sc[i].p[j][0]; polls[j][1] = (short)sc[i].p[j][1]; polls[j][2] = (short)sc[i].p[j][2]; if (polls[j][1] == -1) { polls[j][1] = (short)bx; polls[j][2] = (short)by; } }
            nkeys = sc[i].nk; kpos = 0; for (j = 0; j < nkeys; j++) keys[j] = sc[i].k[j];
            exhausted = 0; fk_reset(); automap_note_mode(); sprintf(s, "notemode.%s polls=%d keys=%d", sc[i].tag, ppos, kpos); rep(s);
        }
    }
    /* ---- the delete mode */
    {
        struct { const char *tag; int np; int p[8][3]; } sc[] = {
            { "button at once", 2, { { 0, 0, 0 }, { 1, -1, -1 } } },
            { "outside the window", 5, { { 0, 0, 0 }, { 1, 0x1f, 60 }, { 1, 0x170, 60 }, { 1, 100, 0xf }, { 1, -1, -1 } } },
            { "hit nothing", 3, { { 0, 0, 0 }, { 1, 150, 100 }, { 1, -1, -1 } } },
            { "first note", 3, { { 0, 0, 0 }, { 1, 101, 55 }, { 1, -1, -1 } } },
            { "last note", 3, { { 0, 0, 0 }, { 1, 201, 85 }, { 1, -1, -1 } } },
            { "overlap and edges", 6, { { 0, 0, 0 }, { 1, 100, 55 }, { 1, 111, 55 }, { 1, 110, 50 }, { 1, 110, 59 }, { 1, -1, -1 } } },
            { "two in a row", 4, { { 0, 0, 0 }, { 1, 101, 55 }, { 1, 201, 85 }, { 1, -1, -1 } } },
        };
        for (i = 0; i < (int)(sizeof sc / sizeof sc[0]); i++) {
            int j; clearnotes(); note(100, 50, "ab"); note(200, 80, "hello"); note(105, 52, "xyz"); g_automap_origin_col = 0; g_automap_origin_row = 0; g_draw_page = 0;
            if (i == 5) { clearnotes(); note(100, 50, "ab"); note(105, 52, "xyz"); }
            npolls = sc[i].np; ppos = 0; for (j = 0; j < npolls; j++) { polls[j][0] = (short)sc[i].p[j][0]; polls[j][1] = (short)sc[i].p[j][1]; polls[j][2] = (short)sc[i].p[j][2]; if (polls[j][1] == -1) { polls[j][1] = (short)dx; polls[j][2] = (short)dy; } }
            exhausted = 0; fk_reset(); automap_delete_note_mode(); sprintf(s, "delmode.%s polls=%d", sc[i].tag, ppos); rep(s);
            { char *t = g_automap_notes; int n = 0; while (*(short *)(t + 4) && n < 6) { t_line("   rec x=%d y=%d len=%d", *(short *)t, *(short *)(t + 2), *(short *)(t + 4)); t += 6 + *(short *)(t + 4); n++; } }
        }
    }
    /* ---- cases added by lane 4.V4: the note mode with clicks in the button's column range above it (inside the window: a note edited) and below it */
    {
        static const short p4[5][3] = { { 0, 0, 0 }, { 0, 0, 0 }, { 1, 200, 60 }, { 1, 200, 290 }, { 1, -1, -1 } };
        int j; clearnotes(); note(40, 20, "old"); g_automap_origin_col = 0; g_automap_origin_row = 0; g_draw_page = 0; g_gfx_show_page = 1;
        npolls = 5; ppos = 0; for (j = 0; j < npolls; j++) { polls[j][0] = p4[j][0]; polls[j][1] = p4[j][1]; polls[j][2] = p4[j][2]; if (polls[j][1] == -1) { polls[j][1] = (short)bx; polls[j][2] = (short)by; } }
        nkeys = 1; kpos = 0; keys[0] = 27;
        exhausted = 0; fk_reset(); automap_note_mode(); sprintf(s, "notemode2.column polls=%d keys=%d", ppos, kpos); rep(s);
    }
    t_stub_report();
    t_check("scripted input ran out", total_exh, 0);
    return t_done();
}
