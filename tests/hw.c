/* Hardware helpers of the interrupt-level tests, see tests/include/hw.h.  C89, Watcom 9.5b and 10.0a. */
#include <conio.h>
#include <i86.h>
#include "hw.h"

void hw_pic_mask(int bits) { outp(0x21, bits); }
int hw_pic_get(void) { return inp(0x21); }
void hw_kbc_wait(void) { long k; for (k = 0; k < 200000L && (inp(0x64) & 2); k++) ; }
void hw_inject(int sc)
{
    long k;
    hw_kbc_wait(); outp(0x64, 0xd2); hw_kbc_wait(); outp(0x60, sc);
    for (k = 0; k < 200000L && !(inp(0x64) & 1); k++) ;
}
void hw_kbc_drain(void) { while (inp(0x64) & 1) inp(0x60); }
int hw_rtc_reg(int r) { int v; _disable(); outp(0x70, r); v = inp(0x71); _enable(); return v; }
int hw_rtc_sec(void)
{
    int a, b;
    do { while (hw_rtc_reg(0x0a) & 0x80) ; a = hw_rtc_reg(0); b = hw_rtc_reg(0); } while (a != b);
    return a;
}
int hw_rtc_elapsed(int s0)
{
    int v = hw_rtc_sec(), d = ((v >> 4) * 10 + (v & 15)) - ((s0 >> 4) * 10 + (s0 & 15));
    if (d < 0) d += 60;
    return d > 30 ? 0 : d;
}
unsigned hw_pit(void) { unsigned lo; _disable(); outp(0x43, 0); lo = inp(0x40); lo |= inp(0x40) << 8; _enable(); return lo; }
void hw_pit_divisor(unsigned d) { _disable(); outp(0x43, 0x36); outp(0x40, d & 0xff); outp(0x40, (d >> 8) & 0xff); _enable(); }
long hw_bios_ticks(void) { return *(volatile long *)0x46c; }
long hw_ticks_in_seconds(int (*ticks)(void), int n)
{
    int s0 = hw_rtc_sec(); long t0;
    while (hw_rtc_elapsed(s0) < 1) ;
    t0 = ticks();
    while (hw_rtc_elapsed(s0) < 1 + n) ;
    return ticks() - t0;
}
long hw_wraps_per_ticks(int (*ticks)(void), int n)
{
    long t0 = ticks(), w = 0; unsigned p0, p;
    while (ticks() == t0) ;
    t0 = ticks(); p0 = hw_pit();
    while (ticks() - t0 < n) { p = hw_pit(); if (p > p0) w++; p0 = p; }
    return w;
}
