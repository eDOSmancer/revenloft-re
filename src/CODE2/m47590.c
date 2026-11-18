#include "farproc.h"
/* Module: res_load_packed_blob, res_free_packed_blob */
/* ---- from build/var/mod/parts/p47590.c */
/* res_load_packed_blob @ 00047590: read a length-prefixed packed block from fd: allocate n + 2 bytes, keep n in the first
   word and unpack the data behind it through the level-file byte reader; res_free_packed_blob frees one */
extern void *mem_alloc(int); extern int pf_file_read(void *, unsigned, int); extern void mem_free(void *);
extern void stream_set_file(int), stream_begin(void), lzss_unpack_start(int, int, int, int, unsigned char);
unsigned short *res_load_packed_blob(int unused, int fd)
{
    unsigned short n; unsigned short *p;
    pf_file_read(&n, 2, fd);
    p = mem_alloc(n + 2);
    *p = n;
    stream_set_file(fd);
    stream_begin();
    lzss_unpack_start(0, 0, (int)(p + 1), n, 0);
    return p;
}

/* ---- from build/var/mod/parts/p475f0.c */
void res_free_packed_blob(void *p) { mem_free(p); }

