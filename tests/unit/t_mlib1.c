/* TWIN TEST (one executable, several parts: the CODE.1 test session of the runner has room for about twelve
   tests, so related parts share a program).  Small helpers of m3f960, m411e0, m38210, m37d20, m40700, m390d0.
   --   [mtxt]  small helpers of the level-file / text module m3f960 (CODE.1: m172d0): the file handle setter
   FUN_0003f960, image byte size FUN_00040050, string shift (obfuscation) FUN_00040268, text cursor setter / getters
   FUN_000404f4 / FUN_0004058c / FUN_00040594, text colour setter FUN_0004059c.  State: the module's own data
   (DAT_0005f568 file handle, B0007b684_aF / B0007b680_az cursor, DAT_0005f56c colour); everything else the
   module imports is a stub.
   --   [mfile]  three small functions of the DOS-service module m411e0 (CODE.1: m161c0): the BIOS tick counter
   FUN_000411e0 (value depends on time: properties only), the DOS "print string" FUN_000411e8 (its output goes to
   the console through int 21h AH=9; here the string is checked afterwards: '$' replaced by '*', the terminator
   restored; the characters it prints appear between out=< and > on the result line) and the attribute getter FUN_00041274 for the find record.  The file functions of the module (class 4)
   are not driven.
   --   [msnd]  sound / music module accessors: m38210 (CODE.1: m1b060) directory lookup FUN_00038670, music volume
   FUN_0003873c, setters FUN_000388e4 / FUN_000388f0 and getters FUN_00039048 / 39050 / 39098 / 390a0; m37d20
   (CODE.1: m1c2d0) setter FUN_000380dc and the sound request queue FUN_00038110 (+ the empty FUN_00038164).
   State: the modules' own data, set by name (directory pointer DAT_0005ee8c, config block pointer DAT_0005f050,
   volumes, the queue DAT_0005ee48 of two {id, vol, prio} records and its enable flag DAT_0005ee40); the rest
   of the two modules is stubbed.  The lookup is driven with entry bytes above 127 on purpose (it compares
   signed chars with the unsigned argument).
   --   [mkbd]  the keyboard buffer helpers of the timer / keyboard module m40700 (CODE.1: m17f50): clear
   (FUN_00040b1c: the buffered-key flag DAT_0005f588 and the last key DAT_0005f571 become 0), accept
   (FUN_00040b2c: the key byte DAT_0005f572 takes the last key, the click flag DAT_0005f574 is cleared) and the
   empty function FUN_000408f4.  State fixture: the module's data bytes 0x5f570 .. 0x5f575 and DAT_0005f588 set
   to a marker pattern per case; the printed bytes show what changed.
   --   [mvid]  the video-state helpers of m390d0 (CODE.1: m164b0) that do no drawing: random seeding FUN_000390d0
   (a non-zero seed is returned and seeds rand; seed 0 takes the BIOS tick: only a property), page selectors
   FUN_000391b0 / FUN_000391c8 (callees FUN_00039fec / FUN_00039ffc faked: they record the page), the clip window
   FUN_000396c0 (clamped to the screen size, top and bottom rounded to rows of four) and its reader FUN_00039738
   (copies the 16 bytes of the window).  The video state block is addressed by its base: CODE.1 VID_000323d4,
   CODE.2 DAT_0005ef3c (twins.csv pairs the other symbols of the block wrongly; offsets are the same in both:
   width at +3, height at +5, current page +0x11, second page +0x12, clip left / right / top / bottom at
   +0x19 / +0x1d / +0x21 / +0x25).
*/
#include <stdio.h>
#include <string.h>
#include "t.h"
#include <stdlib.h>

/* covers: FUN_0003f960 FUN_00040050 FUN_00040268 FUN_000404f4 FUN_0004058c FUN_00040594 FUN_0004059c */
extern void FUN_0003f960(int);
extern unsigned short FUN_00040050(unsigned short *);
extern char *FUN_00040268(char *, char);
extern void FUN_000404f4(int, int);
extern int FUN_0004058c(void), FUN_00040594(void);
extern void FUN_0004059c(int);
extern int B0007b684_aF, B0007b680_az;
/* twins.csv pairs the handle and the colour of CODE.1 wrongly (DAT_00032904 with DAT_0005f56c, DAT_00032908 unpaired,
   DAT_00032881 with DAT_0005f568): by the code, handle = DAT_00032904 / DAT_0005f568, colour = DAT_00032908 / DAT_0005f56c */
#ifdef TEST_CODE1
extern int DAT_00032904, DAT_00032908;
#define HANDLE DAT_00032904
#define COLOUR DAT_00032908
#else
extern int DAT_0005f568, DAT_0005f56c;
#define HANDLE DAT_0005f568
#define COLOUR DAT_0005f56c
#endif

static void part_mtxt(void)
{
    static const int vals[] = { 0, 1, -1, 7, 255, 256, 32767, -32768, 0x12345678, -0x12345678 };
    static const unsigned short dims[][2] = { {0,0},{1,1},{8,8},{320,200},{640,480},{255,255},{256,256},{65535,1},{65535,65535},{300,0} };
    int i, j; unsigned short img[8]; unsigned long c;
    char buf[64], *r; static const char *strs[] = { "", "A", "Hello, World", "x\x7f\x80\xff", "$$$" }; static const char ks[] = { 0, 1, -1, 5, 127, -128 };
    for (i = 0; i < 10; i++) {
        FUN_0003f960(vals[i]); t_line("handle.%d got=%d", i, HANDLE);
        FUN_0004059c(vals[i]); t_line("colour.%d got=%d", i, COLOUR);
        FUN_000404f4(vals[i], vals[9 - i]); t_line("cursor.%d x=%d y=%d vars=%d,%d", i, FUN_0004058c(), FUN_00040594(), B0007b684_aF, B0007b680_az);
    }
    /* image size: w*h + 8, +1 when bit 7 of byte 7 (high byte of word 3) is set */
    for (i = 0; i < 10; i++) for (j = 0; j < 4; j++) {
        memset(img, 0, sizeof img); img[0] = dims[i][0]; img[1] = dims[i][1];
        img[3] = (unsigned short)(j == 0 ? 0 : j == 1 ? 0x8000 : j == 2 ? 0x7fff : 0xff00);
        t_line("imgsize.%d.%d w=%u h=%u hi=%02x size=%u", i, j, img[0], img[1], img[3] >> 8, FUN_00040050(img));
    }
    for (i = 0; i < 5; i++) for (j = 0; j < 6; j++) {
        strcpy(buf, strs[i]); r = FUN_00040268(buf, ks[j]);
        c = t_crc(0, buf, strlen(strs[i]) + 1);
        t_line("shift.%d.%d k=%d ret=%s len=%d crc=%08lx", i, j, ks[j], r == buf ? "same" : "OTHER", (int)strlen(buf), c);
    }
    t_check("shift of a null pointer returns it", (long)FUN_00040268(0, 3), 0);
    strcpy(buf, "Round trip"); FUN_00040268(buf, 9); FUN_00040268(buf, -9); t_check("shift +k -k is identity", strcmp(buf, "Round trip"), 0);
    return;
}


/* covers: FUN_000411e0 FUN_000411e8 FUN_00041274 */
extern int FUN_000411e0(void);
extern void FUN_000411e8(signed char *);
extern char FUN_00041274(void);
/* the find record: CODE.1 B00038904_eu, CODE.2 B0007b6d0_hn (twins.csv has no pair); the attribute is byte 0x15 */
#ifdef TEST_CODE1
extern unsigned char B00038904_eu[43];
#define REC B00038904_eu
#else
extern unsigned char B0007b6d0_hn[43];
#define REC B0007b6d0_hn
#endif

static void part_mfile(void)
{
    int a, b, i; char s[32]; static const char *strs[] = { "", "A", "no dollars", "a$b$$c", "$", "$$$$" };
    t_stub_counting = 1;
    t_line("== mfile");
    a = FUN_000411e0(); b = FUN_000411e0();
    t_prop("tick counter is non-decreasing (no midnight wrap in the run)", (unsigned)b >= (unsigned)a || (unsigned)a > 0x1800b0u - 100);
    for (i = 0; i < 6; i++) {
        strcpy(s, strs[i]); s[strlen(strs[i]) + 1] = 'Z';
        printf("out=<"); fflush(stdout);
        FUN_000411e8((signed char *)s);
        t_line(">  print.%d len=%d tail=%02x after=%s", i, (int)strlen(s), (unsigned char)s[strlen(strs[i]) + 1], s);
    }
    memset(REC, 0xcc, 43);
    for (i = 0; i < 256; i += 15) { REC[0x15] = (unsigned char)i; t_line("attr.%d got=%d", i, (int)(unsigned char)FUN_00041274()); }
    return;
}


/* covers: FUN_00038670 FUN_0003873c FUN_000388e4 FUN_000388f0 FUN_00039048 FUN_00039050 FUN_00039098 FUN_000390a0 FUN_000380dc FUN_00038110 FUN_00038164 */
extern char *FUN_00038670(unsigned short a, unsigned short b);
extern int FUN_0003873c(void), FUN_00039048(void), FUN_00039050(void), FUN_00039098(void), FUN_000390a0(void);
extern void FUN_000388e4(int), FUN_000388f0(int), FUN_000380dc(int), FUN_00038110(int id, int vol, int ch, int prio), FUN_00038164(int, int, unsigned char);
extern char *DAT_0005ee8c, *DAT_0005f050;
extern int DAT_0005ee74, DAT_0005ee7c, DAT_0005ef28, DAT_0005ef2c, DAT_0005ef30, DAT_0005ef34, DAT_0005ee40, DAT_0005ee44;
extern int DAT_0005ee48;

static void part_msnd(void)
{
    static const int vals[] = { 0, 1, -1, 99, 100, 101, 12345, -12345, 0x7fffffff };
    static unsigned char dir[6 * 8 + 6 + 64], cfg[0x40];
    static const unsigned char ent[][2] = { {1,2}, {3,4}, {127,5}, {0,0}, {9,9} };   /* (b, a) pairs; a is entry byte 1 */
    static const unsigned qa[] = { 0, 1, 2, 4, 5, 9, 127, 128, 255, 256 };
    int i, j, k, ch, id, *q = &DAT_0005ee48, base; char *r;
    t_stub_counting = 1;
    t_line("== msnd");
    /* directory: entries {b, a, offset(4)}; terminator has a == 0xff */
    memset(dir, 0, sizeof dir);
    for (i = 0; i < 5; i++) { dir[i * 6] = ent[i][0]; dir[i * 6 + 1] = ent[i][1]; *(int *)(dir + i * 6 + 2) = 100 + i * 7; }
    dir[30 + 1] = 0xff; DAT_0005ee8c = (char *)dir;
    for (i = 0; i < 10; i++) for (j = 0; j < 10; j++) {
        r = FUN_00038670((unsigned short)qa[i], (unsigned short)qa[j]);
        t_line("find.a%u.b%u off=%d", qa[i], qa[j], r ? (int)(r - (char *)dir) : -1);
    }
    dir[0 * 6 + 1] = 0xff; t_line("find terminated first: %d", FUN_00038670(2, 1) != 0);
    dir[0 * 6 + 1] = 0x80; t_line("find a=0x80 entry: a=128 -> %d, a=-128 -> %d", FUN_00038670(128, 1) != 0, FUN_00038670(0xff80, 1) != 0);
    dir[0 * 6 + 1] = 0xfe; t_line("find a=0xfe entry: a=254 -> %d, a=0xfffe -> %d", FUN_00038670(254, 1) != 0, FUN_00038670(0xfffe, 1) != 0);
    /* volume */
    DAT_0005f050 = (char *)cfg; memset(cfg, 0, sizeof cfg);
    for (i = 0; i < 9; i++) for (k = 0; k < 3; k++) {
        DAT_0005ef30 = vals[i]; *(short *)(cfg + 0x32) = (short)(k == 0 ? 0 : k == 1 ? 3 : 4);
        t_line("volume.v%d.t%d got=%d", i, k, FUN_0003873c());
    }
    for (i = 0; i < 9; i++) {
        FUN_000388e4(vals[i]); FUN_000388f0(vals[8 - i]);
        DAT_0005ef2c = vals[i] + 1; DAT_0005ef28 = vals[i] + 2; DAT_0005ef34 = vals[i] + 3;
        t_line("set.%d ee74=%d ee7c=%d get=%d,%d,%d,%d", i, DAT_0005ee74, DAT_0005ee7c, FUN_00039048(), FUN_00039050(), FUN_00039098(), FUN_000390a0());
        FUN_000380dc(vals[i]); t_check("setter 380dc", DAT_0005ee44, vals[i]);
    }
    /* queue: channel records {id, vol, prio} at ch * 12; empty means id == -1 */
    for (k = 0; k < 2; k++) {
        static const int pri[] = { 0, 1, 5, 9 };
        for (ch = 0; ch < 2; ch++) for (id = -1; id <= 4; id += 5) for (i = 0; i < 4; i++) for (j = 0; j < 4; j++) {
            DAT_0005ee40 = k; for (base = 0; base < 6; base++) q[base] = 0x5a5a + base;
            q[ch * 3] = id; q[ch * 3 + 1] = 111; q[ch * 3 + 2] = pri[i];
            FUN_00038110(77, 88, ch, pri[j]);
            t_line("queue.en%d.ch%d.id%d.p%d.n%d rec=%d,%d,%d other=%d,%d,%d", k, ch, id, pri[i], pri[j], q[ch * 3], q[ch * 3 + 1], q[ch * 3 + 2],
                   q[(1 - ch) * 3], q[(1 - ch) * 3 + 1], q[(1 - ch) * 3 + 2]);
        }
    }
    FUN_00038164(1, 2, 3); t_line("empty stub returns");
    t_line("stubs hit total=%d", t_stub_report());
    return;
}


/* covers: FUN_00040b1c FUN_00040b2c FUN_000408f4 */
extern void FUN_00040b1c(void), FUN_00040b2c(void), FUN_000408f4(void);
extern volatile unsigned char DAT_0005f570, DAT_0005f571, DAT_0005f572, DAT_0005f573, DAT_0005f574, DAT_0005f575, DAT_0005f588;

static void set(int m)
{
    DAT_0005f570 = (unsigned char)(0x10 + m); DAT_0005f571 = (unsigned char)(0x20 + m); DAT_0005f572 = (unsigned char)(0x30 + m);
    DAT_0005f573 = (unsigned char)(0x40 + m); DAT_0005f574 = (unsigned char)(0x50 + m); DAT_0005f575 = (unsigned char)(0x60 + m);
    DAT_0005f588 = (unsigned char)(0x70 + m);
}
static void dump(const char *tag, int m)
{
    t_line("%s.%d bytes=%02x %02x %02x %02x %02x %02x flag=%02x", tag, m, DAT_0005f570, DAT_0005f571, DAT_0005f572, DAT_0005f573, DAT_0005f574, DAT_0005f575, DAT_0005f588);
}
static void part_mkbd(void)
{
    int m;
    t_stub_counting = 1;
    t_line("== mkbd");
    for (m = 0; m < 3; m++) { set(m); FUN_00040b1c(); dump("clear", m); set(m); FUN_00040b2c(); dump("accept", m); set(m); FUN_000408f4(); dump("empty", m); }
    set(0xff - 0x70); DAT_0005f571 = 0; FUN_00040b2c(); dump("accept0", 0);
    t_line("stubs hit total=%d", t_stub_report());
    return;
}


/* covers: FUN_000390d0 FUN_000391b0 FUN_000391c8 FUN_000396c0 FUN_00039738 */
extern unsigned short FUN_000390d0(unsigned short);
extern void FUN_000391b0(unsigned char), FUN_000391c8(unsigned char), FUN_000396c0(int, int, int, int), FUN_00039738(void *);
#ifdef TEST_CODE1
extern unsigned char VID_000323d4[];
#define VID VID_000323d4
#else
extern unsigned char DAT_0005ef3c[];
#define VID DAT_0005ef3c
#endif
static int fa, fb, na, nb;
void FUN_00039fec(int p) { fa = p; na++; }
void FUN_00039ffc(int p) { fb = p; nb++; }

static void part_mvid(void)
{
    static const unsigned seeds[] = { 1, 2, 255, 256, 12345, 65535 };
    static const int v[] = { -5, -1, 0, 1, 3, 4, 5, 100, 199, 200, 319, 320, 1000 };
    int i, j, k, l, n = 0; unsigned short r; unsigned long c; unsigned char w[16], pg;
    t_stub_counting = 1;
    t_line("== mvid");
    for (i = 0; i < 6; i++) {
        r = FUN_000390d0((unsigned short)seeds[i]); c = 0; for (k = 0; k < 8; k++) c = t_crc_long(c, rand());
        t_line("seed.%u ret=%u rand-crc=%08lx", seeds[i], r, c);
    }
    r = FUN_000390d0(0); t_prop("seed 0 returns the BIOS tick (low word, within 2 ticks)", (unsigned short)(*(unsigned short *)0x46c - r) <= 2);
    for (i = 0; i < 6; i++) {
        pg = (unsigned char)(i * 51); FUN_000391b0(pg); FUN_000391c8((unsigned char)(255 - pg));
        t_line("page.%d a=%d(%d) b=%d(%d) bytes=%d,%d", i, fa, na, fb, nb, VID[0x11], VID[0x12]);
    }
    VID[3] = 0x40; VID[4] = 0x01; VID[5] = 200; VID[6] = 0;       /* 320 x 200 */
    for (i = 0; i < 13; i++) for (j = 0; j < 13; j += 3) for (k = 0; k < 13; k += 4) for (l = 0; l < 13; l += 3) {
        FUN_000396c0(v[i], v[j], v[k], v[l]); FUN_00039738(w);
        c = t_crc(0, w, 16); n++;
        if (n % 5 == 0 || (i == 12 && j == 12)) t_line("clip.%d,%d,%d,%d left,right,top,bottom=%d,%d,%d,%d crc=%08lx", v[i], v[j], v[k], v[l],
            *(int *)(VID + 0x19), *(int *)(VID + 0x1d), *(int *)(VID + 0x21), *(int *)(VID + 0x25), c);
    }
    t_line("clip cases=%d", n);
    VID[3] = 0; VID[4] = 0; VID[5] = 0; VID[6] = 0; FUN_000396c0(0, 0, 0, 0); t_line("zero screen: %d,%d,%d,%d", *(int *)(VID + 0x19), *(int *)(VID + 0x1d), *(int *)(VID + 0x21), *(int *)(VID + 0x25));
    return;
}

int main(void)
{
    part_mtxt();
    part_mfile();
    part_msnd();
    part_mkbd();
    part_mvid();
    return t_done();
}
