/* TWIN TEST: the small resource loaders of m474e0 (CODE.1: m1e0d0) and m47590 (CODE.1: m1e190), unmodified objects.
   res_load_sound_block (type 5): copy the 0x1c-byte header the resource points to into a new block of 0x1b + size bytes and
   read the rest from the file;  res_load_packed_blob (types 6 and 7 in CODE.2; CODE.1 has a second copy res_load_packed_blob_t7 that is not
   driven here): read a length word, allocate n + 2, store n, unpack through the stream reader.  The two free functions
   pass the pointer to pf_mem_free.  All callees are driver-side fakes that log their arguments (allocation sizes, read counts and
   descriptors, stream calls, unpack arguments); the allocator hands out blocks of a static pool, so pointers are printed
   as offsets inside the block. */
#include <stdio.h>
#include <string.h>
#include "t.h"
/* covers: res_load_sound_block res_free_sound_block res_load_packed_blob res_free_packed_blob */
struct H { short a[11]; int size; char c1, c2; };
extern struct H *res_load_sound_block(char *hdr, int fd);
extern void res_free_sound_block(void *p);
extern unsigned short *res_load_packed_blob(int unused, int fd);
extern void res_free_packed_blob(void *p);

static unsigned char pool[600]; static int alloc_n, freed_ok, freed_bad; static int last_size;
static unsigned char *last_blk;
static int rd_n, rd_bytes, rd_fd, rd_off; static unsigned short script_len;
static char lg[400];
void *pf_mem_alloc(int n) { last_size = n; alloc_n++; memset(pool, 0xcd, sizeof pool); last_blk = pool + 3; return last_blk; }
void pf_mem_free(void *p) { if (p == last_blk) freed_ok++; else freed_bad++; }
int pf_file_read(void *p, unsigned n, int fd)
{
    unsigned i; unsigned char *d = (unsigned char *)p;
    rd_n++; rd_bytes = (int)n; rd_fd = fd;
    rd_off = (last_blk && d >= last_blk && d < pool + sizeof pool) ? (int)(d - last_blk) : -1;
    if (n == 2 && rd_off < 0) { memcpy(p, &script_len, 2); return 2; }
    for (i = 0; i < n; i++) d[i] = (unsigned char)(0x40 + i + fd);
    return (int)n;
}
static int sf_fd, sb_calls; static int u_a, u_b, u_off, u_d, u_e, u_n;
void stream_set_file(int fd) { sf_fd = fd; strcat(lg, "F"); }
void stream_begin(void) { sb_calls++; strcat(lg, "B"); }
void lzss_unpack_start(int a, int b, int c, int d, unsigned char e) { u_a = a; u_b = b; u_off = (int)((unsigned char *)c - last_blk); u_d = d; u_e = e; u_n++; strcat(lg, "U"); }

int main(void)
{
    static const int sizes[] = { 1, 2, 3, 28, 29, 100, 300, 500 };
    static const int fds[] = { 0, 3, 17, -1 };
    static const unsigned lens[] = { 0, 1, 2, 3, 255, 256, 0x7fff, 0xffff, 0x8000 };
    static char hdr[16]; static struct H src;
    struct H *p; unsigned short *q; int i, j, k; unsigned long crc;
    t_stub_counting = 1;
    for (i = 0; i < 8; i++) for (j = 0; j < 4; j++) {
        memset(&src, 0, sizeof src);
        for (k = 0; k < 11; k++) src.a[k] = (short)(0x1111 * (k + 1) + i);
        src.size = sizes[i]; src.c1 = (char)(0x30 + i); src.c2 = (char)(0xe0 + j);
        memset(hdr, 0x99, sizeof hdr); { struct H *sp = &src; memcpy(hdr + 5, &sp, sizeof sp); }
        alloc_n = rd_n = 0; rd_bytes = rd_fd = rd_off = -2;
        p = res_load_sound_block(hdr, fds[j]);
        crc = t_crc(0, pool, 0x1b + (sizes[i] > 0 ? 8 : 0));
        t_line("snd.%d.%d allocs=%d asize=%d ret=%s hdr=%08lx size=%d c=%02x,%02x reads=%d n=%d fd=%d off=%d pool=%08lx",
               i, j, alloc_n, last_size, (unsigned char *)p == last_blk ? "blk" : "other",
               t_crc(0, p, 22), p->size, (unsigned char)p->c1, (unsigned char)p->c2, rd_n, rd_bytes, rd_fd, rd_off, crc);
    }
    freed_ok = freed_bad = 0; last_blk = pool + 3; res_free_sound_block(pool + 3); res_free_sound_block(pool + 9);
    t_line("free snd ok=%d bad=%d", freed_ok, freed_bad);
    freed_ok = freed_bad = 0; res_free_packed_blob(pool + 3); res_free_packed_blob(pool + 11); res_free_packed_blob(0);
    t_line("free blob ok=%d bad=%d", freed_ok, freed_bad);

    for (i = 0; i < 9; i++) for (j = 0; j < 4; j++) {
        script_len = (unsigned short)lens[i]; alloc_n = rd_n = sb_calls = u_n = 0; lg[0] = 0; sf_fd = -9;
        last_blk = 0; q = 0;
        /* the allocation inside the function sets last_blk; the length read happens before it */
        q = res_load_packed_blob(0x1234 + i, fds[j]);
        t_line("blob.%d.%d len=%u alloc=%d first=%u order=%s setfile=%d begin=%d unpack=(%d,%d,off %d,%d,%d) reads=%d fd=%d ret=%s",
               i, j, lens[i], last_size, *q, lg, sf_fd, sb_calls, u_a, u_b, u_off, u_d, u_e, rd_n, rd_fd, (unsigned char *)q == last_blk ? "blk" : "other");
    }
    return t_done();
}
