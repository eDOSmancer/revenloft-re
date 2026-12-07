/* tools/port/host/launch.c - the test launcher of the host integration runs (tools/port/hostprog.py), in place of
   tests/launch/launch.asm (a 16-bit .COM program that EXECs the relinked game under DOS): the same contract in the
   same process.  A 256-byte configuration block (its bytes from LAUNCH.BLK in the current directory if there is one,
   else zero), the game's main (renamed port_game_main) started with one argument, the block's address in decimal (the
   Watcom start-up globals _argc / _argv as well); at the exit the block is written to LAUNCH.OUT and the exit code
   printed as "exit=XX" (hex) on the standard output, as the DOS launcher does.  Argument T: the BIOS tick is pinned
   (the VGA model's BIOS data area answers 0 for 40:6Ch; it always does - nothing advances it on the host).
   The C heap of the DOS runs is tools/port/host/heap.c (lane 5.I; before, the host's malloc under an RLIMIT_DATA of
   32 MB).
   Test scaffolding: not a backend service (a modern backend has no launcher; app/ takes that role, docs/REFACTOR.md 7). */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
extern int port_game_main(int, char **);
extern int _argc;
extern char **_argv;
static unsigned char block[256];

static void at_end(int status, void *arg)
{
    FILE *f = fopen("LAUNCH.OUT", "wb");
    (void)arg;
    if (f) { fwrite(block, 1, sizeof block, f); fclose(f); }
    printf("exit=%02x\r\n", status & 0xff);
    fflush(stdout);
}

int main(int argc, char **argv)
{
    static char arg[16]; static char *av[3]; FILE *f = fopen("LAUNCH.BLK", "rb");
    (void)argc; (void)argv;
    if (f) { if (fread(block, 1, sizeof block, f) == 0) { /* empty: zero */ } fclose(f); }
    sprintf(arg, "%lu", (unsigned long)block);
    av[0] = "RELINK.EXE"; av[1] = arg; av[2] = 0;
    _argc = 2; _argv = av;
    on_exit(at_end, 0);
    exit(port_game_main(2, av));
}
