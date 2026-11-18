/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
struct MSAVE { unsigned char pg; unsigned char buf[2][0x400]; } B000373ee_eu;   /* 0x373ee: the page the cursor is drawn on and what was under it, per page */
short B000373ec_eu;
short B000373ea_eu;
short B000373e8_eu;
short B000373e6_eu;
struct MCUR B000371d4_eu;
struct SREGS B000371c8_eu;
union REGS B000371ac_eu;
union REGS B00037190_eu;
struct CSAVE B00037178_eu;
char B00037140_eu[56];
/* BSS end */
/* Module: mouse_event_callback, mouse_install_handler, FUN_0001527c, FUN_000152ac, FUN_0001538c, FUN_000153b4, FUN_000153e4,
   FUN_00015454, FUN_0001550c, FUN_000155dc, FUN_000156dc, FUN_00015780, FUN_000157dc */
#include "vmode.h"
#define DAT_000323e6 (VID_000323d4.fe6)
#define DAT_00032401 (*(struct CRECT *)&VID_000323d4.cx)
/* ---- from build/var/mod/parts/p150c0.c */
extern void FUN_00015780(void); /* module prototype */
extern void FUN_000157dc(void); /* module prototype */
struct CRECT { short x, y, w, h; };   /* 0x32401: cursor rectangle */

struct CSAVE { int x1, x2, y1, y2; struct CRECT save; };   /* 0x37178: clip rectangle (FUN_00016c44) and the saved cursor rectangle */
extern struct CSAVE B00037178_eu;
struct MCUR { short shape, y, x, on; char img[522]; };   /* 0x371d4: mouse cursor shape and position, mouse present, cursor image (one object: record cuts of 0x150c0, and its size class) */
extern struct MCUR B000371d4_eu;
extern int mouse_is_swift(void), DAT_0003097c;
extern void FUN_00016c44(int *), FUN_00016bc0(int, int, int, int);
extern short B000373ec_eu, B000373e6_eu, B000373e8_eu;
void mouse_event_callback(int ev, int shape, int y, int x, short *pos)
{
    y >>= 1;
    if (mouse_is_swift()) {
        x = ((pos[1] + 0x1fc0) * 0x18f + 0x1fa0) / 0x3f40;
        y = ((pos[0] + 0x1fc0) * 0x13f + 0x1fa0) / 0x3f40;
    }
    if (B000373ec_eu >= 1 && !DAT_0003097c) {
        if (B000373e6_eu != x || B000373e8_eu != y) {
            B000371d4_eu.x = x;
            B000371d4_eu.y = y;
            B000371d4_eu.shape = shape;
            B00037178_eu.save.x = DAT_00032401.x;
            B00037178_eu.save.y = DAT_00032401.y;
            B00037178_eu.save.w = DAT_00032401.w;
            B00037178_eu.save.h = DAT_00032401.h;
            FUN_00016c44(&B00037178_eu.x1);
            FUN_00016bc0(0, 0, 0x18f, 0x13f);
            FUN_00015780();
            FUN_000157dc();
            FUN_00016bc0(B00037178_eu.x1, B00037178_eu.y1, B00037178_eu.x2, B00037178_eu.y2);
            DAT_00032401.x = B00037178_eu.save.x;
            DAT_00032401.y = B00037178_eu.save.y;
            DAT_00032401.w = B00037178_eu.save.w;
            DAT_00032401.h = B00037178_eu.save.h;
        }
        B000371d4_eu.shape = shape;
    }
}

/* ---- from build/var/mod/parts/p15230.c */
/* mouse_install_handler: installs the mouse handler (int 33h, function 0Ch). FP_OFF/FP_SEG of the far handler directly, no local far pointer: with a `void (__far *h)()` local 9.5b gives the object an empty paragraph-aligned _BSS that moves _BSS from 0x355f8 to 0x35600 in the WLINK link (round 25); same code */
#include <i86.h>
extern union REGS B000371ac_eu, B00037190_eu; extern struct SREGS B000371c8_eu;
extern void __far mouse_callback_stub();
void mouse_install_handler(int m) { B000371ac_eu.w.ax = 0xc; B000371ac_eu.w.cx = m; B000371ac_eu.x.edx = FP_OFF(mouse_callback_stub); B000371c8_eu.es = FP_SEG(mouse_callback_stub); int386x(0x33, &B000371ac_eu, &B00037190_eu, &B000371c8_eu); }

/* ---- from build/var/mod/parts/p1527c.c */
/* FUN_0001527c */
/* struct MCUR: defined above */   /* 0x371d4: mouse cursor shape and position (round 24: one symbol, record cuts of 0x150c0) */
extern struct MCUR B000371d4_eu;
void FUN_0001527c(short *a, short *b, short *c) { *a = B000371d4_eu.x; *b = B000371d4_eu.y; *c = B000371d4_eu.shape; }

/* ---- from build/var/mod/parts/p152ac.c */
extern void mouse_install_handler(int m); /* module prototype */
/* FUN_000152ac */
/* struct MCUR: defined above */   /* 0x371d4: mouse cursor shape and position (round 24: one symbol, record cuts of 0x150c0) */
extern struct MCUR B000371d4_eu;
void *memmove(void *, const void *, unsigned); extern short mouse_present(void); extern void mouse_set_range_y(int, int), mouse_set_range_x(int, int), mouse_set_pos(int, int), FUN_00016bc0(int, int, int, int); extern short *mouse_read_status(void); extern void *FUN_0001954c(int, int); extern short B000373e6_eu, B000373e8_eu, B000373ec_eu, B000373ea_eu;  extern int B00037134_eu; 
void FUN_000152ac(void) { short *p; void *q; if (B000371d4_eu.on = mouse_present()) { mouse_set_range_y(0, 0x18f); mouse_set_range_x(0, 0x27e); mouse_set_pos(0xc8, 0xa0); p = mouse_read_status(); B000373e6_eu = B000371d4_eu.x = p[3]; B000373e8_eu = B000371d4_eu.y = p[2]; B000373ec_eu = 0; B000371d4_eu.shape = 0; B000373ea_eu = 0; B000373ee_eu.pg = DAT_000323e6; q = FUN_0001954c(B00037134_eu + 0x2f, 0); memmove(B000371d4_eu.img, q, 0x20a); FUN_00016bc0(0, 0, 0x18f, 0x13f); mouse_install_handler(0xffff); } }

/* ---- from build/var/mod/parts/p1538c.c */
extern void FUN_00015780(void); /* module prototype */
/* FUN_0001538c */
extern void mouse_reset(void); extern short B000373ec_eu;
void FUN_0001538c(void) { if (B000371d4_eu.on) { if (B000373ec_eu) FUN_00015780(); mouse_reset(); } }

/* ---- from build/var/mod/parts/p153b4.c */
/* FUN_000153b4: poll the input device; its current value (0 without one) */
extern void sys_poll_quit(void); extern short *mouse_read_status(void); extern short B000373ea_eu;
int FUN_000153b4(void) { short *p; sys_poll_quit(); if (B000371d4_eu.on) { p = mouse_read_status(); B000373ea_eu = *p; return *p; } return 0; }

/* ---- from build/var/mod/parts/p153e4.c */
extern void FUN_00015780(void); /* module prototype */
extern void FUN_000157dc(void); /* module prototype */
/* FUN_000153e4: old-style definition (the callers push an int, the body reads the byte; a prototype with unsigned char makes them narrow it) */
extern void sys_poll_quit(void), FUN_000165a4(int); extern short B000373ec_eu; extern int DAT_0003097c; 
void FUN_000153e4(pg) unsigned char pg; { sys_poll_quit(); if (B000371d4_eu.on) { DAT_0003097c = 1; B000373ee_eu.pg = pg; B000373ec_eu = 0; FUN_000157dc(); FUN_000165a4(pg); B000373ee_eu.pg = pg ^ 1; FUN_00015780(); B000373ee_eu.pg = pg; B000373ec_eu = 1; DAT_0003097c = 0; } }

/* ---- from build/var/mod/parts/p15454.c */
extern void FUN_00015780(void); /* module prototype */
extern void FUN_000157dc(void); /* module prototype */
#define FUN_000165a4 ((void (*)(unsigned char))FUN_000165a4)
/* FUN_00015454 */
#define B000373ef_eu (B000373ee_eu.buf)
void *memmove(void *, const void *, unsigned); extern void sys_poll_quit(void), FUN_00018740(int), pf_video_copy_page(int), FUN_00018788(void); extern short B000373ec_eu; extern int DAT_0003097c; 
void FUN_00015454(int pg) { sys_poll_quit(); if (B000371d4_eu.on) { DAT_0003097c = 1; B000373ee_eu.pg = pg; B000373ec_eu = 0; FUN_000157dc(); FUN_000165a4(pg); FUN_00018740(pg); pf_video_copy_page(pg ^ 1); B000373ee_eu.pg = pg ^ 1; memmove(B000373ef_eu[pg ^ 1], B000373ef_eu[pg], 0x400); FUN_00015780(); FUN_00018788(); B000373ee_eu.pg = pg; B000373ec_eu = 1; DAT_0003097c = 0; } }

#undef FUN_000165a4
/* ---- from build/var/mod/parts/p1550c.c */
extern void FUN_00015780(void); /* module prototype */
extern void FUN_000157dc(void); /* module prototype */
#define FUN_000165a4 ((void (*)(unsigned char))FUN_000165a4)
/* FUN_0001550c */
void *memmove(void *, const void *, unsigned); extern void sys_poll_quit(void), FUN_00018740(int), pf_video_copy_rect(int, int, int, int, int, int, int), FUN_00018788(void); extern short B000373ec_eu; extern int DAT_0003097c; 
void FUN_0001550c(int pg, int x, int y, int w, int h) { sys_poll_quit(); if (B000371d4_eu.on) { DAT_0003097c = 1; B000373ee_eu.pg = pg; B000373ec_eu = 0; FUN_000157dc(); FUN_000165a4(pg); FUN_00018740(pg); pf_video_copy_rect(pg ^ 1, x, y, x, y, w, h); B000373ee_eu.pg = pg ^ 1; memmove(B000373ef_eu[pg ^ 1], B000373ef_eu[pg], 0x400); FUN_00015780(); FUN_00018788(); B000373ee_eu.pg = pg; B000373ec_eu = 1; DAT_0003097c = 0; } }

#undef FUN_000165a4
/* ---- from build/var/mod/parts/p155dc.c */
extern void FUN_00015780(void); /* module prototype */
extern void FUN_000157dc(void); /* module prototype */
void *memmove(void *, const void *, unsigned); extern void pf_video_copy_rect(int, int, int, int, int, int, int); extern short B000373ec_eu, B000373e6_eu, B000373e8_eu; extern int DAT_0003097c; 
void FUN_000155dc(int pg, int x, int y, int w, int h) { int old; if (B000371d4_eu.on) { DAT_0003097c = 1; if (B000373e6_eu + 0x20 < x || B000373e6_eu > x + w || B000373e8_eu + 0x10 < y || B000373e8_eu > y + h) pf_video_copy_rect(pg ^ 1, x, y, x, y, w, h); else { old = B000373ee_eu.pg; B000373ee_eu.pg = pg; B000373ec_eu--; FUN_000157dc(); pf_video_copy_rect(pg ^ 1, x, y, x, y, w, h); memmove(B000373ef_eu[pg ^ 1], B000373ef_eu[pg], 0x400); FUN_00015780(); B000373ee_eu.pg = old; B000373ec_eu++; } DAT_0003097c = 0; } }

/* ---- from build/var/mod/parts/p156dc.c */
extern void FUN_00015780(void); /* module prototype */
/* FUN_000156dc */
void *memmove(void *, const void *, unsigned); extern void FUN_00018740(int), pf_video_copy_page(int), FUN_00018788(void); extern short B000373ec_eu; extern int DAT_0003097c; 
void FUN_000156dc(void) { int old; if (B000371d4_eu.on) { old = B000373ee_eu.pg; DAT_0003097c = 1; FUN_00018740(DAT_000323e6); pf_video_copy_page(DAT_000323e6 ^ 1); B000373ee_eu.pg = DAT_000323e6 ^ 1; memmove(B000373ef_eu[B000373ee_eu.pg], B000373ef_eu[old], 0x400); FUN_00015780(); FUN_00018788(); B000373ee_eu.pg = old; DAT_0003097c = 0; B000373ec_eu++; } }

/* ---- from build/var/mod/parts/p15780.c */
/* FUN_00015780 */
extern void FUN_00018740(int), FUN_00016744(unsigned char *, int, int, int, int), FUN_00018788(void); extern short B000373ec_eu, B000373e6_eu, B000373e8_eu; 
void FUN_00015780(void) { if (B000371d4_eu.on && !--B000373ec_eu) { FUN_00018740(B000373ee_eu.pg); FUN_00016744(B000373ef_eu[B000373ee_eu.pg], B000373e6_eu, B000373e8_eu, 0x20, 0x10); FUN_00018788(); } }

/* ---- from build/var/mod/parts/p157dc.c */
extern void FUN_0001527c(short *a, short *b, short *c); /* module prototype */
/* FUN_000157dc */
extern void FUN_00018740(int), FUN_000166c0(unsigned char *, int, int, int, int), FUN_00016d54(int, int, int, void *), FUN_00018788(void); extern short B000373ec_eu, B000373e6_eu, B000373e8_eu, B000373ea_eu;  
void FUN_000157dc(void) { if (B000371d4_eu.on) { if (!B000373ec_eu) { FUN_00018740(B000373ee_eu.pg); FUN_0001527c(&B000373e6_eu, &B000373e8_eu, &B000373ea_eu); FUN_000166c0(B000373ef_eu[B000373ee_eu.pg], B000373e6_eu, B000373e8_eu, 0x20, 0x10); FUN_00016d54(0, B000373e6_eu, B000373e8_eu, B000371d4_eu.img); FUN_00018788(); } B000373ec_eu++; } }

/* ---- module data _DATA 0003097c-00030980 (docs/data/dataown.CODE1.csv: certain), generated by tools/data2c.py */
int DAT_0003097c = 0;
/* ---- end of module data _DATA */
