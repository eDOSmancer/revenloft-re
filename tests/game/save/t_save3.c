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
/* covers: save_delete_dir_files save_copy_dir save_quick_save save_quick_load */
extern void save_delete_dir_files(void), save_quick_save(void), save_quick_load(void);
extern int save_copy_dir(char *src, char *dst);
extern char g_dir_work[], g_save_dir_template[], g_fcb_wildcard[48], *g_quick_restore_failed, *g_quick_save_failed, *g_quick_save_no_space, *g_dos_dir_error, *g_restore_no_space;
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
    g_quick_restore_failed = "restore failed"; g_quick_save_failed = "save failed"; g_quick_save_no_space = "no space for save"; g_dos_dir_error = "dir error"; g_restore_no_space = "no space for restore";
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
    chdir(cwd);
    t_stub_report();
    return t_done();
}
