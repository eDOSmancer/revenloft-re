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
   (configuration bytes, hex), --only N (one run of CODE.N). */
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
#include "machine.h"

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
extern int port_chdir(const char *path);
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
                else if (rc == 12) { unlink("CHARS"); rc = 10; }
            }
        }
        work_clear();                               /* R.EXE: and at the end, before CHARS goes */
        if (!only) unlink("CHARS");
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
    fprintf(stderr, "usage: ravenloft [--game DIR] [--cd DIR] [--scale N] [--aspect 4:3] [--fullscreen] [--opl2] [--no-sound] [--sound-cfg] [--irq sync|signal]\n"
                    "  (or RAVENLOFT_GAME / RAVENLOFT_CD in the environment; docs/RUNNING.md)\n");
    exit(2);
}

int main(int argc, char **argv)
{
    const char *gamedir = getenv("RAVENLOFT_GAME"), *cd = getenv("RAVENLOFT_CD"), *script = 0, *blk = 0;
    const char *irq = getenv("RAVENLOFT_IRQ");
    int k, scale = 2, aspect = 0, fullscreen = 0, opl2 = 0, nosound = 0, soundcfg = 0; pthread_t t; pthread_attr_t at;
    for (k = 1; k < argc; k++) {
        const char *a = argv[k], *v = k + 1 < argc ? argv[k + 1] : 0;
        if (!strcmp(a, "--game") && v) gamedir = argv[++k];
        else if (!strcmp(a, "--cd") && v) cd = argv[++k];
        else if (!strcmp(a, "--scale") && v) scale = atoi(argv[++k]);
        else if (!strcmp(a, "--aspect") && v) aspect = !strcmp(argv[++k], "4:3");
        else if (!strcmp(a, "--fullscreen")) fullscreen = 1;
        else if (!strcmp(a, "--opl2")) opl2 = 1;
        else if (!strcmp(a, "--no-sound")) nosound = 1;
        else if (!strcmp(a, "--sound-cfg")) soundcfg = 1;
        else if (!strcmp(a, "--lockstep") && v) script = argv[++k];
        else if (!strcmp(a, "--block") && v) blk = argv[++k];
        else if (!strcmp(a, "--only") && v) only = atoi(argv[++k]);
        else if (!strcmp(a, "--irq") && v) irq = argv[++k];
        else usage();
    }
    if (!gamedir) { fprintf(stderr, "ravenloft: no game directory (--game DIR or RAVENLOFT_GAME)\n"); usage(); }
    if (cd && !(cd = realpath(cd, 0))) { perror("--cd"); return 2; }       /* before the change of directory */
    if (script && !(script = realpath(script, 0))) { perror("--lockstep"); return 2; }
    if (chdir(gamedir)) { perror(gamedir); return 2; }
    if (access("RES0", R_OK) && access("res0", R_OK)) fprintf(stderr, "ravenloft: %s does not look like the game's directory (no RES0)\n", gamedir);
    if (cd) {                                   /* the CD at the drive letter of INFO.DAT's path ("E:\RLOFT") */
        FILE *f = fopen("INFO.DAT", "rb"); unsigned char b[64]; size_t n = f ? fread(b, 1, sizeof b, f) : 0; int drive = 4;
        if (f) fclose(f);
        for (size_t j = 1; j + 1 < n; j++) if (b[j] == ':' && b[j + 1] == '\\' && isalpha(b[j - 1])) { drive = toupper(b[j - 1]) - 'A'; break; }
        pf_dosfs_mount(drive, cd);
    }
    mkdir("WORK", 0777); mkdir("AUTOMAPS", 0777);
    lockstep = script != 0;
    if (nosound && !lockstep) { block[8] = 0x71; block[0x64] = block[0x66] = 1; }   /* device "none", SOUND.CFG not read */
    else if (!soundcfg && !lockstep) sound_block(opl2);
    if (blk) {
        const char *p = blk;
        while (*p) { unsigned o, v; int used; if (sscanf(p, "%x:%x%n", &o, &v, &used) != 2) break; if (o < sizeof block) block[o] = (unsigned char)v; p += used; if (*p == ',') p++; }
    }
    pfm_init(lockstep ? PFM_LOCKSTEP : PFM_REALTIME);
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
