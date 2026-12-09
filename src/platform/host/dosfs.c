/* @modular CODE1 CODE2 */
/* dosfs.c - the DOS file services of the host build (docs/REFACTOR.md 6.6, "Status: 5.C"): what the C library and DOS
   give the DOS backend's file layer (src/platform/dos/file.c, services.c) and the game's own calls, on a host file
   system.  Not a module of the DOS programs (no line of link/modular/<PROG>/order.txt); the host build
   (tools/port/hosttest.py) links it, and tools/port/compat.h renames the calls to the port_* functions below.
   The model:
   - drives: D: is the directory the program starts in (the integration runs' copy of the game directory, which the
     DOS runs mount as D: too), E: the directory named by the environment variable PORT_DRIVE_E (the CD's files);
     no other drive exists.  The current drive is D:, with a current directory per drive ("\" at the start); a change
     of the current directory of the current drive is also made in the process, so that a relative name means the
     same file to every caller (the test harness opens its files by relative names);
   - names: '\' separates, a drive letter selects the drive, case does not matter (each component is looked up case
     insensitively); a component that is created (a file, a directory) gets its name in upper case, as DOS stores it;
     trailing dots end a component as DOS ends it ("COLORS." is COLORS: the spell screens and the intro's cards load
     their palette by that name; lane 5.R);
   - the SDL3 program mounts the CD at INFO.DAT's letter (pf_dosfs_mount); when that is D:, the start directory
     becomes C: (lane 5.R);
   - drives C: (PORT_DRIVE_C: the DOS runs have the compiler's directory there) exists too;
   - open() takes the host's flag values plus O_BINARY / O_TEXT as tools/port/compat.h defines them; a handle opened
     without O_BINARY is a text handle, as every handle of creat() (Watcom's default mode, below);
   - _dos_findfirst / _dos_findnext: the directory's entries sorted by name (DOSBox-X lists a host directory sorted),
     matched by DOS wildcards (* and ? per 8.3 part), "." and ".." for a subdirectory when directories are asked for;
     the search state lives in the record's reserved bytes (an index into a table here); a new search with the same
     record, or a full table, ends an unfinished search (lane 5.R);
   - PORT_FILE_TRACE=FILE (lane 5.R): every call of this layer with its DOS name, the host path and the result;
   - handles: 3 and 4 are taken at the start, as DOS's stdaux / stdprn take them (the first file opened gets 5);
   - _dos_getdiskfree: DOSBox's defaults for a mounted directory (512 bytes per sector, 32 sectors per cluster, 32765
     clusters, 16000 free). */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include <errno.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <time.h>
#include <sys/stat.h>
#include "isofs.h"

#pragma pack(push, 1)
struct find_t { char reserved[21]; char attrib; unsigned short wr_time, wr_date; unsigned int size; char name[13]; };
#pragma pack(pop)
struct diskfree_t { unsigned total_clusters, avail_clusters, sectors_per_cluster, bytes_per_sector; };

#define NDRIVES 26
static char *root[NDRIVES];                 /* host directory of each drive (0: none) */
static char cwd[NDRIVES][260];              /* the drive's current directory, DOS form without the drive ("\", "\WORK") */
static int cur = 3;                         /* the current drive: D: */
static const struct pf_dosfs_drive_ops *dops[NDRIVES];   /* lane 6.B: a drive of another kind (a CD image, isofs.c) */
static void dos_dir_of(const char *rootdir, const char *host, char *out, size_t n)   /* the DOS form below rootdir */
{
    const char *r = host + strlen(rootdir); char *p;
    snprintf(out, n, "%s", *r ? r : "/");
    for (p = out; *p; p++) *p = *p == '/' ? '\\' : (char)toupper((unsigned char)*p);
}

/* DOS opens five standard handles (stdin, stdout, stderr, stdaux, stdprn): the first file a program opens gets 5.  The
   host has three; handles 3 and 4 are taken here (on /dev/null) so that the numbering is DOS's (the tests' fakes log
   the handles: svgame3) */
__attribute__((constructor)) static void dos_handles(void)
{
    int k, fd;
    for (k = 3; k <= 4; k++) if (fcntl(k, F_GETFD) < 0 && (fd = open("/dev/null", O_RDWR)) >= 0 && fd != k) { dup2(fd, k); close(fd); }
}

/* PORT_FILE_TRACE=FILE: every call of this layer with its DOS name, the host path and the result (lane 5.R) */
static FILE *trace_f; static int trace_done;
static void ftrace(const char *fmt, ...)
{
    va_list a;
    if (!trace_done) { trace_done = 1; if (getenv("PORT_FILE_TRACE")) trace_f = fopen(getenv("PORT_FILE_TRACE"), "w"); }
    if (!trace_f) return;
    va_start(a, fmt); vfprintf(trace_f, fmt, a); va_end(a); fputc('\n', trace_f); fflush(trace_f);
}
static void init(void)
{
    static int done; char buf[4096];
    if (done) return;
    done = 1;
    for (int k = 0; k < NDRIVES; k++) strcpy(cwd[k], "\\");
    if (getcwd(buf, sizeof buf)) root[3] = strdup(buf);
    if (getenv("PORT_DRIVE_D")) {           /* D: is a directory above the start directory (the unit tests: D:\NAME) */
        char *d = realpath(getenv("PORT_DRIVE_D"), 0);
        if (d && !strncmp(buf, d, strlen(d)) && (buf[strlen(d)] == '/' || !buf[strlen(d)])) { dos_dir_of(d, buf, cwd[3], sizeof cwd[3]); root[3] = d; }
    }
    if (getenv("PORT_DRIVE_C")) root[2] = strdup(getenv("PORT_DRIVE_C"));      /* the DOS runs' C: (another directory) */
    if (getenv("PORT_DRIVE_E")) root[4] = strdup(getenv("PORT_DRIVE_E"));
}

/* lane 5.F: the SDL3 program mounts the CD's directory at the drive letter the game's INFO.DAT names (drive 0 = A:).
   lane 5.R: when that letter is the game directory's own (an installation whose CD was D:, the letter this model gives
   the start directory), the game directory moves to C: (or the next free letter), as on the PC it was installed on:
   the game never names its own drive (only the CD's, from INFO.DAT), but a change of directory checks that the
   directory lies below its drive's root - with the CD's root at the current drive every chdir ("WORK" of the save
   slots' service, src/res/slotdir.c) failed and no saved game could be loaded. */
void pf_dosfs_mount(int drive, const char *dir)
{
    init();
    if (drive < 0 || drive >= NDRIVES || !dir) return;
    if (drive == cur && root[cur]) {
        int k;
        for (k = 2; k < NDRIVES && (k == drive || root[k]); k++) ;
        if (k < NDRIVES) { root[k] = root[cur]; strcpy(cwd[k], cwd[cur]); cur = k; }
    }
    root[drive] = strdup(dir);
    strcpy(cwd[drive], "\\");
    ftrace("mount %c: %s (current drive %c: %s)", 'A' + drive, dir, 'A' + cur, root[cur]);
}

/* lane 6.B: a drive whose files the ops give (src/platform/host/isofs.c: a CD image): mounted as pf_dosfs_mount mounts
   a directory, with root the host directory its paths lie below (the image's mirror); host_path resolves its names
   through ops->resolve, _dos_findfirst lists its directories through ops->list */
void pf_dosfs_mount_ops(int drive, const char *dir, const struct pf_dosfs_drive_ops *ops)
{
    pf_dosfs_mount(drive, dir);
    if (drive >= 0 && drive < NDRIVES) dops[drive] = ops;
}

/* the path of a DOS name p ('/'-separated, no drive) relative to the root of drive k: from the drive's current
   directory when p is relative, "." and ".." resolved (never above the root) */
static void drive_rel(int k, const char *p, char *out, size_t n)
{
    char tmp[1024], *t, *save = 0; size_t len;
    if (*p == '/') snprintf(tmp, sizeof tmp, "%s", p);
    else { char *q; snprintf(tmp, sizeof tmp, "%s/%s", cwd[k], p); for (q = tmp; *q; q++) if (*q == '\\') *q = '/'; }
    out[0] = 0;
    for (t = strtok_r(tmp, "/", &save); t; t = strtok_r(0, "/", &save)) {
        if (!strcmp(t, ".")) continue;
        if (!strcmp(t, "..")) { char *s_ = strrchr(out, '/'); if (s_) *s_ = 0; else out[0] = 0; continue; }
        len = strlen(out); snprintf(out + len, n - len, "/%s", t);
    }
}

/* the host name of an existing entry of directory dir matching name case-insensitively, or 0 */
static int match_entry(const char *dir, const char *name, char *out, size_t n)
{
    DIR *d; struct dirent *e; int found = 0;
    if (!(d = opendir(dir))) return 0;
    while ((e = readdir(d)) != 0)
        if (!strcasecmp(e->d_name, name)) { snprintf(out, n, "%s", e->d_name); found = 1; if (!strcmp(e->d_name, name)) break; }
    closedir(d);
    return found;
}

/* the host path of a DOS name; create: a missing last component is named in upper case.  Returns 0 when the drive
   does not exist. */
static char *host_path(const char *dos, char *out, size_t n, int create)
{
    char tmp[1024], *p, *save = 0, comp[260]; int drive = cur; size_t len;
    init();
    if (!dos) return 0;
    if (dos[0] == '/') {                    /* a host path (the data tests' game directory), maybe with DOS names behind */
        char *q, *sv = 0; struct stat st;
        snprintf(tmp, sizeof tmp, "%s", dos);
        for (q = tmp; *q; q++) if (*q == '\\') *q = '/';
        if (!stat(tmp, &st) || !create) { if (!stat(tmp, &st)) { snprintf(out, n, "%s", tmp); return out; } }
        out[0] = 0;
        for (char *t = strtok_r(tmp, "/", &sv); t; t = strtok_r(0, "/", &sv)) {
            len = strlen(out);
            if (!match_entry(len ? out : "/", t, comp, sizeof comp)) snprintf(comp, sizeof comp, "%s", t);
            snprintf(out + len, n - len, "/%s", comp);
        }
        return out;
    }
    snprintf(tmp, sizeof tmp, "%s", dos);
    for (p = tmp; *p; p++) if (*p == '\\') *p = '/';
    p = tmp;
    if (isalpha((unsigned char)p[0]) && p[1] == ':') { drive = toupper((unsigned char)p[0]) - 'A'; p += 2; }
    if (drive < 0 || drive >= NDRIVES || !root[drive]) return 0;
    if (dops[drive]) {                      /* lane 6.B: a drive of another kind (a CD image): its own names, read-only */
        char rel[1024];
        if (create) return 0;
        drive_rel(drive, p, rel, sizeof rel);
        dops[drive]->resolve(dops[drive]->ctx, rel, out, n);
        return out;
    }
    if (drive == cur && *p != '/') {        /* relative to the process's directory (it is the drive's current one) */
        char here[1024];
        if (!getcwd(here, sizeof here)) return 0;
        snprintf(out, n, "%s", here);
    } else {
        snprintf(out, n, "%s", root[drive]);
        if (*p != '/') {                    /* relative on another drive: its current directory */
            char c2[260]; char *q;
            snprintf(c2, sizeof c2, "%s", cwd[drive]);
            for (q = c2; *q; q++) if (*q == '\\') *q = '/';
            len = strlen(out); snprintf(out + len, n - len, "%s", strcmp(c2, "/") ? c2 : "");
        }
    }
    for (char *t = strtok_r(p, "/", &save); t; t = strtok_r(0, "/", &save)) {
        if (!strcmp(t, ".")) continue;
        if (!strcmp(t, "..")) { char *s = strrchr(out, '/'); if (s && s != out && strlen(out) > strlen(root[drive])) *s = 0; continue; }
        { size_t tl = strlen(t); while (tl > 1 && t[tl - 1] == '.') t[--tl] = 0; }   /* DOS: "COLORS." names COLORS (empty extension) */
        if (!match_entry(out, t, comp, sizeof comp)) {
            snprintf(comp, sizeof comp, "%s", t);
            if (create) for (char *c = comp; *c; c++) *c = (char)toupper((unsigned char)*c);
        }
        len = strlen(out); snprintf(out + len, n - len, "/%s", comp);
    }
    return out;
}

/* Watcom's text mode: a handle opened without O_BINARY (0x200), and every handle of creat(), writes "\r\n" for "\n" and
   reads "\n" for "\r\n" (and ends at ^Z); the game creates files this way and reopens them in binary mode */
static unsigned char text_fd[1024];
static void set_text(int fd, int text) { if (fd >= 0 && fd < 1024) text_fd[fd] = (unsigned char)text; }
int port_write(int fd, const void *buf, unsigned n)
{
    const unsigned char *b = (const unsigned char *)buf; unsigned k, done = 0;
    if (fd < 0 || fd >= 1024 || !text_fd[fd]) return (int)write(fd, buf, n);
    for (k = 0; k < n; k++) {
        if (b[k] == '\n') { if (k > done && write(fd, b + done, k - done) < 0) return -1; if (write(fd, "\r\n", 2) < 0) return -1; done = k + 1; }
    }
    if (n > done && write(fd, b + done, n - done) < 0) return -1;
    return (int)n;
}
int port_read(int fd, void *buf, unsigned n)
{
    unsigned char *b = (unsigned char *)buf, c; unsigned got = 0;
    if (fd < 0 || fd >= 1024 || !text_fd[fd]) return (int)read(fd, buf, n);
    while (got < n && read(fd, &c, 1) == 1) {
        if (c == 0x1a) { lseek(fd, -1, SEEK_CUR); break; }
        if (c == '\r') {
            unsigned char d;
            if (read(fd, &d, 1) == 1) { if (d == '\n') c = '\n'; else lseek(fd, -1, SEEK_CUR); }
        }
        b[got++] = c;
    }
    return (int)got;
}
int port_close(int fd) { set_text(fd, 0); ftrace("close %d", fd); return close(fd); }

/* open() with the host's flag values and the two of DOS that the host build defines (tools/port/compat.h): O_BINARY,
   O_TEXT; neither: text, Watcom's default mode */
#define PORT_O_BINARY 0x40000000
#define PORT_O_TEXT   0x20000000
int port_open(const char *path, int flags, ...)
{
    char h[1024]; int fd, mode = 0666; va_list a;
    if (flags & O_CREAT) { va_start(a, flags); mode = va_arg(a, int); va_end(a); (void)mode; }
    if (!host_path(path, h, sizeof h, (flags & O_CREAT) != 0)) { ftrace("open %s (no drive) = -1", path); errno = ENOENT; return -1; }
    fd = open(h, flags & ~(PORT_O_BINARY | PORT_O_TEXT), 0666);
    set_text(fd, !(flags & PORT_O_BINARY));
    ftrace("open %s flags %x -> %s = %d", path, flags, h, fd);
    return fd;
}
int port_creat(const char *path, int mode)                 /* DOS 3Ch: a read / write handle */
{
    char h[1024]; (void)mode;
    if (!host_path(path, h, sizeof h, 1)) { ftrace("creat %s (no drive) = -1", path); errno = ENOENT; return -1; }
    { int fd = open(h, O_CREAT | O_TRUNC | O_RDWR, 0666); set_text(fd, 1); ftrace("creat %s -> %s = %d", path, h, fd); return fd; }
}
FILE *port_fopen(const char *path, const char *mode)
{
    char h[1024];
    if (!host_path(path, h, sizeof h, strpbrk(mode, "wa") != 0)) { errno = ENOENT; return 0; }
    return fopen(h, mode);
}
int port_access(const char *path, int mode) { char h[1024]; return host_path(path, h, sizeof h, 0) ? access(h, mode) : -1; }
int port_unlink(const char *path) { char h[1024]; int r = host_path(path, h, sizeof h, 0) ? unlink(h) : -1; ftrace("unlink %s = %d", path, r); return r; }
int port_remove(const char *path) { char h[1024]; return host_path(path, h, sizeof h, 0) ? remove(h) : -1; }
int port_rename(const char *a, const char *b)
{
    char ha[1024], hb[1024];
    if (!host_path(a, ha, sizeof ha, 0) || !host_path(b, hb, sizeof hb, 1)) return -1;
    return rename(ha, hb);
}
int port_mkdir(const char *path) { char h[1024]; int r = host_path(path, h, sizeof h, 1) ? mkdir(h, 0777) : -1; ftrace("mkdir %s = %d", path, r); return r; }
int port_rmdir(const char *path) { char h[1024]; return host_path(path, h, sizeof h, 0) ? rmdir(h) : -1; }

/* the DOS form of a host directory below the root of drive k (upper case, as DOS names it) */
static void dos_dir(int k, const char *host, char *out, size_t n) { dos_dir_of(root[k], host, out, n); }
int port_chdir(const char *path)
{
    char h[1024]; struct stat st; int drive = cur;
    if (!host_path(path, h, sizeof h, 0) || stat(h, &st) || !S_ISDIR(st.st_mode)) { ftrace("chdir %s = -1", path); errno = ENOENT; return -1; }
    if (isalpha((unsigned char)path[0]) && path[1] == ':') drive = toupper((unsigned char)path[0]) - 'A';
    if (strncmp(h, root[drive], strlen(root[drive]))) { ftrace("chdir %s -> %s = -1 (not below %c: %s)", path, h, 'A' + drive, root[drive]); return -1; }
    dos_dir(drive, h, cwd[drive], sizeof cwd[drive]);
    if (drive == cur && chdir(h)) return -1;
    ftrace("chdir %s -> %s = 0 (cwd %c:%s)", path, h, 'A' + drive, cwd[drive]);
    return 0;
}
char *port_getcwd(char *buf, int n)
{
    char t[300];
    init();
    snprintf(t, sizeof t, "%c:%s", 'A' + cur, cwd[cur]);
    if (!buf) return strdup(t);
    snprintf(buf, (size_t)n, "%s", t);
    return buf;
}
void _dos_getdrive(unsigned *drive) { init(); *drive = (unsigned)cur + 1; }
void _dos_setdrive(unsigned drive, unsigned *total)
{
    init();
    if (drive >= 1 && drive <= NDRIVES && root[drive - 1]) {
        char h[1024];
        cur = (int)drive - 1;
        snprintf(h, sizeof h, "%c:%s", 'A' + cur, cwd[cur]);
        { char hp[1024]; if (host_path(h, hp, sizeof hp, 0)) { if (chdir(hp)) { /* stays */ } } }
    }
    if (total) *total = NDRIVES;
    ftrace("setdrive %u (cur %c:)", drive, 'A' + cur);
}
unsigned _dos_getdiskfree(unsigned drive, struct diskfree_t *df)
{
    init();
    if (drive > NDRIVES || !root[drive ? drive - 1 : (unsigned)cur]) return 15;
    df->total_clusters = 32765; df->avail_clusters = 16000; df->sectors_per_cluster = 32; df->bytes_per_sector = 512;
    return 0;
}
unsigned _dos_getfileattr(const char *path, unsigned *attr)
{
    char h[1024]; struct stat st;
    if (!host_path(path, h, sizeof h, 0) || stat(h, &st)) return 2;
    *attr = S_ISDIR(st.st_mode) ? 0x10 : (st.st_mode & S_IWUSR ? 0x20 : 0x21);
    return 0;
}
unsigned _dos_setfileattr(const char *path, unsigned attr)    /* read-only (bit 0): the write permission taken away */
{
    char h[1024]; struct stat st;
    if (!host_path(path, h, sizeof h, 0) || stat(h, &st)) return 2;
    return chmod(h, attr & 1 ? st.st_mode & ~0222u : st.st_mode | 0200u) ? 5 : 0;
}

/* ---- directory searches */
/* a search's entries live here until the last one is taken; DOS keeps a search in its record (the DTA) and holds no
   state of its own, so a search that is not run to its end costs DOS nothing (pf_file_size reads one entry of each;
   the game's sound loads call it for every file).  Lane 5.R: a new search with the same record ends the record's
   earlier one (DOS overwrites the record), and when the table is full the oldest search is ended - before, each such
   unfinished search held its slot, and after 63 of them every _dos_findfirst failed (no file size, no save copied). */
struct search { int used, n, k; char (*names)[13]; unsigned char *attr; unsigned *size; unsigned short *tm, *dt; const void *owner; unsigned long seq; };
static struct search srch[64];
static unsigned long srch_seq;
static void search_end(struct search *s)
{
    if (!s->used) return;
    free(s->names); free(s->attr); free(s->size); free(s->tm); free(s->dt);
    s->used = 0;
}

static int wild(const char *p, const char *s)          /* DOS wildcard match of one 8.3 part, case-insensitive */
{
    for (; *p; p++) {
        if (*p == '*') return 1;
        if (*p == '?') { if (*s) s++; continue; }
        if (toupper((unsigned char)*p) != toupper((unsigned char)*s)) return 0;
        s++;
    }
    return *s == 0;
}
static int match83(const char *pat, const char *name)
{
    char pb[260], pe[260], nb[260], ne[260]; const char *d;
    if (!strcmp(pat, "*.*") || !strcmp(pat, "*")) return 1;
    d = strrchr(pat, '.'); if (d) { snprintf(pb, sizeof pb, "%.*s", (int)(d - pat), pat); snprintf(pe, sizeof pe, "%s", d + 1); } else { snprintf(pb, sizeof pb, "%s", pat); pe[0] = 0; }
    d = strrchr(name, '.'); if (d && d != name) { snprintf(nb, sizeof nb, "%.*s", (int)(d - name), name); snprintf(ne, sizeof ne, "%s", d + 1); } else { snprintf(nb, sizeof nb, "%s", name); ne[0] = 0; }
    return wild(pb, nb) && wild(pe, ne);
}
static int cmpname(const void *a, const void *b) { return strcmp((const char *)a, (const char *)b); }
static void dos_time(time_t t, unsigned short *tm, unsigned short *dt)
{
    struct tm *l = localtime(&t);
    *tm = (unsigned short)(l->tm_hour << 11 | l->tm_min << 5 | l->tm_sec / 2);
    *dt = (unsigned short)((l->tm_year - 80) << 9 | (l->tm_mon + 1) << 5 | l->tm_mday);
}
static unsigned fill(struct find_t *f)
{
    int id = (unsigned char)f->reserved[0]; struct search *s = &srch[id];
    if (!s->used || s->k >= s->n) { search_end(s); return 18; }
    f->attrib = (char)s->attr[s->k]; f->size = s->size[s->k]; f->wr_time = s->tm[s->k]; f->wr_date = s->dt[s->k];
    memcpy(f->name, s->names[s->k], 13);
    s->k++;
    return 0;
}
/* one entry into a search's table, if the attributes and the pattern take it */
static void search_add(struct search *s, int *cap, const char *name, int isdir, unsigned long size, time_t mtime, const char *pat, unsigned attr)
{
    if (isdir && !(attr & 0x10)) return;
    if (strcmp(name, ".") && strcmp(name, "..") && !match83(pat, name)) return;
    if ((!strcmp(name, ".") || !strcmp(name, "..")) && !match83(pat, name) && strcmp(pat, "*.*")) return;
    if (s->n == *cap) { *cap *= 2; s->names = realloc(s->names, *cap * 13); s->attr = realloc(s->attr, *cap); s->size = realloc(s->size, *cap * sizeof *s->size); s->tm = realloc(s->tm, *cap * 2); s->dt = realloc(s->dt, *cap * 2); }
    snprintf(s->names[s->n], 13, "%s", name);
    for (char *c = s->names[s->n]; *c; c++) *c = (char)toupper((unsigned char)*c);
    s->attr[s->n] = isdir ? 0x10 : 0x20; s->size[s->n] = isdir ? 0 : (unsigned)size;
    dos_time(mtime, &s->tm[s->n], &s->dt[s->n]);
    s->n++;
}
/* lane 6.B: the entries an ops drive lists (the readdir loop's filters: "." and ".." only for a subdirectory searched
   with the directory attribute, no name longer than 8.3) */
struct ops_add { struct search *s; int *cap; const char *pat; unsigned attr; int sub; };
static void ops_add_cb(void *arg, const char *name, int dir, unsigned long size, long mtime)
{
    struct ops_add *a = arg;
    if ((!strcmp(name, ".") || !strcmp(name, "..")) && (!(a->attr & 0x10) || !a->sub)) return;
    if (strlen(name) > 12) return;
    search_add(a->s, a->cap, name, dir, size, (time_t)mtime, a->pat, a->attr);
}
unsigned _dos_findfirst(const char *path, unsigned attr, struct find_t *f)
{
    char h[1024], dir[1024], pat[260]; const char *base; int id; DIR *d; struct dirent *e; struct search *s; int cap = 64, sub;
    base = strrchr(path, '\\'); if (!base) base = strrchr(path, '/'); if (!base && path[0] && path[1] == ':') base = path + 1;
    snprintf(pat, sizeof pat, "%s", base ? base + 1 : path);
    if (base) { snprintf(dir, sizeof dir, "%.*s", (int)(base - path + 1), path); if (!host_path(dir, h, sizeof h, 0)) return 3; }
    else if (!host_path(".", h, sizeof h, 0)) return 3;
    for (id = 1; id < 64; id++) if (srch[id].used && srch[id].owner == f) search_end(&srch[id]);
    for (id = 1; id < 64 && srch[id].used; id++) ;
    if (id == 64) {
        int k;
        for (id = 1, k = 2; k < 64; k++) if (srch[k].seq < srch[id].seq) id = k;
        ftrace("findfirst %s: the oldest search #%d ended", path, id);
        search_end(&srch[id]);
    }
    if (!(d = opendir(h))) return 3;
    s = &srch[id]; memset(s, 0, sizeof *s); s->used = 1; s->owner = f; s->seq = ++srch_seq;
    s->names = malloc(cap * 13); s->attr = malloc(cap); s->size = malloc(cap * sizeof *s->size); s->tm = malloc(cap * 2); s->dt = malloc(cap * 2);
    sub = strlen(h) > strlen(root[cur]) || (base && strncmp(h, root[cur], strlen(h)));
    {   /* lane 6.B: a directory of a drive of another kind (a CD image) is listed by its ops, not by the host */
        int k;
        for (k = 0; k < NDRIVES; k++)
            if (dops[k] && root[k] && !strncmp(h, root[k], strlen(root[k])) && (h[strlen(root[k])] == '/' || !h[strlen(root[k])])) {
                struct ops_add a; a.s = s; a.cap = &cap; a.pat = pat; a.attr = attr; a.sub = sub;
                closedir(d);
                if (sub && (attr & 0x10) && h[strlen(root[k])]) { ops_add_cb(&a, ".", 1, 0, (long)time(0)); ops_add_cb(&a, "..", 1, 0, (long)time(0)); }   /* not in a root */
                dops[k]->list(dops[k]->ctx, h + strlen(root[k]), ops_add_cb, &a);
                d = 0; break;
            }
    }
    while (d && (e = readdir(d)) != 0) {
        char full[1300]; struct stat st;
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..")) { if (!(attr & 0x10) || !sub) continue; }
        if (strlen(e->d_name) > 12) continue;
        snprintf(full, sizeof full, "%s/%s", h, e->d_name);
        if (stat(full, &st)) continue;
        search_add(s, &cap, e->d_name, S_ISDIR(st.st_mode), (unsigned long)st.st_size, st.st_mtime, pat, attr);
    }
    if (d) closedir(d);
    /* sorted by name, with the attributes and sizes along: a permutation through an index sort */
    {
        int *ix = malloc((s->n ? s->n : 1) * sizeof *ix), k, j;
        char (*nm)[13] = malloc((s->n ? s->n : 1) * 13); unsigned char *at = malloc(s->n ? s->n : 1); unsigned *sz = malloc((s->n ? s->n : 1) * sizeof *sz);
        unsigned short *tm = malloc((s->n ? s->n : 1) * 2), *dt = malloc((s->n ? s->n : 1) * 2);
        for (k = 0; k < s->n; k++) ix[k] = k;
        for (k = 1; k < s->n; k++) for (j = k; j > 0 && cmpname(s->names[ix[j - 1]], s->names[ix[j]]) > 0; j--) { int t = ix[j]; ix[j] = ix[j - 1]; ix[j - 1] = t; }
        for (k = 0; k < s->n; k++) { memcpy(nm[k], s->names[ix[k]], 13); at[k] = s->attr[ix[k]]; sz[k] = s->size[ix[k]]; tm[k] = s->tm[ix[k]]; dt[k] = s->dt[ix[k]]; }
        free(s->names); free(s->attr); free(s->size); free(s->tm); free(s->dt); free(ix);
        s->names = nm; s->attr = at; s->size = sz; s->tm = tm; s->dt = dt;
    }
    memset(f->reserved, 0, sizeof f->reserved); f->reserved[0] = (char)id;
    if (s->n == 0) { fill(f); ftrace("findfirst %s attr %x -> %s #%d = 18", path, attr, h, id); return 18; }
    { unsigned r = fill(f); ftrace("findfirst %s attr %x -> %s #%d (%d entries) = %u %.13s", path, attr, h, id, s->n, r, f->name); return r; }
}
unsigned _dos_findnext(struct find_t *f) { unsigned r = fill(f); ftrace("findnext #%d = %u %.13s", (unsigned char)f->reserved[0], r, r ? "" : f->name); return r; }
unsigned _dos_findclose(struct find_t *f)
{
    int id = (unsigned char)f->reserved[0];
    if (id > 0 && id < 64 && srch[id].used) { srch[id].k = srch[id].n; fill(f); }
    return 0;
}

/* int 21h AH=13h, the FCB delete (the DOS backend's inline fcb_delete, src/platform/dos/services.c): byte 0 the drive
   (0 = current), bytes 1 .. 11 the 8.3 name blank-padded with '?' wildcards; every normal file of the drive's current
   directory that matches is deleted */
void fcb_delete(const char *fcb)
{
    char h[1024], name[16], dir[8]; DIR *d; struct dirent *e; int drive = fcb[0] ? fcb[0] - 1 : cur;
    init();
    if (drive < 0 || drive >= NDRIVES || !root[drive]) return;
    snprintf(dir, sizeof dir, "%c:.", 'A' + drive);
    if (!host_path(dir, h, sizeof h, 0) || !(d = opendir(h))) return;
    while ((e = readdir(d)) != 0) {
        char full[1300], pad[11]; struct stat st; const char *dot; int k, n, ok = 1;
        snprintf(full, sizeof full, "%s/%s", h, e->d_name);
        if (stat(full, &st) || !S_ISREG(st.st_mode) || strlen(e->d_name) > 12) continue;
        memset(pad, ' ', 11); dot = strrchr(e->d_name, '.');
        n = dot ? (int)(dot - e->d_name) : (int)strlen(e->d_name);
        if (n > 8) continue;
        for (k = 0; k < n; k++) pad[k] = (char)toupper((unsigned char)e->d_name[k]);
        if (dot) for (k = 0; k < 3 && dot[1 + k]; k++) pad[8 + k] = (char)toupper((unsigned char)dot[1 + k]);
        for (k = 0; k < 11; k++) if (fcb[1 + k] != '?' && toupper((unsigned char)fcb[1 + k]) != pad[k]) { ok = 0; break; }
        if (ok) { snprintf(name, sizeof name, "%s", e->d_name); unlink(full); ftrace("fcb delete %s", full); }
    }
    closedir(d);
}

/* int 21h AH=9 (the DOS backend's inline dos_print, src/platform/dos/file.c): the string up to its '$' on the standard
   output (the C library's stream: the test drivers' own output around it keeps its order) */
void dos_print(char *str) { while (*str != '$') fputc(*str++, stdout); }
