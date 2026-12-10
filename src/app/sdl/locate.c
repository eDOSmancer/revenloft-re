/* @host */
/* locate.c - where the game's files are when the program is started with no arguments (lane 6.B, the drop-in program;
   docs/RUNNING.md).  No SDL: the unit test tests/sdl/t_locate.c links it alone.
   The game directory: --game (or RAVENLOFT_GAME, see pfl_find_game), else the program's own directory, else the current
   directory (each with two levels of its sub-directories: a shop's GAME/RLOFT) - the first that holds the installed game's files (INFO.DAT, LEVELS.DAT, RES0 and every RESn that
   INFO.DAT does not put on the CD; names matched case-insensitively, as the DOS file model matches them).
   The CD (pfl_find_cd): --cd (or RAVENLOFT_CD) as given; else, in the game directory, a sub-directory that holds the CD's
   files, then a CD image (.iso, .cue, GOG's .ins / .gog, .bin), then the same in the two directories above it (the
   shops' layout: game.iso beside GAME/RLOFT); else the drive or mount point INFO.DAT's path names
   (Windows: its drive letter, then every CD-ROM drive; elsewhere the usual mount points of removable media).  A CD
   holds INFO.DAT's directory ("\RLOFT") and the resource files INFO.DAT puts there.  None found: the program runs
   without a CD, as the DOS program does with an empty drive (the game then stops with its own message when it opens a
   resource file of the CD). */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <ctype.h>
#include <stdarg.h>
#include <sys/stat.h>
#include <dirent.h>
#if defined(_WIN32)
#include <windows.h>
#endif
#include "locate.h"
#include "isofs.h"

static void add(char *buf, size_t n, const char *fmt, ...)
{
    size_t len = strlen(buf); va_list a;
    va_start(a, fmt);
    if (len < n) vsnprintf(buf + len, n - len, fmt, a);
    va_end(a);
}

/* the name of the entry of dir that matches name case-insensitively (the exact one preferred): 1 and out, else 0 */
int pfl_match(const char *dir, const char *name, char *out, size_t n)
{
    DIR *d = opendir(dir); struct dirent *e; int found = 0;
    if (!d) return 0;
    while ((e = readdir(d)) != 0)
        if (!strcasecmp(e->d_name, name)) { snprintf(out, n, "%s", e->d_name); found = 1; if (!strcmp(e->d_name, name)) break; }
    closedir(d);
    return found;
}

/* dir/rel resolved component by component case-insensitively ('\' or '/' separated); 1 and the path when it exists */
int pfl_resolve(const char *dir, const char *rel, char *out, size_t n)
{
    char tmp[512], *t, *save = 0, comp[260];
    snprintf(out, n, "%s", dir);
    snprintf(tmp, sizeof tmp, "%s", rel);
    for (t = tmp; *t; t++) if (*t == '\\') *t = '/';
    for (t = strtok_r(tmp, "/", &save); t; t = strtok_r(0, "/", &save)) {
        size_t len = strlen(out);
        if (!pfl_match(out, t, comp, sizeof comp)) return 0;
        snprintf(out + len, n - len, "%s%s", len && (out[len - 1] == '/' || out[len - 1] == '\\') ? "" : "/", comp);
    }
    return 1;
}

static int is_dir(const char *p) { struct stat st; return !stat(p, &st) && S_ISDIR(st.st_mode); }
static int is_file(const char *p) { struct stat st; return !stat(p, &st) && S_ISREG(st.st_mode); }

/* INFO.DAT of the game directory: 13 flag characters ('1': resource file n is on the CD), a 16-bit length, the CD's
   path ("E:\RLOFT").  Returns 1 and the fields (drive 0 = A:, path without the drive) */
int pfl_info(const char *gamedir, struct pfl_info *inf)
{
    char p[1100]; FILE *f; unsigned char b[128]; size_t n; int k, len;
    memset(inf, 0, sizeof *inf); inf->drive = -1;
    if (!pfl_resolve(gamedir, "INFO.DAT", p, sizeof p) || !(f = fopen(p, "rb"))) return 0;
    n = fread(b, 1, sizeof b, f); fclose(f);
    if (n < 15) return 0;
    for (k = 0; k < 13; k++) inf->on_cd[k] = b[k] == '1';
    len = b[13] | b[14] << 8;
    if (len < 0 || 15 + (size_t)len > n || len >= (int)sizeof inf->path) len = (int)n - 15;
    memcpy(inf->path, b + 15, (size_t)len); inf->path[len] = 0;
    if (isalpha((unsigned char)inf->path[0]) && inf->path[1] == ':') {
        inf->drive = toupper((unsigned char)inf->path[0]) - 'A';
        memmove(inf->path, inf->path + 2, strlen(inf->path + 2) + 1);
    }
    return 1;
}

/* 1 when dir holds the installed game; else 0 and missing: the files it lacks */
int pfl_game_ok(const char *dir, char *missing, size_t n)
{
    static const char *const need[] = { "INFO.DAT", "LEVELS.DAT", "RES0" };
    struct pfl_info inf; char p[1100], name[16]; int k, ok = 1;
    if (missing && n) missing[0] = 0;
    if (!is_dir(dir)) { if (missing) add(missing, n, "(not a directory)"); return 0; }
    for (k = 0; k < 3; k++)
        if (!pfl_resolve(dir, need[k], p, sizeof p) || !is_file(p)) { ok = 0; if (missing) add(missing, n, "%s%s", missing[0] ? " " : "", need[k]); }
    if (pfl_info(dir, &inf))
        for (k = 1; k < 13; k++) {
            if (inf.on_cd[k]) continue;
            snprintf(name, sizeof name, "RES%d", k);
            if (!pfl_resolve(dir, name, p, sizeof p) || !is_file(p)) { ok = 0; if (missing) add(missing, n, "%s%s", missing[0] ? " " : "", name); }
        }
    return ok;
}

/* the game in a sub-directory of dir, at most depth levels down: the first in the order of the names (out; 0: none) */
static int game_below(const char *dir, int depth, char *out, size_t n)
{
    DIR *d; struct dirent *e; char p[1100], sub[1100], m[64]; int found = 0;
    if (depth <= 0 || !(d = opendir(dir))) return 0;
    while ((e = readdir(d)) != 0) {
        if (e->d_name[0] == '.' || (size_t)snprintf(p, sizeof p, "%s/%s", dir, e->d_name) >= sizeof p || !is_dir(p)) continue;
        if (pfl_game_ok(p, m, sizeof m)) snprintf(sub, sizeof sub, "%s", p);
        else { sub[0] = 0; if (!game_below(p, depth - 1, sub, sizeof sub)) continue; }
        if (!found || strcmp(sub, out) < 0) { snprintf(out, n, "%s", sub); found = 1; }
    }
    closedir(d);
    return found;
}

/* the game directory: opt (--game), exe_dir, cwd, env (RAVENLOFT_GAME) - the first that holds the game; an explicit
   --game is taken even when it lacks files (the message names them).  report: one line per place looked at */
const char *pfl_find_game(const char *opt, const char *exe_dir, const char *cwd, const char *env, char *report, size_t n)
{
    const char *cand[4] = { exe_dir, cwd, env, 0 }; const char *what[3] = { "the program's directory", "the current directory", "RAVENLOFT_GAME" };
    char missing[256]; int k;
    if (report && n) report[0] = 0;
    if (opt) {
        if (!pfl_game_ok(opt, missing, sizeof missing) && report) { add(report, n, "  --game %s: missing %s\n", opt, missing); }
        return opt;
    }
    for (k = 0; k < 3; k++) {
        if (!cand[k] || !cand[k][0]) continue;
        if (pfl_game_ok(cand[k], missing, sizeof missing)) return cand[k];
        if (k < 2) {                             /* a shop's installation: the game two directories below (GAME/RLOFT) */
            static char below[2][1100];
            below[k][0] = 0;
            if (game_below(cand[k], 2, below[k], sizeof below[k])) return below[k];
        }
        if (report) add(report, n, "  %s %s%s: missing %s\n", what[k], cand[k], k < 2 ? " (and two levels of sub-directories)" : "", missing);
    }
    return 0;
}

/* root holds the CD of this installation: INFO.DAT's directory, and every resource file INFO.DAT puts on the CD */
int pfl_cd_ok(const char *root, const struct pfl_info *inf)
{
    char d[1100], p[1200], name[16]; int k;
    if (!pfl_resolve(root, inf->path, d, sizeof d) || !is_dir(d)) return 0;
    for (k = 0; k < 13; k++) {
        if (!inf->on_cd[k]) continue;
        snprintf(name, sizeof name, "RES%d", k);
        if (!pfl_resolve(d, name, p, sizeof p) || !is_file(p)) return 0;
    }
    return 1;
}

static int image_name(const char *name)
{
    static const char *const ext[] = { ".iso", ".cue", ".ins", ".gog", ".bin", 0 };
    const char *dot = strrchr(name, '.'); int k;
    if (!dot) return 0;
    for (k = 0; ext[k]; k++) if (!strcasecmp(dot, ext[k])) return k + 1;
    return 0;
}

static int skip_dir(const char *name)
{
    return name[0] == '.' || !strncasecmp(name, "SAVE", 4) || !strcasecmp(name, "WORK") || !strcasecmp(name, "AUTOMAPS");
}

/* a directory of removable media below dir (the mount points of Linux and other Unix systems): dir itself and two levels
   of sub-directories (/media/USER/LABEL) */
static int find_mounted(const char *dir, int depth, const struct pfl_info *inf, char *out, size_t n, char *report, size_t rn)
{
    DIR *d; struct dirent *e; char p[1100]; int found = 0;
    if (!is_dir(dir)) return 0;
    if (pfl_cd_ok(dir, inf)) { snprintf(out, n, "%s", dir); return 1; }
    if (!depth || !(d = opendir(dir))) return 0;
    while (!found && (e = readdir(d)) != 0) {
        if (e->d_name[0] == '.') continue;
        snprintf(p, sizeof p, "%s/%s", dir, e->d_name);
        if (is_dir(p)) found = find_mounted(p, depth - 1, inf, out, n, report, rn);
    }
    closedir(d);
    return found;
}

/* the CD: see the head of the file.  Returns PFL_CD_NONE, PFL_CD_DIR or PFL_CD_IMAGE and the path in out; report gets
   a line per place looked at when nothing is found */
int pfl_find_cd(const char *gamedir, const char *opt, const char *env, char *out, size_t n, char *report, size_t rn)
{
    struct pfl_info inf; DIR *d; struct dirent *e; char p[1100]; int k;
    if (report && rn) report[0] = 0;
    if (n) out[0] = 0;
    if (opt || env) {
        const char *x = opt ? opt : env;
        snprintf(out, n, "%s", x);
        return is_dir(x) ? PFL_CD_DIR : PFL_CD_IMAGE;
    }
    if (!pfl_info(gamedir, &inf)) { if (report) add(report, rn, "  %s: no INFO.DAT (the CD's place is unknown)\n", gamedir); return PFL_CD_NONE; }
    /* a sub-directory of the game directory, then an image there; then the same in the two directories above it (the
       shops' layout: <folder>/game.iso beside <folder>/GAME/RLOFT) */
    {
        char dir[1100]; int up;
        snprintf(dir, sizeof dir, "%s", gamedir);
        for (up = 0; up < 3; up++) {
            if (up) { if (strlen(dir) + 4 > sizeof dir) break; strcat(dir, "/.."); }
            if ((d = opendir(dir)) != 0) {
                char best[1100] = ""; int bestk = 0;
                while ((e = readdir(d)) != 0) {
                    if ((size_t)snprintf(p, sizeof p, "%s/%s", dir, e->d_name) >= sizeof p) continue;
                    if (is_dir(p) && !skip_dir(e->d_name) && !out[0] && pfl_cd_ok(p, &inf)) { snprintf(out, n, "%s", p); }
                    else if (!is_dir(p) && (k = image_name(e->d_name)) != 0 && (!bestk || k < bestk || (k == bestk && strcmp(p, best) < 0))) {
                        /* the order: .iso, then a cue sheet (.cue, .ins), then a raw image without one (.gog, .bin) */
                        if (pfiso_probe(p, inf.path)) { snprintf(best, sizeof best, "%s", p); bestk = k; }
                    }
                }
                closedir(d);
                if (out[0]) return PFL_CD_DIR;
                if (bestk) { snprintf(out, n, "%s", best); return PFL_CD_IMAGE; }
            }
            if (report) add(report, rn, "  %s: no sub-directory holding %s and no CD image (.iso .cue .ins .gog .bin) holding it\n", dir, inf.path);
        }
    }
#if defined(_WIN32)
    {   /* the drive INFO.DAT names, then every CD-ROM drive */
        DWORD drives = GetLogicalDrives(); int pass;
        for (pass = 0; pass < 2; pass++)
            for (k = 2; k < 26; k++) {
                char r[4] = { (char)('A' + k), ':', '\\', 0 };
                if (!(drives & (1u << k)) || (pass == 0) != (k == inf.drive)) continue;
                if (pass == 1 && GetDriveTypeA(r) != DRIVE_CDROM) continue;
                if (pfl_cd_ok(r, &inf)) { snprintf(out, n, "%s", r); return PFL_CD_DIR; }
            }
        if (report) add(report, rn, "  the drives: %sthe CD-ROM drives hold no CD of the game\n", inf.drive >= 0 ? "INFO.DAT's drive and " : "");
    }
#else
    {
        static const char *const places[] = { "/media", "/run/media", "/mnt", "/cdrom", "/Volumes", 0 };
        const char *mounts = getenv("RAVENLOFT_MOUNTS");     /* the tests: another set of mount points (':'-separated) */
        if (mounts) {
            char list[1024], *t, *save = 0;
            snprintf(list, sizeof list, "%s", mounts);
            for (t = strtok_r(list, ":", &save); t; t = strtok_r(0, ":", &save))
                if (find_mounted(t, 2, &inf, out, n, report, rn)) return PFL_CD_DIR;
        } else
            for (k = 0; places[k]; k++) if (find_mounted(places[k], 2, &inf, out, n, report, rn)) return PFL_CD_DIR;
        if (report) add(report, rn, "  the mount points %s: no CD of the game\n", mounts ? mounts : "/media /run/media /mnt /cdrom /Volumes");
    }
#endif
    out[0] = 0;
    return PFL_CD_NONE;
}
