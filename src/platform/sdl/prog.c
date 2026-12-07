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
   - its heap: what it allocated and did not free is freed at its end (lane 5.G; before, each run's allocations stayed:
     a few megabytes per run).
   What a DOS exec gives and this does not: a file handle it left open stays open (DOS closes them at the exit; the game closes its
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

/* the program's heap (lane 5.G): tools/port/sdlprog.py renames the program's malloc / free / realloc / calloc to these;
   each block is on the run's list, and what the run has not freed is freed at its end */
struct blk { struct blk *next, *prev; size_t size; unsigned pad; };     /* 16 bytes: the user block stays 16-aligned */
static struct blk heap = { &heap, &heap, 0, 0 };
static unsigned long heap_blocks, heap_bytes;
void *pfm_malloc(size_t n)
{
    struct blk *b = malloc(sizeof *b + (n ? n : 1));
    if (!b) return 0;
    b->size = n; b->next = heap.next; b->prev = &heap; heap.next->prev = b; heap.next = b;
    heap_blocks++; heap_bytes += n;
    return b + 1;
}
void pfm_free(void *p)
{
    struct blk *b;
    if (!p) return;
    b = (struct blk *)p - 1;
    b->prev->next = b->next; b->next->prev = b->prev;
    heap_blocks--; heap_bytes -= b->size;
    free(b);
}
void *pfm_calloc(size_t n, size_t z) { void *p = (z && n > (size_t)-1 / z) ? 0 : pfm_malloc(n * z); if (p) memset(p, 0, n * z); return p; }
void *pfm_realloc(void *p, size_t n)
{
    void *q;
    if (!p) return pfm_malloc(n);
    if (!n) { pfm_free(p); return 0; }
    if (!(q = pfm_malloc(n))) return 0;
    memcpy(q, p, ((struct blk *)p - 1)->size < n ? ((struct blk *)p - 1)->size : n);
    pfm_free(p);
    return q;
}
static void heap_release(void) { while (heap.next != &heap) pfm_free(heap.next + 1); }
unsigned long pfm_heap_blocks(void) { return heap_blocks; }

extern void pfsdl_audio_program_end(void) __attribute__((weak));

struct pfm_prog { int (*entry)(int, char **); unsigned char *start, *end, *copy; };

/* the program's main is `void main(...)` as the original declares it, called as int main(int, char **) - the DOS C
   start-up's exit takes main's return register (lane 5.M: clang's -fsanitize=function reports the call; the type the
   game's source gives main is the original's, so the check is left out for this one call) */
#if defined(__clang__)
__attribute__((no_sanitize("function")))
#endif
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
    if (getenv("RAVENLOFT_HEAP_LOG")) fprintf(stderr, "heap: CODE.%d left %lu blocks, %lu bytes (freed now)\n", prog, heap_blocks, heap_bytes);
    if (pfsdl_audio_program_end) pfsdl_audio_program_end();    /* the audio engine lets go of the program's sounds first */
    heap_release();
    return r & 0xff;
}
