/* TWIN TEST (game data): the sprite-set and font loaders of m3f960 (CODE.1: m172d0) on every sprite set (resource type 1)
   and every font (type 2) of the game's resource files RES0 .. RES15 (those that exist on G:), unmodified objects, with
   the real unpacker of the assembler module (lzss_unpack, res_sprite_merge_strips).
   The driver walks each file's offset table itself (count at 0, offsets from 4, 5-byte entry headers "EH" type len), reads
   the entry's data as res_read_entry does and calls res_sprite_load / res_font_load with the file positioned behind it.
   Fakes, all folded into one event CRC per resource in the order they happen: pf_file_seek / pf_file_read (the C
   library's lseek / read on the real file; request and result sizes), sys_poll_quit, pf_video_sprite_store_chunky (index,
   length, CRC of the chunky buffer, key; it copies the buffer into the set at index * size so that the strip merge
   works on real pixels), the quit flag calls (the flag is on: the font loader's flag is then initialised).
   pf_video_sprite_data_size is n * (w * h * 8 + 1 if keyed), pf_mem_alloc / pf_mem_free are malloc / free with a 0xcd fill.
   Per resource: group, index, type, header fields, the event CRC and counts, the CRC of the resulting set (header and
   data) and, for a font, of the width table.  The expected file comes from the game data (tests/expected-local).
   (make mutate: the stream functions of CODE.2 are expanded inline, the raw / run-length paths are not in the data;
   strm covers them on synthetic sets)
   covers: res_sprite_load res_font_load lzss_put_byte */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <setjmp.h>
#include <io.h>
#include <fcntl.h>
#include "t.h"
extern void *res_sprite_load(char *res, int fd);
extern int *res_font_load(void *r, int fd);
extern void res_sprite_free(void *), res_font_free(void **);

/* ---- fakes */
static unsigned long ev; static int nread, npoll, nstore, nfatal, nalloc; static jmp_buf jb; static char fatal_msg[100];
#define EV(a, b) (ev = t_crc_long(t_crc_long(ev, (long)(a)), (long)(b)))
long pf_file_seek(long off, int whence, int fd) { long r = lseek(fd, off, whence); EV(0x5345454b, off * 4 + whence); EV(r, 0); return r; }
int pf_file_read(void *p, unsigned n, int fd) { int k = read(fd, p, n); nread++; EV(0x52454144, n); EV(k, 0); return k; }
void sys_fatal(const char *m) { nfatal++; strncpy(fatal_msg, m, 99); EV(0x46415441, 0); longjmp(jb, 1); }
void sys_poll_quit(void) { npoll++; EV(0x504f4c4c, 0); }
int sys_quit_enabled(void) { EV(0x51454e3f, 0); return 1; }
void sys_quit_disable(void) { EV(0x51444953, 0); }
void sys_quit_enable(void) { EV(0x51454e41, 0); }
void *pf_mem_alloc(int n) { unsigned char *p = malloc((unsigned)n + 1); nalloc++; EV(0x414c4c4f, n); if (p) memset(p, 0xcd, (unsigned)n); return p; }
void pf_mem_free(void *p) { EV(0x46524545, 0); free(p); }
int pf_video_sprite_data_size(int n, int w, int h, int e, int f) { return n * (w * h * e + (f != 0xff)); }
void pf_video_sprite_store_chunky(int i, int len, unsigned char *buf, int set, int f)
{
    unsigned char *s = (unsigned char *)set; unsigned size = *(unsigned short *)s;
    nstore++; EV(0x53544f52, i); EV(len, t_crc(0, buf, (unsigned)len)); EV(f, 0);
    if (i >= 0 && i < *(short *)(s + 2)) memcpy(s + 8 + (unsigned)i * size, buf, (unsigned)len < size ? (unsigned)len : size);
}
void gfx_get_block(void *dst, int a, int b, int c, int d) { (void)dst; (void)a; (void)b; (void)c; (void)d; EV(0x47424c4b, 0); }

#pragma pack(1)
struct rec { unsigned short magic; unsigned char type; short len; char *data; };
#pragma pack()

static unsigned long set_crc(unsigned char *s)
{
    unsigned n = (unsigned)(*(unsigned short *)s) * (unsigned)*(short *)(s + 2) + 8;
    return t_crc(0, s, n);
}

#ifdef TEST_MODULAR
#include "pf_host.h"                       /* step 3.13: the engine's services registered with the platform and res (as */
#include "res_host.h"                      /* sys_register_hooks does) */
static void register_host(void)
{
    struct pf_host_ops h; struct res_host_ops r;
    memset(&h, 0, sizeof h); h.fatal = (void (*)(char *))sys_fatal; pf_set_host_ops(&h);
    memset(&r, 0, sizeof r); r.quit_enabled = sys_quit_enabled; r.quit_disable = sys_quit_disable; r.quit_enable = sys_quit_enable; res_set_host_ops(&r);
}
#endif
int main(int argc, char **argv)
{
    char path[80]; int g, fd, k; long count, off; struct rec r; unsigned char raw[5]; int nsets = 0, nfonts = 0, nother = 0;
    const char *dir = argc > 1 ? argv[argc - 1] : "";
    t_stub_counting = 1;
#ifdef TEST_MODULAR
    register_host();
#endif
    for (g = 0; g < 16; g++) {
        sprintf(path, "%sRES%d", dir, g);
        fd = open(path, O_RDONLY | O_BINARY);
        if (fd < 0) continue;
        count = 0; read(fd, &count, 4);
        t_line("RES%d entries=%ld", g, count);
        for (k = 0; k < count; k++) {
            void *out = 0; unsigned char *sh;
            lseek(fd, 4L + 4L * k, SEEK_SET); off = 0; read(fd, &off, 4); lseek(fd, off, SEEK_SET);
            if (read(fd, raw, 5) != 5 || raw[0] != 'E' || raw[1] != 'H') { t_line("res %d.%d no resource", g, k); continue; }
            memcpy(&r, raw, 5); r.data = 0;
            if (r.type != 1 && r.type != 2) { nother++; continue; }
            r.data = malloc(r.len > 0 ? (unsigned)r.len : 1); read(fd, r.data, (unsigned)r.len);
            sh = (unsigned char *)(r.type == 1 ? r.data : r.data + r.len - 8);
            ev = 0; nread = npoll = nstore = nfatal = nalloc = 0; fatal_msg[0] = 0;
            if (setjmp(jb) == 0) out = r.type == 1 ? res_sprite_load((char *)&r, fd) : (void *)res_font_load(&r, fd);
            if (r.type == 1) {
                nsets++;
                t_line("res %d.%d set n=%d w=%d h8=%d key=%02x comp=%d merge=%d ev=%08lx reads=%d polls=%d stores=%d allocs=%d fatal=%d%s set=%08lx",
                       g, k, *(short *)sh, *(short *)(sh + 2), sh[4], sh[5], sh[6], sh[7], ev, nread, npoll, nstore, nalloc, nfatal, fatal_msg, out ? set_crc(out) : 0UL);
                if (out) res_sprite_free(out);
            } else {
                int *fb = out;
                nfonts++;
                t_line("res %d.%d font widths=%d n=%d w=%d h8=%d key=%02x comp=%d merge=%d ev=%08lx reads=%d polls=%d stores=%d allocs=%d fatal=%d%s table=%08lx set=%08lx",
                       g, k, *(short *)sh, *(short *)sh, *(short *)(sh + 2), sh[4], sh[5], sh[6], sh[7], ev, nread, npoll, nstore, nalloc, nfatal, fatal_msg,
                       fb ? t_crc(0, (unsigned char *)fb + 4, (unsigned)*(short *)sh) : 0UL, fb && *fb ? set_crc((unsigned char *)*fb) : 0UL);
                if (fb) res_font_free((void **)fb);
            }
            free(r.data);
        }
        close(fd);
    }
    t_line("sets=%d fonts=%d other=%d", nsets, nfonts, nother);
    t_check("some sprite sets found", nsets > 0, 1);
    return t_done();
}
