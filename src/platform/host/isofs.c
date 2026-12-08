/* @host */
/* isofs.c - a CD image as a drive of the DOS file model (lane 6.B, docs/RUNNING.md): the game's CD read from an ISO 9660
   image file instead of a mounted CD or a copy of its files.  Not a module of the DOS programs.
   Images: a plain image (.iso, 2048-byte sectors), a raw image of 2352-byte sectors (MODE1 or MODE2 form 1: .bin, GOG's
   .gog) and a cue sheet naming one (.cue, GOG's .ins: the first data track's file, its mode and its INDEX 01); ISO 9660
   level 1 / 2 names (";1" and a trailing '.' taken off), no Joliet / Rock Ridge (the game's CD has plain DOS names).
   The drive (pfiso_mount -> pf_dosfs_mount_ops, src/platform/host/dosfs.c): every DOS name below it resolves against
   the image's directories, case-insensitively as the rest of the model; a file the game names is copied out of the
   image into a private mirror directory the first time (read-only, as on a CD; the mirror is removed at the process's
   exit), a directory is made there; _dos_findfirst lists the image's directory itself (names, sizes, dates), so that a
   search or a size query copies nothing.  The CD's files are read where the game reads them: RES9 .. RES12 at the
   start, a film when it plays.
   pfiso_probe(path, sub): 1 when path is an image whose root holds the directory sub (INFO.DAT's path, "RLOFT"). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <errno.h>
#include <sys/stat.h>
#include <time.h>
#include <dirent.h>
#if defined(_WIN32)
#include <process.h>
#include <direct.h>
#include <io.h>
#define mkdir_(p) _mkdir(p)
#else
#include <unistd.h>
#define mkdir_(p) mkdir(p, 0755)
#endif
#include "isofs.h"

struct pfiso {
    FILE *f;
    unsigned sector;            /* bytes per sector in the file (2048 or 2352) */
    unsigned skip;              /* bytes ahead of the 2048 user bytes in a sector (0, 16 MODE1, 24 MODE2 form 1) */
    unsigned long base;         /* byte offset of the track in the file (the cue's INDEX 01) */
    unsigned long root_extent, root_size;
    char *mirror;               /* the mirror directory (made at the first resolve) */
    char **made; int nmade, capmade;   /* what the mirror holds, in the order it was made (removed backwards) */
};

static int read_sector(struct pfiso *m, unsigned long lba, unsigned char *buf)
{
    if (fseek(m->f, (long)(m->base + lba * m->sector + m->skip), SEEK_SET)) return 0;
    return fread(buf, 1, 2048, m->f) == 2048;
}

static unsigned long le32(const unsigned char *p) { return p[0] | (unsigned long)p[1] << 8 | (unsigned long)p[2] << 16 | (unsigned long)p[3] << 24; }

/* the cue sheet's first data track: its file (beside the cue, case-insensitive), sector size and data offset */
static int parse_cue(const char *cue, char *bin, size_t n, unsigned *sector, unsigned *skip, unsigned long *base)
{
    FILE *f = fopen(cue, "r"); char line[512], file[400] = ""; int track = 0;
    if (!f) return 0;
    *sector = 2352; *skip = 16; *base = 0;
    while (fgets(line, sizeof line, f)) {
        char *p = line, *q;
        while (isspace((unsigned char)*p)) p++;
        if (!strncmp(p, "FILE", 4) && (q = strchr(p, '"')) != 0) {
            char *e = strchr(q + 1, '"');
            if (e && !track) { *e = 0; snprintf(file, sizeof file, "%s", q + 1); }
        } else if (!strncmp(p, "TRACK", 5) && !track) {
            if (strstr(p, "MODE1/2048")) { track = 1; *sector = 2048; *skip = 0; }
            else if (strstr(p, "MODE1/2352")) { track = 1; *sector = 2352; *skip = 16; }
            else if (strstr(p, "MODE2/2352")) { track = 1; *sector = 2352; *skip = 24; }
        } else if (!strncmp(p, "INDEX 01", 8) && track == 1) {
            int mm, ss, ff;
            if (sscanf(p + 8, "%d:%d:%d", &mm, &ss, &ff) == 3) *base = ((unsigned long)mm * 60 * 75 + (unsigned long)ss * 75 + (unsigned long)ff) * *sector;
            track = 2;
        }
    }
    fclose(f);
    if (!file[0] || !track) return 0;
    {   /* the file beside the cue sheet; its name as written, else the entry that matches it case-insensitively */
        const char *slash = strrchr(cue, '/'), *bs = strrchr(cue, '\\'); size_t dl;
        if (bs && (!slash || bs > slash)) slash = bs;
        dl = slash ? (size_t)(slash - cue + 1) : 0;
        snprintf(bin, n, "%.*s%s", (int)dl, cue, file);
        if (pfiso_exists_ci(bin, n)) return 1;
    }
    return 0;
}

/* a raw sector's sync pattern (00 ff x10 00) and mode at its start: (sector 2352, its user data offset) */
static int raw_mode(FILE *f, unsigned *skip)
{
    unsigned char h[16]; int k;
    if (fseek(f, 16L * 2352, SEEK_SET) || fread(h, 1, 16, f) != 16) return 0;
    if (h[0] != 0 || h[11] != 0) return 0;
    for (k = 1; k < 11; k++) if (h[k] != 0xff) return 0;
    *skip = h[15] == 2 ? 24 : 16;
    return 1;
}

struct pfiso *pfiso_open(const char *path)
{
    struct pfiso *m; char bin[1024]; unsigned sector = 2048, skip = 0; unsigned long base = 0; const char *dot = strrchr(path, '.');
    unsigned char pvd[2048];
    if (dot && (!strcasecmp(dot, ".cue") || !strcasecmp(dot, ".ins"))) {
        if (!parse_cue(path, bin, sizeof bin, &sector, &skip, &base)) return 0;
        path = bin;
    }
    m = calloc(1, sizeof *m);
    if (!m || !(m->f = fopen(path, "rb"))) { free(m); return 0; }
    m->sector = sector; m->skip = skip; m->base = base;
    if (!read_sector(m, 16, pvd) || pvd[0] != 1 || memcmp(pvd + 1, "CD001", 5)) {
        /* no cue sheet and no plain image: a raw image (2352-byte sectors, the sync pattern and mode at their start) */
        if (dot && (!strcasecmp(dot, ".cue") || !strcasecmp(dot, ".ins"))) { fclose(m->f); free(m); return 0; }
        m->sector = 2352; m->base = 0;
        if (!raw_mode(m->f, &m->skip) || !read_sector(m, 16, pvd) || pvd[0] != 1 || memcmp(pvd + 1, "CD001", 5)) { fclose(m->f); free(m); return 0; }
    }
    m->root_extent = le32(pvd + 156 + 2); m->root_size = le32(pvd + 156 + 10);
    return m;
}

/* the entries of the directory at (extent, size): cb(arg, entry) for each but "." and "..", until cb returns non-zero */
static int each_entry(struct pfiso *m, unsigned long extent, unsigned long size, int (*cb)(void *, const struct pfiso_entry *), void *arg)
{
    unsigned char buf[2048]; unsigned long done;
    for (done = 0; done < size; done += 2048) {
        unsigned p = 0;
        if (!read_sector(m, extent + done / 2048, buf)) return 0;
        while (p < 2048 && buf[p]) {
            unsigned len = buf[p], nl = buf[p + 32]; struct pfiso_entry e; unsigned k; const unsigned char *d = buf + p + 18;
            struct tm t;
            if (len < 34 || p + len > 2048) break;
            if (!(nl == 1 && (buf[p + 33] == 0 || buf[p + 33] == 1))) {
                memset(&e, 0, sizeof e);
                for (k = 0; k < nl && k < sizeof e.name - 1 && buf[p + 33 + k] != ';'; k++) e.name[k] = (char)buf[p + 33 + k];
                while (k > 1 && e.name[k - 1] == '.') k--;
                e.name[k] = 0;
                e.dir = (buf[p + 25] & 2) != 0; e.extent = le32(buf + p + 2); e.size = le32(buf + p + 10);
                memset(&t, 0, sizeof t);
                t.tm_year = d[0]; t.tm_mon = d[1] ? d[1] - 1 : 0; t.tm_mday = d[2] ? d[2] : 1; t.tm_hour = d[3]; t.tm_min = d[4]; t.tm_sec = d[5]; t.tm_isdst = -1;
                e.mtime = (long)mktime(&t);
                if (cb(arg, &e)) return 1;
            }
            p += len;
        }
    }
    return 0;
}

struct find_one { const char *name; struct pfiso_entry *out; };
static int find_cb(void *arg, const struct pfiso_entry *e)
{
    struct find_one *f = arg;
    if (strcasecmp(e->name, f->name)) return 0;
    *f->out = *e; return 1;
}

/* the entry of a '/'-separated path below the root ("" or "/" = the root itself); components "." and ".." handled,
   trailing dots of a component dropped (DOS: "COLORS." is COLORS).  Returns 1 and the entry, else 0 */
int pfiso_lookup(struct pfiso *m, const char *path, struct pfiso_entry *out)
{
    char tmp[1024], *tok, *save = 0; struct pfiso_entry stack[64]; int depth = 0;
    snprintf(tmp, sizeof tmp, "%s", path);
    for (tok = tmp; *tok; tok++) if (*tok == '\\') *tok = '/';
    memset(&stack[0], 0, sizeof stack[0]); stack[0].dir = 1; stack[0].extent = m->root_extent; stack[0].size = m->root_size;
    for (tok = strtok_r(tmp, "/", &save); tok; tok = strtok_r(0, "/", &save)) {
        struct find_one f; size_t tl = strlen(tok);
        while (tl > 1 && tok[tl - 1] == '.') tok[--tl] = 0;
        if (!strcmp(tok, ".")) continue;
        if (!strcmp(tok, "..")) { if (depth) depth--; continue; }
        if (!stack[depth].dir || depth == 63) return 0;
        f.name = tok; f.out = &stack[depth + 1];
        if (!each_entry(m, stack[depth].extent, stack[depth].size, find_cb, &f)) return 0;
        depth++;
    }
    *out = stack[depth];
    return 1;
}

int pfiso_list(struct pfiso *m, const struct pfiso_entry *dir, int (*cb)(void *, const struct pfiso_entry *), void *arg)
{
    if (!dir->dir) return 0;
    each_entry(m, dir->extent, dir->size, cb, arg);
    return 1;
}

long pfiso_read(struct pfiso *m, const struct pfiso_entry *e, unsigned long off, void *buf, unsigned long n)
{
    unsigned char sec[2048]; unsigned long got = 0;
    if (off >= e->size) return 0;
    if (n > e->size - off) n = e->size - off;
    while (got < n) {
        unsigned long at = off + got, k = at % 2048, take = 2048 - k;
        if (take > n - got) take = n - got;
        if (m->sector == 2048 && !m->skip && k == 0 && n - got >= 2048) {   /* whole sectors of a plain image: straight */
            unsigned long whole = (n - got) / 2048 * 2048;
            if (fseek(m->f, (long)(m->base + (e->extent + at / 2048) * 2048UL), SEEK_SET) || fread((unsigned char *)buf + got, 1, whole, m->f) != whole) return -1;
            got += whole; continue;
        }
        if (!read_sector(m, e->extent + at / 2048, sec)) return -1;
        memcpy((unsigned char *)buf + got, sec + k, take);
        got += take;
    }
    return (long)got;
}

/* ---- the mirror */
static void remember(struct pfiso *m, const char *path)
{
    if (m->nmade == m->capmade) { m->capmade = m->capmade ? 2 * m->capmade : 32; m->made = realloc(m->made, (size_t)m->capmade * sizeof *m->made); }
    m->made[m->nmade++] = strdup(path);
}

static struct pfiso *mounted[8]; static int nmounted;
static void cleanup(void)
{
    int k, j;
    for (k = 0; k < nmounted; k++) {
        struct pfiso *m = mounted[k];
        for (j = m->nmade - 1; j >= 0; j--) {
            struct stat st;
            if (stat(m->made[j], &st)) continue;
            if (S_ISDIR(st.st_mode)) { chmod(m->made[j], 0755); rmdir(m->made[j]); }
            else { chmod(m->made[j], 0644); remove(m->made[j]); }
        }
        if (m->mirror) { chmod(m->mirror, 0755); rmdir(m->mirror); }
    }
}

static const char *mirror_root(struct pfiso *m)
{
    if (!m->mirror) {
        char base[900], path[1024]; const char *t = getenv("TMPDIR");
#if defined(_WIN32)
        if (!t) t = getenv("TEMP");
        if (!t) t = getenv("TMP");
        if (!t) t = ".";
        snprintf(base, sizeof base, "%s", t);
        { int k; for (k = 0; k < 1000; k++) { snprintf(path, sizeof path, "%s\\ravenloft-cd-%d-%d", base, (int)_getpid(), k); if (!_mkdir(path)) break; } if (k == 1000) return 0; }
#else
        snprintf(base, sizeof base, "%s", t ? t : "/tmp");
        snprintf(path, sizeof path, "%s/ravenloft-cd-XXXXXX", base);
        if (!mkdtemp(path)) return 0;
#endif
        m->mirror = strdup(path);
    }
    return m->mirror;
}

/* the mirror's path of rel (resolved in the image; ISO names), the file copied out / the directory made when it
   exists.  Returns 1 when the entry exists, 0 when not (out: the path it would have, the missing part upper case) */
static int resolve(void *ctx, const char *rel, char *out, size_t n)
{
    struct pfiso *m = ctx; char tmp[1024], acc[1024] = "", *tok, *save = 0; struct pfiso_entry cur, e; const char *root = mirror_root(m);
    int found = 1; size_t len;
    if (!root) return 0;
    snprintf(out, n, "%s", root);
    snprintf(tmp, sizeof tmp, "%s", rel);
    for (tok = tmp; *tok; tok++) if (*tok == '\\') *tok = '/';
    memset(&cur, 0, sizeof cur); cur.dir = 1; cur.extent = m->root_extent; cur.size = m->root_size;
    for (tok = strtok_r(tmp, "/", &save); tok; tok = strtok_r(0, "/", &save)) {
        size_t tl = strlen(tok);
        while (tl > 1 && tok[tl - 1] == '.') tok[--tl] = 0;
        if (!strcmp(tok, ".")) continue;
        if (!strcmp(tok, "..")) {               /* the model resolves ".." before; kept for a direct caller */
            char *s = strrchr(acc, '/'); if (s) *s = 0; else acc[0] = 0;
            if (!pfiso_lookup(m, acc, &cur)) found = 0;
            continue;
        }
        if (found) {
            struct find_one f; f.name = tok; f.out = &e;
            if (cur.dir && each_entry(m, cur.extent, cur.size, find_cb, &f)) { cur = e; tok = e.name; }
            else { found = 0; for (char *c = tok; *c; c++) *c = (char)toupper((unsigned char)*c); }
        }
        len = strlen(acc); snprintf(acc + len, sizeof acc - len, "%s%s", len ? "/" : "", tok);
        len = strlen(out); snprintf(out + len, n - len, "/%s", tok);
        if (found) {
            struct stat st;
            if (cur.dir) { if (stat(out, &st)) { if (mkdir_(out)) return 0; remember(m, out); } }
            else if (stat(out, &st)) {          /* copied out once, read-only as on the CD */
                char part[1100]; FILE *w; static unsigned char buf[1 << 16]; unsigned long at = 0; long got = 0;
                snprintf(part, sizeof part, "%s.part", out);
                if (!(w = fopen(part, "wb"))) return 0;
                while (at < cur.size && (got = pfiso_read(m, &cur, at, buf, sizeof buf)) > 0) { if (fwrite(buf, 1, (size_t)got, w) != (size_t)got) { got = -1; break; } at += (unsigned long)got; }
                if (fclose(w) || got < 0 || at != cur.size || rename(part, out)) { remove(part); return 0; }
                chmod(out, 0444); remember(m, out);
            }
        }
    }
    return found;
}

struct list_arg { void (*add)(void *, const char *, int, unsigned long, long); void *arg; };
static int list_cb(void *a, const struct pfiso_entry *e) { struct list_arg *l = a; l->add(l->arg, e->name, e->dir, e->size, e->mtime); return 0; }
static int list(void *ctx, const char *rel, void (*add)(void *, const char *, int, unsigned long, long), void *arg)
{
    struct pfiso *m = ctx; struct pfiso_entry d; struct list_arg l;
    if (!pfiso_lookup(m, rel, &d) || !d.dir) return 0;
    l.add = add; l.arg = arg;
    pfiso_list(m, &d, list_cb, &l);
    return 1;
}

int pfiso_mount(int drive, const char *image)
{
    static struct pf_dosfs_drive_ops ops[8];
    struct pfiso *m; const char *root;
    if (nmounted == 8 || !(m = pfiso_open(image))) return 0;
    if (!(root = mirror_root(m))) { fclose(m->f); free(m); return 0; }
    if (!nmounted) atexit(cleanup);
    mounted[nmounted] = m;
    ops[nmounted].ctx = m; ops[nmounted].resolve = resolve; ops[nmounted].list = list;
    pf_dosfs_mount_ops(drive, root, &ops[nmounted]);
    nmounted++;
    return 1;
}

int pfiso_probe(const char *image, const char *sub)
{
    struct pfiso *m = pfiso_open(image); struct pfiso_entry e; int ok;
    if (!m) return 0;
    ok = pfiso_lookup(m, sub ? sub : "", &e) && e.dir;
    fclose(m->f); free(m);
    return ok;
}

void pfiso_close(struct pfiso *m) { if (m) { fclose(m->f); free(m); } }

/* the entry of directory dir whose name matches name case-insensitively (the exact name preferred) */
static int dir_match(const char *dir, const char *name, char *out, size_t n)
{
    DIR *d = opendir(dir); struct dirent *e; int found = 0;
    if (!d) return 0;
    while ((e = readdir(d)) != 0)
        if (!strcasecmp(e->d_name, name)) { snprintf(out, n, "%s", e->d_name); found = 1; if (!strcmp(e->d_name, name)) break; }
    closedir(d);
    return found;
}

/* path names an existing file, or one in the same directory whose name matches case-insensitively (path rewritten) */
int pfiso_exists_ci(char *path, size_t n)
{
    struct stat st; char dir[1024], *slash; const char *name;
    if (!stat(path, &st)) return 1;
    snprintf(dir, sizeof dir, "%s", path);
    slash = strrchr(dir, '/');
#if defined(_WIN32)
    { char *bs = strrchr(dir, '\\'); if (bs && (!slash || bs > slash)) slash = bs; }
#endif
    if (slash) { *slash = 0; name = slash + 1; } else { strcpy(dir, "."); name = path; }
    {
        char found[256]; int ok = dir_match(dir, name, found, sizeof found);
        if (ok) { char full[1300]; snprintf(full, sizeof full, "%s/%s", dir, found); snprintf(path, n, "%s", full); }
        return ok;
    }
}
