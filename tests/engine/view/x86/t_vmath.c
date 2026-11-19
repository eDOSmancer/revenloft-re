/* Unit test (class 1 / 2, docs/REFACTOR.md 5.5 and 4.7), CODE.2: the fixed-point helpers of the assembler module
   a45680 (src/thirdparty/ail/ail.asm, non-AIL part), unmodified object build/CODE2/cc/A45680.OBJ; generated stubs for
   everything it imports (the AIL code is linked but never entered; the view globals are data stubs set here).
   fixed_mul_trig(a, b)   |a| * (b & 0xffff) >> 16 (32 bits of the 48-bit product), negated when the sign of a xor
       bit 31 of b is set.  arms: a >= 0 / a < 0 (high word compared signed: a = 0x80000000 stays 0x80000000 after neg
       and counts as 2^31), sign of b clear / set, result negated or not; bits 16..30 of b are ignored (cases junk).
   fixed_mul_frac(a, b)   the same without the sign of b (bit 31 of b ignored).
   math_abs(v)            v < 0 -> -v (0x80000000 stays), else v.
   view_hit_column_height()   depth = trig(ray_y - origin_y, cos) - trig(ray_x - origin_x, sin); depth < 0x1680
       (signed, negative included) -> 0x1680; result (param_a / (depth >> 8)) & 0xffff.  arms: clamp / no clamp;
       quotients above 0xffff (truncation, case "big").
   view_project_point(a, b, &col, &size)   d = trig(a - origin_y, cos) - trig(b - origin_x, sin) - 0x2000,
       l = trig(a - origin_y, sin) + trig(b - origin_x, cos); d < 0 (high word < 0) or d < 0x5800 -> size = 0, col
       untouched; else col = param3 + (param7 * l) / d (64-bit imul / idiv, 16 bits stored), size = param_a / (d >> 8).
       arms: behind (d < 0), near (0 <= d < 0x5800), visible with high word 0 and with high word > 0.  The routine
       ends with popad, so eax at return is eax at entry (the "result 1 / 0" of the old comment is not returned; the
       callers ignore it): not observed here.
   Inputs: boundary values and t_rand vectors; trig entries as the SINTAB table holds them (magnitude 0..0xffff, sign
   in bit 31).  Properties: fixed_mul_* equal a 16-bit-limb model of the formula above; math_abs; the four
   view_project_point arms; in the fixed cases no data stub changes (the outputs are locals).  Per group a CRC of the
   results and sample lines. */
#include <stdio.h>
#include <string.h>
#include "t.h"
/* covers: fixed_mul_trig fixed_mul_frac math_abs view_hit_column_height view_project_point */
extern long fixed_mul_trig(long a, long b), fixed_mul_frac(long a, long b), math_abs(long v);
extern unsigned long view_hit_column_height(void);
extern void view_project_point(long a, long b, short *col, unsigned short *size);
extern long g_ray_x, g_ray_y, g_ray_origin_x, g_ray_origin_y, g_view_cos, g_view_sin, g_view_param_a, g_sintab_param7, g_sintab_param3;

static int bad;
static unsigned long model(unsigned long a, unsigned long b, int use_bsign)
{
    int neg = 0; unsigned long m = b & 0xffffUL, u;
    if (a & 0x80000000UL) { a = 0UL - a; neg = 1; }
    if (use_bsign && (b & 0x80000000UL)) neg ^= 1;
    u = (a >> 16) * m + (((a & 0xffffUL) * m) >> 16);
    return neg ? 0UL - u : u;
}

static const unsigned long avals[] = { 0, 1, 2, 0x7fff, 0x8000, 0xffff, 0x10000, 0x10001, 0x12345, 0x7fffffffUL, 0x80000000UL,
    0x80000001UL, 0xffffffffUL, 0xfffffffeUL, 0xffff0000UL, 0xfffeffffUL, 0x00ff00ffUL, 0x40000000UL, 0xc0000000UL };
static const unsigned long mags[] = { 0, 1, 0x7fff, 0x8000, 0xb505, 0xfffe, 0xffff };

static void part_mul(int frac)
{
    unsigned ia, im, k; unsigned long crc, r, b, crcall = 0; int s, j;
    for (ia = 0; ia < sizeof avals / sizeof avals[0]; ia++) {
        crc = 0;
        for (im = 0; im < sizeof mags / sizeof mags[0]; im++) for (s = 0; s < 2; s++) for (j = 0; j < 2; j++) {
            b = mags[im] | (s ? 0x80000000UL : 0) | (j ? 0x5a5a0000UL & 0x7fff0000UL : 0);
            r = (unsigned long)(frac ? fixed_mul_frac((long)avals[ia], (long)b) : fixed_mul_trig((long)avals[ia], (long)b));
            if (r != model(avals[ia], b, !frac)) { bad++; t_line("%s MODEL a=%08lx b=%08lx got=%08lx want=%08lx", frac ? "frac" : "trig", avals[ia], b, r, model(avals[ia], b, !frac)); }
            crc = t_crc_long(crc, (long)r);
        }
        t_line("%s.a%08lx crc=%08lx x*ffff=%08lx x*-8000=%08lx", frac ? "frac" : "trig", avals[ia], crc,
               (unsigned long)(frac ? fixed_mul_frac((long)avals[ia], 0xffffL) : fixed_mul_trig((long)avals[ia], 0xffffL)),
               (unsigned long)(frac ? fixed_mul_frac((long)avals[ia], (long)0x80008000UL) : fixed_mul_trig((long)avals[ia], (long)0x80008000UL)));
        crcall = t_crc_long(crcall, (long)crc);
    }
    t_seed(frac ? 22 : 11); crc = 0;
    for (k = 0; k < 4000; k++) {
        unsigned long a = t_rand(); b = t_rand();
        if (k & 1) a >>= t_rand_n(32);
        r = (unsigned long)(frac ? fixed_mul_frac((long)a, (long)b) : fixed_mul_trig((long)a, (long)b));
        if (r != model(a, b, !frac)) { bad++; if (bad < 10) t_line("%s MODEL a=%08lx b=%08lx got=%08lx", frac ? "frac" : "trig", a, b, r); }
        crc = t_crc_long(crc, (long)r);
    }
    t_line("%s.random4000 crc=%08lx table=%08lx", frac ? "frac" : "trig", crc, crcall);
}

static void part_abs(void)
{
    static const unsigned long v[] = { 0, 1, 0xffffffffUL, 0x7fffffffUL, 0x80000000UL, 0x80000001UL, 12345, 0xffffcfc7UL };
    unsigned k; unsigned long crc = 0, r;
    for (k = 0; k < sizeof v / sizeof v[0]; k++) { r = (unsigned long)math_abs((long)v[k]); t_line("abs.%08lx = %08lx", v[k], r); }
    t_seed(5);
    for (k = 0; k < 2000; k++) {
        long x = (long)t_rand(); r = (unsigned long)math_abs(x);
        if ((long)r != (x < 0 ? -x : x)) bad++;
        crc = t_crc_long(crc, (long)r);
    }
    t_line("abs.random2000 crc=%08lx", crc);
}

static unsigned long trig(void) { unsigned long m = t_rand_n(0x10000); return m | (t_rand_n(2) ? 0x80000000UL : 0); }

static void part_height(void)
{
    unsigned k, clamps = 0; unsigned long r, crc = 0, sd;
    static const long dist[][2] = { { 0, 0 }, { 0x1680, 0 }, { 0x167f, 0 }, { 0x10000, 0 }, { -0x10000, 0 }, { 0x7fff0000L, 0 }, { 0, 0x20000L }, { 0x30000L, -0x30000L } };
    /* fixed cases: cos = 1.0 (0xffff), sin = 0: depth = trig(dy, cos) */
    for (k = 0; k < sizeof dist / sizeof dist[0]; k++) {
        g_ray_origin_x = 0x50000L; g_ray_origin_y = 0x70000L; g_ray_y = g_ray_origin_y + dist[k][0]; g_ray_x = g_ray_origin_x + dist[k][1];
        g_view_cos = 0xffff; g_view_sin = 0; g_view_param_a = 0x1a0000L;
        sd = t_crc_stubdata(); r = view_hit_column_height(); if (sd != t_crc_stubdata()) { bad++; t_line("height: data changed"); }
        t_line("height.fixed%u dy=%08lx dx=%08lx h=%08lx", k, (unsigned long)dist[k][0], (unsigned long)dist[k][1], r);
    }
    g_ray_y = g_ray_origin_y + 0x2000; g_view_param_a = 0x7fffffffL; r = view_hit_column_height();
    t_line("height.big h=%08lx", r);                                          /* depth 0x1fff: 0x7fffffff / 0x1f = 0x4210842, only the low word is kept */
    t_seed(77);
    for (k = 0; k < 3000; k++) {
        g_ray_origin_x = (long)t_rand_n(0x400000); g_ray_origin_y = (long)t_rand_n(0x400000);
        g_ray_x = g_ray_origin_x + (long)t_rand_n(0x80000) - 0x40000L; g_ray_y = g_ray_origin_y + (long)t_rand_n(0x80000) - 0x40000L;
        g_view_cos = (long)trig(); g_view_sin = (long)trig(); g_view_param_a = (long)t_rand_n(0x800000);
        r = view_hit_column_height();
        if (r == (unsigned long)(g_view_param_a / (0x1680 >> 8)) % 0x10000UL) clamps++;
        crc = t_crc_long(crc, (long)r);
    }
    t_line("height.random3000 crc=%08lx clamp-valued=%u", crc, clamps);
}

static void part_project(void)
{
    unsigned k, n[4] = { 0, 0, 0, 0 }; unsigned long crc = 0, sd; short col; unsigned short size;
    static const long pts[][2] = { { 0x10000L, 0 }, { 0x7800L, 0 }, { 0x7801L, 0 }, { 0x77ffL, 0 }, { 0x2000L, 0 }, { 0, 0 }, { -0x10000L, 0 },
                                   { 0x30000L, 0x8000L }, { 0x30000L, -0x8000L }, { 0x120000L, 0x40000L }, { 0x8000L, 0x30000L } };
    g_ray_origin_x = 0x100000L; g_ray_origin_y = 0x200000L; g_view_cos = 0xffff; g_view_sin = 0;
    g_sintab_param7 = 160; g_sintab_param3 = 160; g_view_param_a = 0x1a0000L;
    for (k = 0; k < sizeof pts / sizeof pts[0]; k++) {
        col = 0x1111; size = 0x2222; sd = t_crc_stubdata();
        view_project_point(g_ray_origin_y + pts[k][0], g_ray_origin_x + pts[k][1], &col, &size);
        if (sd != t_crc_stubdata()) { bad++; t_line("project: data changed"); }
        t_line("project.fixed%u da=%08lx db=%08lx col=%04x size=%04x", k, (unsigned long)pts[k][0], (unsigned long)pts[k][1], (unsigned short)col, size);
    }
    t_seed(99);
    for (k = 0; k < 3000; k++) {
        long a, b, d;
        g_ray_origin_x = (long)t_rand_n(0x400000); g_ray_origin_y = (long)t_rand_n(0x400000);
        g_view_cos = (long)trig(); g_view_sin = (long)trig();
        g_sintab_param7 = (long)t_rand_n(400); g_sintab_param3 = (long)t_rand_n(320); g_view_param_a = (long)t_rand_n(0x400000);
        a = g_ray_origin_y + (long)t_rand_n(0x100000) - 0x80000L; b = g_ray_origin_x + (long)t_rand_n(0x100000) - 0x80000L;
        col = 0x1111; size = 0x2222;
        view_project_point(a, b, &col, &size);
        d = fixed_mul_trig(a - g_ray_origin_y, g_view_cos) - fixed_mul_trig(b - g_ray_origin_x, g_view_sin) - 0x2000;
        if (d < 0) { n[0]++; if (size != 0 || col != 0x1111) bad++; }
        else if (d < 0x5800) { n[1]++; if (size != 0 || col != 0x1111) bad++; }
        else if (d < 0x10000L) n[2]++; else n[3]++;
        crc = t_crc_long(crc, (long)col); crc = t_crc_long(crc, (long)size);
    }
    t_line("project.random3000 crc=%08lx behind=%u near=%u visible-lo=%u visible-hi=%u", crc, n[0], n[1], n[2], n[3]);
    t_check("project: every arm reached", n[0] > 0 && n[1] > 0 && n[2] > 0 && n[3] > 0, 1);
}

int main(void)
{
    t_stub_counting = 0;
    part_mul(0); part_mul(1); part_abs(); part_height(); part_project();
    t_check("property failures", bad, 0);
    return t_done();
}
