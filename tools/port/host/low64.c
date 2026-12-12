/* tools/port/host/low64.c - the memory of a 64-bit host test program below 2 GB (tools/port/hosttest.py --m64, lane 6.I)
   In the 64-bit builds the game keeps its 32-bit data model (include/p32.h): a pointer it stores is a 4-byte slot that
   holds an address below 2 GB, and p32_narrow stops a store of any other address (p32_fault).  The SDL program puts its
   memory there itself (src/platform/sdl/prog.c: the heap arena and the game thread's stack, MAP_32BIT); a test program
   gets the same from this file, linked with -Wl,--wrap=main:
     - main runs on a stack mapped below 2 GB (MAP_32BIT), its arguments copied there: the drivers hand the game
       addresses of their locals and of argv strings;
     - the host's malloc takes every block from the program break (M_MMAP_MAX 0): a -no-pie program lies at 0x400000,
       its break follows its data, so every block lies below 2 GB (glibc maps large blocks elsewhere otherwise);
     - p32_fault (include/p32.h) reports the address and ends the run (exit by SIGABRT: the runner's FAIL).
   Test scaffolding: not a backend service. */
#define _GNU_SOURCE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <malloc.h>
#include <unistd.h>
#include <ucontext.h>
#include <sys/mman.h>

#define LOW_STACK (16u << 20)

extern int __real_main(int, char **, char **);
static ucontext_t uc_host, uc_low;
static int s_argc, s_ret;
static char **s_argv, **s_envp;

static void *low_map(size_t n)
{
    /* at 1.75 GB and up (a hint, not MAP_FIXED): the kernel randomises the break of a -no-pie program up to 1 GB, and
       MAP_32BIT places a block from 1 GB on - right above such a break, where the heap must grow (tools/port/host/heap.c
       takes 32 MB from it: "no memory for the heap model" in about one run of thirty) */
    static unsigned char *hint = (unsigned char *)0x70000000;
    void *p = mmap(hint, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (p == MAP_FAILED || (unsigned long)p + n > 0x80000000UL) {
        if (p != MAP_FAILED) munmap(p, n);
        p = mmap(0, n, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS | MAP_32BIT | MAP_NORESERVE, -1, 0);
    }
    if (p == MAP_FAILED) { perror("low64.c: no memory below 2 GB (MAP_32BIT)"); _exit(0x7e); }
    hint = (unsigned char *)p + ((n + 0xfffff) & ~0xfffffUL);
    return p;
}

static void low_main(void) { s_ret = __real_main(s_argc, s_argv, s_envp); }

void p32_fault(const void *p)
{
    fprintf(stderr, "p32_fault: the address %p does not fit a 4-byte slot (the game's 32-bit data model)\n", p);
    fflush(stdout);
    abort();
}

int __wrap_main(int argc, char **argv, char **envp)
{
    size_t n = 0; int k; char *s;
    mallopt(M_MMAP_MAX, 0);
    for (k = 0; k < argc; k++) n += strlen(argv[k]) + 1;
    s_argv = low_map((argc + 1) * sizeof(char *) + n);
    s = (char *)(s_argv + argc + 1);
    for (k = 0; k < argc; k++) { s_argv[k] = s; strcpy(s, argv[k]); s += strlen(s) + 1; }
    s_argv[argc] = 0; s_argc = argc; s_envp = envp;
    getcontext(&uc_low);
    uc_low.uc_stack.ss_sp = low_map(LOW_STACK);
    uc_low.uc_stack.ss_size = LOW_STACK;
    uc_low.uc_link = &uc_host;
    makecontext(&uc_low, low_main, 0);
    swapcontext(&uc_host, &uc_low);
    return s_ret;
}
