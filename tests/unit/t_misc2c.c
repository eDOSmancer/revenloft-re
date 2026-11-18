/* Class 1 / 2 unit test with state fixtures, CODE.2 (docs/REFACTOR.md, section 5.5): the small state functions of m2c0c0
   that are not the dice, the quest flags, the party records or the map (t_dice, t_party2, t_mapq), from the unmodified
   object build/CODE2/cc/M2C0C0.OBJ.  The module's own data (DAT_0005c000 .., B00064580_eK) is real; the three limit /
   clock words that belong to other modules (B00064570_dX .. B0006457a_ay of m2af90, DAT_0005a7e4 of m29c80) are data
   stubs.  Fakes: the tick counter FUN_00040700 (returns the value the driver sets) and the music start FUN_00038110
   (records its four arguments).  rand() is the C library's, pinned by srand.
   FUN_0002c0c0  compass angle -> stored facing (DAT_0005c658), plain or rounded to 90 degrees by DAT_0005c02f
   FUN_0002c21c  post a message: deadline = tick + 0x5a, text copied, flag set
   FUN_0002e74c  set the game clock and its mark
   FUN_0002f7b0  clamp axis i of the 6-short block DAT_0005c000 to +- its limit B00064570_dX[i]
   FUN_0002f7f8  store a limit;  FUN_0002f80c  clear the 12-byte block;  FUN_0002f820  the six default limits
   FUN_0002ef7c  start the music of the area DAT_0005c6c8 (night variants by the hour in the high word of DAT_0005cf4c)
   Per case the property "nothing else changed" is a CRC of the module's data and bss and of all data stubs
   without the objects the function may write. */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "t.h"
/* covers: FUN_0002c0c0 FUN_0002c21c FUN_0002e74c FUN_0002f7b0 FUN_0002f7f8 FUN_0002f80c FUN_0002f820 FUN_0002ef7c */
extern void FUN_0002c0c0(int a), FUN_0002c21c(const char *s), FUN_0002e74c(int t), FUN_0002f7b0(int i), FUN_0002f7f8(int i, int v),
            FUN_0002f80c(void), FUN_0002f820(void), FUN_0002ef7c(void);
extern unsigned char DAT_0005c02f, DAT_0005cf59;
extern int DAT_0005c658, DAT_0005cf54, DAT_0005bf50, DAT_0005a7e4, DAT_0005c6c8;
extern unsigned DAT_0005cf4c;
extern short DAT_0005c000[6], B00064570_dX[6];
extern char B00064580_eK[2048];
extern unsigned char DAT_00056dae, B000758fe_j6;        /* first and last data stub (one contiguous block) */

static int tick; static int mlog[8][4]; static int mn;
int FUN_00040700(void) { return tick; }
void FUN_00038110(int a, int b, int c, int d) { if (mn < 8) { mlog[mn][0] = a; mlog[mn][1] = b; mlog[mn][2] = c; mlog[mn][3] = d; } mn++; }

static unsigned char *dlo, *dhi, *blo, *bhi;
static unsigned long snap(const t_span *ex, int n)
{
    return t_crc_except(dlo, dhi, ex, n) ^ t_crc_except(blo, bhi, ex, n) ^ t_crc_except(&DAT_00056dae, &B000758fe_j6 + 2, ex, n);
}

int main(void)
{
    int a, f, i, j, v, area, hour, bad = 0, s; unsigned long crc, before, after; t_span ex[6]; char msg[200];
    t_check("region m2c0c0.data known", t_region("m2c0c0.data", &dlo, &dhi), 1);
    t_check("region m2c0c0.bss known", t_region("m2c0c0.bss", &blo, &bhi), 1);

    /* FUN_0002c0c0: every angle -400 .. 799 with the rounding off and on (the quotient of a negative angle is kept as found) */
    for (f = 0; f < 2; f++) {
        DAT_0005c02f = (unsigned char)(f ? 1 : 0); crc = 0;
        ex[0].p = &DAT_0005c658; ex[0].n = 4; before = snap(ex, 1);
        for (a = -400; a < 800; a++) { FUN_0002c0c0(a); crc = t_crc_long(crc, DAT_0005c658); }
        after = snap(ex, 1); if (before != after) bad++;
        t_line("facing.%s crc=%08lx", f ? "rounded" : "plain", crc);
        if (f) { char w[120]; w[0] = 0; for (a = 0; a <= 360; a += 15) { FUN_0002c0c0(a); sprintf(w + strlen(w), " %d", DAT_0005c658); } t_line("facing.rounded step 15:%s", w); }
    }
    DAT_0005c02f = 0; FUN_0002c0c0(-1); t_line("facing.plain -1 -> %d", DAT_0005c658);
    DAT_0005c02f = 2; FUN_0002c0c0(100); t_line("facing.flag=2 100 -> %d", DAT_0005c658);   /* any non-zero flag rounds */
    DAT_0005c02f = 0;

    /* FUN_0002c21c: messages of several lengths, two clock values; B00064580_eK holds 2048 bytes */
    ex[0].p = &DAT_0005cf54; ex[0].n = 4; ex[1].p = &DAT_0005cf59; ex[1].n = 1; ex[2].p = B00064580_eK; ex[2].n = 2048;
    for (s = 0; s < 6; s++) {
        static const int lens[] = { 0, 1, 2, 31, 100, 199 }; static const int ticks[] = { 0, 1000, -5, 7, 123456, 99 };
        for (i = 0; i < lens[s]; i++) msg[i] = (char)('A' + (i * 7 + s) % 26); msg[lens[s]] = 0;
        memset(B00064580_eK, 0x77, sizeof B00064580_eK); DAT_0005cf54 = 0x1234; DAT_0005cf59 = 0; tick = ticks[s];
        before = snap(ex, 3); FUN_0002c21c(msg); after = snap(ex, 3); if (before != after) bad++;
        t_line("msg.%d len=%d deadline=%d flag=%d text=%08lx tail=%02x,%02x", s, lens[s], DAT_0005cf54, DAT_0005cf59,
               t_crc(0, B00064580_eK, lens[s] + 1), (unsigned char)B00064580_eK[lens[s] + 1], (unsigned char)B00064580_eK[lens[s] + 2]);
        if (strcmp(B00064580_eK, msg) != 0) bad++;
    }
    DAT_0005cf59 = 1; tick = 5; FUN_0002c21c("X"); t_check("flag stays 1", DAT_0005cf59, 1);

    /* FUN_0002e74c */
    ex[0].p = &DAT_0005a7e4; ex[0].n = 4; ex[1].p = &DAT_0005bf50; ex[1].n = 4;
    { static const int tv[] = { 0, 1, -1, 0x438, 0x7fffffff, -0x80000000L }; for (i = 0; i < 6; i++) {
        DAT_0005a7e4 = 0x55; DAT_0005bf50 = 0x66; before = snap(ex, 2); FUN_0002e74c(tv[i]); after = snap(ex, 2); if (before != after) bad++;
        t_line("clock set %d -> now=%d mark=%d", tv[i], DAT_0005a7e4, DAT_0005bf50); } }

    /* FUN_0002f820 / f7f8 / f80c / f7b0 on the 6-short blocks */
    memset(B00064570_dX, 0x5a, 12); memset(DAT_0005c000, 0x6b, 12);
    ex[0].p = B00064570_dX; ex[0].n = 12; before = snap(ex, 1); FUN_0002f820(); after = snap(ex, 1); if (before != after) bad++;
    t_line("limits default %d %d %d %d %d %d", B00064570_dX[0], B00064570_dX[1], B00064570_dX[2], B00064570_dX[3], B00064570_dX[4], B00064570_dX[5]);
    for (i = 0; i < 6; i++) { ex[0].p = B00064570_dX + i; ex[0].n = 2; before = snap(ex, 1); FUN_0002f7f8(i, 0x10000 + 100 + i * 3); after = snap(ex, 1); if (before != after) bad++; }
    t_line("limits stored %d %d %d %d %d %d (the value is truncated to 16 bits)", B00064570_dX[0], B00064570_dX[1], B00064570_dX[2], B00064570_dX[3], B00064570_dX[4], B00064570_dX[5]);
    FUN_0002f7f8(2, -7); t_check("limit stored negative", B00064570_dX[2], -7);
    ex[0].p = DAT_0005c000; ex[0].n = 12; before = snap(ex, 1); FUN_0002f80c(); after = snap(ex, 1); if (before != after) bad++;
    t_line("block cleared %d %d %d %d %d %d", DAT_0005c000[0], DAT_0005c000[1], DAT_0005c000[2], DAT_0005c000[3], DAT_0005c000[4], DAT_0005c000[5]);
    { static const int lim[] = { -3, 0, 1, 5, 0x7fff }; static const int val[] = { -0x8000, -0x7fff, -9, -6, -5, -4, -1, 0, 1, 4, 5, 6, 9, 0x7ffe, 0x7fff };
      for (i = 0; i < 6; i++) { crc = 0;
        for (a = 0; a < 5; a++) for (j = 0; j < 15; j++) {
            for (v = 0; v < 6; v++) { DAT_0005c000[v] = 0x4321; B00064570_dX[v] = 0x1111; }
            B00064570_dX[i] = (short)lim[a]; DAT_0005c000[i] = (short)val[j];
            ex[0].p = DAT_0005c000 + i; ex[0].n = 2; before = snap(ex, 1); FUN_0002f7b0(i); after = snap(ex, 1); if (before != after) bad++;
            crc = t_crc_long(crc, DAT_0005c000[i]);
        }
        t_line("clamp.axis%d crc=%08lx", i, crc); }
      for (a = 0; a < 5; a++) { char w[160]; w[0] = 0; for (j = 0; j < 15; j++) { B00064570_dX[1] = (short)lim[a]; DAT_0005c000[1] = (short)val[j]; FUN_0002f7b0(1); sprintf(w + strlen(w), " %d", DAT_0005c000[1]); }
        t_line("clamp.limit%d:%s", lim[a], w); } }

    /* FUN_0002ef7c: every area code from -1 to 40 at day and night hours, rand() pinned; the music calls are recorded */
    for (area = -1; area <= 40; area++) {
        char w[200]; w[0] = 0; crc = 0;
        for (hour = 0; hour < 24; hour++) {
            for (s = 0; s < 2; s++) {
                DAT_0005c6c8 = area; DAT_0005cf4c = (unsigned)hour << 16 | 0x1234; srand(area * 31 + hour * 3 + s); mn = 0;
                FUN_0002ef7c();
                crc = t_crc_long(crc, mn ? mlog[0][0] : -99);
                if (mn > 1) bad++;
                if (mn && (mlog[0][1] != 0xff || mlog[0][2] != 1 || mlog[0][3] != 6)) bad++;
                if (s == 0 && (hour == 12 || hour == 22 || hour == 4 || hour == 5 || hour == 20 || hour == 21)) sprintf(w + strlen(w), " h%d=%d", hour, mn ? mlog[0][0] : -1);
            }
        }
        t_line("music.area%d crc=%08lx%s", area, crc, w);
    }
    t_check("property failures", bad, 0);
    return t_done();
}
