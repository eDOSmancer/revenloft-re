#include "c1res.h"
/* Module: res_load_sound_block, res_free_sound_block */
/* ---- from build/var/mod/parts/p1e0d0.c */
/* Module: res_load_sound_block, res_free_sound_block */
/* ---- from build/var/mod/parts/p1e0d0.c */
/* res_load_sound_block */
struct H { short a[11]; int size; char c1, c2; };
extern struct H *mem_alloc(int); extern int pf_file_read(void *, int, int);
struct H *res_load_sound_block(char *hdr, int fd) { struct H *s, *p; s = *(struct H **)(hdr + 5); p = mem_alloc(0x1b + s->size); p->a[0] = s->a[0]; p->a[1] = s->a[1]; p->a[2] = s->a[2]; p->a[3] = s->a[3]; p->a[4] = s->a[4]; p->a[5] = s->a[5]; p->a[6] = s->a[6]; p->a[7] = s->a[7]; p->a[8] = s->a[8]; p->a[9] = s->a[9]; p->a[10] = s->a[10]; p->size = s->size; p->c1 = s->c1; p->c2 = s->c2; pf_file_read(p + 1, p->size - 1, fd); return p; }

/* ---- from build/var/mod/parts/p1e174.c */
/* ---- from build/var/mod/parts/p1e174.c */
/* res_free_sound_block */
extern void mem_free(int);
void res_free_sound_block(int a) { mem_free(a); }

