/* tools/port/host/heap.c - the C heap of the DOS runs for the host integration runs (tools/port/hostprog.py; lane 5.I)
   The game's objects, the test's fakes and the Watcom library stand-ins (dosshim.c) call these in place of malloc /
   free / calloc / realloc / strdup (hostprog.py renames the symbols in their objects); the host backend, the launcher
   and the C library's own blocks (a FILE of fopen, stdio buffers, opendir) keep the host's allocator.
   Why: evict1 fills the heap until malloc fails and frees 300000 bytes for the game, whose pf_mem_alloc then makes room
   by its eviction stages.  On glibc's heap (a) blocks freed into its per-thread cache and fast bins are not merged with
   their neighbours, so after every unlocked resource was released the 64008-byte sprite sets of group 0 found no room
   (exit 0Ah, "Trouble in memory management"), and (b) fopen takes its FILE from the same heap, so the harness's result
   lines were lost whenever the full heap had no 472 bytes left - Watcom's fopen takes a slot of the static __iob table
   (or a closed stream's node again) and runs unbuffered when the buffer's malloc fails (clib3s allocfp / ioalloc).
   The model: Watcom 10.0a's near heap allocator as clib3s __MemAllocator / __MemFree do it, in one block of the DOS
   runs' 32 MB (no growth): a block is a 4-byte header (its size with bit 0 set while in use) and the data; a request
   takes (n + 7) & ~3 bytes, at least 12; the free blocks form a list in address order and a request takes the first
   one large enough (Watcom starts at a rover, but only when no block before the rover is large enough: the same
   block), its low part, the rest staying free when it is 12 bytes or more; a freed block merges with a free block on
   either side.  realloc grows or shrinks in place when the next block is free (_nexpand), else moves.  Not modelled:
   the miniheap chain and its growth through sbrk (one block of the whole size), _heapmin.  The block headers are not
   read by any test (lane 5.B), only how much fits and what merges.
   Lane 6.I: the list links are 4-byte addresses (FB / AD), so that a free block's header and links take 12 bytes in the
   64-bit test programs as well (tools/port/hosttest.py --m64: the program and its break lie below 2 GB,
   tools/port/host/low64.c) - the same block sizes, the same fits.
   Test scaffolding: not a backend service. */
#define _GNU_SOURCE
#include <stddef.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <stdint.h>

#define HEAP_SIZE (32UL << 20)
#define MINBLK 12u
#define USED 1u

struct fb { unsigned size, prev, next; };               /* a free block: header, then the list links (addresses) in its data */
#define FB(a) ((struct fb *)(uintptr_t)(a))             /* a link to the block */
#define AD(f) ((unsigned)(uintptr_t)(f))                /* the block to a link */
static unsigned char *base, *top;
static struct fb head;                                   /* the list's sentinel (address order, circular) */

static void init(void)
{
    void *p = sbrk(0);
    unsigned pad = (unsigned)(-(long)(size_t)p & 15);    /* the block starts aligned */
    if (sbrk((intptr_t)(pad + HEAP_SIZE)) == (void *)-1) { static const char m[] = "heap.c: no memory for the heap model\n"; write(2, m, sizeof m - 1); _exit(0x7e); }
    base = (unsigned char *)p + pad; top = base + HEAP_SIZE - 4;
    *(unsigned *)top = USED;                              /* the end marker: a block in use of size 0 */
    {   struct fb *f = (struct fb *)base; f->size = (unsigned)(top - base);
        head.size = 0; head.prev = head.next = AD(f); f->prev = f->next = AD(&head); }
}

static void unlink_fb(struct fb *f) { FB(f->prev)->next = f->next; FB(f->next)->prev = f->prev; }

void *port_heap_malloc(size_t n)
{
    unsigned sz; struct fb *f;
    if (!base) init();
    if (n == 0 || n > HEAP_SIZE) return 0;
    sz = ((unsigned)n + 7u) & ~3u; if (sz < MINBLK) sz = MINBLK;
    for (f = FB(head.next); f != &head; f = FB(f->next)) {
        if (f->size < sz) continue;
        if (f->size - sz >= MINBLK) {                     /* the low part is the block; the rest takes its place in the list */
            struct fb *r = (struct fb *)((unsigned char *)f + sz);
            r->size = f->size - sz; r->prev = f->prev; r->next = f->next; FB(r->prev)->next = AD(r); FB(r->next)->prev = AD(r);
            f->size = sz;
        } else unlink_fb(f);
        f->size |= USED;
        return (unsigned char *)f + 4;
    }
    return 0;
}

static int ours(void *p) { return base && (unsigned char *)p > base && (unsigned char *)p < top; }

void port_heap_free(void *p)
{
    struct fb *b, *f, *next;
    if (!p) return;
    if (!ours(p)) { free(p); return; }                    /* a block of the host's allocator (a library call made it) */
    b = (struct fb *)((unsigned char *)p - 4);
    if (!(b->size & USED)) return;                        /* not in use: Watcom ignores it as well */
    b->size &= ~USED;
    for (f = FB(head.next); f != &head && f < b; f = FB(f->next)) ;   /* the first free block behind b */
    next = (struct fb *)((unsigned char *)b + b->size);
    b->prev = f->prev; b->next = AD(f); FB(f->prev)->next = AD(b); f->prev = AD(b);
    if (f == next) { b->size += f->size; unlink_fb(f); }  /* merge with the block behind */
    if (FB(b->prev) != &head && (unsigned char *)FB(b->prev) + FB(b->prev)->size == (unsigned char *)b) { FB(b->prev)->size += b->size; unlink_fb(b); }
}

void *port_heap_calloc(size_t n, size_t z)
{
    void *p;
    if (z && n > HEAP_SIZE / z) return 0;
    p = port_heap_malloc(n * z);
    if (p) memset(p, 0, n * z);
    return p;
}

void *port_heap_realloc(void *p, size_t n)
{
    struct fb *b, *nx; unsigned sz, have; void *q;
    if (!p) return port_heap_malloc(n);
    if (!ours(p)) return realloc(p, n);
    if (n == 0) { port_heap_free(p); return 0; }
    if (n > HEAP_SIZE) return 0;
    b = (struct fb *)((unsigned char *)p - 4); have = b->size & ~USED;
    sz = ((unsigned)n + 7u) & ~3u; if (sz < MINBLK) sz = MINBLK;
    nx = (struct fb *)((unsigned char *)b + have);
    if (sz > have && !(nx->size & USED) && have + nx->size >= sz) {   /* _nexpand: take the free block behind */
        unlink_fb(nx); have += nx->size; b->size = have | USED;
    }
    if (sz <= have) {
        if (have - sz >= MINBLK) {                        /* the rest given back (merges with a free block behind) */
            b->size = sz | USED;
            *(unsigned *)((unsigned char *)b + sz) = (have - sz) | USED;
            port_heap_free((unsigned char *)b + sz + 4);
        }
        return p;
    }
    q = port_heap_malloc(n);
    if (!q) return 0;
    memcpy(q, p, have - 4);
    port_heap_free(p);
    return q;
}

char *port_heap_strdup(const char *s)
{
    size_t n = strlen(s) + 1; char *p = port_heap_malloc(n);
    if (p) memcpy(p, s, n);
    return p;
}
