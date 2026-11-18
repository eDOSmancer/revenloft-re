#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
struct RES g_res_header;
char g_numstr_buf[34];
unsigned char g_pagestack[10];
unsigned g_frame_mark_tick;
/* BSS end */
/* Module: mouse_present, mouse_is_swift, mouse_button_count, gfx_draw_frame, gfx_remap_picture, gfx_draw_picture_part_clip, gfx_draw_picture_clip,
   gfx_draw_picture_part, gfx_draw_picture, gfx_draw_resource_picture, gfx_mirror_picture, gfx_flip_picture, pagestack_push, pagestack_pop,
   sys_frame_mark, sys_wait_ticks, sys_beep, str_int_to_dec, str_long_to_dec, math_sign, res_set_load_hook,
   sys_set_idle_hook, sys_idle, res_read_info, res_open_files, res_release_all, res_stamp_loaded, res_close_files,
   res_loaded_count, res_read_entry, res_group_file, res_group_count, res_load, res_release, res_evict_lru,
   res_lock, res_unlock, res_unlock_all_but_font, res_reload_ui_font, res_get, sys_critical_error_handler, sys_init,
   ui_set_msgbox_style, sys_shutdown_devices, sys_exit, sys_shutdown, sys_fatal, ui_msgbox, sys_quit_disable,
   sys_quit_enable, sys_quit_enabled, sys_request_quit, sys_poll_quit */
/* ---- from build/var/mod/parts/p3e340.c */
/* mouse_present @ 0003e340: value behind a short pointer */
extern short *g_mouse_state;
int mouse_present(void) { return *g_mouse_state; }

/* ---- from build/var/mod/parts/p3e34c.c */
/* mouse_is_swift @ 0003e34c: true when the current font record says mode 1 */
extern short *g_mouse_state;
int mouse_is_swift(void) { return g_mouse_state[2] == 1; }

/* ---- from build/var/mod/parts/p3e360.c */
/* mouse_button_count @ 0003e360: second word of the current record, 0 when it is empty */
extern short *g_mouse_state;
int mouse_button_count(void) { if (*g_mouse_state) return g_mouse_state[1]; return 0; }

/* ---- from build/var/mod/parts/p3e374.c */
/* gfx_draw_frame @ 0003e374: draw a w x h frame at (x, y) in colour col */
extern void gfx_vline(int, int, int, unsigned char), gfx_hline(int, int, int, unsigned char);
void gfx_draw_frame(int x, int y, int w, int h, unsigned char col)
{
    gfx_vline(x, y, h, col);
    if (w > 2) gfx_hline(x + 1, y, w - 2, col);
    if (w > 1) gfx_vline(x + w - 1, y, h, col);
    if (w > 2 && h > 1) gfx_hline(x + 1, y + h - 1, w - 2, col);
}

/* ---- from build/var/mod/parts/p3e404.c */
/* gfx_remap_picture @ 0003e404 */
extern void gfx_remap_sprite(int, int, char *);
void gfx_remap_picture(int a, char *p)
{
    int i;
    for (i = 0; i < *(unsigned short *)(p + 2); i++) gfx_remap_sprite(i, a, p);
}

/* ---- from build/var/mod/parts/p3e438.c */
/* gfx_draw_picture_part_clip @ 0003e438: draw rows first..last of an image, one strip per row, stepping y by the image row height */
extern void gfx_draw_image_clipped(int, int, int, unsigned short *);
void gfx_draw_picture_part_clip(int y, int x, int first, int last, unsigned short *img)
{
    int k, step;
    if (last == -1) last = img[1];
    else last += first;
    k = first;
    step = img[2];
    for (; k < last; k++) {
        gfx_draw_image_clipped(k, y, x, img);
        y += step;
    }
}

/* ---- from build/var/mod/parts/p3e488.c */
extern void gfx_draw_picture_part_clip(int y, int x, int first, int last, unsigned short *img); /* module prototype */
extern void gfx_draw_picture_part(int y, int x, int first, int last, unsigned short *img); /* module prototype */
#define gfx_draw_picture_part_clip ((void (*)(int, int, int, int, int))gfx_draw_picture_part_clip)
/* gfx_draw_picture_clip, gfx_draw_picture */
 
void gfx_draw_picture_clip(int a, int b, int c) { gfx_draw_picture_part_clip(a, b, 0, -1, c); }

#undef gfx_draw_picture_part_clip
/* ---- from build/var/mod/parts/p3e4a4.c */
/* gfx_draw_picture_part @ 0003e4a4: draw rows (masked) first..last of an image, one strip per row, stepping y by the image row height */
extern void gfx_draw_image(int, int, int, unsigned short *);
void gfx_draw_picture_part(int y, int x, int first, int last, unsigned short *img)
{
    int k, step;
    if (last == -1) last = img[1];
    else last += first;
    k = first;
    step = img[2];
    for (; k < last; k++) {
        gfx_draw_image(k, y, x, img);
        y += step;
    }
}

/* ---- from build/var/mod/parts/p3e4f4.c */
extern void gfx_draw_picture_part_clip(int y, int x, int first, int last, unsigned short *img); /* module prototype */
extern void gfx_draw_picture_part(int y, int x, int first, int last, unsigned short *img); /* module prototype */
#define gfx_draw_picture_part ((void (*)(int, int, int, int, int))gfx_draw_picture_part)
 

void gfx_draw_picture(int a, int b, int c) { gfx_draw_picture_part(a, b, 0, -1, c); }

#undef gfx_draw_picture_part
/* ---- from build/var/mod/parts/p3e510.c */
extern void gfx_draw_picture_part(int y, int x, int first, int last, unsigned short *img); /* module prototype */
extern int *res_get(int a, int b); /* module prototype */
#define gfx_draw_picture_part ((void (*)(int, int, int, int, int))gfx_draw_picture_part)
#define res_get ((int (*)(int, int))res_get)
/* gfx_draw_resource_picture @ 0003e510 */
 
void gfx_draw_resource_picture(int a, int b, int c, int d) { int r = res_get(c, d); gfx_draw_picture_part(a, b, 0, -1, r); }

#undef gfx_draw_picture_part
#undef res_get
/* ---- from build/var/mod/parts/p3e538.c */
/* gfx_mirror_picture @ 0003e538 */
extern void gfx_mirror_sprite(int, char *);
void gfx_mirror_picture(char *p)
{
    int i;
    for (i = 0; i < *(unsigned short *)(p + 2); i++) gfx_mirror_sprite(i, p);
}

/* ---- from build/var/mod/parts/p3e564.c */
/* gfx_flip_picture @ 0003e564: draw every row of image img */
extern void gfx_flip_sprite(int, unsigned short *);
void gfx_flip_picture(unsigned short *img) { int k; for (k = 0; k < img[1]; k++) gfx_flip_sprite(k, img); }

/* ---- from build/var/mod/parts/p3e590.c */
extern void sys_fatal(char *msg); /* module prototype */
/* pagestack_push @ 0003e590: push the page stack (the post-increment index form also compiles like the original under the module's -oa; n = count, count = n + 1 does not) */
 extern void gfx_set_draw_page(unsigned char);
extern unsigned char g_pagestack_depth, g_pagestack[10], g_gfx_draw_page;

void pagestack_push(unsigned char page)
{
    if (g_pagestack_depth == 10) sys_fatal("Page Stack Overflow");
    g_pagestack[g_pagestack_depth++] = g_gfx_draw_page;
    gfx_set_draw_page(page);
}

/* ---- from build/var/mod/parts/p3e5d4.c */
extern void sys_fatal(char *msg); /* module prototype */
/* pagestack_pop @ 0003e5d4: pop the page stack */
 extern void gfx_set_draw_page(unsigned char);
extern unsigned char g_pagestack_depth, g_pagestack[10];

void pagestack_pop(void)
{
    if (g_pagestack_depth == 0) sys_fatal("Page Stack Underflow");
    g_pagestack_depth--;
    gfx_set_draw_page(g_pagestack[g_pagestack_depth]);
}

/* ---- from build/var/mod/parts/p3e608.c */
/* sys_frame_mark @ 0003e608: remember the current timer value */
extern unsigned pf_ticks(void); extern unsigned g_frame_mark_tick;
void sys_frame_mark(void) { g_frame_mark_tick = pf_ticks(); }

/* ---- from build/var/mod/parts/p3e614.c */
extern int mouse_present(void); /* module prototype */
extern void sys_poll_quit(void); /* module prototype */
#define pf_ticks ((int (*)(void))pf_ticks)
/* sys_wait_ticks @ 0003e614: wait up to t ticks for input (flags: 1 key, 2 mouse button, 4 return at once); returns the key, 0x1f8 + button, 0x1f0 or 0 */
extern int pf_key_pending(void), pf_key_get(void); extern short *mouse_read_status(void); 
extern unsigned g_frame_mark_tick;
int sys_wait_ticks(unsigned t, int flags)
{
    unsigned end; int k; short *p;
    if (g_frame_mark_tick) end = g_frame_mark_tick + t;
    else end = t + pf_ticks();
    if (flags & 4) flags &= ~4;
    do {
        sys_poll_quit();
        if ((flags & 1) && pf_key_pending()) {
            g_frame_mark_tick = 0;
            return pf_key_get();
        }
        if ((flags & 2) && mouse_present()) {
            p = mouse_read_status();
            if (*p) {
                k = *p;
                while (*mouse_read_status()) ;
                g_frame_mark_tick = 0;
                return k + 0x1f8;
            }
        }
        if (flags & 4) {
            g_frame_mark_tick = 0;
            return 0x1f0;
        }
    } while (pf_ticks() < end);
    g_frame_mark_tick = 0;
    return 0;
}

#undef pf_ticks
/* ---- from build/var/mod/parts/p3e6d0.c */
extern int sys_wait_ticks(unsigned t, int flags); /* module prototype */
/* sys_beep @ 0003e6d0 */
void sound(unsigned); void nosound(void); 
void sys_beep(void) { sound(0x416); sys_wait_ticks(6, 0); nosound(); }

/* ---- from build/var/mod/parts/p3e6f0.c */
/* str_int_to_dec @ 0003e6f0: a as a decimal string (itoa, the library function at 0x473bf) */
extern char *itoa(int, char *, int);
extern char g_numstr_buf[34];
char *str_int_to_dec(int a) { itoa(a, g_numstr_buf, 10); return g_numstr_buf; }

/* ---- from build/var/mod/parts/p3e70c.c */
/* str_long_to_dec @ 0003e70c: a as a decimal string (ltoa, the library function at 0x47483) */
extern char *ltoa(long, char *, int);
extern char g_numstr_buf[34];
char *str_long_to_dec(int a) { ltoa(a, g_numstr_buf, 10); return g_numstr_buf; }

/* ---- from build/var/mod/parts/p3e728.c */
/* math_sign @ 0003e728: sign of v (-1, 0, 1) */
int math_sign(int v)
{
    if (v < 0) return -1;
    if (v > 0) return 1;
    return 0;
}

/* ---- from build/var/mod/parts/p3e740.c */
/* res_set_load_hook @ 0003e740: install the hook res_load calls with (index, group) after loading a resource (round 18: the hook pointer
   is declared as res_load calls it, one declaration per symbol in module 0x3e340) */
extern void (*g_res_load_hook)(int, int);
void res_set_load_hook(void (*c)(int, int)) { g_res_load_hook = c; }

/* ---- from build/var/mod/parts/p3e74c.c */
/* sys_set_idle_hook @ 0003e74c: install the idle/redraw hook that sys_idle and sys_poll_quit call (round 18: declared as they call it) */
extern void (*g_sys_idle_hook)(void);
void sys_set_idle_hook(void (*c)(void)) { g_sys_idle_hook = c; }

/* ---- from build/var/mod/parts/p3e758.c */
/* sys_idle @ 0003e758: call the redraw hook if one is installed */
extern void (*g_sys_idle_hook)(void);
void sys_idle(void) { if (g_sys_idle_hook) g_sys_idle_hook(); }

/* ---- from build/var/mod/parts/p3e768.c */
extern void sys_fatal(char *msg); /* module prototype */
/* res_read_info @ 0003e768: read INFO.DAT */
void *memset(void *, int, unsigned);
extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int); extern void pf_file_close(int);
 extern unsigned char g_res_path_flags[13], g_res_install_path[];
void res_read_info(void)
{
    int k; short n;
    int h = pf_file_open_read("INFO.DAT");
    if (h == -1) sys_fatal("Cannot Find INFO.DAT, rerun INSTALL.EXE");
    pf_file_read(g_res_path_flags, 13, h);
    memset(g_res_install_path, 0, 0x50);
    for (k = 0; k < 13; k++) g_res_path_flags[k] -= 0x30;
    pf_file_read(&n, 2, h);
    pf_file_read(g_res_install_path, n, h);
    pf_file_close(h);
}

/* ---- from build/var/mod/parts/p3e7f0.c */
extern char *str_int_to_dec(int a); /* module prototype */
extern void res_read_info(void); /* module prototype */
extern void sys_fatal(char *msg); /* module prototype */
/* res_open_files @ 0003e7f0: open the n resource files <path\>name<k> (path only for those flagged in g_res_path_flags), read each one's entry count and allocate its 9-byte entry table, all marked not loaded */
#include <string.h>
#define g_res_install_path ((char *)g_res_install_path)
#pragma pack(1)
struct RE { unsigned short lo : 4, ld : 1, b5 : 3, f1 : 8; unsigned char f2; unsigned short f3; int f5; };
#pragma pack()
struct RF { int fh, f4, count; struct RE *tab; };
extern struct RF *g_res_groups; extern int g_res_group_count; extern unsigned char g_res_path_flags[]; 
 extern void *mem_alloc(int);  extern int pf_file_open_read(char *), pf_file_read(void *, unsigned, int);
void res_open_files(char *name, int n)
{
    char path[80]; int i, k, off; struct RF *f;
    res_read_info();
    g_res_groups = mem_alloc(n << 4);
    g_res_group_count = n;
    for (i = 0; i < n; i++) {
        if (g_res_path_flags[i]) {
            strcpy(path, g_res_install_path);
            strcat(path, "\\");
            strcat(path, name);
        } else strcpy(path, name);
        strcat(path, str_int_to_dec(i));
        if ((g_res_groups[i].fh = pf_file_open_read(path)) == -1) sys_fatal("Unable to open resource file");
        pf_file_read(&g_res_groups[i].count, 4, g_res_groups[i].fh);
        g_res_groups[i].f4 = 0;
        off = 0;
        g_res_groups[i].tab = mem_alloc(g_res_groups[i].count * 9);
        for (k = 0; k < (f = &g_res_groups[i])->count; k++, off += 9) {
            ((struct RE *)((char *)f->tab + off))->lo = -1;
            ((struct RE *)((char *)f->tab + off))->ld = 0;
            ((struct RE *)((char *)f->tab + off))->f2 = 0;
            ((struct RE *)((char *)f->tab + off))->f3 = 0;
            ((struct RE *)((char *)f->tab + off))->f5 = 0;
        }
    }
}

#undef g_res_install_path
#pragma pack()
/* ---- from build/var/mod/parts/p3e9cc.c */
extern void res_release(int a, int b); /* module prototype */
#define g_res_groups ((char *)g_res_groups)
/* res_release_all @ 0003e9cc */

extern int g_res_group_count; 
void res_release_all(void)
{
    int g, j;
    for (g = 0; g < g_res_group_count; g++) {
        for (j = 0; j < *(int *)(g_res_groups + g * 16 + 8); j++) {
            unsigned char *p = *(unsigned char **)(g_res_groups + g * 16 + 12) + j * 9;
            if (p[2]) *p &= ~0x10;
            res_release(j, g);
        }
    }
}

#undef g_res_groups
/* ---- from build/var/mod/parts/p3ea28.c */
#define g_res_groups ((char *)g_res_groups)
/* res_stamp_loaded @ 0003ea28: set the colour field of every active menu entry */
extern int g_res_group_count; 
void res_stamp_loaded(unsigned c)
{
    int j, g; unsigned char *p;
    c >>= 5;
    for (g = 0; g < g_res_group_count; g++) {
        for (j = 0; j < *(int *)(g_res_groups + g * 16 + 8); j++) {
            p = *(unsigned char **)(g_res_groups + g * 16 + 12) + j * 9;
            if (p[2]) *(short *)(p + 3) = c;
        }
    }
}

#undef g_res_groups
/* ---- from build/var/mod/parts/p3ea9c.c */
extern void res_release_all(void); /* module prototype */
/* res_close_files @ 0003ea9c: close the resource files and free their entry tables (round 18: the table is res_open_files's struct RF,
   one declaration of g_res_groups in module 0x3e340) */
#pragma pack(1)
/* struct RE: defined above */
#pragma pack()
/* struct RF: defined above */
extern void pf_file_close(int), mem_free(void *);
extern int g_res_group_count; extern struct RF *g_res_groups;
void res_close_files(void)
{
    int g;
    res_release_all();
    for (g = 0; g < g_res_group_count; g++) {
        if (g_res_groups[g].fh) {
            pf_file_close(g_res_groups[g].fh);
            g_res_groups[g].fh = 0;
            g_res_groups[g].count = 0;
        }
        if (g_res_groups[g].tab) {
            mem_free(g_res_groups[g].tab);
            g_res_groups[g].tab = 0;
        }
    }
    mem_free(g_res_groups);
    g_res_groups = 0;
}

#pragma pack()
/* ---- from build/var/mod/parts/p3eb28.c */
#define g_res_groups ((char *)g_res_groups)
/* res_loaded_count @ 0003eb28: total entry count over all menu groups */
extern int g_res_group_count; 
int res_loaded_count(void)
{
    int k, s = 0;
    for (k = 0; k < g_res_group_count; k++) s += *(int *)(g_res_groups + k * 16 + 4);
    return s;
}

#undef g_res_groups
/* ---- from build/var/mod/parts/p3eb60.c */
extern char *str_int_to_dec(int a); /* module prototype */
extern char *str_long_to_dec(int a); /* module prototype */
extern void sys_fatal(char *msg); /* module prototype */
/* res_read_entry @ 0003eb60: read the resource at offset pos of file fh into r (5-byte header, then the data in a new buffer); abort with "Attempt to load non-resource file: <file>/<n>" when the magic is not "EH" */
#include <string.h>
#pragma pack(1)
struct RES { unsigned short magic; unsigned char k; short len; char *data; };
#pragma pack()
extern void pf_file_seek_entry(int, int); extern int pf_file_read(void *, unsigned, int);
extern char *mem_alloc(int);
void res_read_entry(struct RES *r, int pos, int fh, int n)
{
    char buf[80];
    pf_file_seek_entry(pos, fh);
    pf_file_read(r, 5, fh);
    if (r->len) {
        r->data = mem_alloc(r->len);
        pf_file_read(r->data, r->len, fh);
    } else r->data = 0;
    if (r->magic != 0x4845) {
        strcpy(buf, "Attempt to load non-resource file: ");
        strcat(buf, str_int_to_dec(pos));
        strcat(buf, "/");
        strcat(buf, str_long_to_dec(n));
        sys_fatal(buf);
    }
}

#pragma pack()
/* ---- from build/var/mod/parts/p3ec74.c */
#define g_res_groups ((char *)g_res_groups)
/* res_group_file @ 0003ec74: pointer field of a 16-byte font record */

int res_group_file(int n) { return *(int *)(g_res_groups + n * 16); }

#undef g_res_groups
/* ---- from build/var/mod/parts/p3ec84.c */
#define g_res_groups ((char *)g_res_groups)
/* res_group_count @ 0003ec84: third field of a 16-byte font record */

int res_group_count(int n) { return *(int *)(g_res_groups + n * 16 + 8); }

#undef g_res_groups
/* ---- from build/var/mod/parts/p3ecb4.c */
extern char *str_int_to_dec(int a); /* module prototype */
extern char *str_long_to_dec(int a); /* module prototype */
extern void res_read_entry(struct RES *r, int pos, int fh, int n); /* module prototype */
extern void sys_fatal(char *msg); /* module prototype */
/* res_load @ 0003ecb4 (-oa): types 6 and 7 call the same address under two names (g_res_load_packed_blob_alt), so the cases are not merged. Make resource idx of group grp resident: load it through the loader for its type, mark it loaded and stamp its last use */
#include <string.h>
#define g_res_groups ((struct GRP *)g_res_groups)
#define pf_ticks ((unsigned (*)(void))pf_ticks)
#pragma pack(1)
/* struct RES: defined above */
struct REC { unsigned short type : 4, locked : 1; unsigned char loaded; unsigned short used; void *data; };
#pragma pack()
struct GRP { int fh, nloaded, n; struct REC *rec; };
 extern void (*g_res_load_hook)(int, int); extern struct RES g_res_header;
extern void mem_free(void *);
 
extern void *res_sprite_load(struct RES *, int), *res_font_load(struct RES *, int), *snd_music_read_block(struct RES *, int), *snd_sfx_read_block(struct RES *, int), *res_load_sound_block(struct RES *, int), *res_load_packed_blob(struct RES *, int), *g_res_load_packed_blob_alt(struct RES *, int);
/* the second name of the type-7 loader is an object-level alias of res_load_packed_blob (one function, two C names, so the
   compiler keeps the two cases apart as in the original); the object references res_load_packed_blob for both (round 18) */
#pragma aux g_res_load_packed_blob_alt "res_load_packed_blob";
void res_load(int idx, int grp)
{
    char buf[80];
    if (idx < 0 || idx >= g_res_groups[grp].n) {
        strcpy(buf, "Attempt to load out-of-range: ");
        strcat(buf, str_int_to_dec(idx));
        strcat(buf, "/");
        strcat(buf, str_long_to_dec(grp));
        sys_fatal(buf);
    }
    if (!g_res_groups[grp].rec[idx].loaded) {
        if (g_res_load_hook) g_res_load_hook(idx, grp);
        res_read_entry(&g_res_header, idx, g_res_groups[grp].fh, grp);
        switch (g_res_header.k) {
        case 1: g_res_groups[grp].rec[idx].data = res_sprite_load(&g_res_header, g_res_groups[grp].fh); break;
        case 2: g_res_groups[grp].rec[idx].data = res_font_load(&g_res_header, g_res_groups[grp].fh); break;
        case 3: g_res_groups[grp].rec[idx].data = snd_music_read_block(&g_res_header, g_res_groups[grp].fh); break;
        case 4: g_res_groups[grp].rec[idx].data = snd_sfx_read_block(&g_res_header, g_res_groups[grp].fh); break;
        case 5: g_res_groups[grp].rec[idx].data = res_load_sound_block(&g_res_header, g_res_groups[grp].fh); break;
        case 6: g_res_groups[grp].rec[idx].data = res_load_packed_blob(&g_res_header, g_res_groups[grp].fh); break;
        case 7: g_res_groups[grp].rec[idx].data = g_res_load_packed_blob_alt(&g_res_header, g_res_groups[grp].fh); break;
        default: sys_fatal("Unknown resource type");
        }
        g_res_groups[grp].rec[idx].loaded = 1;
        g_res_groups[grp].rec[idx].type = g_res_header.k;
        g_res_groups[grp].rec[idx].locked = 0;
        if (g_res_header.data) mem_free(g_res_header.data);
        g_res_groups[grp].nloaded++;
    }
    g_res_groups[grp].rec[idx].used = pf_ticks() >> 5;
}

#undef g_res_groups
#undef pf_ticks
#pragma pack()
/* ---- from build/var/mod/parts/p3efd0.c */
#define g_res_groups ((struct S *)g_res_groups)
/* Round 18: MATCH in module 0x3e340 with d declared in an inner block after the head test (lever catalogue: inner-block scope reorders the cross-block nodes; the b*16+g / a*9 tie flips to the original). Earlier note: NEAR MISS 226/226 with -oa, 16 lines: case 7 calls the same address as case 6 under another name (g_res_free_packed_blob_alt; in CODE.1 the two cases call different functions, FUN_0001e1f4 and FUN_0001e26c), which keeps the compiler from merging the two tails; left: the entry address takes ebx for g + b * 16 and edx for a * 9 (original edx and ebx: "b * 16 + g" operand order); index spellings, casts, pointer locals and parameter types do not change it tried 2026-11-10: the rest of the function matches; only the two index temporaries swap (orig b*16 in edx, a*9 in ebx which the switch value reuses). Without the switch our compile gives the original registers. Switching on a local k gives ebx right but k as int moves the movzx (as unsigned short/short +2 bytes); .n-- forms, store order, b[DAT] and *(DAT+b) spellings change nothing. 2026-11-10 (module round): Q1 no clobber, Q2 no live-range difference, Q3 an allocation tie (recipe 28): the head computes b*16/a*9 in the form res_lock/f1b4/f29c have alone, the original in the form of its own tail; in ui_set_msgbox_style the same two forms flip between blocks with the spelling of the other block. Q4 no. Tried: the head test as two returns, the body under the inverted test (both unchanged, 16 lines). Tie round 3 (2026-11-11, gate IDENTICAL in module 0x3e340): (a) b*16+g (t8) and a (t88) tie at savings 6, t88 first; tiemodel: removing one of g_res_groups's, a's, the type bit-field's or a head temp's node, or one more zero-savings node at positions 0-7, flips it. 600 instrument variants (parameter types of a, b and d, head test forms, n-- forms, (DAT+b)-> and (t+a)-> spellings): none closer; no 10.0a compile. Tie round 4 (2026-11-11, instrument with the reversed declaration chain, gate IDENTICAL): (a) b*16+g (t9) and a*9 (t89) tie at 6; whatif: move a's parameter node, remove g_res_groups's -oa node or a block-local temp, or one more node at the list front. Levers of the catalogue tried (ALLOCATOR.md "Lever catalogue"): parameter types of a, b and d with the module prototypes (192, int/unsigned/long one code, char/short change the code), tail forms with e/s pointers and n-- spellings (20); g_res_groups cannot be a structure member (res_unlock_all_but_font caches its neighbours g_res_group_count/g_ui_font_index as scalars). No match; no 10.0a compile. */
/* res_release @ 0003efd0: release entry a of menu group b: free what it holds by type, then clear it and count it out of the group */
#pragma pack(1)
struct E { unsigned short type : 4, off : 1, rest : 11; unsigned char g; unsigned short pr; int data; };
#pragma pack()
struct S { int a, n, c; struct E *t; };

extern void res_sprite_free(int), res_font_free(int), snd_music_free_block(int), snd_sfx_free_block(int), res_free_sound_block(int), res_free_packed_blob(int), g_res_free_packed_blob_alt(int);
/* the type-7 free under its second name: an object-level alias of res_free_packed_blob (see f3ecb4.c) */
#pragma aux g_res_free_packed_blob_alt "res_free_packed_blob";
void res_release(int a, int b)
{
    if (g_res_groups[b].t[a].off || !g_res_groups[b].t[a].g) return;
    {
    int d;
    d = g_res_groups[b].t[a].data;
    switch (g_res_groups[b].t[a].type) {
    case 1: if (g_res_groups[b].t[a].g == 1) res_sprite_free(d); break;
    case 2: res_font_free(d); break;
    case 3: snd_music_free_block(d); break;
    case 4: snd_sfx_free_block(d); break;
    case 5: res_free_sound_block(d); break;
    case 6: if (g_res_groups[b].t[a].g == 1) res_free_packed_blob(d); break;
    case 7: if (g_res_groups[b].t[a].g == 1) g_res_free_packed_blob_alt(d); break;
    }
    }
    g_res_groups[b].t[a].g = 0;
    g_res_groups[b].t[a].pr = 0;
    g_res_groups[b].t[a].data = 0;
    g_res_groups[b].n--;
}

#undef g_res_groups
#pragma pack()
/* ---- from build/var/mod/parts/p3f0b4.c */
extern void res_release(int a, int b); /* module prototype */
/* Round 18: MATCH in module 0x3e340. The entry table is the resource table of res_open_files/res_load (struct RF/RE): key is the
   loaded state f2, ld the lock bit (a 1-bit field test, recipe 43), f3 the last-use stamp; with the struct accesses written out (recipe 6)
   best takes ebp as in the original, and `unsigned best` declared first gives the original frame slots (g@0, fg@8). This is not a menu
   hot key: it picks the least recently used loaded entry and releases it through res_release. Earlier note: NEAR MISS 207/207 with -oa, 34 lines: struct-indexed group table (GRP), unsigned best and the return-0-first exit give the size and the inner loop; left: the original keeps best in ebp (also used as the zero for g and off) and lays out g@0, off@4, fg@8 and the two off copies at 0xc/0x10; here best is edi and g sits at 0x10. 720 declaration orders tried 2026-11-10 (module round, in context 43 differing lines): Q1 no clobber; Q2 none (best is loop-carried in both, its zero also stores g); Q3 the cause: best (2 uses per inner iteration) and the e[2] temporary (def + compare) are an equal-savings pair; the original allocates the temporary first (edi) and best gets ebp, ours the reverse (recipe 28). Q4 follows from Q3. Tried: unsigned short best (47), int best with an unsigned compare (43), key == e[2] (68, frame grows), best = 0 as a statement (43). */
/* res_evict_lru @ 0003f0b4: release the least recently used resource entry whose state is key (unlocked, lowest last-use stamp); -oa module */
#pragma pack(1)
/* struct RE: defined above */
#pragma pack()
/* struct RF: defined above */

extern int g_res_group_count; extern struct RF *g_res_groups;
int res_evict_lru(int key)
{
    unsigned best = 0; int g, j, found = -1, fg;
    for (g = 0; g < g_res_group_count; g++) {
        if (g_res_groups[g].f4) {
            for (j = 0; j < g_res_groups[g].count; j++) {
                if (g_res_groups[g].tab[j].f2 == key && !g_res_groups[g].tab[j].ld && (found == -1 || g_res_groups[g].tab[j].f3 < best)) {
                    best = g_res_groups[g].tab[j].f3;
                    found = j;
                    fg = g;
                }
            }
        }
    }
    if (found == -1) return 0;
    res_release(found, fg);
    return 1;
}

#pragma pack()
/* ---- from build/var/mod/parts/p3f184.c */
extern void res_release_all(void); /* module prototype */
extern void res_load(int idx, int grp); /* module prototype */
#define E T35_E
#define S T35_S
#define g_res_groups ((struct S *)g_res_groups)
/* res_lock, res_unlock, res_reload_ui_font: set/clear the highlight bit of glyph a in font b, highlight the current glyph (one -oa module: -oe inlines res_lock into res_reload_ui_font) */
struct E { unsigned char f, x, g, r[6]; };
struct S { int a, b, c; struct E *t; };

 extern int g_ui_font_index;
void res_lock(int a, int b)
{
    if (g_res_groups[b].t[a].g) g_res_groups[b].t[a].f |= 0x10;
}


 extern int g_ui_font_index;

void res_unlock(int a, int b)
{
    if (g_res_groups[b].t[a].g) g_res_groups[b].t[a].f &= ~0x10;
}

#undef g_res_groups
#undef E
#undef S
/* ---- from build/var/mod/parts/p3f1e4.c */
#define g_res_groups ((char *)g_res_groups)
/* res_unlock_all_but_font @ 0003f1e4: clear the highlight flag of every menu entry except the current one (-oa module:
   the two globals are cached in registers and written back at the end) */
extern int g_res_group_count, g_ui_font_index; 
void res_unlock_all_but_font(void)
{
    int j, g;
    for (g = 0; g < g_res_group_count; g++) {
        for (j = 0; j < *(int *)(g_res_groups + g * 16 + 8); j++) {
            if (j != g_ui_font_index) {
                unsigned char *p = *(unsigned char **)(g_res_groups + g * 16 + 0xc) + j * 9;
                if (p[2]) *p &= ~0x10;
            }
        }
    }
}

#undef g_res_groups
/* ---- from build/var/mod/parts/p3f260.c */
extern void res_release_all(void); /* module prototype */
extern void res_load(int idx, int grp); /* module prototype */
#define g_res_groups ((struct S *)g_res_groups)

 extern int g_ui_font_index;

void res_reload_ui_font(void)
{
    res_release_all();
    res_load(g_ui_font_index, 0);
    res_lock(g_ui_font_index, 0);
}

#undef g_res_groups
/* ---- from build/var/mod/parts/p3f29c.c */
extern void res_load(int idx, int grp); /* module prototype */
#define g_res_groups ((char *)g_res_groups)
/* res_get @ 0003f29c: glyph entry a of font b: its data pointer when the entry is in use, else 0 */
 
int *res_get(int a, int b)
{
    unsigned char *p;
    res_load(a, b);
    p = *(unsigned char **)(g_res_groups + b * 16 + 12) + a * 9;
    if (p[2] == 1) return *(int **)(p + 5);
    return 0;
}

#undef g_res_groups
/* ---- from build/var/mod/parts/p3f2e0.c */
extern void res_open_files(char *name, int n); /* module prototype */
/* sys_critical_error_handler, sys_init: critical-error handler and game start-up (error handler, timer, sound config, mouse, sound driver) */
#include <dos.h>
#include <conio.h>
#include <string.h>
#include <stdlib.h>
#define res_open_files ((void (*)(int, int))res_open_files)
#define pf_file_read ((void (*)(void *, int, int))pf_file_read)
extern unsigned g_dos_error_code; extern short g_gfx_unknown_182; extern unsigned char g_gfx_msgbox_rows, g_gfx_flag68, g_gfx_mode; extern int g_ui_font_index; extern short *g_mouse_state; extern int _argc; extern char **_argv;
extern char *g_cfg;
extern unsigned short rng_seed_from_ticks(unsigned short); extern void irq_install(void), pf_file_close(int), snd_sfx_init(char *, int, int, int, int), snd_music_init(char *, int, int, int, int), mouse_set_range_x(int, int), mouse_set_range_y(int, int);
extern void *mem_alloc(int); extern int pf_file_open_read(char *); extern short *mouse_reset(void);
#define SW(o) (*(short *)(p + (o)))
/* sys_critical_error_handler @ 0003f2e0: _harderr handler: remember the error code, ignore the error */
int __far sys_critical_error_handler(unsigned deverr, unsigned errcode, unsigned __far *devhdr)
{
    g_dos_error_code = errcode;
    return 0;
}

extern unsigned g_dos_error_code; extern short g_gfx_unknown_182; extern unsigned char g_gfx_msgbox_rows, g_gfx_flag68, g_gfx_mode; extern int g_ui_font_index; extern short *g_mouse_state; extern int _argc; extern char **_argv;
extern char *g_cfg;
extern unsigned short rng_seed_from_ticks(unsigned short); extern void irq_install(void), pf_file_close(int), snd_sfx_init(char *, int, int, int, int), snd_music_init(char *, int, int, int, int), mouse_set_range_x(int, int), mouse_set_range_y(int, int);
extern void *mem_alloc(int); extern int pf_file_open_read(char *); extern short *mouse_reset(void);

/* sys_init @ 0003f2ec */
void sys_init(int a, int b)
{
    char *p; int f;
    g_gfx_unknown_182 = 0x182;
    g_gfx_msgbox_rows = 0xc;
    g_gfx_flag68 = 1;
    g_gfx_mode = 0xff;
    g_ui_font_index = -1;
    _harderr(sys_critical_error_handler);
    irq_install();
    rng_seed_from_ticks(0);
    if (_argc != 2) {
        g_cfg = mem_alloc(0x100);
        memset(g_cfg, 0, 0x100);
    } else g_cfg = (char *)atoi(_argv[1]);
    if (!g_cfg[0x64]) {
        f = pf_file_open_read("sound.cfg");
        pf_file_read(g_cfg, 0x3b, f);
        pf_file_close(f);
        g_cfg[0x64] = 1;
        g_cfg[0x66] = 1;
    }
    g_mouse_state = mouse_reset();
    p = g_cfg;
    if (SW(8) != 0x71) {
        if (SW(8) == 0x79) {
            outp(SW(0xa) + 4, 0x83);
            outp(SW(0xa) + 5, 0xb);
        }
        if (SW(0x14)) snd_sfx_init(p + 0x24, SW(0xa), SW(0xc), SW(0xe), SW(0x10));
        snd_music_init(p + 0x16, SW(0), SW(2), SW(4), SW(6));
    }
    mouse_set_range_x(0, 0x27e);
    mouse_set_range_y(0, 0xc7);
    if (a) res_open_files(a, b);
}

#undef res_open_files
#undef pf_file_read
#undef SW
/* ---- from build/var/mod/parts/p3f468.c */
extern void res_load(int idx, int grp); /* module prototype */
/* ui_set_msgbox_style @ 0003f468: select menu entry b of the current menu */
#pragma pack(1)
/* struct RE: defined above */
#pragma pack()
/* struct RF: defined above */

extern int g_ui_font_index; extern char *g_game_title; extern struct RF *g_res_groups; extern unsigned char g_msgbox_colour;
void ui_set_msgbox_style(char *a, int b, char c)
{
    if (g_ui_font_index != -1) { if (g_res_groups->tab[g_ui_font_index].f2) g_res_groups->tab[g_ui_font_index].ld = 0; }
    g_ui_font_index = b;
    res_load(b, 0);
    if (g_res_groups->tab[g_ui_font_index].f2) g_res_groups->tab[g_ui_font_index].ld = 1;
    g_game_title = a;
    g_msgbox_colour = c;
}

#pragma pack()
/* ---- from build/var/mod/parts/p3f4e0.c */
extern void res_close_files(void); /* module prototype */
/* sys_shutdown_devices @ 0003f4e0: shut down sound, video and input */
#include "snd.h"
extern short *mouse_reset(void); extern void snd_music_shutdown(void), snd_sfx_shutdown(void), irq_restore(void);
extern int g_snd_music_ready, g_snd_sfx_ready; extern struct RF *g_res_groups; extern char *g_cfg;
void sys_shutdown_devices(void)
{
    int snd; char *p;
    mouse_reset();
    p = g_cfg;
    snd = g_snd_music_ready | g_snd_sfx_ready;
    if (*(short *)(p + 8) != 0x71) {
        snd_music_shutdown();
        if (*(short *)(p + 0x14)) snd_sfx_shutdown();
        if (snd) ail_shutdown(0);
    }
    if (g_res_groups) res_close_files();
    irq_restore();
}

/* ---- from build/var/mod/parts/p3f540.c */
extern void sys_shutdown_devices(void); /* module prototype */
extern int ui_msgbox(char *msg, int mode); /* module prototype */
/* sys_exit @ 0003f540, sys_shutdown @ 0003f554, sys_request_quit @ 0003f860, sys_poll_quit @ 0003f868: shutdown
   and the quit key.  One file because sys_poll_quit calls sys_shutdown(1), which 10.0a expands one level: the
   nested sys_exit call stays a call (recipe 26), while sys_shutdown itself expands sys_exit. */
#include <string.h>
extern void app_exit_hook(void); void exit(int);
extern void gfx_set_mode(int);
extern void (*g_sys_idle_hook)(void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern char *g_game_title;


/* sys_exit: shut the video down and exit */
void sys_exit(int code) { app_exit_hook(); exit(code); }

extern void app_exit_hook(void); void exit(int);
extern void gfx_set_mode(int);
extern void (*g_sys_idle_hook)(void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern char *g_game_title;



/* sys_shutdown: shut the display down; with quit set also exit to DOS */
void sys_shutdown(int quit)
{
    gfx_set_mode(0xff);
    sys_shutdown_devices();
    if (quit) sys_exit(1);
}

/* ---- from build/var/mod/parts/p3f580.c */
extern void sys_shutdown_devices(void); /* module prototype */
extern int ui_msgbox(char *msg, int mode); /* module prototype */
/* sys_fatal @ 0003f580: fatal error: show msg in the game's own box when possible, shut down, print it and exit(1) */
 extern void gfx_set_mode(int), pf_dos_print(char *), app_exit_hook(void); void exit(int);
extern int g_ui_font_index; extern unsigned char g_sys_flags;
void sys_fatal(char *msg)
{
    int k;
    if (g_ui_font_index != -1 && !(g_sys_flags & 0x80)) {
        k = ui_msgbox(msg, 0);
        gfx_set_mode(0xff);
        sys_shutdown_devices();
        if (k == 0x54) pf_dos_print(msg);
    } else {
        gfx_set_mode(0xff);
        sys_shutdown_devices();
        pf_dos_print(msg);
    }
    app_exit_hook();
    exit(1);
}

/* ---- from build/var/mod/parts/p3f5f4.c */
extern int sys_wait_ticks(unsigned t, int flags); /* module prototype */
#define gfx_set_draw_page ((void (*)(unsigned char))gfx_set_draw_page)
/* ui_msgbox @ 0003f5f4: message box: save the top strip, print msg centred, wait (mode > 1: timed, 1: Y/N, 0: space or T), restore; returns the key (module 0x3e340 is -oa. Frame slots of pg/lim: no register is involved (Q1 no clobber, Q2 equal live ranges, Q4 both stay in memory across the calls); Q3 the slot order follows the order of the conflict list, which -oa extends by the globals; declaration order fitted with tools/modclimb.py under -oa, 14 compiles) */
extern void pf_dos_print(char *), gfx_get_block(void *, int, int, int, int), pf_video_draw_line(int, int, int, int, int), text_set_pos(int, int), text_draw_string(char *, int), pf_video_set_split_row(int), gfx_put_block(void *, int, int, int, int), mem_free(void *);
extern int text_get_row(void), text_get_col(void), text_width(char *, int), pf_key_get(void); extern void *mem_alloc(int);
extern unsigned char g_gfx_mode, g_gfx_draw_page, g_gfx_show_page, g_gfx_msgbox_rows, g_msgbox_colour; extern int g_ui_font_index; extern short g_gfx_split_row;
int ui_msgbox(char *msg, int mode)
{
    int oy; unsigned char pg; int ox; int key, w, k, h; unsigned char lim; void *save;
    if (g_gfx_mode != 0xff) {
    lim = 0xff;
    pg = g_gfx_draw_page;
    ox = text_get_row();
    oy = text_get_col();
    w = 0x140;
    if (g_gfx_mode != 5 && g_gfx_draw_page != g_gfx_show_page) gfx_set_draw_page(g_gfx_show_page);
    else if (g_gfx_mode == 5) {
        gfx_set_draw_page(0);
        w -= 8;
    }
    save = mem_alloc(g_gfx_msgbox_rows * 0x140);
    w--;
    gfx_get_block(save, 0, 0, g_gfx_msgbox_rows, 0x140);
    for (k = 0; k < g_gfx_msgbox_rows; k++) pf_video_draw_line(k, 0, k, w, g_msgbox_colour - k);
    if (g_ui_font_index != -1 && msg) {
        text_set_pos(0, 0xa0 - text_width(msg, g_ui_font_index) / 2);
        text_draw_string(msg, g_ui_font_index);
    }
    if (g_gfx_mode == 5 && g_gfx_show_page) {
        lim = g_gfx_split_row;
        h = 0xc8 - g_gfx_msgbox_rows;
        if (g_gfx_split_row > h) pf_video_set_split_row(h);
    }
    if (mode > 1) sys_wait_ticks(mode, 0);
    else if (mode == 1) {
        do key = pf_key_get(); while (key != 0x4e && key != 0x59 && key != 0x53);
        if (key == 0x53) key = 0x59;
    } else {
        do key = pf_key_get(); while (key != 0x20 && key != 0x54);
    }
    gfx_put_block(save, 0, 0, g_gfx_msgbox_rows, 0x140);
    mem_free(save);
    gfx_set_draw_page(pg);
    text_set_pos(ox, oy);
    if (g_gfx_mode == 5 && lim != 0xff && g_gfx_show_page) pf_video_set_split_row(lim);
    return key;
    }
    pf_dos_print(msg);
    return 0;
}

#undef gfx_set_draw_page
/* ---- from build/var/mod/parts/p3f83c.c */
/* sys_quit_disable @ 0003f83c: set the top bit of the display flags */
extern unsigned char g_sys_flags;
void sys_quit_disable(void) { g_sys_flags |= 0x80; }

/* ---- from build/var/mod/parts/p3f844.c */
/* sys_quit_enable @ 0003f844: clear the top bit of the display flags */
extern unsigned char g_sys_flags;
void sys_quit_enable(void) { g_sys_flags &= 0x7f; }

/* ---- from build/var/mod/parts/p3f84c.c */
/* sys_quit_enabled @ 0003f84c: true when the top display flag is clear */
extern unsigned char g_sys_flags;
int sys_quit_enabled(void) { return (g_sys_flags & 0x80) == 0; }

/* ---- from build/var/mod/parts/p3f860.c */
extern void sys_shutdown_devices(void); /* module prototype */
extern int ui_msgbox(char *msg, int mode); /* module prototype */
extern void app_exit_hook(void); void exit(int);
extern void gfx_set_mode(int);
extern void (*g_sys_idle_hook)(void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern char *g_game_title;



/* sys_poll_quit: poll the quit key: run the idle hook, and when the quit request is pending ask "Quit <name> (Y/N) ?";
   on Y shut down and exit */
void sys_poll_quit(void);
void sys_request_quit(void) { g_sys_flags |= 1; sys_poll_quit(); }

extern void app_exit_hook(void); void exit(int);
extern void gfx_set_mode(int);
extern void (*g_sys_idle_hook)(void); extern unsigned char g_sys_flags, g_sys_quit_prompt_busy; extern char *g_game_title;


void sys_poll_quit(void)
{
    char buf[80];
    if (g_sys_idle_hook) g_sys_idle_hook();
    if (g_sys_flags && !(g_sys_flags & 0x80) && !g_sys_quit_prompt_busy) {
        g_sys_quit_prompt_busy = 1;
        g_sys_flags = 0;
        strcpy(buf, "Quit ");
        if (g_game_title) strcat(buf, g_game_title);
        strcat(buf, " (Y/N) ?");
        if (ui_msgbox(buf, 1) == 'Y') sys_shutdown(1);
        g_sys_quit_prompt_busy = 0;
        g_sys_flags = 0;
    }
}

/* ---- module data _DATA 0005f04c-0005f0d4 (docs/data/dataown.CODE2.csv: certain (ref; some shared)), generated by tools/data2c.py */
short *g_mouse_state = 0;
char *g_cfg = 0;
unsigned char g_res_path_flags[13] = { 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 1 };
unsigned char g_res_install_path[80] = { 0 };
unsigned char g_sys_flags = 0;
unsigned char g_sys_quit_prompt_busy = 0;
unsigned char g_sys_pad_f0b3[1] = { 0 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int g_res_group_count = 0;
struct RF *g_res_groups = 0;
char *g_game_title = 0;
int g_ui_font_index = -1;
unsigned char g_msgbox_colour = 0;
unsigned char g_sys_pad_f0c5[3] = { 0, 0, 0x5f };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
void (*g_sys_idle_hook)(void) = 0;
void (*g_res_load_hook)(int, int) = 0;
unsigned char g_pagestack_depth = 0;
/* ---- end of module data _DATA */
