/* Class 3 / 4 unit test (call-log fakes with hooks), CODE.2 (docs/REFACTOR.md, section 5.5): printing, saving, loading, clicking and scrolling of the
   automap in module m106c0 (unmodified build/CODE.2/cc/M106C0.OBJ; the printer module is NOT linked: pf_printer_ready is a driver fake with a
   settable answer, covered by t_amap5).  The fakes are those of t_amap1 (tests/game/ui/t_fk106c0.c); their hooks stand in for a file system:
   pf_file_open_* / create / read / seek / write / close work on in-memory images, pf_mem_alloc / pf_mem_free on the C heap, the mouse polls and the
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
/* branch-review: automap_print_note_list CODE2 (4.S8)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap4.txt (notelist.0-3 and 8 to the printer stream, 4-7 and 9 to the file;
 *           k % 4: 0 no notes, 1 one note, 2 two notes with carriage returns, 3 30 notes; 8 one note, 9 56 notes, the last ending with a carriage return)
 *   loop#1  while (1) over the notes: break at the zero-length record notelist.0 notelist.1 notelist.3
 *   if#1    length == 0: taken notelist.0 notelist.4 (at once) notelist.1; not taken notelist.1 notelist.3
 *   if#2    first_letter == 'Z': taken notelist.3 notelist.7 (note 26); not taken notelist.1 notelist.3
 *   if#3    second_letter == ' ': taken notelist.3 notelist.7 (note 27, the first wrap); not taken notelist.9 (note 53, the second wrap)
 *   loop#2  for i over the text: exit at the length notelist.1 notelist.2
 *   if#4    *s == '\r': taken notelist.2 notelist.6; not taken notelist.1 notelist.5
 *   if#5    !tofile (carriage return): printer notelist.2; file notelist.6
 *   loop#3  for k < 0x4f (the line at a carriage return): exit at 0x4f notelist.2
 *   if#6    !tofile (end of note): printer notelist.1 notelist.2; file notelist.5 notelist.6
 *   if#7    has_text (printer): taken notelist.1 notelist.2; not taken notelist.8 (the last note ends with a carriage return)
 *   loop#4  for k < 0x4f (the last line): exit at 0x4f notelist.1
 *   if#8    has_text (file): taken notelist.5 notelist.6; not taken notelist.9 (the last note ends with a carriage return)
 *   if#9    !tofile (the list end): printer notelist.0 notelist.1; file notelist.4 notelist.5
 *   mutate-branches: 12 of 12 killed (CONFIG=reference)
 *   cases added: notelist.8 notelist.9 (4.S8)
 *   4.V5: the printer stream and the file are one engine text output (include/eng_out.h: eng_out_write); the arms that
 *          wrote the same bytes (if#5 the line at a carriage return, if#9 the list end; if#7 / if#8 the last line) are one
 *          write each, if#6 stays (CR LF / LF ends a note): printer notelist.1 notelist.2, file notelist.5 notelist.6; the
 *          branches are those above, the text as 4.S8 left it
 *   mutate-branches: 12 of 12 killed (CONFIG=modular, the code before 4.V5)
 *   mutate-branches: 7 of 7 killed (CONFIG=modular, 4.V5's code: the arms merged, rerun after the driver's 2b form)
 */
/* branch-review: automap_print CODE2 (4.V5)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap4.txt (print.0-3 and 6 to the printer stream, 4, 5 and 7 to
 *           the file; a 4 x 3 map, cell k at column k % 4, row k / 4: 1 a wall, 0x20 / 0x33 / 0x2e glyph tiles, 0x34 none, 0xff not shown)
 *   if#1    !tofile (the printer checks): taken print.0 print.1; not taken print.4
 *   if#2    !eng_printer_ready(): taken print.0 (beep, nothing written); not taken print.1
 *   if#3    height > 0x50 (the condensed print byte 0x0f): taken print.2; not taken print.1 (0x50) print.3
 *   loop#1  for col < width: exit at the width print.1 print.4; no early exit
 *   loop#2  for row (the glyph line): exit at the height print.1; no early exit (continue only)
 *   if#4    class != 0xff (shown): taken print.1; not taken print.1 (cell 5)
 *   if#5    class < 0x20 (a wall: automap_pick_wall_tile): taken print.1 (cells 0, 4, 6, 8 - 11); not taken print.1 (cells 1, 2, 3, 7)
 *   if#6    picked tile 0x20 .. 0x33 (its glyph): taken print.6 print.7 (cell 5, class 3 beside open floor: 0x21); not taken
 *           print.1 (the solid block)
 *   if#7    class 0x20 .. 0x33 (its glyph): taken print.1 (cells 1, 2, 7); not taken print.1 (cell 3: 0x34, a space)
 *   loop#3  for row (the fixture marks): exit at the height print.1
 *   if#8    the cell shown: taken print.1; not taken print.1 (cell 5)
 *   loop#4  for fixture (automap_find_fixture_at until -1): a fixture at the cell print.1; none print.6
 *   if#9    fixture type 0x3c .. 0x41: '*' print.1 (types 0x3c, 0x41); the block print.1 (types 0x42, 0x3b)
 *   loop#5  for row (the note labels): exit at the height print.1
 *   if#10   a note label at the cell: taken print.1 (A, B, C); not taken print.1
 *   if#11   !tofile (the three lines over each other / one merged line): printer print.1; file print.4
 *   loop#6  the glyph line to the printer: exit at the height print.1
 *   loop#7  the mark line to the printer: exit at the height print.1
 *   loop#8  the label line to the printer: exit at the height print.1
 *   loop#9  the merge of the file line: exit at the height print.4
 *   if#12   mark != ' ': taken print.4 ('*'); not taken print.4
 *   if#13   label != ' ': taken print.4 ('A'); not taken print.4
 *   if#14   !tofile (form feed, flush): taken print.1; not taken print.4
 *   mutate-branches: 27 of 27 killed (CONFIG=reference)
 *   cases added: print.6 print.7 (4.V5)
 */
/* branch-review: automap_load_level CODE2 (4.S8)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap4.txt (load.K: level 3 the live one for K = 0, level 11 missing for K = 4,
 *           K = 1 no fixtures, K = 3 an earlier fixture copy, K = 5 the live notes saved before, K = 6 / 7 notes length 0x7ff / 0x7fe)
 *   if#1    g_automap_saved_notes.data == 0: taken load.0 load.1; not taken load.5
 *   if#2    level == g_level: taken load.0; not taken load.1 load.2
 *   if#3    file == -1: taken load.4; not taken load.1 load.2
 *   if#4    g_automap_saved_fixtures: taken load.3; not taken load.1 load.2
 *   if#5    g_automap_saved_fixture_count: taken load.2 load.3; not taken load.1
 *   if#6    notes length < 0x7ff: taken load.7 load.1; not taken load.6
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 *   4.V1: the work file opened and closed by the level codec (level_fmt_open / level_fmt_close) and read by
 *           level_fmt_get_work_fixtures / level_fmt_get_work_automap (src/res/fmtfile.c).  Left in the function:
 *           if#1 .. if#4 above with the same cases.  Moved with the reads into the codec: if#5 (fixture count: taken
 *           load.2 load.3, not taken load.1) and if#6 (notes length < LEVEL_NOTES_LIMIT, 0x7ff: taken load.7 load.1,
 *           not taken load.6), still decided by those cases: F=level_fmt_get_work_fixtures T=amap4 CONFIG=modular
 *           1 of 1 killed, F=level_fmt_get_work_automap T=amap4 CONFIG=modular 1 of 1 killed (reviewed after the
 *           change, on 2026-11-25: link/modular/transition-2a.txt)
 *   mutate-branches: 7 of 7 killed (CONFIG=modular, 4.V1's code: if#1 .. if#4, the two jumps of the inline
 *           tail walk of automap_notes_tail under if#1, and +0x1ec, bytes behind the function's ret that the linear
 *           sweep decodes as je)
 *   4.V5: rerun after amap4's driver changed (phase4-rules 2b), code unchanged: 6 of 6 - the +0x1ec of the line above
 *          is gone, the bytes behind the function's ret are others now (the next function's code moved)
 *   mutate-branches: 6 of 6 killed (CONFIG=modular)
 *   4.U4: reviewed on the text as 4.V1 / 4.V5 left it: if#1 .. if#4 above, with the same cases; the copy of the live
 *           notes (if#1) and their return for the live level (if#2 taken) go to automap_notes_stash /
 *           automap_notes_restore (src/game/level/amnotes.c); mutation run again on that code (rule 2a)
 *   mutate-branches: 7 of 7 killed (CONFIG=modular, rule 2a: the code as the earlier lanes left it, before the 4.U4 change)
 *   4.X1: today's code (the record carries its code key since lane 4.X1, phase4-rules section 2 step 4; run again on
 *          the build of 2026-12-01): mutate-branches: 8 of 8 killed (CONFIG=modular)
 */
/* branch-review: automap_click CODE2 (4.S8)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap4.txt (click.bB: a click at button B's corner, B = 12 none; left, right
 *           and both buttons; live / notes shown from the z loop; click.outside: no button, buttons 0 2 3 1)
 *   loop#1  for over the buttons: exit at the end mark click.b12 click.outside; early exit (break) click.b0 .. click.b11
 *   if#1    mouse inside button (x0 <= x <= x1 && y0 <= y <= y1): taken click.b0 click.b11; x / y outside click.outside click.b12 (every earlier button)
 *   if#2    no button: taken click.b12 click.outside; not taken click.b0
 *   if#3    !(buttons & 2): taken (left: nothing) click.b12 click.outside; not taken (right: exit) click.outside
 *   if#4    buttons & 2 on a button: taken click.b0 (right, both) click.b4; not taken click.b0 (left)
 *   if#5    button < 0 || button > 3: taken (right on button 4..11: exit) click.b4 click.b11; not taken click.b0 click.b3 (page scroll)
 *   case#1  0 1 2 3: click.b0 click.b1 click.b2 click.b3 (left)
 *   case#2  (1): click.b1
 *   case#3  (2): click.b2
 *   case#4  (3): click.b3
 *   case#5  12 13 14 15: click.b0 click.b1 click.b2 click.b3 (right, both)
 *   case#6  (13): click.b1
 *   case#7  (14): click.b2
 *   case#8  (15): click.b3
 *   case#9  ADD_NOTE (4): click.b4
 *   case#10 DELETE_NOTE (5): click.b5
 *   case#11 NEXT_LEVEL (6): click.b6
 *   case#12 PREV_LEVEL (7): click.b7
 *   case#13 TOGGLE_NOTES (8): click.b8
 *   case#14 PRINT (9): click.b9
 *   case#15 SAVE_FILE (10): click.b10
 *   case#16 EXIT (11): click.b11 (and every right click off the scroll buttons)
 *   if#6    add note: shown && live: taken click.b4 (live=1 notes=1); shown only / live only / neither click.b4
 *   if#7    delete note: shown && live: taken click.b5 (live=1 notes=1); not taken click.b5
 *   loop#2  do-while (next level) until a level loads: from 1 over the missing levels 2 3 to 4 click.b6; from 0 to 1 click.b6; from 30 over 31 to 0 click.b6
 *   if#8    ++level > 0x1f: taken click.b6 (from 31; from 30 after the missing 31); not taken click.b6 (from 1, from 0)
 *   if#9    live after next: taken click.b6 (from 0 to level 1 = g_level); not taken click.b6 (to 4, to 0)
 *   if#10   origin col < -40 (next): unreached: taken - the party's cell is >= 0 in the game, so the origin is >= -24; the test's party is at (30, 2) (the mutant, which always clamps, is killed)
 *   if#11   origin row < -40 (next): unreached: taken - as if#10
 *   loop#3  do-while (previous level) until a level loads: from 1 to 0 click.b7; from 4 over 3 2 to 1 click.b7; from 0 to 31 (missing) to 30 click.b7
 *   if#12   --level < 0: taken click.b7 (from 0); not taken click.b7 (from 1, from 4)
 *   if#13   live after previous: taken click.b7 (from 4 to level 1 = g_level); not taken click.b7 (to 0, to 30)
 *   if#14   origin col < -40 (previous): unreached: taken - as if#10
 *   if#15   origin row < -40 (previous): unreached: taken - as if#10
 *   if#16   print: live: taken click.b9 (live=1; printer not ready); not taken click.b9 (live=0)
 *   if#17   save: live: taken click.b10 (live=1); not taken click.b10 (live=0)
 *   mutate-branches: 27 of 27 killed (CONFIG=reference)
 *   4.V3: the printer stream (if#16) asked of the platform (pf_printer_stream through the engine's eng_printer_stream),
 *           faked in the driver as stdprn; the branches are those above
 *   4.V5: the printer (if#16) handed to automap_print as the engine's printer output (eng_out_printer) instead of
 *          eng_printer_stream's C stream: taken click.b9 (printer not ready: the beep); the branches are those above
 *   mutate-branches: 27 of 27 killed (CONFIG=modular, the code before 4.V5)
 */
/* branch-review: automap_screen CODE2 (4.S8)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap4.txt (screen.K: K & 1 saved notes, K & 2 saved fixtures, K = 3 no dispatch;
 *           screen.4 dispatches that leave the scroll command alone)
 *   loop#1  for i < 0x100 (the identity table): exit at 0x100 screen.0
 *   if#1    origin col < -40: unreached: taken - the party's cell is >= 0 (origin >= -24); the test's party at (6, 50) (the mutant is killed)
 *   if#2    origin row < -40: unreached: taken - as if#1
 *   loop#2  while (1): left by the screen change screen.0 (third dispatch selects screen 5) screen.3 (the first dispatch selects screen 0)
 *   if#3    g_ui_screen != 4: taken (break) screen.0 screen.3; not taken screen.0 (dispatches 1, 2)
 *   if#4    scroll command set: taken screen.0 (commands 2, 4 set by the dispatches); not taken screen.3 screen.0 (first pass)
 *   if#5    g_mouse_buttons == 0: taken screen.4 (the release clears the command: no scroll on the next pass) screen.0; not taken screen.4 (held: the
 *           command stays and scrolls again) screen.0
 *   if#6    saved notes: taken screen.1 screen.3; not taken screen.0 screen.2
 *   if#7    saved fixtures: taken screen.2 screen.3; not taken screen.0 screen.1
 *   mutate-branches: 8 of 8 killed (CONFIG=reference)
 *   cases added: screen.4 (4.S8)
 *   4.U4: reviewed on the text as 4.S8 left it: loop#1, loop#2, if#1 .. if#7 above, with the same cases; the return of
 *           the live notes (if#6 taken) goes to automap_notes_restore (src/game/level/amnotes.c); mutation run (rule 2a)
 *   mutate-branches: 8 of 8 killed (CONFIG=modular, rule 2a: the code as the earlier lanes left it, before the 4.U4 change)
 */
/* branch-review: automap_save_file CODE2 (4.V1)
 *   source: src/game/ui/automap.c at phase3; case ids of tests/expected/code2/amap4.txt
 *   if#1    file == -1: taken save.5 (sys_beep, nothing written); not taken save.0 save.1 save.2 save.3 save.4 (automap_print to the file, closed)
 *   mutate-branches: 1 of 1 killed (CONFIG=reference)
 *   4.V5: the file handed to automap_print as an engine text output (eng_out_file) instead of the handle and the
 *          tofile flag; the branches are those above (save.0 .. save.5)
 *   mutate-branches: 1 of 1 killed (CONFIG=modular, the code before 4.V5)
 */
/* covers: automap_print_note_list automap_print automap_save_file automap_load_level automap_click automap_scroll automap_screen */
extern void automap_save_file(int l), automap_click(int x, int y, int b), automap_scroll(void), automap_screen(int u);
#if !defined(TEST_MODULAR) || defined(TEST_PHASE3)     /* reference and tag phase3: the signatures automap_print / _note_list had there */
extern void automap_print_note_list(FILE *fp, FILE *out, int tofile), automap_print(FILE *fp, FILE *out, int tofile);
static void notes_to(FILE *fp) { if (fp) automap_print_note_list(fp, 0, 0); else automap_print_note_list(0, (FILE *)5, 1); }
static void map_to(FILE *fp) { if (fp) automap_print(fp, 0, 0); else automap_print(0, (FILE *)5, 1); }
#else                                                    /* phase 4 (lane 4.V5): one engine text output (eng_out.h), the printer */
#include "eng_out.h"                                     /* through the platform's pf_printer_put / pf_printer_flush, faked here */
extern void automap_print_note_list(struct eng_out *out), automap_print(struct eng_out *out);
static FILE *prn;                                        /* the stream the faked printer writes to (PRNOUT.TMP) */
void pf_printer_put(int c) { fputc(c, prn); }
void pf_printer_flush(void) { fflush(prn); }
static void out_to(struct eng_out *o, FILE *fp) { if (fp) { prn = fp; eng_out_printer(o); } else eng_out_file(o, 5); }
static void notes_to(FILE *fp) { struct eng_out o; out_to(&o, fp); automap_print_note_list(&o); }
static void map_to(FILE *fp) { struct eng_out o; out_to(&o, fp); automap_print(&o); }
#endif
extern int automap_load_level(int l);
extern char *automap_notes_tail(void);
extern unsigned char g_automap_cells[16384]; extern char g_automap_notes[2048]; extern volatile unsigned char g_automap_live; extern unsigned char g_automap_show_notes, g_automap_scroll_cmd, g_crlf[], g_text_buf[], g_ui_screen;
extern char g_automap_file_name[], g_level_work_path[]; extern P32T(char) g_automap_saved_fixtures; extern unsigned char g_automap_title[52];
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
/* lane 4.V3: the printer's stream comes from the platform (the code of tag phase3 names stdprn itself) */
FILE *pf_printer_stream(void) { return stdprn; }

/* in-memory files */
static unsigned char cap[6000]; static int caplen;                 /* what pf_file_write was given */
/* the work file's image: load.7 reads 0x7fe bytes of notes from offset 176 - lane 5.E: 2400 bytes (was 400: the read went on into
   the driver's statics behind the image, whose order and contents are the compiler's) */
static unsigned char fimg[2400]; static int fpos; static char lastname[40]; static int missing[40];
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
    if (dpos < ndisp) { if (disp[dpos][0] >= 0) g_automap_scroll_cmd = (unsigned char)disp[dpos][0]; g_mouse_buttons = (short)disp[dpos][1]; g_ui_screen = (unsigned char)disp[dpos][2]; dpos++; } else g_ui_screen = 0;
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
        if (k < 4) { fp = fopen("PRNOUT.TMP", "wb"); notes_to(fp); fclose(fp); d = readfile("PRNOUT.TMP", &n); sprintf(s, "notelist.%d printer", k); out(s, d, n); }
        else { notes_to(0); sprintf(s, "notelist.%d file", k); out(s, cap, caplen); }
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
        if (k < 4) { fp = fopen("PRNOUT.TMP", "wb"); map_to(fp); fclose(fp); d = readfile("PRNOUT.TMP", &n); sprintf(s, "print.%d printer ready=%d height=%d", k, ready, g_level_header.height); out(s, d, n); }
        else { map_to(0); sprintf(s, "print.%d file", k); out(s, cap, caplen); }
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
            if (k == 3) { P32_SET(g_automap_saved_fixtures, (char *)malloc(10)); g_automap_saved_fixture_count = 5; }
            else { P32_SET(g_automap_saved_fixtures, 0); g_automap_saved_fixture_count = 0; }
            if (k == 5) { P32_SET(g_automap_saved_notes.data, malloc(8)); memcpy(P32_GET(g_automap_saved_notes.data), "SAVEDSV", 8); g_automap_saved_notes.size = 8; }
            else { P32_SET(g_automap_saved_notes.data, 0); g_automap_saved_notes.size = 0; }
            lastname[0] = 0; fk_reset(); n = automap_load_level(lv[k]);
            sprintf(s, "load.%d level=%d ret=%d name=[%s]", k, lv[k], n, lastname);
            t_line("%s calls=%d log:%.260s", s, fk_calls, fk_lg);
            t_line("  size=%dx%d cells crc=%08lx notes crc=%08lx fixtures=%s/%d savednotes=%s/%d title=[%s]", g_automap_width, g_automap_height, t_crc(0, g_automap_cells, 16384), t_crc(0, g_automap_notes, 2048),
                   P32_GET(g_automap_saved_fixtures) ? "set" : "null", g_automap_saved_fixture_count, P32_GET(g_automap_saved_notes.data) ? "set" : "null", g_automap_saved_notes.size, (char *)g_automap_title);
        }
        P32_SET(g_automap_saved_notes.data, 0); g_automap_saved_notes.size = 0; P32_SET(g_automap_saved_fixtures, 0); g_automap_saved_fixture_count = 0;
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
        P32_SET(g_automap_saved_notes.data, 0); g_automap_saved_notes.size = 0; P32_SET(g_automap_saved_fixtures, 0); g_automap_saved_fixture_count = 0;
        if (k & 1) { P32_SET(g_automap_saved_notes.data, malloc(20)); memset(P32_GET(g_automap_saved_notes.data), 0, 20); *(short *)((char *)P32_GET(g_automap_saved_notes.data) + 4) = 3; memcpy((char *)P32_GET(g_automap_saved_notes.data) + 6, "old", 3); g_automap_saved_notes.size = 20; }
        if (k & 2) { P32_SET(g_automap_saved_fixtures, (char *)malloc(10)); g_automap_saved_fixture_count = 4; }
        ndisp = 3; dpos = 0; disp[0][0] = 2; disp[0][1] = 1; disp[0][2] = 4; disp[1][0] = 4; disp[1][1] = 0; disp[1][2] = 4; disp[2][0] = 8; disp[2][1] = 1; disp[2][2] = 5;
        if (k == 3) { ndisp = 0; }
        fk_reset(); automap_screen(k);
        sprintf(s, "screen.%d", k); rep(s);
        t_line("  size=%dx%d level=%d live=%d scroll=%d text_buf crc=%08lx title0=%d saved notes=%s fixtures=%s/%d dispatches=%d screen=%d", g_automap_width, g_automap_height, g_automap_level, g_automap_live, g_automap_scroll_cmd,
               t_crc(0, g_text_buf, 256), g_automap_title[0], P32_GET(g_automap_saved_notes.data) ? "set" : "null", P32_GET(g_automap_saved_fixtures) ? "set" : "null", g_automap_saved_fixture_count, dpos, g_ui_screen);
    }
    /* cases added in lane 4.S8: a note list whose last note ends with a carriage return (no text after the last line
       break), to the printer with one note and to the file with 56 notes (the second letter's second wrap, note 53) */
    for (k = 8; k < 10; k++) {
        clearnotes();
        if (k == 9) for (i = 0; i < 55; i++) note(i, i, "a");
        note(60, 60, "end\r");
        caplen = 0; fk_reset();
        if (k == 8) { fp = fopen("PRNOUT.TMP", "wb"); notes_to(fp); fclose(fp); d = readfile("PRNOUT.TMP", &n); sprintf(s, "notelist.%d printer", k); out(s, d, n); }
        else { notes_to(0); sprintf(s, "notelist.%d file", k); out(s, cap, caplen); }
        t_line("  log:%.200s calls=%d", fk_lg, fk_calls);
    }
    /* case added in lane 4.S8: dispatches that leave the scroll command alone (-1), so that only the released button clears it:
       scrolled twice while held and on the release pass, not after it */
    clearnotes(); note(5, 5, "live"); map(2, 2, 3); g_level = 2; g_level_header.width = 4; g_level_header.height = 3; g_party_x = (6 << 16); g_party_y = (50 << 16); g_held_item = -1; g_held_item_flag = 0;
    memset(g_text_buf, 0xee, 256); g_automap_scroll_cmd = 2; g_draw_page = 0;
    P32_SET(g_automap_saved_notes.data, 0); g_automap_saved_notes.size = 0; P32_SET(g_automap_saved_fixtures, 0); g_automap_saved_fixture_count = 0;
    ndisp = 4; dpos = 0; disp[0][0] = -1; disp[0][1] = 1; disp[0][2] = 4; disp[1][0] = -1; disp[1][1] = 0; disp[1][2] = 4; disp[2][0] = -1; disp[2][1] = 0; disp[2][2] = 4; disp[3][0] = -1; disp[3][1] = 0; disp[3][2] = 5;
    fk_reset(); automap_screen(4); rep("screen.4");
    t_line("  size=%dx%d level=%d live=%d scroll=%d dispatches=%d screen=%d", g_automap_width, g_automap_height, g_automap_level, g_automap_live, g_automap_scroll_cmd, dpos, g_ui_screen);
    /* cases added in lane 4.V5: a wall cell whose picked tile is one of the glyph tiles 0x20..0x33 (every wall cell of
       print.0-5 picks a tile outside them: the solid block) - a door cell without an object (class 3) with open floor
       ('/') on its left only picks 0x21; to the printer (print.6) and to the file (print.7) */
    for (k = 6; k < 8; k++) {
        clearnotes(); memset(g_fixtures, 0, sizeof g_fixtures); g_level_header.n_fixtures = 0;
        map(4, 3, 1); g_automap_cells[1] = 0x20; g_automap_cells[4] = '/'; g_automap_cells[5] = 3;
        note(8, 5, "f");
        ready = 1; g_level_header.height = 3; caplen = 0; fk_reset();
        if (k == 6) { fp = fopen("PRNOUT.TMP", "wb"); map_to(fp); fclose(fp); d = readfile("PRNOUT.TMP", &n); sprintf(s, "print.%d printer ready=%d height=%d", k, ready, g_level_header.height); out(s, d, n); }
        else { map_to(0); sprintf(s, "print.%d file", k); out(s, cap, caplen); }
        t_line("  log:%.300s calls=%d", fk_lg, fk_calls);
    }
    ready = 0;
    t_stub_report();
    t_check("scripted input ran out", total_exh, 0);
    return t_done();
}
