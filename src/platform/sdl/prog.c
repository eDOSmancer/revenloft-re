/* @host */
/* prog.c - running the two DOS programs one after the other in one process (lane 5.F; docs/REFACTOR.md 6.6 "Status:
   5.F").  tools/port/sdlprog.py links each program's object set into one relocatable object whose symbols are all
   local but its entry (pfprogN_main, the program's main) and the bounds of its data (__pfprogN_data_start / _end: every
   initialised and zero-initialised object of the program, in one block); a call of exit() inside the program is
   renamed to pfm_prog_exit.  A run here is what a DOS exec gives the program:
   - its data as the executable has them: the first run keeps a copy of the block, every later run starts from it;
   - the machine as a new program finds it (machine.c pfm_program_start: no interrupt vector of the last program, the
     mouse driver reset, the DOS memory free);
   - the C start-up globals _argc / _argv;
   - its end: exit(code) anywhere in the program (also inside an interrupt handler) returns here with the code, as the
     exit status of the exec.
   What a DOS exec gives and this does not: the program's heap is not given back (each run's allocations stay: a few
   megabytes per run) and a file handle it left open stays open (DOS closes them at the exit; the game closes its
   files); the video mode and the VGA's registers stay as the last program left them (as on the machine). */
#define _GNU_SOURCE
#include <setjmp.h>
#include <stdlib.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <stdio.h>
#include "machine.h"

extern int _argc;
extern char **_argv;
static sigjmp_buf jb;
static volatile int running;

void pfm_prog_exit(int code)
{
    if (running) siglongjmp(jb, 0x100 | (code & 0xff));
    fflush(0);
    _exit(code & 0xff);
}

struct pfm_prog { int (*entry)(int, char **); unsigned char *start, *end, *copy; };

int pfm_prog_run(int prog, struct pfm_prog *p, int argc, char **argv)
{
    int r; size_t n = (size_t)(p->end - p->start);
    if (!p->copy) { p->copy = malloc(n ? n : 1); memcpy(p->copy, p->start, n); }
    else memcpy(p->start, p->copy, n);
    pfm_program_start(prog);
    _argc = argc; _argv = argv;
    r = sigsetjmp(jb, 1);
    if (!r) {
        running = 1;
        r = 0x100 | (p->entry(argc, argv) & 0xff);      /* main returning: the C start-up's exit with its value */
    }
    running = 0;
    fflush(0);
    return r & 0xff;
}
