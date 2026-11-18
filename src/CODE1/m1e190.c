/* Module: FUN_0001e190, FUN_0001e1f4, FUN_0001e208, FUN_0001e26c */
/* ---- from build/var/mod/parts/p1e190.c */
/* FUN_0001e190 */
extern int pf_file_read(void *, int, int); extern unsigned short *mem_alloc(int); extern void FUN_000172d0(int), FUN_000172e0(void), FUN_0001746c(int, int, void *, int, int);
unsigned short *FUN_0001e190(int a, int f) { volatile unsigned short n; unsigned short *p; pf_file_read((void *)&n, 2, f); p = mem_alloc(n + 2); *p = n; FUN_000172d0(f); FUN_000172e0(); FUN_0001746c(0, 0, p + 1, n, 0); return p; }

/* ---- from build/var/mod/parts/p1e1f4.c */
/* FUN_0001e1f4 */
extern void mem_free(int);
void FUN_0001e1f4(int a) { mem_free(a); }

/* ---- from build/var/mod/parts/p1e208.c */
/* FUN_0001e208 */
extern int pf_file_read(void *, int, int); extern unsigned short *mem_alloc(int); extern void FUN_000172d0(int), FUN_000172e0(void), FUN_0001746c(int, int, void *, int, int);
unsigned short *FUN_0001e208(int a, int f) { volatile unsigned short n; unsigned short *p; pf_file_read((void *)&n, 2, f); p = mem_alloc(n + 2); *p = n; FUN_000172d0(f); FUN_000172e0(); FUN_0001746c(0, 0, p + 1, n, 0); return p; }

/* ---- from build/var/mod/parts/p1e26c.c */
/* FUN_0001e26c */
extern void mem_free(int);
void FUN_0001e26c(int a) { mem_free(a); }

