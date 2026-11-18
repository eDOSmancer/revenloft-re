/* TWIN TEST: sound / music module accessors: m38210 (CODE.1: m1b060) directory lookup FUN_00038670, music volume
   FUN_0003873c, setters FUN_000388e4 / FUN_000388f0 and getters FUN_00039048 / 39050 / 39098 / 390a0; m37d20
   (CODE.1: m1c2d0) setter FUN_000380dc and the sound request queue FUN_00038110 (+ the empty FUN_00038164).
   State: the modules' own data, set by name (directory pointer DAT_0005ee8c, config block pointer DAT_0005f050,
   volumes, the queue DAT_0005ee48 of two {id, vol, prio} records and its enable flag DAT_0005ee40); the rest
   of the two modules is stubbed.  The lookup is driven with entry bytes above 127 on purpose (it compares
   signed chars with the unsigned argument). */
#include <stdio.h>
#include <string.h>
#include "t.h"
/* covers: FUN_00038670 FUN_0003873c FUN_000388e4 FUN_000388f0 FUN_00039048 FUN_00039050 FUN_00039098 FUN_000390a0 FUN_000380dc FUN_00038110 FUN_00038164 */
extern char *FUN_00038670(unsigned short a, unsigned short b);
extern int FUN_0003873c(void), FUN_00039048(void), FUN_00039050(void), FUN_00039098(void), FUN_000390a0(void);
extern void FUN_000388e4(int), FUN_000388f0(int), FUN_000380dc(int), FUN_00038110(int id, int vol, int ch, int prio), FUN_00038164(int, int, unsigned char);
extern char *DAT_0005ee8c, *DAT_0005f050;
extern int DAT_0005ee74, DAT_0005ee7c, DAT_0005ef28, DAT_0005ef2c, DAT_0005ef30, DAT_0005ef34, DAT_0005ee40, DAT_0005ee44;
extern int DAT_0005ee48;

int main(void)
{
    static const int vals[] = { 0, 1, -1, 99, 100, 101, 12345, -12345, 0x7fffffff };
    static unsigned char dir[6 * 8 + 6 + 64], cfg[0x40];
    static const unsigned char ent[][2] = { {1,2}, {3,4}, {127,5}, {0,0}, {9,9} };   /* (b, a) pairs; a is entry byte 1 */
    static const unsigned qa[] = { 0, 1, 2, 4, 5, 9, 127, 128, 255, 256 };
    int i, j, k, ch, id, *q = &DAT_0005ee48, base; char *r;
    t_stub_counting = 1;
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
    return t_done();
}
