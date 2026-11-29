/* CODE.1 only: the second copies of the packed-blob routines of m1e190: res_load_packed_blob_t7 (identical body to the type-6 loader
   res_load_packed_blob, which test ldrs drives) and res_free_packed_blob_t6 (the free routine of type 6: passes the block to pf_mem_free).
   They have no CODE.2 twin (CODE.2 keeps one copy of each), so this is a CODE.1 test; the loader sweep is the one of test ldrs, so
   the expected lines can be compared with ldrs's "blob" lines of CODE.1 (same values).  All callees are driver-side fakes that log
   their arguments (allocation size, read count and descriptor, stream calls, unpack arguments); the allocator hands out a static
   block, pointers are printed as offsets.
   Arms: loader: length word read (2 bytes from the descriptor), allocation of length + 2, length stored in the first word, stream
   set up on the descriptor, unpack started with the blob data address / length (no branches; swept over lengths 0 .. 0xffff and
   descriptors 0, 3, 17, -1); free: block address handed to pf_mem_free (a block, another address, 0).
   covers: res_load_packed_blob_t7 res_free_packed_blob_t6 */
#include <stdio.h>
#include <string.h>
#include "t.h"
extern unsigned short *res_load_packed_blob_t7(int unused, int fd);
extern void res_free_packed_blob_t6(void *p);

static unsigned char pool[600]; static int alloc_n, freed_ok, freed_bad; static int last_size;
static unsigned char *last_blk;
static int rd_n, rd_bytes, rd_fd, rd_off; static unsigned short script_len;
static char lg[400];
void *pf_mem_alloc(int n) { last_size = n; alloc_n++; memset(pool, 0xcd, sizeof pool); last_blk = pool + 3; return last_blk; }
void pf_mem_free(void *p) { if (p == last_blk) freed_ok++; else freed_bad++; }
int pf_file_read(void *p, unsigned n, int fd)
{
    unsigned char *d = (unsigned char *)p;
    rd_n++; rd_bytes = (int)n; rd_fd = fd;
    rd_off = (last_blk && d >= last_blk && d < pool + sizeof pool) ? (int)(d - last_blk) : -1;
    if (n == 2 && rd_off < 0) { memcpy(p, &script_len, 2); return 2; }
    return (int)n;
}
static int sf_fd, sb_calls; static int u_a, u_b, u_off, u_d, u_e, u_n;
void stream_set_file(int fd) { sf_fd = fd; strcat(lg, "F"); }
void stream_begin(void) { sb_calls++; strcat(lg, "B"); }
void lzss_unpack_start(int a, int b, int c, int d, unsigned char e) { u_a = a; u_b = b; u_off = (int)((unsigned char *)c - last_blk); u_d = d; u_e = e; u_n++; strcat(lg, "U"); }

int main(void)
{
    static const int fds[] = { 0, 3, 17, -1 };
    static const unsigned lens[] = { 0, 1, 2, 3, 255, 256, 0x7fff, 0xffff, 0x8000 };
    unsigned short *q; int i, j;
    t_stub_counting = 1;
    freed_ok = freed_bad = 0; last_blk = pool + 3; res_free_packed_blob_t6(pool + 3); res_free_packed_blob_t6(pool + 11); res_free_packed_blob_t6(0);
    t_line("free blob t6 ok=%d bad=%d", freed_ok, freed_bad);
    for (i = 0; i < 9; i++) for (j = 0; j < 4; j++) {
        script_len = (unsigned short)lens[i]; alloc_n = rd_n = sb_calls = u_n = 0; lg[0] = 0; sf_fd = -9;
        last_blk = 0; q = 0;
        q = res_load_packed_blob_t7(0x1234 + i, fds[j]);
        t_line("blob7.%d.%d len=%u alloc=%d first=%u order=%s setfile=%d begin=%d unpack=(%d,%d,off %d,%d,%d) reads=%d fd=%d ret=%s",
               i, j, lens[i], last_size, *q, lg, sf_fd, sb_calls, u_a, u_b, u_off, u_d, u_e, rd_n, rd_fd, (unsigned char *)q == last_blk ? "blk" : "other");
    }
    return t_done();
}
