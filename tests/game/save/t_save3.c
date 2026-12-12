/* Class 3 / 4 unit test (real DOS directories and files under the test emulator, call-log fakes for the rest), CODE.2 (docs/REFACTOR.md, section 5.5):
   the directory code of the save module m13a78 that t_save1 / t_opts1 could not reach, from the unmodified object build/CODE.2/cc/M13A78.OBJ
   (fakes of tests/game/ui/t_fk13a78.c for the other modules).  The file functions of the platform module are driver hooks that do REAL
   work on the test's own directory (size by findfirst, open / create / read / write / close / delete by the C library), so the copies can be
   read back; the directory functions of the module (chdir, mkdir, _dos_findfirst / _dos_findnext of the C library, the FCB delete INT 21h AH=13h) run
   for real.  hud_msg_post and sys_fatal log the text of the message they are given (ui_msg_panel is real, its fakes show in the log).
   save_delete_dir_files   every file of the current directory is deleted (three files, then none: nothing to delete)
   save_copy_dir           an empty source (0, nothing copied); two files copied into an empty and into a directory holding a file of the same
                           name (replaced; the other file kept); a source file that cannot be opened (1); a destination that cannot be opened for
                           writing (1, buffer freed); a write that stores fewer bytes (1, file closed, buffer freed)
   save_quick_save         save_write fails (the "no space" panel; the template untouched); everything works (SAVE00 made, emptied, filled with the
                           files of the work directory; the template restored); SAVE00 cannot be made or entered (a file of that name: failure message, the
                           template is left cut at SAVE00); the copy fails (failure message, template cut)
   save_screen_save / save_screen_load (lane 4.V1)  slot 1 clicked and its name kept (Enter): the save made, SAVE01 made, emptied and
                           filled (0); SAVE01 a file (1); the save fails (1); the load: WORK emptied and filled from SAVE01, the game read (its
                           result); WORK missing (1); the copy fails (sys_fatal logged, the screen goes on to the right button: 2)
   save_quick_load         SAVE00 missing (message, template cut); the work directory missing (message); all there (the work directory emptied and
                           filled with the files of SAVE00, the template restored, the game read); the copy running out of space (sys_fatal logged,
                           the code goes on: the original does not return from it)
   Not reached: the two sys_fatal calls after chdir("..") (".." of an existing directory always works).
   Every case prints the log of the fakes, the messages and the listing (name, size, CRC) of the directories it touched. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dos.h>
#include <direct.h>
#include <fcntl.h>
#include <io.h>
#include <sys/stat.h>
#include "t.h"
#include "p32.h"
/* branch-review: save_delete_dir_files CODE2 (4.V1)
 *   source: src/game/save/save.c at phase3; case ids of tests/expected/code2/svgame3.txt
 *   none:   straight-line code (delete: three files deleted; delete empty: nothing to delete; wildcard: the request)
 *   mutate-branches: 0 of 0 killed (CONFIG=reference)
 */
/* branch-review: save_copy_dir CODE2 (4.V1)
 *   source: src/game/save/save.c at phase3; case ids of tests/expected/code2/svgame3.txt
 *   if#1    !res_find_open(..): taken copy (copy empty: returns 0, nothing copied); not taken copy (copy two)
 *   loop#1  do .. while (res_find_more(..)): exit at the bound copy (copy two, copy over: after the last file); early exits copy (src fail, dst fail, short write: return 1)
 *   if#2    file == -1 (source): taken copy (copy src fail); not taken copy (copy two)
 *   if#3    file == -1 (destination): taken copy (copy dst fail: buffer freed); not taken copy (copy two)
 *   if#4    write != size: taken copy (copy short write: buffer freed, file closed); not taken copy (copy two)
 *   mutate-branches: 19 of 21 killed (CONFIG=reference); survivors: +0xae jne, +0x162 jne (the second byte of the inline strcat of "\\": the mutant copies on into the literal's zero padding - the same terminator; equivalent)
 */
/* branch-review: save_quick_save CODE2 (4.V1)
 *   source: src/game/save/save.c at phase3; case ids of tests/expected/code2/svgame3.txt
 *   if#1    save_write(0) == 0: taken quick (quick save); not taken quick (quick save: write fails: the "no space" panel)
 *   if#2    res_dir_change(SAVE00): taken quick (quick save: SAVE00 is a file: failure message); not taken quick (quick save)
 *   if#3    res_dir_change(".."): not taken quick (quick save); unreached: taken - ".." of an existing directory always works (sys_fatal)
 *   if#4    save_copy_dir(..) == 1: taken quick (quick save: copy fails); not taken quick (quick save: template restored)
 *   mutate-branches: 4 of 4 killed (CONFIG=reference)
 */
/* branch-review: save_quick_load CODE2 (4.V1)
 *   source: src/game/save/save.c at phase3; case ids of tests/expected/code2/svgame3.txt
 *   if#1    res_dir_change(SAVE00): taken quick (quick load: no SAVE00); not taken quick (quick load)
 *   if#2    res_dir_change(".."): not taken quick (quick load); unreached: taken - ".." of an existing directory always works (sys_fatal)
 *   if#3    res_dir_change(work): taken quick (quick load: no work dir); not taken quick (quick load)
 *   if#4    res_dir_change(".."): not taken quick (quick load); unreached: taken - as if#2
 *   if#5    save_copy_dir(..) == 1: taken quick (quick load: copy fails: sys_fatal logged, the code goes on); not taken quick (quick load)
 *   mutate-branches: 4 of 5 killed (CONFIG=reference, one jump per run: F=M13A78:3e30-3e50, 3e50-3e70, 3e70-3e90, 3e90-3ec8); +0x24 je (if#1): its mutant goes on without SAVE00, leaves the run directory with ".." and runs the FCB delete there, which deletes the harness's DOSBox-X configuration: the run aborts (tools/dos.py FileNotFoundError) - killed, but no record is written (the run of F=save_quick_load as a whole aborts the same way)
 *   4.V6: the run of F=save_quick_load as a whole now completes (the harness keeps its configuration outside the run
 *         directory since lane 4.X3): +0x24 je (if#1) killed as well; the branches and cases are those above
 *   mutate-branches: 5 of 5 killed (CONFIG=reference, F=save_quick_load, lane 4.V6)
 */
/* branch-review: save_screen_save CODE2 (4.V1)
 *   source: src/game/save/save.c at phase3; case ids of tests/expected/code2/svgame3.txt (every line of the screen cases starts "screen")
 *   loop#1  while (1): left by the break screen (screen save: after the slot) and the return 2 screen (screen save right); repeated by the continues screen (screen save: the clicks outside)
 *   loop#2  while (mouse_poll_buttons()): body screen (screen save right: the button still down); exit screen (screen save)
 *   loop#3  while (!mouse_poll_buttons()): body screen (screen save right: released first); exit screen (screen save)
 *   if#1    g_mouse_buttons & 2: taken screen (screen save right: 2); not taken screen (screen save)
 *   if#2    slot_x < 0x15 || slot_x >= 0x17b || mouse_y < 0x14 || mouse_y >= 0x5c: slot_x < 0x15 screen (screen save: column 0x10); slot_x >= 0x17b screen (column 0x180); mouse_y < 0x14 screen (row 0x10); mouse_y >= 0x5c screen (row 0x5c); none screen (screen save: slot 1)
 *   if#3    slot_x % 0x25 > 0x19 (between two buttons): taken screen (screen save: column 0x2f); not taken screen (screen save: column 0x20)
 *   if#4    save_edit_slot_name(..): taken screen (screen save: Enter); not taken screen (screen save cancelled: Esc, 0)
 *   if#5    save_write(slot_number) == 0: taken screen (screen save); not taken screen (screen save write fails: 1)
 *   if#6    res_dir_change(SAVEnn) == 0: taken screen (screen save: SAVE01 made, emptied, filled); not taken screen (screen save SAVE01 file: 1)
 *   if#7    res_dir_change(".."): not taken screen (screen save); unreached: taken - ".." of an existing directory always works (sys_fatal)
 *   loop#4  for strip < 10: body and exit at the bound screen (screen save: the ten strips freed)
 *   mutate-branches: 13 of 13 killed (CONFIG=reference)
 *   cases added: screen (screen save .. screen save right) (4.V1)
 */
/* branch-review: save_screen_load CODE2 (4.V1)
 *   source: src/game/save/save.c at phase3; case ids of tests/expected/code2/svgame3.txt (every line of the screen cases starts "screen")
 *   loop#1  while (1): left by the break screen (screen load no work dir), the return of the read screen (screen load) and the return 2 screen (screen load copy fails: after sys_fatal the loop goes on to the right button); repeated by the continues screen (screen load: the clicks outside)
 *   loop#2  while (mouse_poll_buttons()): body screen (screen load copy fails: the second round); exit screen (screen load)
 *   loop#3  while (!mouse_poll_buttons()): body screen (screen load copy fails); exit screen (screen load)
 *   if#1    g_mouse_buttons & 2: taken screen (screen load copy fails: 2); not taken screen (screen load)
 *   if#2    slot_x < 0x15 || slot_x >= 0x17b || mouse_y < 0x14 || mouse_y >= 0x5c: slot_x < 0x15 screen (screen load: column 0x10); slot_x >= 0x17b screen (column 0x180); mouse_y < 0x14 screen (row 0x10); mouse_y >= 0x5c screen (row 0x5c); none screen (screen load: slot 1)
 *   if#3    slot_x % 0x25 > 0x19: taken screen (screen load: column 0x2f); not taken screen (screen load: column 0x20)
 *   if#4    res_dir_change(g_dir_work) != 0: taken screen (screen load no work dir: 1); not taken screen (screen load)
 *   if#5    res_dir_change(".."): not taken screen (screen load); unreached: taken - ".." of an existing directory always works (sys_fatal)
 *   if#6    result != 1: taken screen (screen load: the game read); not taken screen (screen load copy fails: sys_fatal logged)
 *   loop#4  for strip < 10 (after the read): body and exit at the bound screen (screen load)
 *   loop#5  for strip < 10 (after the break): body and exit at the bound screen (screen load no work dir)
 *   mutate-branches: 13 of 13 killed (CONFIG=reference)
 *   cases added: screen (screen load .. screen load copy fails) (4.V1)
 */
/* covers: save_delete_dir_files save_copy_dir save_quick_save save_quick_load save_screen_save save_screen_load */
extern void save_delete_dir_files(void), save_quick_save(void), save_quick_load(void);
extern int save_screen_save(void), save_screen_load(void);
extern unsigned char g_mouse_col[2], g_mouse[2], g_mouse_buttons[2]; extern char g_save_slot_names[551]; extern int g_res_base_hud;
extern int (*fk_fn_mouse_poll_buttons)(int, int, int, int, int, int), (*fk_fn_pf_key_get)(int, int, int, int, int, int);
extern int save_copy_dir(char *src, char *dst);
extern char g_dir_work[], g_save_dir_template[], g_fcb_wildcard[48]; extern P32T(char) g_quick_restore_failed; extern P32T(char) g_quick_save_failed; extern P32T(char) g_quick_save_no_space; extern P32T(char) g_dos_dir_error; extern P32T(char) g_restore_no_space;
extern char fk_lg[]; extern int fk_len, fk_calls; extern unsigned long fk_crc; extern void fk_reset(void);
extern int (*fk_fn_pf_file_size)(int, int, int, int, int, int), (*fk_fn_pf_file_open_read)(int, int, int, int, int, int), (*fk_fn_pf_file_open_rw)(int, int, int, int, int, int),
           (*fk_fn_pf_file_create)(int, int, int, int, int, int), (*fk_fn_pf_file_close)(int, int, int, int, int, int), (*fk_fn_pf_file_read)(int, int, int, int, int, int),
           (*fk_fn_pf_file_write)(int, int, int, int, int, int), (*fk_fn_pf_file_delete)(int, int, int, int, int, int), (*fk_fn_mem_alloc)(int, int, int, int, int, int),
           (*fk_fn_mem_free)(int, int, int, int, int, int), (*fk_fn_hud_msg_post)(int, int, int, int, int, int), (*fk_fn_ui_msgbox)(int, int, int, int, int, int),
           (*fk_fn_sys_fatal)(int, int, int, int, int, int);
extern unsigned char g_level_save_inhibit; extern int g_level;

static char msgs[400]; static char failname[40]; static int shortwrite, nfree, nalloc, in_load;
static void say(const char *s) { if (strlen(msgs) + strlen(s) + 2 < sizeof msgs) { if (msgs[0]) strcat(msgs, "|"); strcat(msgs, s); } }
static int h_size(int name, int b, int c, int d, int e, int f) { struct find_t ft; return _dos_findfirst((char *)name, 0, &ft) ? -1 : (int)ft.size; }
static int h_open_read(int name, int b, int c, int d, int e, int f) { if (in_load && !strcmp((char *)name, "WORK\\SAVE.DAT")) { say("save_read: SAVE.DAT not opened by the test"); return -1; } if (failname[0] && strstr((char *)name, failname)) return -1; return open((char *)name, O_RDONLY | O_BINARY); }
static int h_open_rw(int name, int b, int c, int d, int e, int f) { if (failname[0] && strstr((char *)name, failname) && !strchr(failname, 'R')) return -1; return open((char *)name, O_RDWR | O_BINARY); }
static int h_create(int name, int b, int c, int d, int e, int f) { return creat((char *)name, S_IREAD | S_IWRITE); }
static int h_close(int fd, int b, int c, int d, int e, int f) { if (fd >= 0) close(fd); return 0; }
static int h_read(int buf, int n, int fd, int d, int e, int f) { return read(fd, (void *)buf, (unsigned)n); }
static int h_write(int buf, int n, int fd, int d, int e, int f) { int w = write(fd, (void *)buf, (unsigned)(shortwrite ? n - 1 : n)); return w; }
static int h_delete(int name, int b, int c, int d, int e, int f) { remove((char *)name); return 0; }
static int h_alloc(int n, int b, int c, int d, int e, int f) { nalloc++; return (int)malloc((unsigned)n + 8); }
static int h_free(int p, int b, int c, int d, int e, int f) { nfree++; if (p) free((void *)p); return 0; }
static int h_msg(int p, int b, int c, int d, int e, int f) { say((char *)p); return 0; }
/* the screens (lane 4.V1): the mouse script {result, column, row, buttons} (past its end: released / the right button in turn), the key (Enter or Esc) */
static int mscript[12][4], mpos, mn, mflip, key = 0x0d;
static int h_poll(int a, int b, int c, int d, int e, int f)
{
    if (mpos >= mn) { if (mflip ^= 1) { *(short *)g_mouse_buttons = 2; return 1; } return 0; }
    *(short *)g_mouse = (short)mscript[mpos][1]; *(short *)g_mouse_col = (short)mscript[mpos][2]; *(short *)g_mouse_buttons = (short)mscript[mpos][3];
    return mscript[mpos++][0];
}
static int h_key(int a, int b, int c, int d, int e, int f) { return key; }
static void mk(const char *path, int n, int seed)
{
    FILE *f = fopen(path, "wb"); int i; if (!f) return; for (i = 0; i < n; i++) fputc((seed + i * 7) & 0xff, f); fclose(f);
}
static void rmdirfiles(const char *dir)
{
    struct find_t ft; char p[64]; int r = _dos_findfirst("*.*", 0, &ft); (void)dir; (void)p;
    while (!r) { remove(ft.name); r = _dos_findnext(&ft); }
}
static void clean(const char *dir)
{
    char old[100]; getcwd(old, sizeof old);
    if (chdir(dir) == 0) { rmdirfiles(dir); chdir(old); } else mkdir(dir);
}
static void list(const char *dir, char *out)
{
    struct find_t ft; char path[64]; int r; unsigned char buf[300];
    sprintf(path, "%s\\*.*", dir); out[0] = 0; r = _dos_findfirst(path, _A_NORMAL, &ft);
    if (r) { strcat(out, " (none)"); return; }
    while (!r) {
        FILE *f; unsigned long crc = 0; int n = 0; sprintf(path, "%s\\%s", dir, ft.name);
        f = fopen(path, "rb"); if (f) { n = (int)fread(buf, 1, sizeof buf, f); crc = t_crc(0, buf, (unsigned)n); fclose(f); }
        sprintf(out + strlen(out), " %s:%d:%08lx", ft.name, (int)ft.size, crc); r = _dos_findnext(&ft);
    }
}
static void show(const char *tag, const char *d1, const char *d2)
{
    char a[400], b[400]; list(d1, a); list(d2, b);
    if (fk_len < 700) t_line("%s calls=%d log:%s | msgs:%s | %s:%s | %s:%s | alloc=%d free=%d template=[%s] fcb0=%d", tag, fk_calls, fk_lg, msgs, d1, a, d2, b, nalloc, nfree, g_save_dir_template, g_fcb_wildcard[0]);
    else t_line("%s calls=%d crc=%08lx head:%.260s tail:%.160s | msgs:%s | %s:%s | %s:%s | alloc=%d free=%d template=[%s] fcb0=%d", tag, fk_calls, fk_crc, fk_lg, fk_lg + fk_len - 160, msgs, d1, a, d2, b, nalloc, nfree, g_save_dir_template, g_fcb_wildcard[0]);
    msgs[0] = 0; nalloc = nfree = 0; failname[0] = 0; shortwrite = 0; fk_reset();
}

int main(void)
{
    int r; char cwd[100];
    t_stub_counting = 1;
    fk_fn_pf_file_size = h_size; fk_fn_pf_file_open_read = h_open_read; fk_fn_pf_file_open_rw = h_open_rw; fk_fn_pf_file_create = h_create; fk_fn_pf_file_close = h_close; fk_fn_pf_file_read = h_read;
    fk_fn_pf_file_write = h_write; fk_fn_pf_file_delete = h_delete; fk_fn_mem_alloc = h_alloc; fk_fn_mem_free = h_free; fk_fn_hud_msg_post = h_msg; fk_fn_sys_fatal = h_msg;
    P32_SET(g_quick_restore_failed, "restore failed"); P32_SET(g_quick_save_failed, "save failed"); P32_SET(g_quick_save_no_space, "no space for save"); P32_SET(g_dos_dir_error, "dir error"); P32_SET(g_restore_no_space, "no space for restore");
    strcpy(g_dir_work, "WORK"); strcpy(g_save_dir_template, "SAVE00\\SAVE.DAT");
    getcwd(cwd, sizeof cwd);
    clean("TDIR"); clean("TSRC"); clean("TDST"); clean("WORK"); clean("SAVE00");
    fk_reset(); msgs[0] = 0;

    /* ---- the FCB delete */
    mk("TDIR\\A.DAT", 10, 1); mk("TDIR\\B.DAT", 300, 2); mk("TDIR\\C.TXT", 0, 3); show("before delete", "TDIR", "TDST"); chdir("TDIR"); save_delete_dir_files(); chdir("..");
    show("delete", "TDIR", "TDST"); chdir("TDIR"); save_delete_dir_files(); chdir(".."); show("delete empty", "TDIR", "TDST");
    t_line("wildcard: [%.12s] first byte %d", g_fcb_wildcard + 1, g_fcb_wildcard[0]);
    /* ---- the copy */
    r = save_copy_dir("TSRC", "TDST"); t_line("copy empty ret=%d", r); show("copy empty", "TSRC", "TDST");
    mk("TSRC\\ONE.DAT", 40, 5); mk("TSRC\\TWO.TXT", 300, 9);
    r = save_copy_dir("TSRC", "TDST"); t_line("copy two ret=%d", r); show("copy two", "TSRC", "TDST");
    mk("TSRC\\ONE.DAT", 41, 6); mk("TDST\\KEEP.ME", 5, 1);
    r = save_copy_dir("TSRC", "TDST"); t_line("copy over ret=%d", r); show("copy over", "TSRC", "TDST");
    clean("TDST"); strcpy(failname, "TWO"); r = save_copy_dir("TSRC", "TDST"); t_line("copy, source cannot be opened ret=%d", r); show("copy src fail", "TSRC", "TDST");
    clean("TDST"); strcpy(failname, "TDST\\TWO"); r = save_copy_dir("TSRC", "TDST"); t_line("copy, destination cannot be opened ret=%d", r); show("copy dst fail", "TSRC", "TDST");
    clean("TDST"); shortwrite = 1; r = save_copy_dir("TSRC", "TDST"); t_line("copy, short write ret=%d", r); show("copy short write", "TSRC", "TDST");
    clean("TDST");
    /* ---- quick save */
    clean("WORK"); mk("WORK\\SAVE.DAT", 20, 3); mk("WORK\\LEV001.DAT", 64, 4); g_level = 1; g_level_save_inhibit = 7;
    strcpy(failname, "WORK\\SAVE.DAT"); strcat(failname, "R"); failname[strlen(failname) - 1] = 0;
    fk_fn_pf_file_open_rw = h_close; /* placeholder, replaced below */
    fk_fn_pf_file_open_rw = h_open_rw;
    {   /* save_write fails: the file cannot be opened for writing */
        strcpy(failname, "SAVE.DAT"); save_quick_save(); t_line("inhibit after=%d", g_level_save_inhibit); show("quick save: write fails", "WORK", "SAVE00");
    }
    clean("SAVE00"); mk("SAVE00\\OLD.DAT", 12, 8);
    save_quick_save(); t_line("inhibit after=%d", g_level_save_inhibit); show("quick save", "WORK", "SAVE00");
    {   /* SAVE00 is a file: mkdir and chdir fail */
        FILE *f; chdir("SAVE00"); rmdirfiles("."); chdir(".."); rmdir("SAVE00"); f = fopen("SAVE00", "wb"); if (f) fclose(f);
        strcpy(g_save_dir_template, "SAVE00\\SAVE.DAT"); save_quick_save(); show("quick save: SAVE00 is a file", "WORK", "WORK");
        remove("SAVE00"); mkdir("SAVE00");
    }
    strcpy(g_save_dir_template, "SAVE00\\SAVE.DAT"); strcpy(failname, "LEV001"); save_quick_save(); show("quick save: copy fails", "WORK", "SAVE00");
    /* ---- quick load */
    strcpy(g_save_dir_template, "SAVE00\\SAVE.DAT"); clean("WORK"); clean("SAVE00");
    mk("SAVE00\\SAVE.DAT", 30, 11); mk("SAVE00\\LEV002.DAT", 70, 12); mk("WORK\\SAVE.DAT", 3, 1); mk("WORK\\LEV009.DAT", 4, 2);
    {   /* no SAVE00 */
        chdir("SAVE00"); rmdirfiles("."); chdir(".."); rmdir("SAVE00"); in_load = 1; save_quick_load(); in_load = 0; show("quick load: no SAVE00", "WORK", "TDST"); mkdir("SAVE00"); mk("SAVE00\\SAVE.DAT", 30, 11); mk("SAVE00\\LEV002.DAT", 70, 12);
    }
    strcpy(g_save_dir_template, "SAVE00\\SAVE.DAT");
    {   /* no WORK */
        chdir("WORK"); rmdirfiles("."); chdir(".."); rmdir("WORK"); in_load = 1; save_quick_load(); in_load = 0; show("quick load: no work dir", "SAVE00", "TDST"); mkdir("WORK"); mk("WORK\\SAVE.DAT", 3, 1); mk("WORK\\LEV009.DAT", 4, 2);
    }
    strcpy(g_save_dir_template, "SAVE00\\SAVE.DAT");
    in_load = 1; save_quick_load(); in_load = 0; show("quick load", "SAVE00", "WORK");
    strcpy(g_save_dir_template, "SAVE00\\SAVE.DAT"); strcpy(failname, "LEV002"); in_load = 1; save_quick_load(); in_load = 0; show("quick load: copy fails", "SAVE00", "WORK");
    /* ---- the save and load screens as far as the directories (lane 4.V1): the clicks outside the ten buttons, slot 1 clicked and its
       name kept (Enter), then the directories; t_save1 covers the screens up to there */
    {
        static const int cl[][4] = { { 0, 0, 0, 0 }, { 1, 0x10, 0x20, 1 }, { 0, 0, 0, 0 }, { 1, 0x180, 0x20, 1 }, { 0, 0, 0, 0 }, { 1, 0x20, 0x10, 1 },
                                     { 0, 0, 0, 0 }, { 1, 0x20, 0x5c, 1 }, { 0, 0, 0, 0 }, { 1, 0x2f, 0x20, 1 }, { 0, 0, 0, 0 }, { 1, 0x20, 0x20, 1 } };
        static const int one[][4] = { { 0, 0, 0, 0 }, { 1, 0x20, 0x20, 1 } };     /* release, a click on slot 1 */
        fk_fn_mouse_poll_buttons = h_poll; fk_fn_pf_key_get = h_key; g_res_base_hud = 1000;
        strcpy(g_save_slot_names + 50, "SLOT ONE");
        clean("WORK"); mk("WORK\\SAVE.DAT", 20, 3); mk("WORK\\LEV001.DAT", 64, 4); clean("SAVE01"); mk("SAVE01\\OLD.DAT", 12, 8);
        memcpy(mscript, cl, sizeof cl); mpos = 0; mn = 12; mflip = 0;
        strcpy(g_save_dir_template, "SAVE00\\SAVE.DAT"); r = save_screen_save(); t_line("screen save ret=%d mouse %d of %d", r, mpos, mn); show("screen save", "WORK", "SAVE01");
        memcpy(mscript, one, sizeof one);
        chdir("SAVE01"); rmdirfiles("."); chdir(".."); rmdir("SAVE01");
        {   FILE *f = fopen("SAVE01", "wb"); if (f) fclose(f); }
        mpos = 0; mn = 2; strcpy(g_save_dir_template, "SAVE00\\SAVE.DAT"); r = save_screen_save(); t_line("screen save, SAVE01 is a file ret=%d", r); show("screen save SAVE01 file", "WORK", "WORK");
        remove("SAVE01"); mkdir("SAVE01");
        mpos = 0; mn = 2; strcpy(failname, "SAVE.DAT"); strcpy(g_save_dir_template, "SAVE00\\SAVE.DAT"); r = save_screen_save(); t_line("screen save, write fails ret=%d", r); show("screen save write fails", "WORK", "SAVE01");
        mpos = 0; mn = 2; key = 0x1b; strcpy(g_save_dir_template, "SAVE00\\SAVE.DAT"); r = save_screen_save(); key = 0x0d; t_line("screen save, name cancelled ret=%d", r); show("screen save cancelled", "WORK", "SAVE01");
        mpos = 0; mn = 0; mflip = 0; strcpy(g_save_dir_template, "SAVE00\\SAVE.DAT"); r = save_screen_save(); t_line("screen save, right button ret=%d", r); show("screen save right", "WORK", "SAVE01");
        clean("SAVE01"); mk("SAVE01\\SAVE.DAT", 30, 11); mk("SAVE01\\LEV002.DAT", 70, 12); clean("WORK"); mk("WORK\\LEV009.DAT", 4, 2);
        memcpy(mscript, cl, sizeof cl); mpos = 0; mn = 12;
        strcpy(g_save_dir_template, "SAVE00\\SAVE.DAT"); in_load = 1; r = save_screen_load(); in_load = 0; t_line("screen load ret=%d mouse %d of %d", r, mpos, mn); show("screen load", "SAVE01", "WORK");
        memcpy(mscript, one, sizeof one);
        chdir("WORK"); rmdirfiles("."); chdir(".."); rmdir("WORK");
        mpos = 0; mn = 2; strcpy(g_save_dir_template, "SAVE00\\SAVE.DAT"); in_load = 1; r = save_screen_load(); in_load = 0; t_line("screen load, no work dir ret=%d", r); show("screen load no work dir", "SAVE01", "TDST");
        mkdir("WORK");
        mpos = 0; mn = 2; mflip = 0; strcpy(failname, "LEV002"); strcpy(g_save_dir_template, "SAVE00\\SAVE.DAT"); in_load = 1; r = save_screen_load(); in_load = 0; t_line("screen load, copy fails ret=%d", r); show("screen load copy fails", "SAVE01", "WORK");
    }
    chdir(cwd);
    t_stub_report();
    return t_done();
}
