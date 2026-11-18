/* TWIN TEST: small helpers of the level-file / text module m3f960 (CODE.1: m172d0): the file handle setter
   FUN_0003f960, image byte size FUN_00040050, string shift (obfuscation) FUN_00040268, text cursor setter / getters
   FUN_000404f4 / FUN_0004058c / FUN_00040594, text colour setter FUN_0004059c.  State: the module's own data
   (DAT_0005f568 file handle, B0007b684_aF / B0007b680_az cursor, DAT_0005f56c colour); everything else the
   module imports is a stub. */
#include <stdio.h>
#include <string.h>
#include "t.h"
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

int main(void)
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
    return t_done();
}
