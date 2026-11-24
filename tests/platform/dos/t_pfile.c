/* TWIN TEST: the DOS file wrappers of m411e0 (CODE.1: m161c0), unmodified objects, run against REAL files: the test creates, writes,
   reads, seeks, searches and deletes files in its own run directory (D:\PFILE under DOSBox-X) and in a sub directory it makes; nothing
   is faked (the C library's DOS calls run for real).  Observed: return values, file contents (CRC / bytes), sizes, found names (sorted:
   the host decides the directory order), the current directory and drive.  Pairs of twins.csv verified by reading both texts: all 22
   are the same wrappers (CODE.1 declares pf_file_exists / pf_find_first with an int address and pf_file_seek with an int result, pf_drive_count
   / pf_dir_make / pf_file_delete / pf_file_close as void: the result register is read here anyway, it holds the callee's value in both).
   Twin differences in the data: the find buffer and the saved directory are g_find_record / g_cwd (CODE.1, in the module) and
   g_dos_find_buf / g_cwd_saved (CODE.2, stubbed); only the directory string is read (name per program below).
   The drives differ between the programs (CODE.1's session also mounts E:), so drive letters beyond D: are not driven; pf_chdir's drive
   test is driven with letters whose outcome is the same in both sessions.
   Arms (by case):
     pf_file_exists        access ok (1) / missing (0) / access mode write on a read-only file (0)                      [exists]
     pf_find_first         match (name) / no match (0); attribute mask 0 (files only) vs 0x10 (directories included)      [find]
     pf_find_next          next match / end of the list (0)                                                               [find]
     pf_find_attr          attribute byte of a file (0x20) and of a directory (0x10)                                      [find]
     pf_file_size          size from the find record / missing (-1) / a directory (not found with mask 0: -1)             [size]
     pf_file_open_read     existing (handle) / missing (-1); the handle cannot write (write -> -1)                        [open]
     pf_file_open_rw       existing (handle, writes work) / missing (-1)                                                  [open]
     pf_file_create        new / existing file truncated to 0 bytes                                                       [create]
     pf_file_close         the handle is dead afterwards (read -> -1)                                                     [close]
     pf_file_read / write  full, short at the end (0 at EOF), zero length, on a closed handle (-1)                        [rw]
     pf_file_seek          from start / current / end, past the end, result = new position                                [seek]
     pf_file_seek_entry    entry 0 .. 2 of an offset table (the dword at 4 + 4 * index, then seek to it)                  [entry]
     pf_file_delete        removes (exists 0) / missing file (nothing happens)                                            [delete]
     pf_drive_get / set    current drive (A: = 1), set it again (returns the drive count)                                 [drive]
     pf_drive_count        returns the drive count (CODE.1: void, the register holds it)                                  [drive]
     pf_cwd_save           stores the current directory (the string is compared)                                          [cwd]
     pf_dir_make           new directory (0) / existing one (-1)                                                          [dir]
     pf_chdir              no drive part: dot (0) / missing directory (-1) / sub directory and back; with a drive part:
                           drive selected and directory ok (0) / drive not selectable (-1) / drive selected, chdir fails
                           (-1, the first drive is selected again)                                                        [chdir]
   Not reached: none of the arms of the module (every function is a straight wrapper or has the arms above); pf_dos_print, pf_boot_ticks
   are covered by test mlib1.
   covers: pf_file_exists pf_find_first pf_find_next pf_file_size pf_file_open_read pf_file_open_rw pf_file_create pf_file_close pf_file_read pf_file_write pf_file_seek pf_file_seek_entry pf_file_delete pf_drive_set pf_drive_get pf_drive_count pf_cwd_save pf_chdir pf_dir_make pf_find_attr */
/* branch-review: pf_chdir CODE2 (4.D)
 *   source: src/platform/dos/file.c at phase3; case ids of tests/expected/code2/pfile.txt
 *   if#1    path[1] == ':': taken chdir (E:. e:SUB E:NOSUCH D:. D:NOSUCH Z:. A:.); not taken chdir (. NOSUCH SUB ..)
 *   if#2    now_drive != new_drive: taken chdir (Z:. and A:.: drive not selectable, -1); not taken chdir (E:. D:.)
 *   if#3    result == -1: taken chdir (NOSUCH, E:NOSUCH and D:NOSUCH: the start drive selected again); not taken chdir (. SUB ..)
 *   mutate-branches: 3 of 3 killed (CONFIG=reference)
 *   device: none - DOS services through the C library (_dos_getdrive / _dos_setdrive / chdir), the same calls in the
 *           same order before and after; only the copy of the start drive into a second variable goes
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dos.h>
#include <direct.h>
#include "t.h"

extern int pf_file_exists(const char *path, unsigned short mode);
extern char *pf_find_first(char *path, unsigned short attr), *pf_find_next(void);
extern char pf_find_attr(void);
extern long pf_file_size(const char *path);
extern int pf_file_open_read(const char *name), pf_file_open_rw(const char *name), pf_file_create(const char *name);
extern void pf_file_close(int fd);
extern int pf_file_read(void *buf, unsigned len, int fd), pf_file_write(const void *buf, unsigned len, int fd);
extern long pf_file_seek(long offset, int whence, int fd);
extern void pf_file_seek_entry(int entry_index, int fd);
extern void pf_file_delete(const char *name);
extern int pf_drive_set(int drive), pf_drive_get(void), pf_drive_count(void), pf_dir_make(char *path), pf_chdir(signed char *path);
extern void pf_cwd_save(void);
#ifdef TEST_CODE1
extern char B0003892f_eu[];
#define SAVED B0003892f_eu
#else
extern char g_cwd_saved[];
#define SAVED g_cwd_saved
#endif

static unsigned char buf[64];

static void fill(unsigned char *p, int n, int seed) { int k; for (k = 0; k < n; k++) p[k] = (unsigned char)(0x30 + (seed + k * 7) % 70); }   /* printable: no CR, LF or Ctrl-Z (text mode translates those) */
static void show(const char *what, const void *p, int n) { t_line("%s n=%d crc=%08lx", what, n, t_crc(0, p, n < 0 ? 0 : n)); }
static void cleanup(void)
{
    static const char *const names[] = { "T1.DAT", "T2.DAT", "TAB.DAT", "SUB\\IN.DAT", "A1.TST", "A2.TST", "B1.TST" };
    unsigned k;
    for (k = 0; k < sizeof names / sizeof names[0]; k++) { _dos_setfileattr(names[k], _A_NORMAL); remove(names[k]); }
    rmdir("SUB"); rmdir("DIR.TST");
}
static int cmp_str(const void *a, const void *b) { return strcmp(*(char *const *)a, *(char *const *)b); }

int main(void)
{
    int h, h2, r, k, n, drive, dcount, count; long l; char rec[8][16]; char *names[8]; char *p; unsigned char in[64], out[64];
    t_stub_counting = 1;
    cleanup();
    fill(out, 40, 3);

    /* [exists] / [open] on missing files */
    t_line("exists missing mode0=%d mode2=%d", pf_file_exists("NOFILE.DAT", 0), pf_file_exists("NOFILE.DAT", 2));
    t_line("open_read missing=%d open_rw missing=%d", pf_file_open_read("NOFILE.DAT"), pf_file_open_rw("NOFILE.DAT"));
    t_line("size missing=%ld", pf_file_size("NOFILE.DAT"));
    t_line("find missing=%s", pf_find_first("NOFILE.*", 0) ? "found" : "null");

    /* [create] [rw] [seek] [close] */
    h = pf_file_create("T1.DAT"); t_line("create T1.DAT -> handle %s", h >= 0 ? "ok" : "FAIL");
    t_line("write 40 -> %d", pf_file_write(out, 40, h));
    t_line("write 0 -> %d", pf_file_write(out, 0, h));
    t_line("seek cur 0 -> %ld", pf_file_seek(0, 1, h));
    t_line("seek start 0 -> %ld", pf_file_seek(0, 0, h));
    memset(in, 0xee, sizeof in); n = pf_file_read(in, 64, h); t_line("read 64 of 40 -> %d", n); show("  data", in, 40); t_check("  bytes after the data untouched", in[40], 0xee);
    t_line("read at EOF -> %d", pf_file_read(in, 8, h));
    t_line("seek end 0 -> %ld", pf_file_seek(0, 2, h));
    t_line("seek cur -4 -> %ld", pf_file_seek(-4, 1, h));
    memset(in, 0, sizeof in); t_line("read 8 -> %d", pf_file_read(in, 8, h)); show("  tail", in, 4);
    t_line("seek start 10 -> %ld", pf_file_seek(10, 0, h));
    memset(in, 0, sizeof in); t_line("read 5 -> %d", pf_file_read(in, 5, h)); show("  mid", in, 5);
    t_line("seek past the end 100 -> %ld", pf_file_seek(100, 0, h));
    t_line("write 3 past the end -> %d", pf_file_write(out, 3, h));
    t_line("seek end 0 -> %ld", pf_file_seek(0, 2, h));
    pf_file_close(h);
    t_line("read closed handle -> %d", pf_file_read(in, 4, h));
    t_line("write closed handle -> %d", pf_file_write(out, 4, h));
    t_line("seek closed handle -> %ld", pf_file_seek(0, 0, h));
    t_line("size T1.DAT=%ld exists=%d mode0=%d mode2=%d mode4=%d", pf_file_size("T1.DAT"), pf_file_exists("T1.DAT", 0), pf_file_exists("T1.DAT", 0), pf_file_exists("T1.DAT", 2), pf_file_exists("T1.DAT", 4));

    /* [open] read only handle; read-write handle; the gap written by the seek past the end reads as zeros */
    h = pf_file_open_read("T1.DAT"); t_line("open_read T1.DAT -> %s", h >= 0 ? "ok" : "FAIL");
    t_line("write on a read handle -> %d", pf_file_write(out, 4, h));
    memset(in, 0xee, sizeof in); t_line("read 100 -> %d", pf_file_read(in, 64, h)); show("  all", in, 64);
    l = pf_file_seek(50, 0, h); n = pf_file_read(in, 4, h); t_line("seek 50 -> %ld read 4 -> %d", l, n); show("  gap", in, 4);
    pf_file_close(h);
    h = pf_file_open_rw("T1.DAT"); t_line("open_rw T1.DAT -> %s", h >= 0 ? "ok" : "FAIL");
    l = pf_file_seek(5, 0, h); n = pf_file_write("WXYZ", 4, h); t_line("seek 5 -> %ld write 4 -> %d", l, n);
    l = pf_file_seek(0, 0, h); n = pf_file_read(in, 12, h); t_line("seek 0 -> %ld read 12 -> %d", l, n); show("  after patch", in, 12);
    pf_file_close(h);
    t_line("size after patch=%ld", pf_file_size("T1.DAT"));

    /* a read-only file: exists with write access fails, open_rw fails */
    _dos_setfileattr("T1.DAT", _A_RDONLY);
    t_line("read-only: mode0=%d mode2=%d mode4=%d open_rw=%d", pf_file_exists("T1.DAT", 0), pf_file_exists("T1.DAT", 2), pf_file_exists("T1.DAT", 4), pf_file_open_rw("T1.DAT"));
    _dos_setfileattr("T1.DAT", _A_NORMAL);

    /* create on an existing file truncates it */
    h = pf_file_create("T1.DAT"); t_line("create again: size=%ld", pf_file_size("T1.DAT")); pf_file_close(h);

    /* the create handle is in TEXT mode (creat without O_BINARY), the open handles are binary: a LF is written as CR LF, and read back as LF by the same handle (original quirk) */
    h = pf_file_create("T2.DAT"); n = pf_file_write("A\nB", 3, h); t_line("text mode: write 3 bytes with a LF through the create handle -> %d", n);
    l = pf_file_seek(0, 0, h); memset(in, 0, 8); n = pf_file_read(in, 8, h); t_line("  same handle reads back %d bytes: %02x %02x %02x (seek %ld)", n, in[0], in[1], in[2], l);
    pf_file_close(h); t_line("  file size %ld", pf_file_size("T2.DAT"));
    h = pf_file_open_read("T2.DAT"); memset(in, 0, 8); n = pf_file_read(in, 8, h); t_line("  binary handle reads %d bytes: %02x %02x %02x %02x", n, in[0], in[1], in[2], in[3]); pf_file_close(h);
    pf_file_delete("T2.DAT");

    /* [entry]: offset table: dword count, three dword offsets at 4, 8, 12, entry data at 20, 24, 30 */
    {
        unsigned long tab[5]; static const unsigned char d[16] = "ABCDEFGHIJKLMNO";
        unsigned char file[48]; memset(file, '.', sizeof file);
        tab[0] = 3; tab[1] = 20; tab[2] = 24; tab[3] = 30; tab[4] = 0; memcpy(file, tab, 20);
        memcpy(file + 20, d, 4); memcpy(file + 24, d + 4, 6); memcpy(file + 30, d + 10, 5);
        h = pf_file_create("TAB.DAT"); t_line("table written %d", pf_file_write(file, 48, h)); pf_file_close(h);
        h = pf_file_open_read("TAB.DAT");
        for (k = 0; k < 3; k++) { memset(in, 0, sizeof in); pf_file_seek_entry(k, h); n = pf_file_read(in, 4, h); in[n > 0 ? n : 0] = 0; t_line("entry %d: read %d '%s'", k, n, in); }
        pf_file_seek_entry(1, h); t_line("position after entry 1 + 2 bytes: %ld", pf_file_seek(2, 1, h) - 24);
        pf_file_close(h);
    }

    /* [find] */
    h = pf_file_create("A1.TST"); pf_file_write(out, 5, h); pf_file_close(h);
    h = pf_file_create("A2.TST"); pf_file_write(out, 7, h); pf_file_close(h);
    h = pf_file_create("B1.TST"); pf_file_close(h);
    t_line("mkdir DIR.TST -> %d", pf_dir_make("DIR.TST"));
    t_line("mkdir DIR.TST again -> %d", pf_dir_make("DIR.TST"));
    for (n = 0; n < 2; n++) {
        static const unsigned masks[2] = { 0, 0x10 }; count = 0; memset(rec, 0, sizeof rec);
        p = pf_find_first("*.TST", masks[n]);
        while (p && count < 8) { strncpy(rec[count], p, 15); names[count] = rec[count]; count++; if (n == 1 && !strcmp(p, "DIR.TST")) t_line("  attr of DIR.TST = %02x", (unsigned char)pf_find_attr()); if (n == 0) t_line("  attr of file = %02x", (unsigned char)pf_find_attr()); p = pf_find_next(); }
        qsort(names, count, sizeof names[0], cmp_str);
        t_line("find *.TST mask %02x: %d found:", masks[n], count); for (k = 0; k < count; k++) t_line("  %s", names[k]);
        t_line("  next after the end -> %s", pf_find_next() ? "found" : "null");
    }
    t_line("find A1.* -> %s", (p = pf_find_first("A1.*", 0)) ? p : "null");
    t_line("find A1.* then next -> %s", pf_find_next() ? "found" : "null");
    t_line("size A1.TST=%ld A2.TST=%ld B1.TST=%ld DIR.TST=%ld", pf_file_size("A1.TST"), pf_file_size("A2.TST"), pf_file_size("B1.TST"), pf_file_size("DIR.TST"));
    t_line("exists DIR.TST=%d", pf_file_exists("DIR.TST", 0));

    /* [delete] */
    pf_file_delete("A1.TST"); pf_file_delete("A2.TST"); pf_file_delete("B1.TST"); pf_file_delete("NOFILE.DAT"); pf_file_delete("T1.DAT"); pf_file_delete("TAB.DAT");
    t_line("after delete: A1=%d A2=%d B1=%d T1=%d TAB=%d", pf_file_exists("A1.TST", 0), pf_file_exists("A2.TST", 0), pf_file_exists("B1.TST", 0), pf_file_exists("T1.DAT", 0), pf_file_exists("TAB.DAT", 0));
    rmdir("DIR.TST");

    /* [drive] */
    drive = pf_drive_get(); t_line("drive current=%d (D:)", drive);
    dcount = pf_drive_set(drive); t_line("drive_set(current) -> count %s, drive now %d", dcount >= drive ? "ok" : "BAD", pf_drive_get());
    t_line("drive_count -> %s", pf_drive_count() == dcount ? "same count" : "DIFFERENT");
    t_line("drive count seen=%d", dcount);

    /* [cwd] [dir] [chdir] */
    pf_cwd_save(); t_line("cwd saved = %s", SAVED);
    t_line("mkdir SUB -> %d", pf_dir_make("SUB")); t_line("mkdir SUB again -> %d", pf_dir_make("SUB"));
    t_line("chdir . -> %d", pf_chdir((signed char *)".")); pf_cwd_save(); t_line("  cwd = %s", SAVED);
    t_line("chdir NOSUCH -> %d", pf_chdir((signed char *)"NOSUCH")); t_line("  drive still %d", pf_drive_get());
    t_line("chdir SUB -> %d", pf_chdir((signed char *)"SUB")); pf_cwd_save(); t_line("  cwd = %s", SAVED);
    h = pf_file_create("IN.DAT"); t_line("  create IN.DAT in SUB -> %s", h >= 0 ? "ok" : "FAIL"); pf_file_close(h);
    t_line("  exists IN.DAT=%d", pf_file_exists("IN.DAT", 0));
    t_line("chdir .. -> %d", pf_chdir((signed char *)"..")); pf_cwd_save(); t_line("  cwd = %s", SAVED);
    t_line("  exists SUB\\IN.DAT=%d IN.DAT=%d", pf_file_exists("SUB\\IN.DAT", 0), pf_file_exists("IN.DAT", 0));
    pf_file_delete("SUB\\IN.DAT");
    /* a drive part: the letter is turned into 0 = A: but the drive functions count from 1 = A: (original behaviour), so the letter E selects D: (the run drive) */
    r = pf_chdir((signed char *)"E:."); k = pf_drive_get(); t_line("chdir E:. -> %d drive now %d", r, k); pf_drive_set(drive);
    r = pf_chdir((signed char *)"e:SUB"); k = pf_drive_get(); t_line("chdir e:SUB -> %d drive now %d", r, k); pf_cwd_save(); t_line("  cwd = %s", SAVED); pf_chdir((signed char *)".."); pf_drive_set(drive);
    r = pf_chdir((signed char *)"E:NOSUCH"); k = pf_drive_get(); t_line("chdir E:NOSUCH -> %d drive now %d (restored)", r, k); pf_drive_set(drive);
    r = pf_chdir((signed char *)"D:."); k = pf_drive_get(); t_line("chdir D:. (selects C:) -> %d drive now %d", r, k); pf_drive_set(drive);
    r = pf_chdir((signed char *)"D:NOSUCH"); k = pf_drive_get(); t_line("chdir D:NOSUCH (selects C:, chdir fails) -> %d drive now %d (restored)", r, k); pf_drive_set(drive);
    r = pf_chdir((signed char *)"Z:."); k = pf_drive_get(); t_line("chdir Z:. (drive not selectable) -> %d drive now %d", r, k); pf_drive_set(drive);
    r = pf_chdir((signed char *)"A:."); k = pf_drive_get(); t_line("chdir A:. -> %d drive now %d", r, k); pf_drive_set(drive);
    t_line("drive finally %d, cwd unchanged: %s", pf_drive_get(), (pf_cwd_save(), SAVED));
    cleanup();
    t_line("leftovers: SUB=%d T1=%d", pf_file_exists("SUB", 0), pf_file_exists("T1.DAT", 0));
    (void)h2;
    return t_done();
}
