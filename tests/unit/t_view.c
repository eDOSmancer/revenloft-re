/* Class 2 unit test with state fixtures, CODE.2 (docs/REFACTOR.md, section 5.5): the "is the party enclosed" ray cast
   FUN_00014040, the rest check FUN_00014100 and the lectern flag FUN_00016c68 of m13a78, from the unmodified objects of
   the build.  Their callees are real: m3c800 (FUN_0003df2c step vector, FUN_0003c8e4 monster hit test), m3ac80
   (FUN_0003acdc person-monster test), m2c0c0 (FUN_0002e930 wall decoration, FUN_0002e8c8 object entry; also the owner of
   the map, the monster list and the object lists), a45680 (the fixed-point multiply FUN_00045680); everything else those
   objects import is a generated stub.  The state is set by name: the level header (map size, entity count), the map
   B000698e0_b7 (a rim of wall cells around every random room, interior walls, doors with and without decoration,
   flag bits), the party position B000755d0_ao / B000755d4_ak (16.16), the monster records B00064d80_ay, the monster
   type table B00072230_c4 (a driver buffer; radius at +0x16 of 0x45-byte records), the area DAT_0005c6c8 and the two
   trigonometry table pointers (DAT_0005c664 holds the pointer in its first four bytes, DAT_0005c65c): 360-entry 16.16
   tables built here with an integer sine formula (no floating point; the multiply of a45680 reads the sign from bit 31 and
   a magnitude of at most 0xffff), so the result is repeatable on any compiler.
   Per scenario: the results, and the property that the map, the monsters and the level header are unchanged. */
#include <stdio.h>
#include <string.h>
#include "world.h"
#include "t.h"
/* covers: FUN_00014040 FUN_00014100 FUN_00016c68 */
extern int FUN_00014040(void), FUN_00014100(void);
extern void FUN_00016c68(void);
extern unsigned short B000698e0_b7[128 * 128];
extern unsigned char B00064d80_ay[];
extern int B000755d0_ao, B000755d4_ak, DAT_00056688, DAT_0005c6c8, DAT_0005cf6c;
extern unsigned char DAT_0005c664[100], DAT_0005c02f;
extern void *DAT_0005c65c;
extern unsigned char *B00072230_c4;
extern unsigned char *DAT_0005cb3c[], *DAT_0005cd3c[];

static int costab[360], sintab[360];
static unsigned char types[0x60 * 0x45];
static unsigned char lists[40][2][10 * 8];

static int sn(int a)            /* sine of a degrees in 16.16, at most 0xffff, the sign in bit 31 (integer only: Bhaskara's formula) */
{
    int neg = 0; unsigned long v; a %= 360; if (a < 0) a += 360; if (a >= 180) { a -= 180; neg = 1; }
    v = 262144UL * (unsigned long)(a * (180 - a)) / (unsigned long)(40500 - a * (180 - a)); if (v > 0xffff) v = 0xffff;
    return neg ? (int)(0x80000000UL | v) : (int)v;
}
static void trig(void)
{
    int a;
    for (a = 0; a < 360; a++) { costab[a] = sn(a + 90); sintab[a] = sn(a); }
    *(int **)DAT_0005c664 = costab; DAT_0005c65c = sintab;
}

static int w, h;
static void room(unsigned seed)
{
    int x, y, k, n; unsigned char *e;
    t_seed(seed); w = 8 + (int)t_rand_n(12); h = 8 + (int)t_rand_n(12);
    B00075618_b1.w = (short)w; B00075618_b1.h = (short)h;
    memset(B000698e0_b7, 0, sizeof B000698e0_b7); memset(lists, 0, sizeof lists);
    for (x = 0; x < 40; x++) { DAT_0005cb3c[x] = 0; DAT_0005cd3c[x] = 0; }
    for (y = 0; y < h; y++) for (x = 0; x < w; x++) {
        unsigned v = t_rand_n(9) == 0 ? 0x400 : 0;                                      /* flag bit read by FUN_00014100 */
        if (t_rand_n(10) == 0) v |= 0x40;                                               /* the "seen" bit */
        if (x == 0 || y == 0 || x == w - 1 || y == h - 1) v = (v & 0x440) | 1;          /* rim: a plain wall */
        else if (t_rand_n(7) == 0) { v |= 1 + t_rand_n(5); if (t_rand_n(3) == 0) v |= 0x80; }   /* interior wall, one in three a door */
        B000698e0_b7[y * w + x] = (unsigned short)v;
    }
    for (x = 1; x < w - 1; x++) {                                                      /* decorations of the doors, some blocking (p6 == 8) */
        e = lists[x][1]; n = 0;
        for (y = 1; y < h - 1; y++) if ((B000698e0_b7[y * w + x] & 0x80) && t_rand_n(2)) { e[0] = 1; e[4] = (unsigned char)y; e[6] = (unsigned char)(t_rand_n(3) ? t_rand_n(16) : 8); e += 10; if (++n == 7) break; }
        e[0] = 0; DAT_0005cd3c[x] = lists[x][1];
    }
    for (k = 0; k < 0x60; k++) { *(unsigned short *)(types + k * 0x45 + 0x16) = (unsigned short)(0x2000 + t_rand_n(0xa000)); }
    B00072230_c4 = types;
}

static void monsters(unsigned seed, int n)
{
    static const unsigned short ty[] = { 0x10, 0x21, 0x22, 0x50, 0x30, 0x00, 0x20 };
    int k; unsigned char *m;
    t_seed(seed); B00075618_b1.nent = (short)n;
    memset(B00064d80_ay, 0, 100 * 0x16);
    for (k = 0; k < n; k++) {
        m = B00064d80_ay + k * 0x16;
        *(int *)(m + 0) = (int)(((1 + t_rand_n(w - 2)) << 16) | (t_rand() & 0xffff)); *(int *)(m + 4) = (int)(((1 + t_rand_n(h - 2)) << 16) | (t_rand() & 0xffff));
        m[0xb] = (unsigned char)(t_rand_n(4) == 0 ? 2 : 0);                              /* bit 1: dead */
        *(unsigned short *)(m + 0xc) = (unsigned short)t_rand_n(w * h); *(unsigned short *)(m + 0xe) = ty[t_rand_n(7)];
    }
}

int main(void)
{
    int s, k, a, r1, r2, bad = 0, n, lastr; unsigned long cm, ce, ch, cm2, ce2, ch2, crc = 0;
    static const int areas[] = { 0, 5, 0xb, 0x1d, -1 };
    unsigned char saved[100]; memcpy(saved, DAT_0005c664, 100);
    trig();
    /* every scenario: a random room, a few monsters near enough to be hit, a random party position inside */
    for (s = 0; s < 36; s++) {
        int px, py, enc = 0, rest[5];
        room(4000 + s); n = (int)(s % 4 == 0 ? 0 : (s % 7)); monsters(5000 + s, n);
        px = 1 + (int)t_rand_n(w - 2); py = 1 + (int)t_rand_n(h - 2);
        B000755d0_ao = (px << 16) | (int)(t_rand() & 0xffff); B000755d4_ak = (py << 16) | (int)(t_rand() & 0xffff);
        if (s % 5 == 0) B000698e0_b7[py * w + px] = 0;                          /* open cell under the party */
        cm = t_crc(0, B000698e0_b7, sizeof B000698e0_b7); ce = t_crc(0, B00064d80_ay, 100 * 0x16); ch = t_crc(0, &B00075618_b1, sizeof B00075618_b1);
        DAT_00056688 = 77;
        enc = FUN_00014040();
        for (a = 0; a < 5; a++) { DAT_0005c6c8 = areas[a]; DAT_00056688 = 77; rest[a] = FUN_00014100(); crc = t_crc_long(crc, rest[a] * 4 + DAT_00056688); lastr = DAT_00056688; (void)lastr; }
        cm2 = t_crc(0, B000698e0_b7, sizeof B000698e0_b7); ce2 = t_crc(0, B00064d80_ay, 100 * 0x16); ch2 = t_crc(0, &B00075618_b1, sizeof B00075618_b1);
        if (cm != cm2 || ce != ce2 || ch != ch2) bad++;
        DAT_0005c6c8 = 0; DAT_00056688 = 77; r1 = FUN_00014100(); r2 = DAT_00056688;
        t_line("view.s%d room=%dx%d ent=%d party=%d,%d enclosed=%d rest(area 0,5,0xb,0x1d,-1)=%d,%d,%d,%d,%d flag=%d", s, w, h, n, px, py, enc, rest[0], rest[1], rest[2], rest[3], rest[4], r2);
        if (r1 != rest[0]) bad++;                                            /* repeatable */
    }
    t_line("view.crc %08lx", crc);

    /* the rounded mode (DAT_0005c02f): eight fixed steps instead of 360 rays */
    DAT_0005c02f = 1;
    for (s = 0; s < 6; s++) {
        int px, py; room(4100 + s); monsters(4200 + s, (int)(s % 3));
        px = 1 + (int)t_rand_n(w - 2); py = 1 + (int)t_rand_n(h - 2); B000755d0_ao = (px << 16) | 0x8000; B000755d4_ak = (py << 16) | 0x8000;
        DAT_00056688 = 77; DAT_0005c6c8 = 0; r1 = FUN_00014040(); r2 = FUN_00014100();
        t_line("view.r%d room=%dx%d party=%d,%d enclosed=%d rest=%d flag=%d", s, w, h, px, py, r1, r2, DAT_00056688);
    }
    DAT_0005c02f = 0;

    /* the area rules before any map access: area 0x1d with the party past row 0x41; area 0xb inside its box */
    room(4300); monsters(4301, 0);
    DAT_0005c6c8 = 0x1d; B000755d4_ak = 5 << 16;                                  /* (the test is on the column cell, B000755d0_ao) */
    for (k = 0x40; k < 0x44; k++) { B000755d0_ao = k << 16; DAT_00056688 = 77; r1 = FUN_00014100(); t_line("rest area 0x1d x=0x%x -> %d flag=%d", k, r1, DAT_00056688); }
    DAT_0005c6c8 = 0xb;
    for (k = 3; k < 9; k++) for (n = 6; n < 13; n += 3) {
        B000755d0_ao = k << 16; B000755d4_ak = n << 16; DAT_00056688 = 77; r1 = FUN_00014100(); t_line("rest area 0xb x=%d y=%d -> %d flag=%d", k, n, r1, DAT_00056688);
    }

    /* FUN_00016c68: object entry at the party cell: type 6, flag 4 in the int at +1, payload byte at +6 */
    for (s = 0; s < 1; s++) {
        int t, f, p6, x, y, in; unsigned long c = 0; int hit = 0;
        room(4400 + s);                                                           /* only for a defined level header */
        for (y = 0; y < h + 2; y += 3) for (x = 0; x < w + 2; x += 5) for (t = 0; t < 8; t++) for (f = 0; f < 2; f++) for (p6 = 0; p6 < 2; p6++) for (in = 0; in < 2; in++) {
            unsigned char *e = lists[x % 40][0]; int col = x % 40;
            memset(e, 0, 10 * 8);
            e[0] = (unsigned char)t; *(int *)(e + 1) = f ? 4 : 0; e[4] = (unsigned char)(y + (in ? 0 : 1)); e[6] = (unsigned char)(p6 ? 3 : 0); e[1] |= 0x10;   /* 0x10: the list goes on */
            e[10] = 0; *(int *)(e + 11) = 0;                                          /* terminator */
            DAT_0005cb3c[col] = e; B00075618_b1.w = (short)(x + 3); B00075618_b1.h = (short)(y + 3);   /* the cell is inside the map */
            B000755d0_ao = (col << 16) | 0x1234; B000755d4_ak = (y << 16) | 0x4321;
            DAT_0005cf6c = 55; FUN_00016c68(); c = t_crc_long(c, DAT_0005cf6c); hit += DAT_0005cf6c == 1;
            if (DAT_0005cf6c != 0 && DAT_0005cf6c != 1) bad++;
            DAT_0005cb3c[col] = 0;
        }
        t_line("lectern crc=%08lx hits=%d", c, hit);
    }
    /* outside the map and with no list: flag 0 */
    B00075618_b1.w = 5; B00075618_b1.h = 5; B000755d0_ao = 6 << 16; B000755d4_ak = 1 << 16; DAT_0005cf6c = 9; FUN_00016c68(); t_check("lectern outside the map", DAT_0005cf6c, 0);
    B000755d0_ao = 1 << 16; DAT_0005cb3c[1] = 0; DAT_0005cd3c[1] = 0; DAT_0005cf6c = 9; FUN_00016c68(); t_check("lectern no list", DAT_0005cf6c, 0);
    memcpy(DAT_0005c664, saved, 100);
    t_check("property failures", bad, 0);
    return t_done();
}
