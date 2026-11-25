/* @modular CODE2 */
#include "c2state.h"
/* vmath.c - C reference implementation of the fixed-point and projection helpers in the non-AIL part of
   src/thirdparty/ail/ail.asm (CODE.2 a45680): fixed_mul_trig, fixed_mul_frac, math_abs, view_hit_column_height,
   view_project_point.  Compiled and linked only in the IMPL=c configuration (docs/refactor/phase3-rules.md, "C
   references of assembler routines"); the assembler stays the DOS default.  Certified by the tests vmath and cast (and
   the other tests that link ail.asm: view, vsprite, move2) with the expected files captured from the assembler (docs/refactor/cref.csv).  The compilers have no 64-bit
   integer type: the 32 x 32 -> 64-bit product and the 64 / 32-bit division of view_project_point are written out. */
#include "c2xref.h"

/* |a| * (b & 0xffff) >> 16 as the 16-bit limbs of the assembler give it (32 bits of the 48-bit product), negated
   when neg is set; a = 0x80000000 stays 0x80000000 after the negation and counts as 2^31 */
static unsigned long mul_trig(unsigned long a, unsigned long b, int neg)
{
    unsigned long m = b & 0xffffUL, u;
    if (a & 0x80000000UL) { a = 0UL - a; neg ^= 1; }
    u = (a >> 16) * m + (((a & 0xffffUL) * m) >> 16);
    return neg ? 0UL - u : u;
}

/* b: a sine / cosine table entry, magnitude in the low word, sign in bit 31 (bits 16..30 are ignored) */
int fixed_mul_trig(int a, int b) { return (int)mul_trig((unsigned long)a, (unsigned long)b, (b & 0x80000000UL) != 0); }

/* b: an unsigned 16-bit fraction, the rest of b is ignored */
int fixed_mul_frac(int a, int b) { return (int)mul_trig((unsigned long)a, (unsigned long)b, 0); }

int math_abs(int v) { return v < 0 ? (int)(0UL - (unsigned long)v) : v; }

/* depth along the view of the ray hit, at least 0x1680; the projected height is param_a / (depth >> 8), 16 bits */
unsigned int view_hit_column_height(void)
{
    int d = fixed_mul_trig(cam->ray_y - cam->ray_origin_y, cam->view_cos) - fixed_mul_trig(cam->ray_x - cam->ray_origin_x, cam->view_sin);
    if (d < 0x1680) d = 0x1680;
    return ((unsigned long)cam->view_param_a / ((unsigned long)d >> 8)) & 0xffffUL;
}

/* (a * b) / d with a 64-bit product and the truncating signed division of imul / idiv; the quotient must fit in 32
   bits (the assembler's idiv faults otherwise; no caller's input does that).  Only the low 32 bits are returned. */
static long muldiv64(long a, long b, long d)
{
    unsigned long ua = a < 0 ? 0UL - (unsigned long)a : (unsigned long)a, ub = b < 0 ? 0UL - (unsigned long)b : (unsigned long)b;
    unsigned long ud = d < 0 ? 0UL - (unsigned long)d : (unsigned long)d;
    unsigned long lo, hi, mid1, mid2, r = 0, q = 0, c; int neg = (a < 0) != (b < 0), i;
    lo = (ua & 0xffffUL) * (ub & 0xffffUL);
    mid1 = (ua >> 16) * (ub & 0xffffUL); mid2 = (ua & 0xffffUL) * (ub >> 16);
    hi = (ua >> 16) * (ub >> 16) + (mid1 >> 16) + (mid2 >> 16);
    c = lo + (mid1 << 16); hi += c < lo; lo = c;
    c = lo + (mid2 << 16); hi += c < lo; lo = c;
    for (i = 63; i >= 0; i--) {                       /* restoring division, one quotient bit per step */
        unsigned long top = r >> 31;
        r = r << 1 | ((i >= 32 ? hi >> (i - 32) : lo >> i) & 1UL);
        q <<= 1;
        if (top || r >= ud) { r -= ud; q |= 1; }
    }
    if (d < 0) neg ^= 1;
    return neg ? (long)(0UL - q) : (long)q;
}

/* the world point (a, b) relative to the eye: depth d = a' cos - b' sin - 0x2000, lateral l = a' sin + b' cos; below
   0x5800 (behind or too near) the size is 0 and the column is not written; else column = param3 + param7 * l / d
   (16 bits), size = param_a / (d >> 8).  No result (the assembler returns with eax as it came). */
void view_project_point(int a, int b, short *col, unsigned short *size)
{
    int da = a - cam->ray_origin_y, db = b - cam->ray_origin_x, d, l;
    d = fixed_mul_trig(da, cam->view_cos) - fixed_mul_trig(db, cam->view_sin) - 0x2000;
    l = fixed_mul_trig(da, cam->view_sin) + fixed_mul_trig(db, cam->view_cos);
    if (d < 0x5800) { *size = 0; return; }
    *col = (short)(g_sintab_param3 + muldiv64(g_sintab_param7, l, d));
    *size = (unsigned short)(cam->view_param_a / (d >> 8));
}
