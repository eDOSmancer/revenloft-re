#include "c1res.h"
/* Module: res_load_packed_blob, res_free_packed_blob_t6, res_load_packed_blob_t7, res_free_packed_blob */
/* ---- from build/var/mod/parts/p1e190.c */
/* res_load_packed_blob */
extern int pf_file_read(void *, int, int); extern unsigned short *mem_alloc(int); extern void stream_set_file(int), stream_begin(void), lzss_unpack_start(int, int, void *, int, int);
unsigned short *res_load_packed_blob(int a, int f) { volatile unsigned short n; unsigned short *p; pf_file_read((void *)&n, 2, f); p = mem_alloc(n + 2); *p = n; stream_set_file(f); stream_begin(); lzss_unpack_start(0, 0, p + 1, n, 0); return p; }

/* ---- from build/var/mod/parts/p1e1f4.c */
/* res_free_packed_blob_t6 */
extern void mem_free(int);
void res_free_packed_blob_t6(int a) { mem_free(a); }

/* ---- from build/var/mod/parts/p1e208.c */
/* res_load_packed_blob_t7 */
extern int pf_file_read(void *, int, int); extern unsigned short *mem_alloc(int); extern void stream_set_file(int), stream_begin(void), lzss_unpack_start(int, int, void *, int, int);
unsigned short *res_load_packed_blob_t7(int a, int f) { volatile unsigned short n; unsigned short *p; pf_file_read((void *)&n, 2, f); p = mem_alloc(n + 2); *p = n; stream_set_file(f); stream_begin(); lzss_unpack_start(0, 0, p + 1, n, 0); return p; }

/* ---- from build/var/mod/parts/p1e26c.c */
/* res_free_packed_blob */
extern void mem_free(int);
void res_free_packed_blob(int a) { mem_free(a); }

