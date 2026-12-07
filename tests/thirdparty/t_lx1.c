/* Class 3/4 unit test, CODE.1: the LX loader of the sound library, module m1f750 (lx_read, lx_image_size, pf_audio_load_driver), from the unmodified
   object of the exact build.  The inputs are synthetic LX images built by the driver (header, object table, page table, fixup tables, data
   pages; two objects, three pages), read either from memory (flags bit 0) or from a file the driver writes (LXTEST.BIN, removed at the end)
   through the C library's open / lseek / read / tell.  pf_mem_alloc, the only game function pf_audio_load_driver calls, is a fake (the destination block).
   The loaded block is observed as bytes; the words the fixups write are absolute addresses, which the driver rewrites to f0000000 + the
   offset in the block before printing.
   covers: lx_read lx_image_size pf_audio_load_driver
   Arms:
     lx_read       flags bit 0: memcpy from (fd + off), returns off + n; else lseek / read / tell on the descriptor (flags 0 and 4 both take the file path)
     lx_image_size memory image / file (open fails -> 0); signature not "LX" -> 0 (file closed); object table summed + 0xf (also with 0 objects)
     pf_audio_load_driver       open fails -> 0; LX_ALLOC_DEST: pf_mem_alloc fails -> 0 (the file is closed), succeeds -> block of image_size bytes; not LX -> 0;
                   the objects: a writable+readable object (flags & 3 == 3) starts on a 16-byte boundary (dst aligned or not), a read-only one does not;
                   the last page of an object is cut to the object's virtual size; the fixups: the three refusals (type & 7 == 0; flags & 4 without
                   & 0x20; type & 0x20) and the accepted flags 4 | 0x20, a source offset beyond the page size is skipped
   Found (original behaviour): pf_audio_load_driver reads the page table from its first entry for EVERY object (the object's page_index is ignored): object 2
   gets the data of page 1.  Not reached: more than 10 objects or 100 pages (stack arrays of pf_audio_load_driver, no bounds check). */
/* branch-review: lx_image_size CODE1 (4.S18)
 *   source: src/thirdparty/ail/lx.c at phase3; case ids of tests/expected/code1/lx1.txt (image_size memory / file mode=N, image_size missing file)
 *   if#1    flags & LX_IMAGE_IN_MEMORY: taken image_size (memory mode=0 .. 7); not taken image_size (file mode=0 .. 7, missing file)
 *   if#2    fd == -1: taken image_size (missing file -> 0); not taken image_size (file mode=0 -> 47)
 *   if#3    strcmp(signature, "LX"): taken image_size (memory / file mode=5: signature XX -> 0); not taken image_size (mode=0 -> 47)
 *   loop#1  for (k < header.object_count): exit at the bound image_size (mode=0: two objects, 0x28 + 0x10 + 0xf = 47); zero passes image_size (mode=6: no objects -> f); no early exit
 *   if#4    !(flags & LX_IMAGE_IN_MEMORY) (close): taken image_size (file mode=0); not taken image_size (memory mode=0)
 *   mutate-branches: 5 of 5 killed (CONFIG=reference)
 */
/* branch-review: pf_audio_load_driver CODE1 (4.S18)
 *   source: src/thirdparty/ail/lx.c at phase3; case ids of tests/expected/code1/lx1.txt (load memory / file mode=N ..., load missing file: block bytes, result, pf_mem_alloc log)
 *   if#1    flags & LX_IMAGE_IN_MEMORY: taken load (memory mode=0 dst aligned flags 1); not taken load (file mode=0 flags 0, missing file)
 *   if#2    fd == -1: taken load (missing file -> null, no allocation); not taken load (file mode=0 flags 0 -> dst)
 *   if#3    flags & LX_ALLOC_DEST: taken load (memory mode=0 alloc (+1) flags 5: pf_mem_alloc(71)); not taken load (memory mode=0 dst aligned flags 1: no call)
 *   if#4    !dst: taken load (memory alloc fails -> null; file mode=0 flags 4, alloc fails -> null); not taken load (alloc (+1) flags 5 -> dst)
 *   if#5    !(flags & LX_IMAGE_IN_MEMORY) after the failed allocation: taken close.file (alloc fails: next fd=first+0, the file was closed); not taken load (memory alloc fails)
 *   if#6    strcmp(signature, "LX"): taken load (memory / file mode=5 -> null); not taken load (mode=0 -> dst)
 *   if#7    !(flags & LX_IMAGE_IN_MEMORY) on a bad signature: taken close.file (mode=5: next fd=first+0); not taken close.memory (mode=5: close-error=1 comes from lx_image_size's own close, B650; pf_audio_load_driver adds none)
 *   loop#1  for (i < header.object_count): exit at the bound load (mode=0: two objects); no early exit
 *   loop#2  for (j < object_entry.page_count): exit at the bound load (object 1: two pages, object 2: one page); no early exit
 *   if#8    j == 0: taken load (the first page of each object sets its base); not taken load (the second page of object 1)
 *   if#9    (flags & 2) && (flags & 1) && (cur & 0xf): all load (object 2, flags 3, behind object 1 at +0x28 / +0x29: aligned to +0x30); flags & 2 false load (object 1, flags 1); cur & 0xf zero load (memory mode=8: object 1 of 0x30 bytes, object 2 follows without a gap)
 *   if#10   virtual size left < page size: taken load (object 1's second page cut to 8 bytes); not taken load (object 1's first page, 0x20 bytes)
 *   loop#3  for (page < header.page_count): exit at the bound load (three pages); no early exit (the refusals return inside, if#12 .. if#17)
 *   if#11   fixup_start != fixup_end: taken load (pages 0 and 2: records); not taken load (page 1: an empty range 14 .. 14)
 *   loop#4  do ... while (pos < end of the page's records): exit at the bound load (mode=0: two records of page 0, one of page 2); early exits load (mode=1 .. 3 refusals)
 *   if#12   !(fixup_type & 7): taken load (memory / file mode=1: type 0 -> null); not taken load (mode=0)
 *   if#13   !(flags & LX_IMAGE_IN_MEMORY) (close): taken close.file (mode=1: next fd=first+0); not taken close.memory (mode=1: close-error=0)
 *   if#14   (fixup_flags & 4) && !(fixup_flags & 0x20): both load (mode=2: flags 4 -> null); & 4 false load (mode=0, mode=7: flags 0x20 accepted); & 0x20 set load (mode=4: flags 0x24 accepted)
 *   if#15   !(flags & LX_IMAGE_IN_MEMORY) (close): taken close.file (mode=2: next fd=first+0); not taken close.memory (mode=2: close-error=0)
 *   if#16   fixup_type & 0x20: taken load (mode=3: type 0x27 -> null); not taken load (mode=0)
 *   if#17   !(flags & LX_IMAGE_IN_MEMORY) (close): taken close.file (mode=3: next fd=first+0); not taken close.memory (mode=3: close-error=0)
 *   if#18   fixup_source <= header.page_size: taken load (sources 4 and 8: the patched words f000...); not taken load (source 0x30 beyond the page size: skipped)
 *   if#19   !(flags & LX_IMAGE_IN_MEMORY) (final close): taken close.file (mode=0 -> dst: next fd=first+0); not taken close.memory (mode=0: close-error=0)
 *   mutate-branches: 26 of 26 killed (CONFIG=reference)
 *   cases added: close.memory* close.file* and load memory mode=8 (4.S18)
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "t.h"
#include "lg.h"
/* the module's entry points do not preserve ebx (the sound library's calling convention, see the pragma in lx.c) */
#pragma aux lx_read modify [eax ebx ecx edx];
#pragma aux lx_image_size modify [eax ebx ecx edx];
#pragma aux pf_audio_load_driver modify [eax ebx ecx edx];
extern int lx_read(int fd, int off, int flags, void *dst, int n);
extern int lx_image_size(char *name, int flags);
extern void *pf_audio_load_driver(char *name, int flags, char *dst);
extern int open(const char *, int, ...); extern int close(int);

static unsigned char pool[512 + 16], img[0x400];
static unsigned char *aligned;                          /* pool, rounded up to 16 */
static int alloc_fail, alloc_off;
void *pf_mem_alloc(int n) { lg("mem_alloc", 1, n); return alloc_fail ? 0 : (void *)(aligned + alloc_off); }

struct hdr { char unk_00[0x14]; unsigned page_count; char unk_18[0x10]; unsigned page_size, page_shift; char unk_30[0x10];
             unsigned object_table_offset, object_count, page_table_offset; char unk_4c[0x1c]; unsigned fixup_page_table_offset, fixup_record_table_offset; char unk_70[0x10]; unsigned data_pages_offset; char unk_84[0xac - 0x84]; };
#define H 0x40
static void put32(int o, unsigned v) { memcpy(img + o, &v, 4); }
static void put16(int o, unsigned v) { img[o] = (unsigned char)v; img[o + 1] = (unsigned char)(v >> 8); }
static void rec(int *p, int type, int flags, int src, int obj, int tgt) { img[(*p)++] = (unsigned char)type; img[(*p)++] = (unsigned char)flags; put16(*p, src); *p += 2; img[(*p)++] = (unsigned char)obj; put16(*p, tgt); *p += 2; }

/* mode: 0 good; 1 type 0; 2 flags 4; 3 type 0x27; 4 flags 0x24 (accepted); 5 signature XX; 6 two objects but zero (object_count 0); 7 flags 0x20 (accepted);
   8 good, object 1 of 0x30 bytes (object 2 starts on a 16-byte boundary) */
static void build(int mode)
{
    struct hdr h; int i, p, fp;
    memset(img, 0, sizeof img); memset(&h, 0, sizeof h);
    h.page_count = 3; h.page_size = 0x20; h.page_shift = 0; h.object_table_offset = 0x100; h.object_count = mode == 6 ? 0 : 2; h.page_table_offset = 0x140;
    h.fixup_page_table_offset = 0x180; h.fixup_record_table_offset = 0x1a0; h.data_pages_offset = 0x300;
    put32(0x3c, H); img[H] = mode == 5 ? 'X' : 'L'; img[H + 1] = 'X';
    memcpy(img + H + 2, (char *)&h + 2, sizeof h - 2);
    /* objects: {virtual_size, base, flags, page_index, page_count, reserved} */
    put32(H + 0x100, mode == 8 ? 0x30 : 0x28); put32(H + 0x108, 1); put32(H + 0x10c, 1); put32(H + 0x110, 2);
    put32(H + 0x118, 0x10); put32(H + 0x120, 3); put32(H + 0x124, 3); put32(H + 0x128, 1);
    /* pages: {data_offset, size, flags} */
    put32(H + 0x140, 0); put16(H + 0x144, 0x20); put32(H + 0x148, 0x20); put16(H + 0x14c, 0x20); put32(H + 0x150, 0x40); put16(H + 0x154, 0x10);
    for (i = 0; i < 0x80; i++) img[0x300 + i] = (unsigned char)(i * 3 + 1);
    fp = H + 0x1a0; p = fp;
    rec(&p, mode == 1 ? 0 : mode == 3 ? 0x27 : 7, mode == 2 ? 4 : mode == 4 ? 0x24 : mode == 7 ? 0x20 : 0, 4, 1, 0x0c);
    rec(&p, 7, 0, 0x30, 2, 1);
    put32(H + 0x180, 0); put32(H + 0x184, 14); put32(H + 0x188, 14); put32(H + 0x18c, 21);
    rec(&p, 7, 0, 8, 2, 3);
}
static void write_file(void) { FILE *f = fopen("LXTEST.BIN", "wb"); fwrite(img, 1, sizeof img, f); fclose(f); }

static void shown(const char *id, void *r, unsigned char *dst, int n)
{
    unsigned char c[0x60]; int i; unsigned w;
    memcpy(c, dst, n);
    for (i = 0; i + 4 <= n; i++) { memcpy(&w, c + i, 4); if (w >= (unsigned)dst && w < (unsigned)dst + 0x400) { w = 0xf0000000u + (w - (unsigned)dst); memcpy(c + i, &w, 4); i += 3; } }
    t_line("%s -> %s", id, r == 0 ? "null" : r == (void *)dst ? "dst" : "OTHER"); t_hex("   block", c, n); lg_dump("   log");
}

int main(void)
{
    int mode, k, r; static char dummy[1]; unsigned char out[16];
    aligned = (unsigned char *)(((unsigned)pool + 15) & ~15u);
    t_line("lx1 start");
    /* lx_read */
    build(0);
    for (k = 0; k < 4; k++) {
        memset(out, 0xee, sizeof out);
        r = lx_read((int)img, 0x3c + k, 1, out, 4 + k);   /* memory image */
        t_line("lx_read memory off=%x n=%d -> %x", 0x3c + k, 4 + k, r); t_hex("   out", out, 12);
    }
    write_file();
    { int fd;
      for (k = 0; k < 4; k++) {
        fd = open("LXTEST.BIN", 0x8000); memset(out, 0xee, sizeof out);
        r = lx_read(fd, 0x40 + 3 * k, k & 1 ? 4 : 0, out, 2 + k);
        t_line("lx_read file flags=%d off=%x n=%d -> %x", k & 1 ? 4 : 0, 0x40 + 3 * k, 2 + k, r); t_hex("   out", out, 8); close(fd); } }
    /* lx_image_size */
    for (mode = 0; mode < 8; mode++) { build(mode); t_line("image_size memory mode=%d -> %x", mode, lx_image_size((char *)img, 1)); }
    for (mode = 0; mode < 8; mode++) { build(mode); write_file(); t_line("image_size file mode=%d -> %x", mode, lx_image_size("LXTEST.BIN", 0)); }
    t_line("image_size missing file -> %x", lx_image_size("NOFILE.BIN", 0));
    /* pf_audio_load_driver.  Mode 6 (no objects, three pages in the header) is not loaded: page_addr[] would be uninitialised stack when the fixups run. */
    for (mode = 0; mode < 8; mode++) for (k = 0; k < 3; k++) {
        char id[60]; void *p; unsigned char *want; if (mode == 6) continue;
        build(mode); memset(pool, 0x99, sizeof pool); lg_reset(); alloc_fail = 0; alloc_off = 1; want = k == 0 ? aligned : aligned + 1;
        p = pf_audio_load_driver((char *)img, k == 2 ? 5 : 1, (char *)want);
        sprintf(id, "load memory mode=%d %s", mode, k == 0 ? "dst aligned flags 1" : k == 1 ? "dst +1 flags 1" : "alloc (+1) flags 5");
        shown(id, p, want, 0x58);
    }
    build(0); memset(pool, 0x99, sizeof pool); lg_reset(); alloc_fail = 1; { void *p = pf_audio_load_driver((char *)img, 5, dummy); shown("load memory alloc fails", p, aligned, 8); }
    for (mode = 0; mode < 8; mode++) for (k = 0; k < 3; k++) {
        char id[60]; void *p; if (mode == 6) continue; build(mode); write_file(); memset(pool, 0x99, sizeof pool); lg_reset(); alloc_fail = 0; alloc_off = 0;
        alloc_fail = k == 2;
        p = pf_audio_load_driver("LXTEST.BIN", k == 0 ? 0 : 4, k == 0 ? (char *)aligned : dummy);
        sprintf(id, "load file mode=%d %s", mode, k == 0 ? "flags 0" : k == 1 ? "flags 4" : "flags 4, alloc fails");
        shown(id, p, aligned, 0x58);
    }
    lg_reset(); alloc_fail = 0; { void *p = pf_audio_load_driver("NOFILE.BIN", 0, (char *)aligned); shown("load missing file", p, aligned, 4); p = pf_audio_load_driver("NOFILE.BIN", 4, dummy); shown("load missing file with alloc", p, aligned, 4); }
    /* lane 4.S18: the closes after a refusal made visible (errno after the memory loads: no descriptor closed - the "descriptor"
       is the image address; the next descriptor after the file loads: the file was closed), and mode 8 (no alignment gap) */
    { static const int cm[5] = { 0, 1, 2, 3, 5 }; int fd, fd0; void *p;
      build(0); write_file(); fd0 = open("LXTEST.BIN", 0x8000); close(fd0);   /* the first free descriptor (host neutral: printed relative to it) */
      for (k = 0; k < 5; k++) { build(cm[k]); alloc_fail = 0; alloc_off = 0; lg_reset(); errno = 0; p = pf_audio_load_driver((char *)img, 1, (char *)aligned);
          t_line("close.memory mode=%d -> %s close-error=%d", cm[k], p ? "dst" : "null", errno != 0); }
      for (k = 0; k < 5; k++) { build(cm[k]); write_file(); lg_reset(); p = pf_audio_load_driver("LXTEST.BIN", 0, (char *)aligned); fd = open("LXTEST.BIN", 0x8000);
          t_line("close.file mode=%d -> %s next fd=first+%d", cm[k], p ? "dst" : "null", fd - fd0); close(fd); }
      build(0); write_file(); lg_reset(); alloc_fail = 1; p = pf_audio_load_driver("LXTEST.BIN", 4, dummy); alloc_fail = 0; fd = open("LXTEST.BIN", 0x8000);
      t_line("close.file alloc fails -> %s next fd=first+%d", p ? "dst" : "null", fd - fd0); close(fd);
      build(8); memset(pool, 0x99, sizeof pool); lg_reset(); p = pf_audio_load_driver((char *)img, 1, (char *)aligned); shown("load memory mode=8 dst aligned flags 1", p, aligned, 0x58); }
    remove("LXTEST.BIN");
    return t_done();
}
