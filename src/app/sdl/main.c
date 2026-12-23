/* @host */
/* main.c - the SDL3 program: CODE.1 and CODE.2 in one process on the modern backend (phase 5, lane 5.F; docs/RUNNING.md,
   docs/REFACTOR.md 6.6 "Status: 5.F").  It takes the place of the DOS launcher R.EXE and keeps its contract (read from
   the launcher of the game's release):
     a 256-byte configuration block, zero, whose address the programs get as their one argument in decimal;
     the directories WORK and AUTOMAPS made in the game directory;
     the work directory emptied (lane 5.Q: R.EXE goes into WORK, deletes every file by the FCB request "???????????"
     and goes back; "Cannot find WORK subdirectory" when it cannot enter it) at the start, after every run of CODE.2
     and at the end - the game keeps the levels the party has seen there (WORK\LEVnnn.DAT, read in place of
     LEVELS.DAT's level), so a new game must not find the last session's;
     CODE.2 first; its exit code 10 runs CODE.1 (character creation), whose exit code 10 runs CODE.2 again; CODE.2's
     exit code 12 (the party's death, the end of the story) deletes CHARS and runs CODE.2 again; any other exit code
     ends the loop, CHARS is deleted and the program ends with that code.
   The two programs are linked side by side (tools/port/sdlprog.py: each one's objects in one relocatable object with
   only its entry and data bounds global) and run one after the other on the game's thread (src/platform/sdl/prog.c);
   the process's main thread is SDL's (src/platform/sdl/sdl.c).  What R.EXE leaves to SOUND.CFG this program puts into
   the block itself unless --sound-cfg: the game's FM music and digital effects (the configuration's "read" flag set, so
   the programs do not read SOUND.CFG), played by the portable audio engine.  The game's files are those of the game
   directory (drive D:, the current directory, as under DOS), the CD's at the drive letter its INFO.DAT names.
   Options (also RAVENLOFT_GAME / RAVENLOFT_CD in the environment):
     --game DIR      the game directory (the installed files: RES*, LEVELS.DAT, INFO.DAT, SAMPLE.AD, the A32*.DLL ...;
                     the game writes its saves, WORK and AUTOMAPS there)
     --cd DIR        the CD's files (the speech; the disk check)
     --scale N       window size: N times 640 x 400 (or 640 x 480 with --aspect 4:3); default 2
     --aspect 4:3    show the 4:3 picture of a VGA monitor (default: square pixels, integer scaling)
     --fullscreen    --opl2 (Ad Lib / Sound Blaster FM instead of OPL3)   --no-sound   --sound-cfg (the game's SOUND.CFG)
   For the tests (tools/port/sdltest.py): --lockstep SCRIPT (src/platform/sdl/script.c), --block OFF:VAL,...
   (configuration bytes, hex), --only N (one run of CODE.N).
   Lane 6.B, the drop-in program (docs/RUNNING.md): with no --game the game directory is the program's own directory,
   else the current directory, else RAVENLOFT_GAME - the first that holds the installed game (src/app/sdl/locate.c); with
   no --cd the CD is found (a sub-directory or a CD image in the game directory - src/platform/host/isofs.c reads the
   image - or the drive / mount point INFO.DAT names); --no-cd runs without one, as the DOS program with an empty drive.
   An optional RAVENLOFT.INI in the game directory holds options, one per line without the dashes ("scale 3",
   "fullscreen", "aspect 4:3", "opl2", "no-sound", "sound-cfg", "cd PATH"); the command line wins.  Alt+Enter switches
   between the window and full screen (src/platform/sdl/sdl.c).
   Lane 6.H (FIX_B1131 only, docs/RUNNING.md "Controls"): the game pad's settings - --pad-deadzone N (raw units of an
   axis, 0 .. 32000; default 8000), --pad-forward N, --pad-turn N, --pad-strafe N (the speeds at full deflection, -1000 ..
   1000; defaults 120, 160, 160: a negative one turns the axis round), --pad-attack BUTTON (a, b, x, y, back, guide,
   start, ls, rs, lb, rb, up, down, left, right, lt, rt; default x) - also in RAVENLOFT.INI ("pad-deadzone 6000").
   Lane 6.J: --pad-interact BUTTON (default a), --pad-prev / --pad-next (lb, rb: the interact focus left / right),
   --pad-member1 .. --pad-member4 (left, up, down, right: who takes an item in the pick-up chooser), --pad-step-delay N
   (0 .. 100 world steps, default 5; 0: a stick held in step movement acts once), --pad-step-repeat N (1 .. 100, default
   1), --pad-hold N (1 .. 100 world steps the interact button is held for the chooser, default 4).
   Lane 6.K: --pad-use BUTTON (default rs - the right stick pressed; y before v2.0.0: tap uses the one usable item held, hold opens the Items wheel), --pad-left-hand /
   --pad-right-hand BUTTON (lt, rt: with the Weapons wheel open, the pointed weapon into that hand), --pad-pause 0|1
   (default 1: the world stops while a wheel or the pick-up chooser is open; 0: it runs).
   Lane 6.L: --pad-cast BUTTON (default b: tap casts the last spell cast again, hold opens the Spells wheel); pad-pause
   also holds the world while a spell's or an item's target is picked.
   Lane 6.N: --pad-inventory BUTTON (default back: opens the inventory screen, and leaves it as B does), --pad-sheet /
   --pad-sheet-all BUTTON (y, ls: the character sheet or the pack of the highlighted member / of all), --pad-doll-order
   0|1 (default 0: the paper doll's highlight goes to the nearest slot in the pushed direction; 1: up / down step through
   the slots in a fixed order).  On the inventory screen the attack button equips, use marks a favourite, left-hand drops,
   right-hand throws.
   Lane 6.O: --pad-menu BUTTON (default start: the menu bar; on the game's own screens - include/engpad.h - the same button
   closes the menu bar, skips a film and ends a typed entry).
   Lane 6.Q: --pad-marker 0|1 (default 0: the interact focus is not marked in the 3D view - a marker gave secret buttons
   away; 1: the game's hand cursor shape drawn on it, as lane 6.J built it).
   Lane 6.R: --pad-aim N (default 28, 0 .. 128): A acts on a switch or a door only when its hit area lies within N picture
   columns of the 3D view's middle (the owner's "only when aimed": a switch that the wall's picture hides is found as
   with the mouse, by pointing at it).
   With FIX_B1130: --present N (RAVENLOFT.INI "present 0"): RAVENLOFT_PRESENT for the frames between the world steps
   (0 off; in real time on by default) - the environment wins.
*/
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <ctype.h>
#include <pthread.h>
#include <signal.h>
#include <sys/stat.h>
#include <dirent.h>
#include <errno.h>
#include <SDL3/SDL.h>
#include "machine.h"
#include "locate.h"
#include "isofs.h"
#include "fixes.h"
#if FIX_B1131
#include "pf_pad.h"                             /* lane 6.J: the settings' defaults */
#endif

struct pfm_prog { int (*entry)(int, char **); unsigned char *start, *end, *copy; };
extern int pfm_prog_run(int prog, struct pfm_prog *p, int argc, char **argv);
extern int pfprog1_main(int, char **), pfprog2_main(int, char **);
extern unsigned char __pfprog1_data_start[], __pfprog1_data_end[], __pfprog2_data_start[], __pfprog2_data_end[];
extern int pfsdl_init(const char *title, int scale, int aspect, int fullscreen), pfsdl_audio_init(int opl2);
extern void pfsdl_loop(void), pfsdl_game_done(void), pfsdl_quit(void), pfsdl_script_start(void), pfsdl_script_log(const char *);
extern int pfsdl_script_load(const char *path);
extern void pfsdl_script_new_run(void);
extern void pfsdl_audio_program_start(const unsigned char *config);
extern void pf_dosfs_mount(int drive, const char *dir);

static struct pfm_prog progs[3] = { { 0, 0, 0, 0 },
    { pfprog1_main, __pfprog1_data_start, __pfprog1_data_end, 0 }, { pfprog2_main, __pfprog2_data_start, __pfprog2_data_end, 0 } };
static unsigned char block[256];
static int only, exit_code, lockstep;

/* the sound part of the block, as the game's set-up program writes SOUND.CFG (include/records.h struct game_config):
   a device (word +8, not 0x71 "none"), a digital driver (+0x14, its file +0x24: the Sound Blaster's), the FM music
   driver (+0x16: Sound Blaster Pro 2 FM, OPL3; or the Sound Blaster's, OPL2) and the music kind +0x32 = 2 (FM: the
   standard songs and the timbres of SAMPLE.AD; 3 / 4 are MT-32 / General MIDI), then the "read" flags +0x64 / +0x66 */
static void sound_block(int opl2)
{
    static const short ports[4] = { 0x220, 7, 1, 0 };
    int k;
    for (k = 0; k < 4; k++) { block[2 * k] = (unsigned char)ports[k]; block[2 * k + 1] = (unsigned char)(ports[k] >> 8); }
    block[8] = 0x70;
    for (k = 0; k < 4; k++) { block[0x0a + 2 * k] = (unsigned char)ports[k]; block[0x0b + 2 * k] = (unsigned char)(ports[k] >> 8); }
    block[0x14] = 1;
    strcpy((char *)block + 0x16, opl2 ? "A32SBFM.DLL" : "A32SP2FM.DLL");
    strcpy((char *)block + 0x24, "A32SBDG.DLL");
    block[0x32] = 2;
    block[0x64] = 1; block[0x66] = 1;
}

/* lane 5.Q: R.EXE's clean-up of the work directory (its function at 0x2558 of the release's launcher): chdir WORK, the
   FCB delete (int 21h 13h) with drive 0 and eleven '?', chdir ".." - here on the DOS-name layer the game's own calls use
   (src/platform/host/dosfs.c, drive D: the game directory).  In lock step the files are logged first (the tests compare
   what CODE.2 left there, as `file after CODE.1` does for CHARS, which the launcher deletes too). */
extern int port_chdir(const char *path), port_mkdir(const char *path), port_unlink(const char *path);
extern void fcb_delete(const char *fcb);
static void work_log(void)
{
    DIR *d = opendir("WORK"); struct dirent *e; char names[64][16]; int n = 0, k, j;
    if (!d) return;
    while ((e = readdir(d)) != 0 && n < 64) if (e->d_name[0] != '.' && strlen(e->d_name) < 16) strcpy(names[n++], e->d_name);
    closedir(d);
    for (k = 1; k < n; k++) for (j = k; j > 0 && strcmp(names[j - 1], names[j]) > 0; j--) { char t[16]; strcpy(t, names[j]); strcpy(names[j], names[j - 1]); strcpy(names[j - 1], t); }
    for (k = 0; k < n; k++) {
        char path[32], line[128]; FILE *f; static unsigned char buf[1 << 20]; size_t m;
        snprintf(path, sizeof path, "WORK/%.15s", names[k]);
        if (!(f = fopen(path, "rb"))) continue;
        m = fread(buf, 1, sizeof buf, f); fclose(f);
        snprintf(line, sizeof line, "file after CODE.2: file %.31s bytes=%lu crc=%08lx", path, (unsigned long)m, pfm_crc32(0, buf, m));
        pfsdl_script_log(line);
    }
}
static void work_clear(void)
{
    static const char request[12] = { 0, '?', '?', '?', '?', '?', '?', '?', '?', '?', '?', '?' };
    if (port_chdir("WORK")) { printf("Cannot find WORK subdirectory\n"); return; }
    fcb_delete(request);
    port_chdir("..");
}

static void work_done(void) { if (lockstep) work_log(); work_clear(); }

static int run(int prog)
{
    char arg[24], name[8], line[64]; char *av[3]; int rc;
    snprintf(arg, sizeof arg, "%lu", (unsigned long)block);
    snprintf(name, sizeof name, "code.%d", prog);
    av[0] = name; av[1] = arg; av[2] = 0;
    pfsdl_audio_program_start(block);
    if (lockstep) {
        char bl[600]; int k, n = 0;
        pfsdl_script_new_run();
        for (k = 0; k < 256; k++) if (block[k]) n += snprintf(bl + n, sizeof bl - (size_t)n, "%s%02x:%x", n ? "," : "", k, block[k]);
        snprintf(line, sizeof line, "run CODE.%d", prog); pfsdl_script_log(line);
        if (n) { char l2[640]; snprintf(l2, sizeof l2, "block %s", bl); pfsdl_script_log(l2); }
    }
    rc = pfm_prog_run(prog, &progs[prog], 2, av);
#if FIX_B1131                                   /* (the overlay is the game pad's: the default build has none, events.c no pfm_overlay_clear) */
    pfm_overlay_clear();                        /* what the program left set (the title menu's highlight on game_exit) */
#endif
    if (lockstep) {                             /* the tests: the exit code, the files the fake runs report */
        FILE *f;
        snprintf(line, sizeof line, "exit CODE.%d %02x", prog, rc); pfsdl_script_log(line);
        if (getenv("RAVENLOFT_HEAP_LOG") && (f = fopen("/proc/self/status", "r")) != 0) {   /* the tests' leak check (Linux) */
            char l2[128]; long kb = -1;
            while (fgets(l2, sizeof l2, f)) if (!strncmp(l2, "VmRSS:", 6)) kb = atol(l2 + 6);
            fclose(f);
            snprintf(line, sizeof line, "rss %ld kB", kb); pfsdl_script_log(line);
        }
        if (prog == 1 && (f = fopen("CHARS", "rb")) != 0) {
            static unsigned char buf[65536]; size_t n = fread(buf, 1, sizeof buf, f); char l2[96];
            fclose(f);
            snprintf(l2, sizeof l2, "file after CODE.1: file CHARS bytes=%lu crc=%08lx", (unsigned long)n, pfm_crc32(0, buf, n));
            pfsdl_script_log(l2);
        }
    }
    return rc;
}

static void *game(void *arg)
{
    int rc = 10;
    (void)arg;
    pfm_bind_game_thread();
    {
    int cycle, cycles = lockstep && getenv("RAVENLOFT_CYCLES") ? atoi(getenv("RAVENLOFT_CYCLES")) : 1;   /* the tests' leak check */
    static unsigned char block0[256];
    memcpy(block0, block, sizeof block);
    for (cycle = 0; cycle < cycles; cycle++) {
        memcpy(block, block0, sizeof block);    /* a new start of the game: R.EXE's block as at its start */
        rc = 10;
        work_clear();                               /* R.EXE: WORK emptied before the first run */
        if (only) { rc = run(only); if (only == 2) work_done(); }
        else {
            while (rc == 10) {                          /* R.EXE */
                rc = run(2);
                work_done();                            /* R.EXE: after every run of CODE.2 */
                if (rc == 10) rc = run(1);
                else if (rc == 12) { port_unlink("CHARS"); rc = 10; }
            }
        }
        work_clear();                               /* R.EXE: and at the end, before CHARS goes */
        if (!only) port_unlink("CHARS");
    }
    }
    exit_code = rc;
    pfsdl_game_done();
    return 0;
}

/* RAVENLOFT_STATS=FILE (lane 5.G, the real-time tests: tools/port/sdltest.py --rt): what the machine measured, at the
   process's end */
static void write_stats(void)
{
    FILE *f = fopen(getenv("RAVENLOFT_STATS"), "w"); int k; static const char *const kind[3] = { "timer", "key", "mouse" };
    extern double pfsdl_wall_seconds(void);
    if (!f) return;
    fprintf(f, "delivery %s\nwall_s %.3f\n", pfm_delivery() == PFM_DELIVER_SYNC ? "sync" : "signal", pfsdl_wall_seconds());
    for (k = 0; k < 3; k++)
        fprintf(f, "%s posted %lu dispatched %lu dropped %lu late %lu latency_max_us %llu latency_mean_us %llu\n", kind[k],
                pfm_stats.posted[k], pfm_stats.dispatched[k], pfm_stats.dropped[k], pfm_stats.late[k], pfm_stats.latency_max_ns[k] / 1000,
                pfm_stats.dispatched[k] ? pfm_stats.latency_sum_ns[k] / pfm_stats.dispatched[k] / 1000 : 0ULL);
    fprintf(f, "reentries %lu\nsafety_net %lu\naudio callbacks %lu wait_max_us %llu hold_max_us %llu\nexit %d\n", pfm_stats.reentries,
            pfm_stats.safety_net, pfm_stats.audio_callbacks, pfm_stats.audio_wait_max_ns / 1000, pfm_stats.audio_hold_max_ns / 1000, exit_code);
    fclose(f);
}

static void usage(void)
{
    fprintf(stderr, "usage: ravenloft [--game DIR] [--cd DIR|IMAGE] [--no-cd] [--scale N] [--aspect 4:3] [--fullscreen] [--opl2] [--no-sound] [--sound-cfg] [--irq sync|signal]\n"
                    "  with no --game: the program's directory, the current directory, RAVENLOFT_GAME; with no --cd: found (RAVENLOFT_CD);\n"
                    "  RAVENLOFT.INI in the game directory: the same options, one per line, without the dashes (docs/RUNNING.md)\n");
    exit(2);
}

/* lane 6.B: the program's own directory (SDL's base path, without its trailing separator), or 0 */
static char *exe_dir(void)
{
    const char *b = SDL_GetBasePath(); char *d; size_t n;
    if (!b || !*b) return 0;
    d = strdup(b); n = strlen(d);
    while (n > 1 && (d[n - 1] == '/' || d[n - 1] == '\\')) d[--n] = 0;
    return d;
}

/* lane 6.B: RAVENLOFT.INI of the game directory (any case): its lines as options ("scale 3" -> --scale 3); returns the
   number of words put into av (at most max), the words allocated */
static int ini_options(const char *gamedir, char **av, int max)
{
    char p[1100], line[512]; FILE *f; int n = 0;
    if (!pfl_resolve(gamedir, "RAVENLOFT.INI", p, sizeof p) || !(f = fopen(p, "r"))) return 0;
    while (fgets(line, sizeof line, f) && n + 2 <= max) {
        char *k = line, *v, *e;
        while (*k == ' ' || *k == '\t') k++;
        if (!*k || *k == '#' || *k == ';' || *k == '\r' || *k == '\n') continue;
        for (e = k + strlen(k); e > k && (e[-1] == '\r' || e[-1] == '\n' || e[-1] == ' ' || e[-1] == '\t'); ) *--e = 0;
        for (v = k; *v && *v != ' ' && *v != '\t' && *v != '='; v++) ;
        if (*v) { *v++ = 0; while (*v == ' ' || *v == '\t' || *v == '=') v++; }
        av[n] = malloc(strlen(k) + 3); sprintf(av[n++], "--%s", k);
        if (*v) av[n++] = strdup(v);
    }
    fclose(f);
    return n;
}

/* the options of the command line (pass 0) and, behind them, of RAVENLOFT.INI (pass 1: what the command line set stays) */
struct opts { const char *game, *cd, *script, *blk, *irq; int scale, aspect, fullscreen, opl2, nosound, soundcfg, nocd, cd_ini; int set[48];
#if FIX_B1130 && FIX_B1124
              const char *present;      /* lane 6.H: --present N (RAVENLOFT.INI "present 0"): RAVENLOFT_PRESENT */
#endif
#if FIX_B1131
              int pad[PFM_PAD_SETTINGS];  /* lane 6.H: dead zone, forward, turn, strafe, the attack button's mask; lane 6.J: the
                                           interact, focus-left / -right, member 1 .. 4 buttons, step repeat delay / rate, hold;
                                           lane 6.K: the use, left-hand, right-hand buttons, the pause option;
                                           lane 6.L: the cast button; lane 6.N: the inventory, sheet and sheet-all buttons,
                                           the doll order; lane 6.O: the menu buttons; lane 6.Q: the focus marker; lane 6.R: the aim
                                           (src/platform/sdl/machine.h PFM_PAD_SETTINGS) */
#endif
            };
#if FIX_B1131
/* lane 6.H: a pad setting's value - a number in lo .. hi, or (attack; lane 6.J: settings 4 .. 11) a button's name; -99999
   when it is no such value */
static const char *const pad_words[PFM_PAD_SETTINGS] = { "deadzone", "forward", "turn", "strafe", "attack", "interact", "prev", "next",
    "member1", "member2", "member3", "member4", "step-delay", "step-repeat", "hold", "use", "left-hand", "right-hand", "pause", "cast",
    "inventory", "sheet", "sheet-all", "doll-order", "menu", "marker", "aim" };
static int pad_value(int which, const char *v)
{
    static const char *const names[] = { "a", "b", "x", "y", "back", "guide", "start", "ls", "rs", "lb", "rb", "up", "down", "left", "right", "", "lt", "rt", 0 };
    static const int lo[PFM_PAD_SETTINGS] = { 0, -1000, -1000, -1000, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 },
                     hi[PFM_PAD_SETTINGS] = { 32000, 1000, 1000, 1000, 0, 0, 0, 0, 0, 0, 0, 0, 100, 100, 100, 0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 1, 128 };
    char *e; long n; int k;
    if ((which >= 4 && which <= 11) || (which >= 15 && which <= 17) || (which >= 19 && which <= 22) || which == 24) {   /* lane 6.K: use, left-hand,
                                                   right-hand; 6.L: cast; 6.N: inventory, sheet, sheet-all; 6.O: menu
                                                   (6.Q's marker is a number, 0 .. 1; 6.R's aim
                                                   0 .. 128) */
        for (k = 0; names[k]; k++) if (names[k][0] && !strcmp(v, names[k])) return 1 << k;
        return -99999;
    }
    n = strtol(v, &e, 10);
    if (*e || e == v || n < lo[which] || n > hi[which]) return -99999;
    return (int)n;
}
#endif
static void options(struct opts *o, int argc, char **argv, int ini)
{
    int k;
    for (k = ini ? 0 : 1; k < argc; k++) {
        const char *a = argv[k], *v = k + 1 < argc ? argv[k + 1] : 0;
#define SET(i, stmt) do { if (!ini || !o->set[i]) { stmt; } o->set[i] = 1; } while (0)
        if (!strcmp(a, "--game") && v && !ini) SET(0, o->game = argv[++k]);
        else if (!strcmp(a, "--cd") && v) { k++; SET(1, (o->cd = argv[k], o->cd_ini = ini)); }
        else if (!strcmp(a, "--scale") && v) { k++; SET(2, o->scale = atoi(argv[k])); }
        else if (!strcmp(a, "--aspect") && v) { k++; SET(3, o->aspect = !strcmp(argv[k], "4:3")); }
        else if (!strcmp(a, "--fullscreen")) SET(4, o->fullscreen = 1);
        else if (!strcmp(a, "--opl2")) SET(5, o->opl2 = 1);
        else if (!strcmp(a, "--no-sound")) SET(6, o->nosound = 1);
        else if (!strcmp(a, "--sound-cfg")) SET(7, o->soundcfg = 1);
        else if (!strcmp(a, "--no-cd")) SET(8, o->nocd = 1);
        else if (!strcmp(a, "--lockstep") && v && !ini) o->script = argv[++k];
        else if (!strcmp(a, "--block") && v && !ini) o->blk = argv[++k];
        else if (!strcmp(a, "--only") && v && !ini) only = atoi(argv[++k]);
        else if (!strcmp(a, "--irq") && v) { k++; SET(9, o->irq = argv[k]); }
#if FIX_B1130 && FIX_B1124
        else if (!strcmp(a, "--present") && v) { k++; SET(15, o->present = argv[k]); }   /* lane 6.H: FIX_B1130's frames between the steps */
#endif
#if FIX_B1131
        else if (!strncmp(a, "--pad-", 6) && v) {   /* lane 6.H: the game pad's settings */
            int i, x;
            for (i = 0; i < PFM_PAD_SETTINGS && strcmp(a + 6, pad_words[i]); i++) ;
            if (i == PFM_PAD_SETTINGS) { if (ini) fprintf(stderr, "ravenloft: RAVENLOFT.INI: %s is not an option here (ignored)\n", a); else usage(); continue; }
            k++;
            if ((x = pad_value(i, argv[k])) == -99999) { fprintf(stderr, "ravenloft: %s %s: not a value of the option (ignored)\n", a, argv[k]); continue; }
            SET(16 + i, o->pad[i] = x);
        }
#endif
        else if (ini) fprintf(stderr, "ravenloft: RAVENLOFT.INI: %s is not an option here (ignored)\n", a);
        else usage();
#undef SET
    }
}

/* an absolute path (the CD's is taken before the change into the game directory) */
static char *absolute(const char *p)
{
#if defined(_WIN32)
    return _fullpath(0, p, 0);
#else
    return realpath(p, 0);
#endif
}

int main(int argc, char **argv)
{
    struct opts o; const char *gamedir, *cd, *script, *blk, *irq; char *base, here[1024], report[2048], cdpath[1100]; int cdkind;
    int scale, aspect, fullscreen, opl2, nosound, soundcfg; pthread_t t; pthread_attr_t at;
    memset(&o, 0, sizeof o); o.scale = 2; o.irq = getenv("RAVENLOFT_IRQ");
#if FIX_B1131
    {   /* include/pf_pad.h's defaults */
        static const int d[PFM_PAD_SETTINGS] = { PF_PAD_DEADZONE, PF_PAD_FORWARD, PF_PAD_TURN, PF_PAD_STRAFE, PF_PAD_ATTACK, PF_PAD_INTERACT, PF_PAD_PREV,
            PF_PAD_NEXT, PF_PAD_MEMBER1, PF_PAD_MEMBER2, PF_PAD_MEMBER3, PF_PAD_MEMBER4, PF_PAD_STEP_DELAY, PF_PAD_STEP_REPEAT, PF_PAD_HOLD,
            PF_PAD_USE, PF_PAD_LHAND, PF_PAD_RHAND, PF_PAD_PAUSE, PF_PAD_CAST, PF_PAD_INVENTORY, PF_PAD_SHEET, PF_PAD_SHEET_ALL, PF_PAD_DOLL_ORDER, PF_PAD_MENU,
            PF_PAD_MARKER, PF_PAD_AIM };
        memcpy(o.pad, d, sizeof o.pad);
    }
#endif
    options(&o, argc, argv, 0);
    /* lane 6.B: the game directory - --game, the program's directory, the current one, RAVENLOFT_GAME */
    base = exe_dir();
    gamedir = pfl_find_game(o.game, base, getcwd(here, sizeof here) ? here : 0, getenv("RAVENLOFT_GAME"), report, sizeof report);
    if (!gamedir) {
        fprintf(stderr, "ravenloft: the game's files were not found.  Looked for INFO.DAT, LEVELS.DAT, RES0 and the RES files INFO.DAT keeps\n"
                        "in the game directory (names in any case) in:\n%s"
                        "Copy this program into the installed game's directory (where CODE.1, CODE.2 and R.EXE are), or start it with\n"
                        "--game DIR (or RAVENLOFT_GAME=DIR).\n", report);
        return 2;
    }
    if (o.game && report[0]) fprintf(stderr, "ravenloft: %s does not look like the installed game:\n%s", gamedir, report);
    {   /* RAVENLOFT.INI: options behind the command line's */
        char *iv[64]; int n = ini_options(gamedir, iv, 64);
        if (n) options(&o, n, iv, 1);
    }
    if (o.cd && o.cd_ini && o.cd[0] != '/' && !(isalpha((unsigned char)o.cd[0]) && o.cd[1] == ':')) {   /* RAVENLOFT.INI's cd: below the game directory */
        char *j = malloc(strlen(gamedir) + strlen(o.cd) + 2); sprintf(j, "%s/%s", gamedir, o.cd); o.cd = j;
    }
    script = o.script; blk = o.blk; irq = o.irq;
    scale = o.scale; aspect = o.aspect; fullscreen = o.fullscreen; opl2 = o.opl2; nosound = o.nosound; soundcfg = o.soundcfg;
    /* the CD: explicit (--cd, RAVENLOFT_CD), else found (src/app/sdl/locate.c); none: as the DOS program with an empty drive */
    cdkind = o.nocd ? PFL_CD_NONE : pfl_find_cd(gamedir, o.cd, o.cd ? 0 : getenv("RAVENLOFT_CD"), cdpath, sizeof cdpath, report, sizeof report);
    cd = 0;
    if (cdkind != PFL_CD_NONE && !(cd = absolute(cdpath))) { fprintf(stderr, "ravenloft: the CD %s: %s\n", cdpath, strerror(errno)); return 2; }   /* before the change of directory */
    if (script && !(script = absolute(script))) { perror("--lockstep"); return 2; }
    if (chdir(gamedir)) { perror(gamedir); return 2; }
    fprintf(stderr, "ravenloft: the game in %s\n", gamedir);
    if (cd) {                                   /* the CD at the drive letter of INFO.DAT's path ("E:\RLOFT") */
        struct pfl_info inf; int drive = pfl_info(".", &inf) && inf.drive >= 0 ? inf.drive : 4;
        if (cdkind == PFL_CD_IMAGE) {           /* lane 6.B: a CD image, read in place (src/platform/host/isofs.c) */
            if (!pfiso_mount(drive, cd)) { fprintf(stderr, "ravenloft: %s is no CD image this program reads (ISO 9660: .iso, .cue / .ins with its .bin / .gog)\n", cd); return 2; }
        } else pf_dosfs_mount(drive, cd);
        fprintf(stderr, "ravenloft: the CD (%s) at %c: from %s\n", cdkind == PFL_CD_IMAGE ? "image" : "directory", 'A' + drive, cd);
    } else if (o.nocd) fprintf(stderr, "ravenloft: no CD (--no-cd): the game runs as with an empty CD drive\n");
    else fprintf(stderr, "ravenloft: no CD found - the game runs as with an empty CD drive.  Looked at:\n%s"
                         "Put the CD's files or its image (.iso, .cue) into the game directory, or start with --cd DIR|IMAGE.\n", report);
    port_mkdir("WORK"); port_mkdir("AUTOMAPS");    /* lane 6.B: through the DOS names (a copied folder's "work" is WORK) */
    lockstep = script != 0;
    if (nosound && !lockstep) { block[8] = 0x71; block[0x64] = block[0x66] = 1; }   /* device "none", SOUND.CFG not read */
    else if (!soundcfg && !lockstep) sound_block(opl2);
    if (blk) {
        const char *p = blk;
        while (*p) { unsigned o, v; int used; if (sscanf(p, "%x:%x%n", &o, &v, &used) != 2) break; if (o < sizeof block) block[o] = (unsigned char)v; p += used; if (*p == ',') p++; }
    }
#if FIX_B1130 && FIX_B1124
    /* lane 6.H: the frames between the world steps (src/platform/native/video.c reads RAVENLOFT_PRESENT): the option or
       RAVENLOFT.INI's "present N" sets it unless the environment already does - "present 0" turns the interpolation off */
    if (o.present && !getenv("RAVENLOFT_PRESENT")) setenv("RAVENLOFT_PRESENT", o.present, 1);
#endif
    pfm_init(lockstep ? PFM_LOCKSTEP : PFM_REALTIME);
#if FIX_B1131
    pfm_pad_settings(o.pad);                    /* lane 6.H, 6.J */
#endif
    if (irq && strcmp(irq, "sync") && strcmp(irq, "signal")) usage();
    pfm_set_delivery(irq && !strcmp(irq, "signal") ? PFM_DELIVER_SIGNAL : irq ? PFM_DELIVER_SYNC : PFM_DELIVER_DEFAULT);
    if (getenv("RAVENLOFT_STATS")) atexit(write_stats);
    if (lockstep && !pfsdl_script_load(script)) { fprintf(stderr, "ravenloft: script %s\n", script); return 2; }
    if (!pfsdl_init("Ravenloft: Strahd's Possession", scale, aspect, fullscreen)) return 1;
    if (!nosound && !lockstep && !pfsdl_audio_init(opl2)) { /* without sound: the AIL calls answer as a silent driver */ }
    if (lockstep) { pfsdl_script_start(); alarm(getenv("RAVENLOFT_LIMIT") ? (unsigned)atoi(getenv("RAVENLOFT_LIMIT")) : 240u); }   /* a test run that waits for ever ends */
    {   /* SIGUSR1 (the machine's interrupt) goes to the game's thread only */
        sigset_t s; sigemptyset(&s); sigaddset(&s, SIGUSR1); pthread_sigmask(SIG_BLOCK, &s, 0);
    }
    pthread_attr_init(&at);
#if defined(__LP64__)                           /* lane 5.U: the game's stack below 2 GB (prog.c pfm_low_alloc) */
    { extern void *pfm_low_alloc(size_t n); void *stk = pfm_low_alloc(16u << 20);
      if (!stk || pthread_attr_setstack(&at, stk, 16u << 20)) { fprintf(stderr, "ravenloft: no stack below 2 GB\n"); return 1; } }
#else
    pthread_attr_setstacksize(&at, 16u << 20);
#endif
    if (pthread_create(&t, &at, game, 0)) { perror("pthread_create"); return 1; }
    pfsdl_loop();
    pthread_join(t, 0);
    pfsdl_quit();
    return exit_code;
}
