/* TWIN TEST: small functions of the menu / font record module m3e340 (CODE.1: m184d0), unmodified objects.
   Groups: current-record accessors (FUN_0003e340 / e34c / e360 on the pointer DAT_0005f04c), per-record loops that
   call a module outside this one (FUN_0003e538 / e564: faked by recording callees FUN_0003a258 / a308), page stack
   push / pop (FUN_0003e590 / e5d4, callee FUN_000391b0 faked, current page byte in the video module), timer stamp
   (FUN_0003e608, fake FUN_00040700), decimal strings (FUN_0003e6f0 / e70c), sign (FUN_0003e728), hooks
   (FUN_0003e740 / e74c / e758), menu entry records (FUN_0003ea28, eb28, ec74, ec84, f184, f1b4, f1e4 over the record
   table DAT_0005f0b8 / count DAT_0005f0b4 / current entry DAT_0005f0c0) and the display flag bits (FUN_0003f83c /
   f844 / f84c on DAT_0005f0b1) and the critical-error handler FUN_0003f2e0 (stores the error code; its variable
   is DAT_0005f6f8 in CODE.2, DAT_000323d0 in CODE.1: twins.csv has no pair for it).  The error exits (page stack over / underflow -> FUN_0003f580) are not driven. */
#include <stdio.h>
#include <string.h>
#include "t.h"
/* covers: FUN_0003e340 FUN_0003e34c FUN_0003e360 FUN_0003e538 FUN_0003e564 FUN_0003e590 FUN_0003e5d4 FUN_0003e608 FUN_0003e6f0 FUN_0003e70c FUN_0003e728 FUN_0003e740 FUN_0003e74c FUN_0003e758 FUN_0003ea28 FUN_0003eb28 FUN_0003ec74 FUN_0003ec84 FUN_0003f184 FUN_0003f1b4 FUN_0003f1e4 FUN_0003f83c FUN_0003f844 FUN_0003f84c FUN_0003f2e0 */
extern int __far FUN_0003f2e0(unsigned deverr, unsigned errcode, unsigned __far *devhdr);
extern int FUN_0003e340(void), FUN_0003e34c(void), FUN_0003e360(void), FUN_0003e728(int), FUN_0003eb28(void), FUN_0003ec74(int), FUN_0003ec84(int), FUN_0003f84c(void);
extern void FUN_0003e538(char *), FUN_0003e564(unsigned short *), FUN_0003e590(unsigned char), FUN_0003e5d4(void), FUN_0003e608(void);
extern char *FUN_0003e6f0(int), *FUN_0003e70c(int);
extern void FUN_0003e740(void (*)(int, int)), FUN_0003e74c(void (*)(void)), FUN_0003e758(void);
extern void FUN_0003ea28(unsigned), FUN_0003f184(int, int), FUN_0003f1b4(int, int), FUN_0003f1e4(void), FUN_0003f83c(void), FUN_0003f844(void);
extern short *DAT_0005f04c; extern int DAT_0005f0b4, DAT_0005f0c0; extern char *DAT_0005f0b8;
extern unsigned char DAT_0005f0b1, DAT_0005f0d0, B0007b644_dg[10]; extern unsigned B0007b640_gk;
extern void (*DAT_0005f0cc)(int, int); extern void (*DAT_0005f0c8)(void);
#ifdef TEST_CODE1
/* the current page byte: CODE.1 reaches it as byte 0x11 of the video state object VID_000323d4, CODE.2 as its own symbol */
extern unsigned char VID_000323d4[];
#define CURPAGE VID_000323d4[0x11]
extern unsigned DAT_000323d0;
#define HARDERR DAT_000323d0
#else
extern unsigned DAT_0005f6f8;
#define HARDERR DAT_0005f6f8
extern unsigned char DAT_0005ef4d;
#define CURPAGE DAT_0005ef4d
#endif

/* fakes for callees in other modules: they record their arguments */
static int log_n; static unsigned long log_crc; static int last_page, page_calls;
void FUN_0003a258(int i, char *p) { log_n++; log_crc = t_crc_long(log_crc, i); log_crc = t_crc_long(log_crc, p ? 1 : 0); }
void FUN_0003a308(int i, unsigned short *p) { log_n++; log_crc = t_crc_long(log_crc, i + 1000); log_crc = t_crc_long(log_crc, p ? 1 : 0); }
void FUN_000391b0(unsigned char pg) { last_page = pg; page_calls++; }
static unsigned tick = 1000;
unsigned FUN_00040700(void) { tick += 7; return tick; }
static int hook_calls, hook_a, hook_b;
static void hook2(int a, int b) { hook_calls++; hook_a = a; hook_b = b; }
static void hook0(void) { hook_calls++; }

int main(void)
{
    static const int sv[] = { -32768, -1000, -2, -1, 0, 1, 2, 77, 32767, 100000, -100000 };
    static short rec[3]; static unsigned short img[16]; static char hdr[8];
    static struct { int a, b, c; char *t; } tab[4]; static unsigned char ent[4][6][9];
    int i, j, k, g; char *s; unsigned long c;
    t_stub_counting = 1;
    /* current record accessors */
    DAT_0005f04c = rec;
    for (i = 0; i < 6; i++) {
        rec[0] = (short)(i == 0 ? 0 : i * 111); rec[1] = (short)(i * 7 - 3); rec[2] = (short)(i & 3);
        t_line("rec.%d e340=%d e34c=%d e360=%d", i, FUN_0003e340(), FUN_0003e34c(), FUN_0003e360());
    }
    /* loops over the rows of a picture / sprite header */
    for (i = 0; i < 4; i++) {
        log_n = 0; log_crc = 0; memset(hdr, 0, 8); *(unsigned short *)(hdr + 2) = (unsigned short)(i * 3); FUN_0003e538(hdr);
        t_line("rows.%d n=%d crc=%08lx", i, log_n, log_crc);
        log_n = 0; log_crc = 0; memset(img, 0, sizeof img); img[1] = (unsigned short)(i * 5); FUN_0003e564(img);
        t_line("img.%d n=%d crc=%08lx", i, log_n, log_crc);
    }
    /* page stack */
    DAT_0005f0d0 = 0; memset(B0007b644_dg, 0xee, 10);
    for (i = 0; i < 10; i++) { CURPAGE = (unsigned char)(10 + i); FUN_0003e590((unsigned char)(50 + i)); t_line("push.%d depth=%d last=%d calls=%d", i, DAT_0005f0d0, last_page, page_calls); }
    t_hex("pagestack", B0007b644_dg, 10);
    for (i = 0; i < 10; i++) { FUN_0003e5d4(); t_line("pop.%d depth=%d page=%d", i, DAT_0005f0d0, last_page); }
    /* timer stamp */
    FUN_0003e608(); t_line("stamp1=%u", B0007b640_gk); FUN_0003e608(); t_line("stamp2=%u", B0007b640_gk);
    /* decimal strings */
    for (i = 0; i < 11; i++) {
        s = FUN_0003e6f0(sv[i]); k = (s == FUN_0003e6f0(sv[i])); t_line("itoa.%d v=%d s=%s same=%d", i, sv[i], s, k);
        s = FUN_0003e70c(sv[i]); t_line("ltoa.%d v=%d s=%s", i, sv[i], s);
        t_line("sign.%d v=%d s=%d", i, sv[i], FUN_0003e728(sv[i]));
    }
    /* hooks */
    DAT_0005f0c8 = 0; FUN_0003e758(); t_check("no hook: no call", hook_calls, 0);
    FUN_0003e74c(hook0); t_check("hook0 installed", DAT_0005f0c8 == hook0, 1); FUN_0003e758(); FUN_0003e758(); t_check("hook0 called twice", hook_calls, 2);
    FUN_0003e740(hook2); t_check("hook2 installed", DAT_0005f0cc == hook2, 1);
    FUN_0003e74c(0); t_check("hook0 removed", DAT_0005f0c8 == 0, 1);
    /* menu entry records: 4 groups of up to 6 entries of 9 bytes {flags, ?, active, colour word, ...} */
    t_seed(99); DAT_0005f0b8 = (char *)tab; DAT_0005f0b4 = 4;
    for (g = 0; g < 4; g++) {
        tab[g].a = 100 + g; tab[g].b = 3 + 2 * g; tab[g].c = g + 3; tab[g].t = (char *)ent[g];
        for (j = 0; j < 6; j++) for (k = 0; k < 9; k++) ent[g][j][k] = (unsigned char)t_rand_n(256);
        for (j = 0; j < 6; j++) ent[g][j][2] = (unsigned char)(t_rand_n(3) ? 1 : 0);
    }
    t_line("sumcount=%d f0=%d,%d,%d,%d f8=%d,%d,%d,%d", FUN_0003eb28(), FUN_0003ec74(0), FUN_0003ec74(1), FUN_0003ec74(2), FUN_0003ec74(3),
           FUN_0003ec84(0), FUN_0003ec84(1), FUN_0003ec84(2), FUN_0003ec84(3));
    t_line("entries crc=%08lx", t_crc(0, ent, sizeof ent));
    FUN_0003ea28(0x1234); t_line("recolour 1234 crc=%08lx", t_crc(0, ent, sizeof ent));
    FUN_0003ea28(0xffff); t_line("recolour ffff crc=%08lx", t_crc(0, ent, sizeof ent));
    FUN_0003ea28(0x1f); t_line("recolour 1f crc=%08lx", t_crc(0, ent, sizeof ent));
    for (g = 0; g < 4; g++) for (j = 0; j < 6; j++) { FUN_0003f184(j, g); }
    t_line("highlight all crc=%08lx", t_crc(0, ent, sizeof ent));
    for (g = 0; g < 4; g++) for (j = 0; j < 6; j++) if ((j + g) & 1) FUN_0003f1b4(j, g);
    t_line("clear odd crc=%08lx", t_crc(0, ent, sizeof ent));
    for (g = 0; g < 4; g++) for (j = 0; j < 6; j++) FUN_0003f184(j, g);
    for (i = 0; i < 7; i++) { DAT_0005f0c0 = i; FUN_0003f1e4(); t_line("keep.%d crc=%08lx cur=%d", i, t_crc(0, ent, sizeof ent), DAT_0005f0c0);
        for (g = 0; g < 4; g++) for (j = 0; j < 6; j++) FUN_0003f184(j, g); }
    /* display flag bits */
    for (i = 0; i < 4; i++) {
        DAT_0005f0b1 = (unsigned char)(i == 0 ? 0 : i == 1 ? 0xff : i == 2 ? 0x80 : 0x7f);
        c = DAT_0005f0b1; t_line("flags.%d start=%02x clear=%d", i, DAT_0005f0b1, FUN_0003f84c());
        FUN_0003f83c(); c = c * 256 + DAT_0005f0b1; FUN_0003f844(); c = c * 256 + DAT_0005f0b1; t_line("flags.%d set,clr=%04lx clear=%d", i, c & 0xffff, FUN_0003f84c());
    }
    /* critical-error handler: stores the code, returns 0 (ignore) */
    for (i = 0; i < 6; i++) { static const unsigned codes[] = { 0, 1, 2, 12, 0xffff, 0x12345 }; HARDERR = 0xdead;
        k = FUN_0003f2e0(0x8000 + i, codes[i], (unsigned __far *)0); t_line("harderr.%d ret=%d stored=%x", i, k, HARDERR); }
    t_line("stubs hit total=%d", t_stub_report());
    return t_done();
}
