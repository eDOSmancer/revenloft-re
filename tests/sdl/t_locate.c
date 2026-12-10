/* t_locate.c - unit tests of the drop-in program's discovery and CD images (lane 6.B; tools/port/sdltest.py, `make sdl-test`,
   `make ci-test`): src/app/sdl/locate.c (the game directory and the CD found with no arguments), src/platform/host/isofs.c
   (ISO 9660 images: plain, raw 2352-byte sectors with a cue sheet) and its drive in the DOS file model
   (src/platform/host/dosfs.c), and the model's case-insensitive names on a game directory copied with mixed-case names.
   No game data: every directory, file and image is made here, in the work directory given as the argument; every
   expected value is written by hand. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <dirent.h>
#include <sys/stat.h>
#include "locate.h"
#include "isofs.h"

/* the DOS file model (dosfs.c; tools/port/compat.h declares them for the game) */
int port_open(const char *path, int flags, ...);
int port_creat(const char *path, int mode);
int port_read(int fd, void *buf, unsigned n);
int port_write(int fd, const void *buf, unsigned n);
int port_close(int fd);
int port_access(const char *path, int mode);
int port_chdir(const char *path);
char *port_getcwd(char *buf, int n);
void pf_dosfs_mount(int drive, const char *dir);
#pragma pack(push, 1)
struct find_t { char reserved[21]; char attrib; unsigned short wr_time, wr_date; unsigned int size; char name[13]; };
#pragma pack(pop)
unsigned _dos_findfirst(const char *path, unsigned attr, struct find_t *f);
unsigned _dos_findnext(struct find_t *f);
#define PORT_O_BINARY 0x40000000

static int checks, failed;
static void check(int ok, const char *what) { checks++; if (!ok) { failed++; printf("FAIL %s\n", what); } }
static void checks_eq(const char *got, const char *want, const char *what)
{
    checks++;
    if (strcmp(got, want)) { failed++; printf("FAIL %s: got \"%s\", expected \"%s\"\n", what, got, want); }
}
static const char *tail(const char *p, int parts)       /* the last `parts` components of a path */
{
    const char *s = p + strlen(p);
    while (s > p && parts) { s--; if (*s == '/') parts--; }
    return *s == '/' ? s + 1 : s;
}

static char W[1024];                                     /* the work directory */
static void mkdirs(const char *rel) { char p[1200], *s; snprintf(p, sizeof p, "%s/%s", W, rel); for (s = p + strlen(W) + 1; *s; s++) if (*s == '/') { *s = 0; mkdir(p, 0755); *s = '/'; } mkdir(p, 0755); }
static void put(const char *rel, const void *b, size_t n) { char p[1200]; FILE *f; snprintf(p, sizeof p, "%s/%s", W, rel); f = fopen(p, "wb"); if (f) { fwrite(b, 1, n, f); fclose(f); } }
static void puts_(const char *rel, const char *t) { put(rel, t, strlen(t)); }
static char *path(const char *rel) { static char p[8][1200]; static int k; k = (k + 1) & 7; snprintf(p[k], sizeof p[k], "%s/%s", W, rel); return p[k]; }
static void rm(const char *rel) { remove(path(rel)); }

/* INFO.DAT as the installer writes it: 13 flags ('1' = resource file n on the CD), a 16-bit length, the CD's path */
static void info(const char *dir, const char *flags, const char *cdpath)
{
    unsigned char b[64]; size_t n = strlen(cdpath); char rel[300];
    memcpy(b, flags, 13); b[13] = (unsigned char)n; b[14] = 0; memcpy(b + 15, cdpath, n);
    snprintf(rel, sizeof rel, "%s/Info.Dat", dir); put(rel, b, 15 + n);
}
static void game(const char *dir)          /* an installed game with mixed-case names (as copied from elsewhere) */
{
    char rel[300]; int k;
    mkdirs(dir);
    info(dir, "0000000001111", "E:\\RLOFT");
    snprintf(rel, sizeof rel, "%s/levels.DAT", dir); puts_(rel, "levels");
    for (k = 0; k <= 8; k++) { snprintf(rel, sizeof rel, "%s/%s%d", dir, k & 1 ? "res" : "Res", k); puts_(rel, "res"); }
}

/* ------------------------------------------------------------------ the game directory */
static void t_game(void)
{
    char miss[256], rep[2048]; const char *g;
    mkdirs("empty");
    check(!pfl_game_ok(path("empty"), miss, sizeof miss), "an empty directory is no game");
    checks_eq(miss, "INFO.DAT LEVELS.DAT RES0", "an empty directory: the files it lacks");
    game("g1");
    check(pfl_game_ok(path("g1"), miss, sizeof miss), "a game directory with mixed-case names");
    checks_eq(miss, "", "nothing missing");
    rm("g1/res3");
    check(!pfl_game_ok(path("g1"), miss, sizeof miss), "RES3 (INFO.DAT: in the game directory) missing");
    checks_eq(miss, "RES3", "the missing resource file named");
    puts_("g1/RES3", "res");
    info("g1", "0000000000000", "E:\\RLOFT");             /* a full installation: RES9 .. RES12 in the directory too */
    check(!pfl_game_ok(path("g1"), miss, sizeof miss), "a full installation without RES9 .. RES12");
    checks_eq(miss, "RES9 RES10 RES11 RES12", "the resource files INFO.DAT keeps here");
    info("g1", "0000000001111", "E:\\RLOFT");
    game("g2");
    /* the order: --game, the program's directory, the current directory, RAVENLOFT_GAME */
    g = pfl_find_game(path("empty"), path("g1"), path("g2"), path("g2"), rep, sizeof rep);
    checks_eq(tail(g, 1), "empty", "--game wins, even without the game's files");
    check(strstr(rep, "--game") && strstr(rep, "missing INFO.DAT LEVELS.DAT RES0"), "--game without the files: reported");
    g = pfl_find_game(0, path("g1"), path("g2"), 0, rep, sizeof rep);
    checks_eq(tail(g, 1), "g1", "the program's directory first");
    /* a shop's installation: the program beside GAME/RLOFT (and its game.iso) */
    mkdirs("top/GAME"); game("top/GAME/RLOFT"); mkdirs("top/Documentation");
    g = pfl_find_game(0, path("top"), path("empty"), 0, rep, sizeof rep);
    checks_eq(tail(g, 2), "GAME/RLOFT", "the game two directories below the program's directory");
    g = pfl_find_game(0, path("empty"), path("top/GAME"), 0, rep, sizeof rep);
    checks_eq(tail(g, 2), "GAME/RLOFT", "the game one directory below the current directory");
    g = pfl_find_game(0, path("empty"), path("g2"), path("g1"), rep, sizeof rep);
    checks_eq(tail(g, 1), "g2", "then the current directory");
    g = pfl_find_game(0, path("empty"), path("empty"), path("g1"), rep, sizeof rep);
    checks_eq(tail(g, 1), "g1", "then RAVENLOFT_GAME");
    g = pfl_find_game(0, path("empty"), 0, 0, rep, sizeof rep);
    check(g == 0, "no game anywhere");
    check(strstr(rep, "the program's directory") && strstr(rep, "missing INFO.DAT LEVELS.DAT RES0") != 0, "the report names the place and the files");
}

/* ------------------------------------------------------------------ ISO 9660 images, made here */
static unsigned char img[64 * 2048];
static void le32(unsigned char *p, unsigned long v) { p[0] = (unsigned char)v; p[1] = (unsigned char)(v >> 8); p[2] = (unsigned char)(v >> 16); p[3] = (unsigned char)(v >> 24); }
static void be32(unsigned char *p, unsigned long v) { p[3] = (unsigned char)v; p[2] = (unsigned char)(v >> 8); p[1] = (unsigned char)(v >> 16); p[0] = (unsigned char)(v >> 24); }
static int rec(unsigned char *p, const char *name, int dir, unsigned long extent, unsigned long size)
{
    size_t nl = name[0] ? strlen(name) : 1; int len = (int)(33 + nl + (nl % 2 == 0));
    memset(p, 0, (size_t)len);
    p[0] = (unsigned char)len; le32(p + 2, extent); be32(p + 6, extent); le32(p + 10, size); be32(p + 14, size);
    p[18] = 95; p[19] = 6; p[20] = 1; p[21] = 12; p[22] = 0; p[23] = 0;     /* 1995-06-01 12:00:00 */
    p[25] = dir ? 2 : 0; p[28] = 1; p[31] = 1; p[32] = (unsigned char)nl; memcpy(p + 33, name, nl);
    return len;
}
#define RES9_SIZE 5000                       /* three sectors: reads across sector bounds */
static unsigned char res9(unsigned long k) { return (unsigned char)(k * 7 + k / 251); }
/* sectors: 16 PVD, 17 terminator, 18 root, 19 RLOFT, 20..22 RES9, 23 RES10, 24 RES11, 25 RES12, 26 STATUS.ME */
static size_t make_iso(void)
{
    unsigned char *p; int k, o; unsigned long j;
    memset(img, 0, sizeof img);
    p = img + 16 * 2048; p[0] = 1; memcpy(p + 1, "CD001", 5); p[6] = 1; le32(p + 80, 27); be32(p + 84, 27);
    p[128] = 0; p[129] = 8; p[130] = 8; p[131] = 0;                       /* 2048-byte blocks */
    rec(p + 156, "\0", 1, 18, 2048);
    p = img + 17 * 2048; p[0] = 255; memcpy(p + 1, "CD001", 5); p[6] = 1;
    p = img + 18 * 2048; o = 0;
    o += rec(p + o, "\0", 1, 18, 2048); o += rec(p + o, "\1", 1, 18, 2048);
    o += rec(p + o, "RLOFT", 1, 19, 2048); o += rec(p + o, "STATUS.ME;1", 0, 26, 3);
    p = img + 19 * 2048; o = 0;
    o += rec(p + o, "\0", 1, 19, 2048); o += rec(p + o, "\1", 1, 18, 2048);
    o += rec(p + o, "RES10.;1", 0, 23, 5); o += rec(p + o, "RES11.;1", 0, 24, 5); o += rec(p + o, "RES12.;1", 0, 25, 5);
    o += rec(p + o, "RES9.;1", 0, 20, RES9_SIZE);
    for (j = 0; j < RES9_SIZE; j++) img[20 * 2048 + j] = res9(j);
    for (k = 0; k < 3; k++) memcpy(img + (23 + k) * 2048, k == 0 ? "res10" : k == 1 ? "res11" : "res12", 5);
    memcpy(img + 26 * 2048, "ok\n", 3);
    return 27 * 2048;
}
static void put_raw(const char *rel, size_t n, int mode)     /* the same sectors as a raw image (2352 bytes each) */
{
    FILE *f = fopen(path(rel), "wb"); size_t s; unsigned char sec[2352];
    for (s = 0; s < n / 2048; s++) {
        memset(sec, 0, sizeof sec); memset(sec + 1, 0xff, 10);
        sec[12] = (unsigned char)(s / 4500); sec[13] = (unsigned char)(s / 75 % 60); sec[14] = (unsigned char)(s % 75); sec[15] = (unsigned char)mode;
        memcpy(sec + (mode == 2 ? 24 : 16), img + s * 2048, 2048);
        fwrite(sec, 1, sizeof sec, f);
    }
    fclose(f);
}

static void t_iso(void)
{
    struct pfiso *m; struct pfiso_entry e; unsigned char buf[RES9_SIZE + 10]; long n; unsigned long j; int ok;
    size_t sz = make_iso();
    mkdirs("iso"); put("iso/plain.iso", img, sz);
    put_raw("iso/game.gog", sz, 1);
    puts_("iso/game.ins", "FILE \"GAME.GOG\" BINARY\n  TRACK 01 MODE1/2352\n    INDEX 01 00:00:00\n");
    put_raw("iso/xa.bin", sz, 2);                         /* MODE2 form 1, no cue sheet: found by its sync pattern */
    puts_("iso/notiso.iso", "this is no image");
    check(!pfiso_open(path("iso/notiso.iso")), "a file that is no image is refused");
    {
        static const char *const imgs[] = { "iso/plain.iso", "iso/game.ins", "iso/xa.bin" };
        int k;
        for (k = 0; k < 3; k++) {
            char what[200];
            m = pfiso_open(path(imgs[k]));
            snprintf(what, sizeof what, "%s opens", imgs[k]); check(m != 0, what);
            if (!m) continue;
            snprintf(what, sizeof what, "%s: rloft/Res9 found (any case, ';1' and the trailing dot off)", imgs[k]);
            check(pfiso_lookup(m, "rloft/Res9", &e) && !e.dir && e.size == RES9_SIZE, what);
            memset(buf, 0, sizeof buf);
            n = pfiso_read(m, &e, 0, buf, sizeof buf);
            for (ok = n == RES9_SIZE, j = 0; ok && j < RES9_SIZE; j++) ok = buf[j] == res9(j);
            snprintf(what, sizeof what, "%s: RES9's 5000 bytes", imgs[k]); check(ok, what);
            n = pfiso_read(m, &e, 2040, buf, 20);
            for (ok = n == 20, j = 0; ok && j < 20; j++) ok = buf[j] == res9(2040 + j);
            snprintf(what, sizeof what, "%s: a read across a sector bound", imgs[k]); check(ok, what);
            snprintf(what, sizeof what, "%s: STATUS.ME in the root, RLOFT a directory, no RES13", imgs[k]);
            check(pfiso_lookup(m, "STATUS.ME", &e) && e.size == 3 && pfiso_lookup(m, "\\RLOFT\\", &e) && e.dir && !pfiso_lookup(m, "RLOFT/RES13", &e), what);
            pfiso_close(m);
        }
    }
    check(pfiso_probe(path("iso/plain.iso"), "\\RLOFT") && !pfiso_probe(path("iso/plain.iso"), "\\OTHER"), "probe: the image holds \\RLOFT, not \\OTHER");
}

/* ------------------------------------------------------------------ the CD found */
static void t_cd(void)
{
    char out[1100], rep[2048]; int k;
    setenv("RAVENLOFT_MOUNTS", path("media"), 1);          /* not the machine's real mount points */
    mkdirs("media");
    game("c1");
    k = pfl_find_cd(path("c1"), 0, 0, out, sizeof out, rep, sizeof rep);
    check(k == PFL_CD_NONE && !out[0], "no CD anywhere");
    check(strstr(rep, "no sub-directory holding \\RLOFT") && strstr(rep, "the mount points"), "the report names the places");
    k = pfl_find_cd(path("c1"), "/some/where", 0, out, sizeof out, rep, sizeof rep);
    check(k == PFL_CD_IMAGE && !strcmp(out, "/some/where"), "--cd is taken as given");
    k = pfl_find_cd(path("c1"), 0, path("c1"), out, sizeof out, rep, sizeof rep);
    check(k == PFL_CD_DIR && !strcmp(out, path("c1")), "RAVENLOFT_CD is taken as given");
    /* a copy of the CD's files below the game directory (any name, any case) */
    mkdirs("c1/Cd/rloft"); puts_("c1/Cd/rloft/RES9", "9"); puts_("c1/Cd/rloft/res10", "10"); puts_("c1/Cd/rloft/Res11", "11");
    k = pfl_find_cd(path("c1"), 0, 0, out, sizeof out, rep, sizeof rep);
    check(k == PFL_CD_NONE, "a CD copy without RES12 is no CD of this installation");
    puts_("c1/Cd/rloft/RES12", "12");
    k = pfl_find_cd(path("c1"), 0, 0, out, sizeof out, rep, sizeof rep);
    check(k == PFL_CD_DIR && !strcmp(tail(out, 1), "Cd"), "the CD's files in a sub-directory of the game directory");
    /* an image in the game directory: .iso before a cue sheet before a raw image */
    game("c2");
    put("c2/Strahd.ISO", img, make_iso());
    put_raw("c2/game.gog", 27 * 2048, 1); puts_("c2/game.ins", "FILE \"game.gog\" BINARY\n  TRACK 01 MODE1/2352\n    INDEX 01 00:00:00\n");
    k = pfl_find_cd(path("c2"), 0, 0, out, sizeof out, rep, sizeof rep);
    check(k == PFL_CD_IMAGE && !strcmp(tail(out, 1), "Strahd.ISO"), "an .iso image in the game directory");
    rm("c2/Strahd.ISO");
    k = pfl_find_cd(path("c2"), 0, 0, out, sizeof out, rep, sizeof rep);
    check(k == PFL_CD_IMAGE && !strcmp(tail(out, 1), "game.ins"), "GOG's cue sheet (.ins) with its .gog");
    rm("c2/game.ins");
    k = pfl_find_cd(path("c2"), 0, 0, out, sizeof out, rep, sizeof rep);
    check(k == PFL_CD_IMAGE && !strcmp(tail(out, 1), "game.gog"), "a raw image without a cue sheet");
    /* the shops' layout: the image two directories above the game directory (<folder>/game.iso, <folder>/GAME/RLOFT) */
    mkdirs("shop/GAME"); game("shop/GAME/RLOFT");
    k = pfl_find_cd(path("shop/GAME/RLOFT"), 0, 0, out, sizeof out, rep, sizeof rep);
    check(k == PFL_CD_NONE && strstr(rep, "RLOFT/../.."), "no image above the game directory: the report names the directories above");
    put("shop/game.iso", img, make_iso());
    k = pfl_find_cd(path("shop/GAME/RLOFT"), 0, 0, out, sizeof out, rep, sizeof rep);
    check(k == PFL_CD_IMAGE && !strcmp(tail(out, 1), "game.iso") && strstr(out, "RLOFT/../../game.iso"), "an image two directories above the game directory");
    rm("shop/game.iso");
    /* a mounted CD (a mount point two levels down, as /media/USER/LABEL) */
    game("c3");
    mkdirs("media/user/RAVENLOFT/RLOFT"); for (k = 9; k <= 12; k++) { char r[200]; snprintf(r, sizeof r, "media/user/RAVENLOFT/RLOFT/RES%d", k); puts_(r, "x"); }
    k = pfl_find_cd(path("c3"), 0, 0, out, sizeof out, rep, sizeof rep);
    check(k == PFL_CD_DIR && !strcmp(tail(out, 2), "user/RAVENLOFT"), "a mounted CD");
    unsetenv("RAVENLOFT_MOUNTS");
}

/* ------------------------------------------------------------------ the DOS file model: names, the image drive */
static int find_all(const char *pat, unsigned attr, char *out, size_t n)   /* "NAME:size NAME:size ..." */
{
    struct find_t f; unsigned r; int count = 0;
    out[0] = 0;
    for (r = _dos_findfirst(pat, attr, &f); !r; r = _dos_findnext(&f), count++)
        snprintf(out + strlen(out), n - strlen(out), "%s%s:%u%s", count ? " " : "", f.name, f.size, f.attrib & 0x10 ? "d" : "");
    return count;
}
static void t_dosfs(void)
{
    char buf[RES9_SIZE + 10], list[512]; int fd, n, ok, j; struct stat st; char home[1024];
    game("d1"); mkdirs("d1/Save01"); puts_("d1/Save01/save.Dat", "saved"); puts_("d1/Colors", "pal");
    if (!getcwd(home, sizeof home) || chdir(path("d1"))) { check(0, "chdir into the game directory"); return; }
    /* drive D: is the start directory (the game directory), as under the SDL program */
    fd = port_open("SAVE01\\SAVE.DAT", O_RDONLY | PORT_O_BINARY);
    n = fd >= 0 ? port_read(fd, buf, sizeof buf) : -1; if (fd >= 0) port_close(fd);
    check(n == 5 && !memcmp(buf, "saved", 5), "SAVE01\\SAVE.DAT opens the file save.Dat in Save01");
    fd = port_open("save01\\Save.Dat", O_RDONLY | PORT_O_BINARY); if (fd >= 0) port_close(fd);
    check(fd >= 0, "any case of the DOS name");
    check(port_access("COLORS.", 0) == 0 && port_access("D:\\levels.dat", 0) == 0 && port_access("INFO.DAT", 0) == 0, "COLORS. (empty extension), D:\\levels.dat, INFO.DAT");
    fd = port_creat("SAVE01\\NEW.DAT", 0); if (fd >= 0) { port_write(fd, "n", 1); port_close(fd); }
    check(fd >= 0 && !stat(path("d1/Save01/NEW.DAT"), &st), "a new file in the existing Save01, its name upper case");
    find_all("SAVE01\\*.*", 0, list, sizeof list);
    checks_eq(list, "NEW.DAT:1 SAVE.DAT:5", "the search lists DOS names, sorted");
    check(port_chdir("save01") == 0 && port_chdir("..") == 0, "chdir into Save01 by another case and back");
    /* the CD image as drive E: */
    mkdirs("cdimg"); put("cdimg/x.iso", img, make_iso());
    check(pfiso_mount(4, path("cdimg/x.iso")), "the image mounted as E:");
    fd = port_open("E:\\RLOFT\\RES9", O_RDONLY | PORT_O_BINARY);
    n = fd >= 0 ? port_read(fd, buf, sizeof buf) : -1;
    for (ok = n == RES9_SIZE, j = 0; ok && j < RES9_SIZE; j++) ok = (unsigned char)buf[j] == res9((unsigned long)j);
    check(ok, "E:\\RLOFT\\RES9 read from the image");
    if (fd >= 0) { check(lseek(fd, 4096, SEEK_SET) == 4096 && port_read(fd, buf, 4) == 4 && (unsigned char)buf[0] == res9(4096), "a seek in it"); port_close(fd); }
    fd = port_open("e:\\rloft\\res12.", O_RDONLY | PORT_O_BINARY);
    n = fd >= 0 ? port_read(fd, buf, sizeof buf) : -1; if (fd >= 0) port_close(fd);
    check(n == 5 && !memcmp(buf, "res12", 5), "e:\\rloft\\res12. (case, trailing dot)");
    check(port_open("E:\\RLOFT\\RES13", O_RDONLY | PORT_O_BINARY) < 0, "a file the image does not hold");
    check(port_open("E:\\RLOFT\\NEW", O_RDWR | O_CREAT | PORT_O_BINARY, 0666) < 0 && port_open("E:\\RLOFT\\RES9", O_RDWR | PORT_O_BINARY) < 0, "the CD is read-only");
    find_all("E:\\RLOFT\\*.*", 0x10, list, sizeof list);
    checks_eq(list, ".:0d ..:0d RES10:5 RES11:5 RES12:5 RES9:5000", "the image's directory listed by the search (no copy)");
    find_all("E:\\RLOFT\\RES1?", 0, list, sizeof list);
    checks_eq(list, "RES10:5 RES11:5 RES12:5", "a wildcard search on the image");
    find_all("E:\\*.*", 0x10, list, sizeof list);
    checks_eq(list, "RLOFT:0d STATUS.ME:3", "the image's root");
    check(port_chdir("E:\\RLOFT") == 0, "chdir on the image drive");
    fd = port_open("E:RES10", O_RDONLY | PORT_O_BINARY);
    n = fd >= 0 ? port_read(fd, buf, sizeof buf) : -1; if (fd >= 0) port_close(fd);
    check(n == 5 && !memcmp(buf, "res10", 5), "E:RES10 relative to E:'s current directory");
    port_getcwd(list, sizeof list);
    checks_eq(list, "D:\\", "the current drive stays the game directory's");
    if (chdir(home)) { }
}

int main(int argc, char **argv)
{
    char *w = argc < 2 ? 0 : realpath(argv[1], 0);      /* realpath into W itself needs PATH_MAX bytes (glibc's fortified check) */
    if (!w || strlen(w) >= sizeof W) { fprintf(stderr, "usage: t_locate WORKDIR\n"); return 2; }
    strcpy(W, w); free(w);
    t_game();
    t_iso();
    t_cd();
    t_dosfs();
    printf("t_locate: %d checks, %d failed\n", checks, failed);
    return failed != 0;
}
