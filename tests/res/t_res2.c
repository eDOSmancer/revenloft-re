/* TWIN TEST: the resource manager of m3e340 (CODE.1: m184d0), unmodified objects, on fixtures of the module's own group table
   (g_res_groups: records of {file handle, loaded count, entry count, entry table}, g_res_group_count; entries of 9 bytes: type
   (low nibble) and lock bit 0x10, the state byte (1 loaded), the last-use stamp (word), the data word).  Covered: res_read_info,
   res_open_files, res_close_files, res_release_all, res_release, res_evict_lru, res_read_entry, res_load, res_get, res_reload_ui_font,
   ui_set_msgbox_style and gfx_draw_resource_picture.  (The small accessors and res_lock / res_unlock are in t_mres.)
   Fakes (logging): the file calls over virtual files, the allocator (a bump arena; sizes and offsets are logged),
   the per-type loaders and freers (they return small ids as data pointers and log the type from the header they are given), the
   timer pf_ticks, the drawing call, and sys_fatal, which logs the message and longjmps back to the driver (the real one exits).
   Data words that hold pointers (the table pointers) are never printed: the entries are printed as bytes, with the data word read as an id.
   Recorded as found: res_load's last-use stamp is the tick count shifted right by 5; res_release_all clears the lock bit of every
   entry whose state byte is non-zero before releasing it (so even locked entries go). */
/* branch-review: res_release CODE1 (4.S18)
 *   source: src/res/resfile.c at phase3; case ids of tests/expected/code1/res2.txt (release.tTYPE.g1 / .g2 / .locked: one entry of each type, state 1 / 2 / locked)
 *   if#1    locked || !state: locked release.t1.locked (nothing freed, entry kept); state 0 release.empty (nothing freed, count kept); neither release.t1.g1
 *   case#1  RES_TYPE_SPRITE_SET: release.t1.g1 (f1)
 *   case#2  RES_TYPE_FONT: release.t2.g1 release.t2.g2 (f2 in both states)
 *   case#3  RES_TYPE_MUSIC: release.t3.g1 (f3)
 *   case#4  RES_TYPE_SFX: release.t4.g1 (f4)
 *   case#5  RES_TYPE_SOUND: release.t5.g1 (f5)
 *   case#6  RES_TYPE_BLOB6: release.t6.g1 (f6)
 *   case#7  RES_TYPE_BLOB7: release.t7.g1 (f6: CODE.1's own free routine is faked with the same log)
 *           no default label: type 8 release.t8.g1 (nothing freed, the entry still cleared)
 *   if#2    state == 1 (type 1): taken release.t1.g1; not taken release.t1.g2 (state 2: no free)
 *   if#3    state == 1 (type 6): taken release.t6.g1; not taken release.t6.g2
 *   if#4    state == 1 (type 7): taken release.t7.g1; not taken release.t7.g2
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 */
/* branch-review: res_release CODE2 (4.S18)
 *   source: src/res/resfile.c at phase3; case ids of tests/expected/code2/res2.txt (release.tTYPE.g1 / .g2 / .locked)
 *   if#1    locked || !state: locked release.t1.locked; state 0 release.empty; neither release.t1.g1
 *   case#1  1: release.t1.g1 (f1)
 *   case#2  2: release.t2.g1 release.t2.g2 (f2)
 *   case#3  3: release.t3.g1 (f3)
 *   case#4  4: release.t4.g1 (f4)
 *   case#5  5: release.t5.g1 (f5)
 *   case#6  6: release.t6.g1 (f6)
 *   case#7  7: release.t7.g1 (f6: the alias of res_free_packed_blob)
 *           no default label: type 8 release.t8.g1 (nothing freed, the entry still cleared)
 *   if#2    state == 1 (type 1): taken release.t1.g1; not taken release.t1.g2
 *   if#3    state == 1 (type 6): taken release.t6.g1; not taken release.t6.g2
 *   if#4    state == 1 (type 7): taken release.t7.g1; not taken release.t7.g2
 *   mutate-branches: 6 of 6 killed (CONFIG=reference)
 */
/* branch-review: res_load CODE2 (4.S18)
 *   source: src/res/resfile.c at phase3; case ids of tests/expected/code2/res2.txt (load.N: index, group, header type 1 + N % 8; load.t3)
 *   if#1    idx < 0 || idx >= count: idx < 0 load.0 (fatal out-of-range -1/0); idx >= count load.1 (4/0) load.10 load.11; neither load.2 load.3
 *   if#2    !state: taken load.3 load.4 (read and built); not taken load.2 (resident: only the use stamp)
 *   if#3    g_res_load_hook: taken load.3 (H1,0 logged first); not taken load.4 (no H)
 *   case#1  1: load.8 (L1)
 *   case#2  2: load.9 (L2)
 *   case#3  3: load.t3 (L3, the music loader of the host table) - case added
 *   case#4  4: load.3 (L4)
 *   case#5  5: load.4 (L5)
 *   case#6  6: load.5 (L6)
 *   case#7  7: load.6 (L6: the alias of res_load_packed_blob)
 *   case#8  default: load.7 (type 8: fatal "Unknown resource type")
 *   if#4    g_res_header.data: taken load.4 (length 4: A4 then F); not taken load.3 (length 0: no free)
 *   mutate-branches: 10 of 12 killed (CONFIG=reference); survivors: +0x8b jne, +0xbd jne (equivalent: the second-byte tests of the inline strcat copies of "/" and of the group number in the out-of-range message; inverted, the copy runs on past the terminator it has already stored, and the message is read only up to that terminator)
 *   cases added: load.t3 (4.S18)
 */
#include <stdio.h>
#include <string.h>
#include <setjmp.h>
#include "t.h"
#include "p32.h"
/* covers: res_read_info res_open_files res_close_files res_release_all res_release res_evict_lru res_read_entry res_load res_get res_reload_ui_font ui_set_msgbox_style gfx_draw_resource_picture */
extern void res_read_info(void), res_open_files(char *name, int n), res_close_files(void), res_release_all(void), res_release(int a, int b), res_read_entry(void *r, int pos, int fh, int n);
extern int res_evict_lru(int key), *res_get(int a, int b);
extern void res_load(int idx, int grp), res_reload_ui_font(void), ui_set_msgbox_style(char *a, int b, char c), gfx_draw_resource_picture(int a, int b, int c, int d);
extern void res_set_load_hook(void (*)(int, int));
extern unsigned char g_res_path_flags[13], g_res_install_path[80], g_msgbox_colour;
extern int g_res_group_count, g_ui_font_index; extern P32T(char) g_res_groups; extern P32T(char) g_game_title;

/* ---- fakes */
static unsigned char arena[6000]; static unsigned abump; static char alog[300]; static int al;
static jmp_buf jb; static int nfatal; static char fatal_msg[120];
static char lg[2500]; static int ln;
#define OFFS(p) ((long)((unsigned long)(p) - (unsigned long)arena))
void *pf_mem_alloc(int n) { unsigned char *p = arena + abump; if (n < 0 || abump + (unsigned)n + 8 > sizeof arena) return 0; abump += (unsigned)n + 8; memset(p, 0xcd, (unsigned)n); al += sprintf(alog + al, "A%d@%ld;", n, OFFS(p)); return p; }
void pf_mem_free(void *p) { al += sprintf(alog + al, "F@%ld;", p ? OFFS(p) : -1L); }
void sys_fatal(const char *m) { nfatal++; strncpy(fatal_msg, m, 119); fatal_msg[119] = 0; longjmp(jb, 1); }
/* virtual files: handle 100 + k, content vfile[k][], position vpos[k]; INFO.DAT is file 0, names RES0.. 1.., a missing name has no file */
static unsigned char vfile[6][200]; static int vpos[6], vlen[6]; static int nopen_fail_at = -1, nopens, info_missing;
int pf_file_open_read(char *name)
{
    int k = -1; nopens++;
    ln += sprintf(lg + ln, "O(%s);", name);
    if (strcmp(name, "INFO.DAT") == 0) k = info_missing ? -1 : 0; else if (nopen_fail_at == nopens) k = -1;
    else { char *d = name + strlen(name) - 1; if (*d >= '0' && *d <= '4') k = 1 + (*d - '0'); }
    if (k < 0) return -1; vpos[k] = 0; return 100 + k;
}
int pf_file_read(void *p, unsigned n, int h)
{
    int k = h - 100, m = n; if (k < 0 || k > 5) return 0;
    if (vpos[k] + m > vlen[k]) m = vlen[k] - vpos[k]; if (m < 0) m = 0;
    memcpy(p, vfile[k] + vpos[k], (unsigned)m); vpos[k] += m; ln += sprintf(lg + ln, "R%u@%d;", n, h); return m;
}
void pf_file_close(int h) { ln += sprintf(lg + ln, "C%d;", h); }
void pf_file_seek_entry(int pos, int fh) { ln += sprintf(lg + ln, "E%d,%d;", pos, fh); }
static unsigned tickv;
unsigned pf_ticks(void) { return tickv; }
static void hook2(int i, int g) { ln += sprintf(lg + ln, "H%d,%d;", i, g); }
/* loaders: id returned = 1000 * type + fd; they read the type from the header record (byte 2) */
static int nextid;
static void *ldr(int t, void *r, int fd) { unsigned char *h = (unsigned char *)r; ln += sprintf(lg + ln, "L%d(k=%d,fd=%d);", t, h[2], fd); nextid++; return (void *)(long)(1000 * h[2] + fd * 10 + nextid % 10); }
void *res_sprite_load(void *r, int fd) { return ldr(1, r, fd); }
void *res_font_load(void *r, int fd) { return ldr(2, r, fd); }
void *snd_music_read_block(void *r, int fd) { return ldr(3, r, fd); }
void *snd_sfx_read_block(void *r, int fd) { return ldr(4, r, fd); }
void *res_load_sound_block(void *r, int fd) { return ldr(5, r, fd); }
void *res_load_packed_blob(void *r, int fd) { return ldr(6, r, fd); }
void res_sprite_free(void *p) { ln += sprintf(lg + ln, "f1(%ld);", (long)p); }
void res_font_free(void *p) { ln += sprintf(lg + ln, "f2(%ld);", (long)p); }
void snd_music_free_block(void *p) { ln += sprintf(lg + ln, "f3(%ld);", (long)p); }
void snd_sfx_free_block(void *p) { ln += sprintf(lg + ln, "f4(%ld);", (long)p); }
void res_free_sound_block(void *p) { ln += sprintf(lg + ln, "f5(%ld);", (long)p); }
void res_free_packed_blob(void *p) { ln += sprintf(lg + ln, "f6(%ld);", (long)p); }
#ifdef TEST_MODULAR
#include "pf_host.h"                       /* step 3.13: the engine's services registered with the platform and res (as */
#include "res_host.h"                      /* sys_register_hooks does); the use stamps keep res's default clock, pf_ticks */
static void register_host(void)
{
    struct pf_host_ops h; struct res_host_ops r;
    memset(&h, 0, sizeof h); h.fatal = (void (*)(char *))sys_fatal; pf_set_host_ops(&h);
    memset(&r, 0, sizeof r); r.music_load = snd_music_read_block; r.sfx_load = snd_sfx_read_block; r.music_free = snd_music_free_block; r.sfx_free = snd_sfx_free_block;
    res_set_host_ops(&r);
}
#endif
#ifdef TEST_CODE1
/* CODE.1 has separate copies for type 6 and 7 (twins.csv: only1); the same logging */
void *FUN_0001e208(void *r, int fd) { return ldr(6, r, fd); }
void FUN_0001e1f4(void *p) { ln += sprintf(lg + ln, "f6(%ld);", (long)p); }
#endif
void gfx_draw_picture_part(int y, int x, int first, int last, void *img) { ln += sprintf(lg + ln, "D%d,%d,%d,%d,%ld;", y, x, first, last, (long)img); }

/* every call that may end in sys_fatal goes through one of these: setjmp lives in a frame of its own, so the caller's loop variables are safe */

static int try_open(const char *name, int n) { if (setjmp(jb) == 0) { res_open_files((char *)name, n); return 0; } return 1; }
static int try_entry(void *r, int pos, int fh, int n) { if (setjmp(jb) == 0) { res_read_entry(r, pos, fh, n); return 0; } return 1; }
static int try_load(int idx, int grp) { if (setjmp(jb) == 0) { res_load(idx, grp); return 0; } return 1; }
static int try_style(char *a, int b, char c) { if (setjmp(jb) == 0) { ui_set_msgbox_style(a, b, c); return 0; } return 1; }
static int try_info(void) { if (setjmp(jb) == 0) { res_read_info(); return 0; } return 1; }
static int try_reload(void) { if (setjmp(jb) == 0) { res_reload_ui_font(); return 0; } return 1; }

/* ---- fixture */
static int grp[4][4]; static unsigned char tab[4][8 * 9];
static void setup(int ng, const int *counts, const int *loaded)
{
    int g;
    memset(grp, 0, sizeof grp); memset(tab, 0, sizeof tab);
    for (g = 0; g < ng; g++) { grp[g][0] = 101 + g; grp[g][1] = loaded ? loaded[g] : 0; grp[g][2] = counts[g]; grp[g][3] = (int)tab[g]; }
    P32_SET(g_res_groups, (char *)grp); g_res_group_count = ng;
}
static void ent(int g, int j, int type, int lock, int state, int stamp, int data)
{
    unsigned char *p = tab[g] + j * 9; p[0] = (unsigned char)(type | (lock ? 0x10 : 0)); p[1] = 0; p[2] = (unsigned char)state; *(short *)(p + 3) = (short)stamp; *(int *)(p + 5) = data;
}
static void dump(int ng, const int *counts, char *out)
{
    int g, j; out[0] = 0;
    for (g = 0; g < ng; g++) {
        sprintf(out + strlen(out), " g%d[fh=%d n=%d cnt=%d", g, grp[g][0], grp[g][1], grp[g][2]);
        for (j = 0; j < counts[g]; j++) { unsigned char *p = tab[g] + j * 9; sprintf(out + strlen(out), " %02x/%d/%d/%d", p[0], p[2], *(short *)(p + 3), *(int *)(p + 5)); }
        strcat(out, "]");
    }
}
static void say(const char *what) { t_line("%s fatal=%d %s log=%s allocs=%s", what, nfatal, nfatal ? fatal_msg : "", lg, alog); }
static void clear_logs(void) { ln = 0; lg[0] = 0; al = 0; alog[0] = 0; abump = 0; nfatal = 0; fatal_msg[0] = 0; }

int main(void)
{
    char d[800]; int i, j, k, g, r; unsigned long crc;
    t_stub_counting = 1;
#ifdef TEST_MODULAR
    register_host();
#endif

    /* res_read_info: INFO.DAT = 13 ASCII digits, a length word, the install path */
    for (k = 0; k < 3; k++) {
        static const char *flags[] = { "0100110100110", "1111111111111", "0000000000000" }; static const char *paths[] = { "C:\\GAMES\\RAVEN", "D", "" };
        memset(vfile[0], 0, 200); memcpy(vfile[0], flags[k], 13); { short n = (short)strlen(paths[k]); memcpy(vfile[0] + 13, &n, 2); } memcpy(vfile[0] + 15, paths[k], strlen(paths[k]));
        vlen[0] = 15 + (int)strlen(paths[k]); vpos[0] = 0; memset(g_res_install_path, 0x7e, 80); memset(g_res_path_flags, 9, 13); clear_logs();
        res_read_info();
        { char w[40]; for (i = 0; i < 13; i++) w[i] = (char)('0' + g_res_path_flags[i]); w[13] = 0;
          t_line("info.%d flags=%s path=%s rest=%02x,%02x log=%s", k, w, (char *)g_res_install_path, g_res_install_path[strlen(paths[k]) + 1], g_res_install_path[79], lg); }
    }
    { short n = 70; memset(vfile[0], '1', 13); memcpy(vfile[0] + 13, &n, 2); memset(vfile[0] + 15, 'p', 70); vlen[0] = 85; vpos[0] = 0; clear_logs(); res_read_info();
      t_line("info.long path len=%d last=%02x,%02x", (int)strlen((char *)g_res_install_path), g_res_install_path[69], g_res_install_path[70]); }
    info_missing = 1; clear_logs(); try_info(); t_line("info.missing fatal=%d msg=%s log=%s", nfatal, fatal_msg, lg); info_missing = 0;

    /* res_open_files: groups from RES0.. (counts read from the files); flags select the install path prefix */
    {
        static const int cnts[3] = { 4, 0, 6 };
        for (k = 0; k < 3; k++) {
            static const char *flg = "0101000000000";
            memset(vfile[0], 0, 200); memcpy(vfile[0], flg, 13); { short n = 8; memcpy(vfile[0] + 13, &n, 2); } memcpy(vfile[0] + 15, "C:\\RAVEN", 8); vlen[0] = 23;
            for (i = 0; i < 3; i++) { memset(vfile[1 + i], 0, 200); memcpy(vfile[1 + i], &cnts[i], 4); vlen[1 + i] = 4; }
            if (k == 2) { /* a flagged name on a failing open: the open of the second file fails */ }
            clear_logs(); nopens = 0; nopen_fail_at = (k == 2) ? 3 : -1; P32_SET(g_res_groups, 0); g_res_group_count = 0; memset(d, 0, sizeof d);
            r = try_open("RES", k == 1 ? 1 : 3);
            if (!nfatal) {
                char t[300]; t[0] = 0;
                for (g = 0; g < g_res_group_count; g++) { int *rec = (int *)(P32_GET(g_res_groups) + g * 16); unsigned char *tb = (unsigned char *)rec[3];
                    sprintf(t + strlen(t), " g%d[fh=%d f4=%d cnt=%d tab=%08lx]", g, rec[0], rec[1], rec[2], t_crc(0, tb, rec[2] * 9)); }
                t_line("open.%d groups=%d%s", k, g_res_group_count, t);
                if (g_res_group_count) { unsigned char *tb = (unsigned char *)((int *)P32_GET(g_res_groups))[3]; t_hex("  entry0", tb, 9); }
            }
            say(k == 0 ? "open.log0" : k == 1 ? "open.log1" : "open.log2");
        }
        nopen_fail_at = -1;
    }

    /* res_release_all / res_release / res_evict_lru */
    {
        static const int cs[] = { 4, 3, 0, 2 }, ld[] = { 3, 1, 0, 2 };
        setup(4, cs, ld);
        ent(0, 0, 1, 0, 1, 10, 501); ent(0, 1, 2, 0, 2, 20, 502); ent(0, 2, 3, 1, 1, 5, 503); ent(0, 3, 6, 0, 1, 30, 504);
        ent(1, 0, 4, 0, 1, 40, 511); ent(1, 1, 5, 0, 0, 0, 0); ent(1, 2, 7, 0, 2, 3, 513);
        ent(3, 0, 6, 1, 1, 7, 531); ent(3, 1, 9, 0, 1, 8, 532);
        clear_logs(); res_release_all(); dump(4, cs, d); say("release_all"); t_line("release_all state%s", d);
        /* res_release on each type, with both state values, locked and not */
        for (k = 1; k <= 8; k++) for (j = 0; j < 3; j++) {
            static const int cs1[] = { 2 }; static const int ld1[] = { 1 };
            setup(1, cs1, ld1); ent(0, 1, k, j == 2, j == 1 ? 2 : 1, 77, 900 + k); ent(0, 0, 3, 0, 0, 1, 5); clear_logs();
            res_release(1, 0);
            { char w[200]; dump(1, cs1, w); t_line("release.t%d.%s log=%s%s", k, j == 0 ? "g1" : j == 1 ? "g2" : "locked", lg, w); }
        }
        { static const int cs1[] = { 2 }, ld1[] = { 1 }; setup(1, cs1, ld1); ent(0, 0, 1, 0, 0, 1, 5); ent(0, 1, 1, 0, 0, 0, 0); clear_logs(); res_release(0, 0); dump(1, cs1, d); t_line("release.empty log=%s%s", lg, d); }
        /* res_evict_lru: the least recently used unlocked entry whose state equals the key */
        t_seed(404); crc = 0;
        for (k = 0; k < 60; k++) {
            static const int csx[] = { 6, 5, 7 }; int ldx[3]; int key = 1 + (int)t_rand_n(2), kk;
            for (g = 0; g < 3; g++) ldx[g] = (int)t_rand_n(3) ? 1 + (int)t_rand_n(5) : 0;
            setup(3, csx, ldx);
            for (g = 0; g < 3; g++) for (j = 0; j < csx[g]; j++) {
                /* lane 5.E: the draws one by one, in the order the original compiler makes them (arguments right to left, the
                   product's right operand first): the same sequence under every compiler */
                int nz = t_rand_n(5) != 0, age = (int)t_rand_n(20) * nz, st = (int)t_rand_n(3), lk = t_rand_n(4) == 0, cnt = 1 + (int)t_rand_n(7);
                ent(g, j, cnt, lk, st, age, 700 + g * 10 + j);
            }
            clear_logs(); kk = res_evict_lru(key); dump(3, csx, d);
            crc = t_crc(crc, d, (unsigned)strlen(d)); crc = t_crc(crc, lg, (unsigned)ln); crc = t_crc_long(crc, kk);
            if (k < 4) t_line("evict.%d key=%d -> %d log=%s%s", k, key, kk, lg, d);
        }
        t_line("evict.random crc=%08lx", crc);
        { static const int csx[] = { 3 }, ldx[] = { 0 }; setup(1, csx, ldx); ent(0, 0, 1, 0, 1, 1, 1); clear_logs(); t_line("evict group without loaded count -> %d log=%s", res_evict_lru(1), lg); }
        { static const int csx[] = { 3 }, ldx[] = { 2 }; setup(1, csx, ldx); ent(0, 0, 1, 1, 1, 1, 1); ent(0, 1, 1, 0, 2, 1, 1); ent(0, 2, 1, 0, 1, 9, 5); clear_logs(); t_line("evict only-late -> %d log=%s", res_evict_lru(1), lg); }
    }

    /* res_close_files */
    {
        static const int cs[] = { 2, 0, 3 }, ld[] = { 1, 0, 2 }; int *rec;
        setup(3, cs, ld); ent(0, 0, 1, 0, 1, 1, 61); ent(2, 2, 2, 0, 1, 1, 62); grp[1][0] = 0; grp[1][3] = 0; grp[2][0] = 0;
        P32_SET(g_res_groups, (char *)pf_mem_alloc(48)); memcpy(P32_GET(g_res_groups), grp, 48); g_res_group_count = 3; clear_logs();
        res_close_files(); rec = 0;
        t_line("close log=%s groups=%s", lg, P32_GET(g_res_groups) ? "kept" : "null");
    }

    /* res_read_entry */
    for (k = 0; k < 5; k++) {
        static const unsigned char heads[5][5] = { { 'E', 'H', 1, 6, 0 }, { 'E', 'H', 2, 0, 0 }, { 'H', 'E', 1, 3, 0 }, { 'E', 'H', 7, 0x20, 0x01 }, { 'X', 'X', 0, 0, 0 } };
        unsigned char rec[9]; memset(rec, 0xee, sizeof rec); memset(vfile[2], 0x33, 200); memcpy(vfile[2], heads[k], 5); vlen[2] = 200; vpos[2] = 0; clear_logs();
        try_entry(rec, 12 + k, 102, 3 + k);
        t_line("entry.%d head=%02x%02x%02x len=%d datafield=%s fatal=%d msg=%s log=%s allocs=%s", k, rec[0], rec[1], rec[2], *(short *)(rec + 3), *(int *)(rec + 5) == 0 ? "null" : "set", nfatal, fatal_msg, lg, alog);
    }

    /* res_load */
    {
        static const int cs[] = { 4, 3 }, ld[] = { 1, 0 };
        int idx, gg;
        for (k = 0; k < 12; k++) {
            static const int idxs[] = { -1, 4, 0, 1, 1, 2, 0, 1, 2, 0, 3, 0 }, gs[] = { 0, 0, 0, 0, 1, 1, 1, 1, 1, 1, 1, 2 };
            idx = idxs[k]; gg = gs[k];
            setup(2, cs, ld); ent(0, 0, 1, 0, 1, 11, 301); ent(0, 3, 4, 1, 1, 12, 302);
            memset(vfile[1], 0, 200); memset(vfile[2], 0, 200); vlen[1] = vlen[2] = 200; vpos[1] = vpos[2] = 0;
            { int t = 1 + (k % 8); unsigned char hd[5]; hd[0] = 'E'; hd[1] = 'H'; hd[2] = (unsigned char)t; hd[3] = (unsigned char)(k % 3 ? 4 : 0); hd[4] = 0; memcpy(vfile[gg == 1 ? 2 : 1], hd, 5); }
            tickv = 0x4a0 + (unsigned)k * 64; clear_logs(); nextid = 0; res_set_load_hook(k % 2 ? hook2 : 0);
            try_load(idx, gg);
            if (gg < 2) { dump(2, cs, d); } else d[0] = 0;
            t_line("load.%d idx=%d grp=%d fatal=%d msg=%s log=%s allocs=%s%s", k, idx, gg, nfatal, fatal_msg, lg, alog, d);
        }
        /* a resource of type 3 (music block): the cases above reach every other type (lane 4.S18) */
        {
            static const unsigned char hd[5] = { 'E', 'H', 3, 0, 0 };
            setup(2, cs, ld); ent(0, 0, 1, 0, 1, 11, 301);
            memset(vfile[1], 0, 200); vlen[1] = 200; vpos[1] = 0; memcpy(vfile[1], hd, 5);
            tickv = 0x777; clear_logs(); nextid = 0; res_set_load_hook(0);
            try_load(2, 0); dump(2, cs, d);
            t_line("load.t3 idx=2 grp=0 fatal=%d msg=%s log=%s allocs=%s%s", nfatal, fatal_msg, lg, alog, d);
        }
        res_set_load_hook(0);
        /* res_get: loaded entry in state 1 returns its data, any other state 0; the load is only the stamp */
        setup(2, cs, ld); ent(0, 0, 1, 0, 1, 11, 301); ent(0, 1, 1, 0, 2, 11, 302); ent(0, 2, 1, 0, 1, 11, 303); tickv = 0x1234; clear_logs();
        { int *a = res_get(0, 0), *b = res_get(1, 0), *c = res_get(2, 0); t_line("get a=%ld b=%ld c=%ld stamp=%d log=%s", (long)a, (long)b, (long)c, *(short *)(tab[0] + 3), lg); }
        /* gfx_draw_resource_picture: res_get then the strip drawing with first 0 and last -1 */
        clear_logs(); gfx_draw_resource_picture(33, 44, 0, 0); t_line("drawres log=%s", lg);
        clear_logs(); gfx_draw_resource_picture(33, 44, 1, 0); t_line("drawres state2 log=%s", lg);
    }

    /* ui_set_msgbox_style / res_reload_ui_font: the font index, the lock bit of its entry */
    {
        static const int cs[] = { 6 }, ld[] = { 6 };
        for (k = 0; k < 4; k++) {
            setup(1, cs, ld); ent(0, 2, 2, 1, 1, 1, 401); ent(0, 3, 2, 0, 1, 1, 402); ent(0, 4, 2, 0, 0, 1, 0);
            g_ui_font_index = k == 0 ? -1 : (k == 1 ? 2 : (k == 2 ? 4 : 2)); tickv = 0; clear_logs(); nextid = 0;
            memset(vfile[1], 0, 200); memcpy(vfile[1], "EH\2\0\0", 5); vlen[1] = 200; vpos[1] = 0;
            try_style("Test Title", k == 3 ? 3 : (k == 2 ? 4 : 2), (char)(0x40 + k));
            dump(1, cs, d); t_line("style.%d font=%d title=%s colour=%02x log=%s%s", k, g_ui_font_index, P32_GET(g_game_title), g_msgbox_colour, lg, d);
        }
        setup(1, cs, ld); ent(0, 2, 2, 1, 1, 1, 401); ent(0, 3, 1, 0, 1, 4, 402); ent(0, 5, 3, 0, 2, 5, 403); g_ui_font_index = 3; tickv = 0; clear_logs();
        memset(vfile[1], 0, 200); memcpy(vfile[1], "EH\2\0\0", 5); vlen[1] = 200; vpos[1] = 0;
        try_reload(); dump(1, cs, d); t_line("reload fatal=%d log=%s%s", nfatal, lg, d);
    }
    return t_done();
}
