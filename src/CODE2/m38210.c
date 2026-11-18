#include "farproc.h"
/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
char *B000770f0_a0;
/* BSS end */
/* Module: snd_music_load_timbres, snd_music_init, snd_music_shutdown, snd_music_find_timbre, snd_music_read_block, snd_music_free_block, snd_music_volume_scaled,
   snd_music_load_song, snd_music_release_song, snd_music_release_all, snd_music_set_res_type, snd_music_set_alt_offset, snd_music_start, snd_music_start_fade_in,
   snd_music_switch, snd_music_play, snd_music_stop, snd_music_fade_out, snd_music_fade_to_song, snd_music_play_fade, snd_music_wait_fade,
   snd_music_set_volume, snd_music_set_tempo, snd_music_get_song, snd_music_get_group, snd_music_is_active, snd_music_get_tempo, snd_music_get_volume,
   snd_music_set_enabled */
/* ---- from build/var/mod/parts/p38210.c */
/* snd_music_load_timbres @ 00038210: load the digital sample file SAMPLE.AD into memory (g_snd_timbre_bank) and mark sound as loaded */
#include <string.h>
#include <stdio.h>
extern int pf_file_size(char *), pf_file_open_read(char *); extern void *mem_alloc(int);
extern void sys_fatal(char *), pf_file_close(int); extern int pf_file_read(void *, unsigned, int);
extern void *g_snd_timbre_bank; extern unsigned char g_snd_timbres_loaded;
void snd_music_load_timbres(void)
{
    char msg[256]; char name[32]; int size; int fh;
    strcpy(name, "SAMPLE.AD");
    size = pf_file_size(name);
    g_snd_timbre_bank = mem_alloc(size);
    fh = pf_file_open_read(name);
    if (fh == -1) {
        sprintf(msg, "Timber file \"%s\" not found\n", name);
        sys_fatal(msg);
    }
    pf_file_read(g_snd_timbre_bank, size, fh);
    pf_file_close(fh);
    g_snd_timbres_loaded = 1;
}

/* ---- from build/var/mod/parts/p382bc.c */
extern void snd_music_load_timbres(void); /* module prototype */
/* snd_music_init @ 000382bc: load the digital sound driver and allocate its buffers. The sound library entry points are cdecl (ebx not preserved). The second cleanup loop indexes with `i`, which is never assigned (bug in the game; the original reads whatever is in esi) */
extern int pf_dosmem_free(int);
struct DRVINFO { int a, type; };
struct SNDCFG { char pad[0x32]; short mode; };
extern void *pf_dosmem_alloc(int, int *, unsigned short *), *mem_alloc(int), *ail_lx_load(void *, int, int);
extern int pf_file_open_read(char *), pf_file_size(char *), ail_register_driver(void *), ail_detect_device(int, int, int, int, int), ail_state_table_size_decl(int), ail_timbre_cache_size_decl(int);
extern struct DRVINFO *ail_describe_driver(int);
extern int pf_file_read(void *, unsigned, int); extern void pf_file_close(int), mem_free(void *), ail_startup(void), ail_shutdown(int), ail_init_driver(int, int, int, int, int), ail_define_timbre_cache_decl(int, void *, int);
extern int g_snd_music_ready, g_snd_seq_buf_seg, g_snd_sfx_ready, g_snd_music_driver, g_snd_state_size, g_snd_state_buf_seg[], g_snd_timbre_cache_size, g_snd_timbre_cache_seg;
extern unsigned short g_snd_seq_buf_sel, g_snd_state_buf_sel[], g_snd_timbre_cache_sel;
extern void *g_snd_seq_buf, *g_snd_state_buf[], *g_snd_timbre_cache;
extern char *g_cfg, *B000770f0_a0;
#pragma aux (cdecl) ail_lx_load;
#pragma aux (cdecl) ail_startup;
#pragma aux (cdecl) ail_shutdown;
#pragma aux (cdecl) ail_register_driver;
#pragma aux (cdecl) ail_describe_driver;
#pragma aux (cdecl) ail_detect_device;
#pragma aux (cdecl) ail_init_driver;
#pragma aux (cdecl) ail_state_table_size_decl;
#pragma aux (cdecl) ail_timbre_cache_size_decl;
#pragma aux (cdecl) ail_define_timbre_cache_decl;
void snd_music_init(char *name, int a, int b, int c, int d)
{
    int fd; int k; int j; int i; void *buf; void *h;
    if (g_snd_music_ready) return;
    if ((g_snd_seq_buf = pf_dosmem_alloc(0xc800, &g_snd_seq_buf_seg, &g_snd_seq_buf_sel)) == 0) return;
    fd = pf_file_open_read(name);
    if (fd == -1) {
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    buf = mem_alloc(pf_file_size(name));
    if (!buf) {
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    pf_file_read(buf, pf_file_size(name), fd);
    pf_file_close(fd);
    h = ail_lx_load(buf, 5, 0);
    if (!h) {
        pf_dosmem_free(g_snd_seq_buf_sel);
        mem_free(buf);
        return;
    }
    mem_free(buf);
    if (!g_snd_sfx_ready) ail_startup();
    g_snd_music_driver = ail_register_driver(h);
    if (g_snd_music_driver == -1) {
        if (!g_snd_sfx_ready) ail_shutdown(0);
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    if (ail_describe_driver(g_snd_music_driver)->type != 3) {
        if (!g_snd_sfx_ready) ail_shutdown(0);
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    if (!ail_detect_device(g_snd_music_driver, a, b, c, d)) {
        if (!g_snd_sfx_ready) ail_shutdown(0);
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    ail_init_driver(g_snd_music_driver, a, b, c, d);
    g_snd_state_size = ail_state_table_size_decl(g_snd_music_driver);
    if (g_snd_state_size)
        for (k = 0; k < 8; k++)
            if ((g_snd_state_buf[k] = pf_dosmem_alloc(g_snd_state_size, &g_snd_state_buf_seg[k], &g_snd_state_buf_sel[k])) == 0) {
                if (!g_snd_sfx_ready) ail_shutdown(0);
                for (j = 0; j < k; j++) pf_dosmem_free(g_snd_state_buf_sel[j]);
                pf_dosmem_free(g_snd_seq_buf_sel);
                return;
            }
    g_snd_timbre_cache_size = ail_timbre_cache_size_decl(g_snd_music_driver);
    if (g_snd_timbre_cache_size) {
        if ((g_snd_timbre_cache = pf_dosmem_alloc(g_snd_timbre_cache_size, &g_snd_timbre_cache_seg, &g_snd_timbre_cache_sel)) == 0) {
            if (!g_snd_sfx_ready) ail_shutdown(0);
            for (j = 0; j < 8; j++) pf_dosmem_free(g_snd_state_buf_sel[i]);
            pf_dosmem_free(g_snd_seq_buf_sel);
            return;
        }
        ail_define_timbre_cache_decl(g_snd_music_driver, g_snd_timbre_cache, g_snd_timbre_cache_size);
    }
    B000770f0_a0 = g_cfg;
    if (((struct SNDCFG *)B000770f0_a0)->mode && ((struct SNDCFG *)B000770f0_a0)->mode != 3) snd_music_load_timbres();
    g_snd_music_ready = 1;
}

/* ---- from build/var/mod/parts/p385d4.c */
/* Sound interface wrappers: snd_sfx_shutdown, snd_sfx_stop, snd_sfx_is_playing, snd_sfx_set_enabled, snd_music_set_tempo, snd_sfx_play (music start: the CODE.2 copy of CODE.1 FUN_0001c4e0, snd_sfx_stop expanded inline) */
#include "snd.h"
#include <string.h>
extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern void *g_snd_sfx_buf; extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;
void snd_sfx_play(int);

void snd_music_shutdown(void)
{
    int k;
    if (g_snd_music_ready) {
        snd_music_stop();
        snd_music_release_all();
        ail_release_driver_handle(g_snd_music_driver);
        if (g_snd_timbre_cache_size) pf_dosmem_free(g_snd_timbre_cache_sel);
        if (g_snd_state_size) for (k = 0; k < 8; k++) pf_dosmem_free(g_snd_state_buf_sel[k]);
        pf_dosmem_free(g_snd_seq_buf_sel);
        if (g_snd_timbres_loaded) { mem_free(g_snd_timbre_bank); g_snd_timbres_loaded = 0; }
        g_snd_music_ready = 0;
    }
}

/* ---- from build/var/mod/parts/p38670.c */
/* snd_music_find_timbre @ 00038670: look up a (b, a) entry in the resource directory at g_snd_timbre_bank */

char *snd_music_find_timbre(unsigned short a, unsigned short b)
{
    signed char *p;
    for (p = ((signed char *)g_snd_timbre_bank); p[1] != -1; p += 6)
        if (p[1] == a && p[0] == b) return (char *)((signed char *)g_snd_timbre_bank) + *(int *)(p + 2);
    return 0;
}

/* ---- from build/var/mod/parts/p386c4.c */
/* snd_music_read_block: read a length-prefixed block from a file into a fresh buffer (twin of snd_sfx_read_block) */
extern void *mem_alloc(int);
extern int g_snd_music_ready;
void *snd_music_read_block(int unused, int fd)
{
    int n; void *p;
    if (g_snd_music_ready) {
        pf_file_read(&n, 4, fd);
        p = mem_alloc(n + 4);
        *(int *)p = n;
        pf_file_read((char *)p + 4, n, fd);
        return p;
    }
    return 0;
}

/* ---- from build/var/mod/parts/p3871c.c */
/* snd_music_free_block: free a block if the digital driver is loaded (twin of snd_sfx_free_block) */
extern void mem_free(void *);
extern int g_snd_music_ready;
void snd_music_free_block(void *p) { if (g_snd_music_ready && p) mem_free(p); }

/* ---- from build/var/mod/parts/p3873c.c */
/* snd_music_volume_scaled @ 0003873c: music volume for the driver (90% on driver type 3) */
extern int g_snd_music_volume;
int snd_music_volume_scaled(void)
{
    B000770f0_a0 = g_cfg;
    if (*(short *)(g_cfg + 0x32) == 3) return (g_snd_music_volume * 0x5a + 0x32) / 100;
    return g_snd_music_volume;
}

/* ---- from build/var/mod/parts/p3878c.c */
/* snd_music_load_song @ 0003878c: load sound effect k into the driver and register its sub-samples */
#include "snd.h"
void snd_music_load_song(int k)
{
    unsigned short hi, lo; int v, r;
    if (g_snd_music_ready && g_snd_song_loaded[k] == 0) {
        g_snd_song_handle[k] = ail_register_sequence(g_snd_music_driver, g_snd_seq_buf, k, g_snd_state_buf[k], 0);
        if (g_snd_song_handle[k] != -1) {
            if (g_snd_timbres_loaded) {
                while ((v = (unsigned short)ail_timbre_request(g_snd_music_driver, g_snd_song_handle[k])) != 0xffff) {
                    hi = v / 256;
                    lo = v % 256;
                    r = snd_music_find_timbre(hi, lo);
                    if (r == 0) return;
                    ail_install_timbre(g_snd_music_driver, hi, lo, r);
                }
            }
            g_snd_song_loaded[k] = 1;
        }
    }
}

/* ---- from build/var/mod/parts/p3885c.c */
/* snd_music_release_song @ 0003885c: release song k from the music driver */
#include "snd.h"
void snd_music_release_song(int k) { if (g_snd_music_ready) ail_release_sequence_handle(g_snd_music_driver, g_snd_song_handle[k]); }

/* ---- from build/var/mod/parts/p38884.c */
/* Sound interface wrappers: snd_sfx_shutdown, snd_sfx_stop, snd_sfx_is_playing, snd_sfx_set_enabled, snd_music_set_tempo, snd_sfx_play (music start: the CODE.2 copy of CODE.1 FUN_0001c4e0, snd_sfx_stop expanded inline) */
#include "snd.h"
#include <string.h>
extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern void *g_snd_sfx_buf; extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;
void snd_sfx_play(int);

void snd_music_release_all(void)
{
    int k;
    if (g_snd_music_ready) {
        for (k = 0; k < 8; k++) {
            if (g_snd_song_loaded[k]) {
                int st = ail_sequence_status(g_snd_music_driver, g_snd_song_handle[k]);
                if (st == 0 || st == 2) ail_release_sequence_handle(g_snd_music_driver, g_snd_song_handle[k]);
                g_snd_song_loaded[k] = 0;
            }
        }
    }
}

/* ---- from build/var/mod/parts/p388e4.c */
/* snd_music_set_res_type @ 000388e4: setter */
extern int g_snd_music_res_type;
void snd_music_set_res_type(int v) { g_snd_music_res_type = v; }

/* ---- from build/var/mod/parts/p388f0.c */
/* snd_music_set_alt_offset @ 000388f0: setter */
extern int g_snd_music_alt_offset;
void snd_music_set_alt_offset(int v) { g_snd_music_alt_offset = v; }

/* ---- from build/var/mod/parts/p388fc.c */
extern void snd_music_load_song(int k); /* module prototype */
extern void snd_music_stop(void); /* module prototype */
/* snd_music_start @ 000388fc: start song k at the music volume (90% on driver type 3) */
extern int ail_sequence_status(int, int); extern void ail_stop_sequence(int, int), ail_start_sequence(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int);
#pragma aux ail_sequence_status modify [eax ebx ecx edx];
#pragma aux ail_stop_sequence modify [eax ebx ecx edx];
#pragma aux ail_start_sequence modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_volume modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_tempo modify [eax ebx ecx edx];
extern int g_snd_music_ready, g_snd_cur_song, g_snd_cur_handle, g_snd_music_driver, g_snd_music_tempo, g_snd_music_volume, g_snd_song_handle[];
extern unsigned char g_snd_music_enabled;
void snd_music_start(int k)
{
    int vol;
    if (!g_snd_music_ready || !g_snd_music_enabled || k == g_snd_cur_song) return;
    snd_music_stop();
    snd_music_load_song(k);
    g_snd_cur_song = k;
    g_snd_cur_handle = g_snd_song_handle[k];
    if (g_snd_cur_handle == -1 || k == -1) return;
    B000770f0_a0 = g_cfg;
    if (*(short *)(g_cfg + 0x32) == 3) vol = (g_snd_music_volume * 0x5a + 0x32) / 100;
    else vol = g_snd_music_volume;
    ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, vol, 0);
    ail_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0);
    ail_start_sequence(g_snd_music_driver, g_snd_cur_handle);
}

/* ---- from build/var/mod/parts/p389e4.c */
extern void snd_music_load_song(int k); /* module prototype */
extern void snd_music_stop(void); /* module prototype */
/* snd_music_start_fade_in @ 000389e4: start song k silently and fade it in to the music volume over t */
extern int ail_sequence_status(int, int); extern void ail_stop_sequence(int, int), ail_start_sequence(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int);
#pragma aux ail_sequence_status modify [eax ebx ecx edx];
#pragma aux ail_stop_sequence modify [eax ebx ecx edx];
#pragma aux ail_start_sequence modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_volume modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_tempo modify [eax ebx ecx edx];
extern int g_snd_music_ready, g_snd_cur_song, g_snd_cur_handle, g_snd_music_driver, g_snd_music_tempo, g_snd_music_volume, g_snd_song_handle[];
extern unsigned char g_snd_music_enabled;
void snd_music_start_fade_in(int k, int t)
{
    int vol;
    if (!g_snd_music_ready || !g_snd_music_enabled || k == g_snd_cur_song) return;
    snd_music_stop();
    snd_music_load_song(k);
    g_snd_cur_song = k;
    g_snd_cur_handle = g_snd_song_handle[k];
    if (g_snd_cur_handle == -1 || k == -1) return;
    ail_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0);
    ail_start_sequence(g_snd_music_driver, g_snd_cur_handle);
    ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, 0);
    B000770f0_a0 = g_cfg;
    if (*(short *)(g_cfg + 0x32) == 3) vol = (g_snd_music_volume * 0x5a + 0x32) / 100;
    else vol = g_snd_music_volume;
    ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, vol, t);
}

/* ---- from build/var/mod/parts/p38ae0.c */
/* snd_music_switch @ 00038ae0: switch to song k: unloaded songs fade in through snd_music_start_fade_in; loaded ones start at the music volume, or from silence fading in over t */
#include "snd.h"
extern void ail_resume_sequence(int, int);
#pragma aux ail_resume_sequence modify [eax ebx ecx edx];
extern int g_snd_music_volume;
void snd_music_switch(int k, int t)
{
    int vol;
    if (!g_snd_music_ready || !g_snd_music_enabled || k == g_snd_cur_song) return;
    snd_music_stop();
    g_snd_cur_song = k;
    g_snd_cur_handle = g_snd_song_handle[k];
    if (g_snd_cur_handle == -1 || k == -1) return;
    if (!g_snd_song_loaded[k]) {
        snd_music_start_fade_in(k, t);
        return;
    }
    B000770f0_a0 = g_cfg;
    if (*(short *)(g_cfg + 0x32) == 3) vol = (g_snd_music_volume * 0x5a + 0x32) / 100;
    else vol = g_snd_music_volume;
    ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, vol, 0);
    ail_resume_sequence(g_snd_music_driver, g_snd_cur_handle);
    if (t) {
        ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, 0);
        B000770f0_a0 = g_cfg;
        if (*(short *)(g_cfg + 0x32) == 3) vol = (g_snd_music_volume * 0x5a + 0x32) / 100;
        else vol = g_snd_music_volume;
        ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, vol, t);
        return;
    }
    ail_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0);
}

/* ---- from build/var/mod/parts/p38c54.c */
/* snd_music_play, snd_music_play_fade @ 00038c54: switch the music/ambient sequence (module compiled without -ot) */
#include "snd.h"
void snd_music_play(int a, int b)
{
    int *p;
    if (g_snd_music_ready && g_snd_music_enabled) {
        snd_music_stop();
        snd_music_release_all();
        if (g_snd_cur_group != a) {
            if (*(short *)(g_cfg + 0x32) == 3 || *(short *)(g_cfg + 0x32) == 4) p = res_get(a + g_snd_music_alt_offset, g_snd_music_res_type);
            else p = res_get(a, g_snd_music_res_type);
            memmove(g_snd_seq_buf, p + 1, *p);
            g_snd_cur_group = a;
        }
        snd_music_start(b);
    }
}

/* ---- from build/var/mod/parts/p38ce8.c */
extern void snd_music_load_song(int k); /* module prototype */
/* snd_music_stop @ 00038ce8: stop the current song: halt it, switch to the silent sequence 0 and wait until it has started */
extern int ail_sequence_status(int, int); extern void ail_stop_sequence(int, int), ail_start_sequence(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int);
#pragma aux ail_sequence_status modify [eax ebx ecx edx];
#pragma aux ail_stop_sequence modify [eax ebx ecx edx];
#pragma aux ail_start_sequence modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_volume modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_tempo modify [eax ebx ecx edx];
extern int g_snd_music_ready, g_snd_cur_song, g_snd_cur_handle, g_snd_music_driver, g_snd_music_tempo, g_snd_music_volume, g_snd_song_handle[];
void snd_music_stop(void)
{
    int st;
    if (!g_snd_music_ready || g_snd_cur_song == -1) return;
    st = ail_sequence_status(g_snd_music_driver, g_snd_cur_handle);
    if (st != 0 && st != 2) ail_stop_sequence(g_snd_music_driver, g_snd_cur_handle);
    snd_music_load_song(0);
    g_snd_cur_song = 0;
    g_snd_cur_handle = g_snd_song_handle[0];
    if (g_snd_cur_handle != -1) {
        ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, 0);
        ail_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0);
        ail_start_sequence(g_snd_music_driver, g_snd_cur_handle);
        while (ail_sequence_status(g_snd_music_driver, g_snd_cur_handle) != 2) ;
    }
    g_snd_cur_song = -1;
    g_snd_cur_handle = -1;
}

/* ---- from build/var/mod/parts/p38dcc.c */
/* Sound interface wrappers: snd_sfx_shutdown, snd_sfx_stop, snd_sfx_is_playing, snd_sfx_set_enabled, snd_music_set_tempo, snd_sfx_play (music start: the CODE.2 copy of CODE.1 FUN_0001c4e0, snd_sfx_stop expanded inline) */
#include "snd.h"
#include <string.h>
extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern void *g_snd_sfx_buf; extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;
void snd_sfx_play(int);

void snd_music_fade_out(int a)
{
    if (g_snd_music_ready && g_snd_cur_song != -1) {
        int st = ail_sequence_status(g_snd_music_driver, g_snd_cur_handle);
        if (st == 0 || st == 2) { g_snd_cur_handle = -1; g_snd_cur_song = -1; }
        else ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, a);
    }
}

/* ---- from build/var/mod/parts/p38e30.c */
extern void snd_music_start_fade_in(int k, int t); /* module prototype */
extern void snd_music_stop(void); /* module prototype */
/* snd_music_fade_to_song @ 00038e30: stop the current song and fade in song k over t */
extern int g_snd_music_ready; extern unsigned char g_snd_music_enabled; 
void snd_music_fade_to_song(int k, int t)
{
    if (g_snd_music_ready && g_snd_music_enabled) {
        snd_music_stop();
        snd_music_start_fade_in(k, t);
    }
}

/* ---- from build/var/mod/parts/p38e58.c */
void snd_music_play_fade(int a, int b, int c)
{
    int *p;
    if (g_snd_music_ready && g_snd_music_enabled) {
        snd_music_stop();
        snd_music_release_all();
        if (g_snd_cur_group != a) {
            if (*(short *)(g_cfg + 0x32) == 3 || *(short *)(g_cfg + 0x32) == 4) p = res_get(a + g_snd_music_alt_offset, g_snd_music_res_type);
            else p = res_get(a, g_snd_music_res_type);
            memmove(g_snd_seq_buf, p + 1, *p);
            g_snd_cur_group = a;
        }
        snd_music_start_fade_in(b, c);
    }
}

/* ---- from build/var/mod/parts/p38ef0.c */
/* Sound interface wrappers: snd_sfx_shutdown, snd_sfx_stop, snd_sfx_is_playing, snd_sfx_set_enabled, snd_music_set_tempo, snd_sfx_play (music start: the CODE.2 copy of CODE.1 FUN_0001c4e0, snd_sfx_stop expanded inline) */
#include "snd.h"
#include <string.h>
extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern void *g_snd_sfx_buf; extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;
void snd_sfx_play(int);

void snd_music_wait_fade(void)
{
    if (g_snd_music_ready && g_snd_cur_song != -1) {
        int st = ail_sequence_status(g_snd_music_driver, g_snd_cur_handle);
        if (st == 0 || st == 2) { g_snd_cur_song = -1; g_snd_cur_handle = -1; return; }
        while (ail_sequence_volume(g_snd_music_driver, g_snd_cur_handle)) ;
        snd_music_stop();
    }
}

/* ---- from build/var/mod/parts/p38f58.c */
/* snd_music_set_volume @ 00038f58: set the music volume v; tell the driver when music is playing (scaled to 90% on driver type 3) */
#include "snd.h"
extern int g_snd_music_volume, g_snd_music_ready, g_snd_cur_song, g_snd_cur_handle, g_snd_music_driver;
void snd_music_set_volume(int v)
{
    int vol;
    if (g_snd_music_volume == v) return;
    g_snd_music_volume = v;
    if (g_snd_music_ready && g_snd_cur_song != -1 && ail_sequence_volume(g_snd_music_driver, g_snd_cur_handle) == 0x64) {
        B000770f0_a0 = g_cfg;
        if (*(short *)(g_cfg + 0x32) == 3) vol = (g_snd_music_volume * 0x5a + 0x32) / 100;
        else vol = g_snd_music_volume;
        ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, vol, 0);
    }
}

/* ---- from build/var/mod/parts/p39008.c */
/* Sound interface wrappers: snd_sfx_shutdown, snd_sfx_stop, snd_sfx_is_playing, snd_sfx_set_enabled, snd_music_set_tempo, snd_sfx_play (music start: the CODE.2 copy of CODE.1 FUN_0001c4e0, snd_sfx_stop expanded inline) */
#include "snd.h"
#include <string.h>
extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern void *g_snd_sfx_buf; extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;
void snd_sfx_play(int);

void snd_music_set_tempo(int v)
{
    if (v != g_snd_music_tempo) {
        g_snd_music_tempo = v;
        if (g_snd_music_ready && g_snd_cur_song != -1) ail_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, v, 0);
    }
}

/* ---- from build/var/mod/parts/p39048.c */
/* snd_music_get_song @ 00039048: getter */
extern int g_snd_cur_song;
int snd_music_get_song(void) { return g_snd_cur_song; }

/* ---- from build/var/mod/parts/p39050.c */
/* snd_music_get_group @ 00039050: getter */
extern int g_snd_cur_group;
int snd_music_get_group(void) { return g_snd_cur_group; }

/* ---- from build/var/mod/parts/p39058.c */
/* snd_music_is_active @ 00039058: 1 while the current song is playing or paused */
#include "snd.h"
int snd_music_is_active(void)
{
    int r = 0;
    if (g_snd_music_ready && g_snd_cur_song != -1) {
        r = ail_sequence_status(g_snd_music_driver, g_snd_cur_handle);
        if (r == 0 || r == 2) r = 1;
    }
    return r;
}

/* ---- from build/var/mod/parts/p39098.c */
/* snd_music_get_tempo @ 00039098: getter */
extern int g_snd_music_tempo;
int snd_music_get_tempo(void) { return g_snd_music_tempo; }

/* ---- from build/var/mod/parts/p390a0.c */
/* snd_music_get_volume @ 000390a0: getter */
extern int g_snd_music_volume;
int snd_music_get_volume(void) { return g_snd_music_volume; }

/* ---- from build/var/mod/parts/p390a8.c */
extern void snd_music_stop(void); /* module prototype */
/* snd_music_set_enabled @ 000390a8: set the music flag; stop the music when it is switched off while playing */
extern unsigned char g_snd_music_enabled; extern int g_snd_music_ready; 
void snd_music_set_enabled(int on) { g_snd_music_enabled = on; if (g_snd_music_ready && !(unsigned char)on) snd_music_stop(); }

/* ---- module data _DATA 0005ee74-0005ef3c (docs/data/dataown.CODE2.csv: certain (ref; some shared)), generated by tools/data2c.py */
int g_snd_music_res_type = 0;
int g_snd_music_ready = 0;
int g_snd_music_alt_offset = 0;
int g_snd_timbre_cache_size = 0;
int g_snd_music_driver = 0;
unsigned char g_snd_timbres_loaded = 0;
unsigned char g_pad_5ee89[3] = { 0x65, 0x5f, 0x63 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
void *g_snd_timbre_bank = 0;
void *g_snd_seq_buf = 0;
int g_snd_seq_buf_seg = 0;
unsigned short g_snd_seq_buf_sel = 0;
unsigned char g_pad_5ee9a[2] = { 0x65, 0x64 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
void *g_snd_state_buf[8] = { 0 };
int g_snd_state_buf_seg[8] = { 0 };
unsigned short g_snd_state_buf_sel[8] = { 0 };
void *g_snd_timbre_cache = 0;
int g_snd_timbre_cache_seg = 0;
unsigned short g_snd_timbre_cache_sel = 0;
unsigned char g_pad_5eef6[2] = { 0, 0 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int g_snd_state_size = 0;
int g_snd_song_handle[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
unsigned char g_snd_song_loaded[8] = { 0 };
int g_snd_cur_handle = -1;
int g_snd_cur_group = -1;
int g_snd_cur_song = -1;
int g_snd_music_volume = 0x64;
int g_snd_music_tempo = 0x64;
unsigned char g_snd_music_enabled = 1;
/* ---- end of module data _DATA */
