/* Unit test, CODE.2, modular-only (lane 4.V5, docs/REFACTOR.md 6.5): the engine's text output of include/eng_out.h
   (src/engine/core/textout.c) at its boundary.  A printer output must hand every byte, in order, to the platform's
   pf_printer_put (n of them for a write of n, none for n <= 0) and flush through pf_printer_flush; a file output must
   make one pf_file_write of the caller's block, count and handle unchanged, per write (n passed as it is) and nothing on
   a flush.  The platform functions are logging fakes; any other call would be a stub of the generated table.
   New functions (phase 4): no reference and no phase 3 build, so the expectations are properties (t_check against
   the values passed) and the expected file was written from the modular build. */
/* covers: eng_out_printer eng_out_file eng_out_write eng_out_put eng_out_flush */
#include <stdio.h>
#include <string.h>
#include "t.h"
#include "eng_out.h"

static char lg[400]; static int ncalls;
static void L(const char *s) { if (strlen(lg) + strlen(s) + 2 < sizeof lg) { strcat(lg, " "); strcat(lg, s); } ncalls++; }
static const unsigned char block[5] = { 'a', 0, 0xff, '\r', 0x80 };
static const char *P(const void *p) { return p == block ? "block" : p == block + 2 ? "block+2" : "other"; }
void pf_printer_put(int c) { char b[40]; sprintf(b, "put(%x)", c); L(b); }
void pf_printer_flush(void) { L("flush"); }
int pf_file_write(void *buf, int count, int fd) { char b[80]; sprintf(b, "write(%s,%d,%d)", P(buf), count, fd); L(b); return count; }

static void expect(const char *what, const char *want)
{
    t_line("%s: calls=%d%s", what, ncalls, lg);
    t_check(what, strcmp(lg, want) == 0, 1);
    lg[0] = 0; ncalls = 0;
}
int main(void)
{
    struct eng_out o;
    eng_out_printer(&o);
    t_check("printer: kind", o.kind, ENG_OUT_PRINTER);
    eng_out_write(&o, block, 5); expect("printer write 5", " put(61) put(0) put(ff) put(d) put(80)");
    eng_out_write(&o, block, 0); expect("printer write 0", "");
    eng_out_write(&o, block, -3); expect("printer write -3", "");
    eng_out_put(&o, 0x10c); expect("printer put 0x10c (a byte)", " put(c)");
    eng_out_flush(&o); expect("printer flush", " flush");
    eng_out_file(&o, 0x12345);
    t_check("file: kind", o.kind, ENG_OUT_FILE);
    t_check("file: handle", o.fd, 0x12345);
    eng_out_write(&o, block + 2, 3); expect("file write 3", " write(block+2,3,74565)");
    eng_out_write(&o, block, 0); expect("file write 0", " write(block,0,74565)");
    eng_out_write(&o, block, -1); expect("file write -1", " write(block,-1,74565)");
    eng_out_put(&o, '\n'); expect("file put", " write(other,1,74565)");
    eng_out_flush(&o); expect("file flush", "");
    return t_done();
}
