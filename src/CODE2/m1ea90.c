#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
void *B00062bb0_hD[17];
/* BSS end */
/* Module: FUN_0001ea90, FUN_0001eabc, FUN_0001ead8, FUN_0001eb3c, FUN_0001ec1c */
/* ---- from build/var/mod/parts/p1ea90.c */
/* FUN_0001ea90 @ 0001ea90 */
extern void *mem_alloc(int); void *memset(void *, int, unsigned);
extern void *B00062bb0_hD[17];
void FUN_0001ea90(void)
{
    int i;
    for (i = 0; i < 17; i++) {
        B00062bb0_hD[i] = mem_alloc(0x50);
        memset(B00062bb0_hD[i], 0, 0x50);
    }
}

/* ---- from build/var/mod/parts/p1eabc.c */
/* FUN_0001eabc @ 0001eabc: free the 17 buffers */
extern void mem_free(void *); extern void *B00062bb0_hD[17];
void FUN_0001eabc(void) { int k; for (k = 0; k < 17; k++) mem_free(B00062bb0_hD[k]); }

/* ---- from build/var/mod/parts/p1ead8.c */
/* FUN_0001ead8 @ 0001ead8: scroll the message lines up and load a new last line */
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
extern void res_string_get(void *, int);
extern char *B00062bb0_hD[17];
void FUN_0001ead8(int n)
{
    int k;
    n %= 0xc0;
    for (k = 0; k < 16; k++) strcpy(B00062bb0_hD[k], B00062bb0_hD[k + 1]);
    res_string_get(B00062bb0_hD[16], n + 0x371);
}

/* ---- from build/var/mod/parts/p1eb3c.c */
/* FUN_0001eb3c: y is computed from k in each iteration (with the start value set before the loop), which keeps y + 12 from becoming a separate induction variable */
/* FUN_0001eb3c @ 0001eb3c: scroll and redraw the seventeen message lines */
extern void FUN_0001ead8(int), text_draw_at(int, int, char *, int), pf_video_draw_line(int, int, int, int, int); extern int text_width(char *, int);
extern char *B00062bb0_hD[17]; extern unsigned char DAT_00056cd8[];
void FUN_0001eb3c(int n, int flag)
{
    int k, line, y, w, xl, yb;
    if (n % 16 == 0) FUN_0001ead8(n / 16 + 16);
    if (flag) {
        y = 0x52 - n % 16;
        line = n / 16;
        for (k = 0; k < 17; k++) {
            w = text_width(B00062bb0_hD[k], 5) / 2;
            xl = 0xa0 - w;
            y = 0x52 - n % 16 + k * 16;
            text_draw_at(y, xl, B00062bb0_hD[k], 5);
            if (DAT_00056cd8[line % 0xc0]) { yb = y + 12; pf_video_draw_line(yb, xl, yb, w + 0xa0, 0x1b); }
            line++;
        }
    }
}

/* ---- from build/var/mod/parts/p1ec1c.c */
/* FUN_0001ec1c @ 0001ec1c: the end-game credits scroll: fade the COLORS palette in, scroll the text until a click or key, then clean up */
#include "snd.h"
extern void gfx_set_draw_page(unsigned char), gfx_draw_res(int, int, int, int, int), pf_video_fill_rect(int, int, int, int, int), pf_video_copy_page(int), pal_load(unsigned char *, int, int, char *, int), pal_fill(char *, int, char, char, char, int), gfx_set_palette(unsigned char *), pal_fade_in(unsigned char *, int, int, unsigned char, unsigned char, unsigned char), FUN_0001ea90(void), sys_frame_mark(void), FUN_0001eb3c(int, int), pf_video_copy_rect(int, int, int, int, int, int, int), sys_wait_ticks(unsigned, int), pal_fade_out(unsigned char *, int, int, unsigned char, unsigned char, unsigned char), gfx_clear_both_pages(void), FUN_000305b4(int);
extern int mouse_poll_buttons(void), pf_key_peek(void);
extern int DAT_0005c050, B000758dc_cl, B000758d0_jK; extern unsigned char DAT_0005c054[]; extern void *B00062bb0_hD[17];
void FUN_0001ec1c(void)
{
    int t, k;
    gfx_set_draw_page(DAT_0005c050);
    gfx_draw_res(0, 0, 0, B000758dc_cl + 0x65, 0);
    gfx_draw_res(0, 0xc8, 0, B000758dc_cl + 0x66, 0);
    pf_video_fill_rect(0xec, 0x53, 0xa0, 0x78, 0);
    pf_video_copy_page(DAT_0005c050 ^ 1);
    DAT_0005c050 ^= 1;
    pal_load(DAT_0005c054, 0, 0xd, "COLORS", 0x100);
    pal_fill(DAT_0005c054, 0x90, 0, 0, 0, 0x6f);
    gfx_set_palette(DAT_0005c054);
    pal_load(DAT_0005c054, 0, 0xd, "COLORS", 0x100);
    gfx_set_draw_page(DAT_0005c050);
    gfx_draw_res(0, 0, 0, B000758dc_cl + 0x65, 0);
    gfx_draw_res(0, 0xc8, 0, B000758dc_cl + 0x66, 0);
    pf_video_copy_page(DAT_0005c050 ^ 1);
    DAT_0005c050 ^= 1;
    snd_sfx_play(B000758d0_jK + 0x11);
    pal_fade_in(DAT_0005c054, 0x90, 0xff, 0, 0, 0);
    t = 0xaf0;
    FUN_0001ea90();
    while (!mouse_poll_buttons() && !pf_key_peek()) {
        sys_frame_mark();
        gfx_set_draw_page(DAT_0005c050);
        gfx_draw_res(0, 0, 0, B000758dc_cl + 0x65, 0);
        gfx_draw_res(0, 0xc8, 0, B000758dc_cl + 0x66, 0);
        FUN_0001eb3c(t, 1);
        t++;
        pf_video_copy_rect(DAT_0005c050 ^ 1, 0x52, 0, 0x52, 0, 0xec, 0x140);
        t %= 0xc00;
        FUN_0001eb3c(t, 0);
        t++;
        t %= 0xc00;
        sys_wait_ticks(1, 0);
    }
    for (k = 0; k < 0x11; k++) mem_free(B00062bb0_hD[k]);
    snd_music_fade_out(0x9c4);
    pal_fade_out(DAT_0005c054, 0, 0xff, 0, 0, 0);
    snd_music_wait_fade();
    snd_music_stop();
    gfx_clear_both_pages();
    FUN_000305b4(0);
}

/* ---- module data _DATA 00056cd8-00056d98 (docs/data/dataown.CODE2.csv: inferred), generated by tools/data2c.py */
unsigned char DAT_00056cd8[192] = {
    1, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 1, 0, 0,
    0, 1, 0, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 1,
    0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0, 1,
    0, 0, 0, 0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    0, 0, 0, 1, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0,
    0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 1, 0, 0, 0, 0,
    0, 0, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0,
    0, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0,
    1, 0, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0,
    1, 0, 0, 1, 0, 0, 1, 0, 0, 1, 0, 0, 0, 0, 1, 0,
    0, 0, 1, 0, 0, 0, 0, 1
};
/* ---- end of module data _DATA */
