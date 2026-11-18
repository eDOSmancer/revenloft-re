#include "farproc.h"
/* Module: snd_sfx_init, snd_sfx_shutdown, snd_sfx_play, snd_sfx_stop, snd_sfx_read_block, snd_sfx_free_block, snd_sfx_set_enabled,
   snd_sfx_set_res_type, snd_sfx_is_playing, snd_sfx_queue, snd_sfx_queue_pan_stub, snd_sfx_flush_queue */
/* ---- from build/var/mod/parts/p37d20.c */
/* the sound library entry points and ail_lx_load are cdecl (ebx not preserved); that decides the register layout */
/* snd_sfx_init @ 00037d20: load the digital sound driver file and initialise the sound card; sets g_snd_sfx_ready on success */
#include "snd.h"
extern int pf_dosmem_alloc(void *, void *, void *), pf_file_open_read(char *), pf_file_size(char *), ail_lx_load(void *, int, int), ail_register_driver(int), ail_detect_device(int, int, int, int, int); extern void *mem_alloc(int);
extern int pf_file_read(void *, unsigned, int); extern void pf_file_close(int), ail_startup(void), ail_shutdown(int), ail_init_driver(int, int, int, int, int); extern int *ail_describe_driver(int);
#pragma aux ail_lx_load modify [eax ebx ecx edx];
#pragma aux ail_startup modify [eax ebx ecx edx];
#pragma aux ail_register_driver modify [eax ebx ecx edx];
#pragma aux ail_describe_driver modify [eax ebx ecx edx];
#pragma aux ail_detect_device modify [eax ebx ecx edx];
#pragma aux ail_init_driver modify [eax ebx ecx edx];
#pragma aux ail_shutdown modify [eax ebx ecx edx];
extern void *g_snd_sfx_buf; extern int g_snd_sfx_buf_seg; extern char g_snd_sfx_buf_size_decl[];
void snd_sfx_init(char *name, int a, int b, int c, int d)
{
    int fd, r; void *buf;
    if (g_snd_sfx_ready == 0) {
        g_snd_sfx_buf = pf_dosmem_alloc(0x61e68, &g_snd_sfx_buf_seg, &g_snd_sfx_buf_sel);
        if (g_snd_sfx_buf != 0) {
            fd = pf_file_open_read(name);
            if (fd == -1) {
                pf_dosmem_free(g_snd_sfx_buf_sel);
                return;
            }
            buf = mem_alloc(pf_file_size(name));
            if (buf == 0) {
                pf_dosmem_free(g_snd_sfx_buf_sel);
                return;
            }
            pf_file_read(buf, pf_file_size(name), fd);
            pf_file_close(fd);
            r = ail_lx_load(buf, 5, 0);
            if (r == 0) {
                pf_dosmem_free(g_snd_sfx_buf_sel);
                mem_free(buf);
                return;
            }
            mem_free(buf);
            ail_startup();
            g_snd_sfx_driver = ail_register_driver(r);
            if (g_snd_sfx_driver == -1) {
                pf_dosmem_free(g_snd_sfx_buf_sel);
                ail_shutdown(0);
                return;
            }
            if (ail_describe_driver(g_snd_sfx_driver)[1] != 2) {
                ail_shutdown(0);
                pf_dosmem_free(g_snd_sfx_buf_sel);
                return;
            }
            if (ail_detect_device(g_snd_sfx_driver, a, b, c, d) == 0) {
                ail_shutdown(0);
                pf_dosmem_free(g_snd_sfx_buf_sel);
                return;
            }
            ail_init_driver(g_snd_sfx_driver, a, b, c, d);
            g_snd_sfx_ready = 1;
        }
    }
}

/* ---- from build/var/mod/parts/p37ecc.c */
/* Sound interface wrappers: snd_sfx_shutdown, snd_sfx_stop, snd_sfx_is_playing, snd_sfx_set_enabled, snd_music_set_tempo, snd_sfx_play (music start: the CODE.2 copy of CODE.1 FUN_0001c4e0, snd_sfx_stop expanded inline) */
#include "snd.h"
#include <string.h>
extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;
void snd_sfx_play(int);
void snd_sfx_shutdown(void)
{
    if (g_snd_sfx_ready) {
        snd_sfx_stop();
        ail_release_driver_handle(g_snd_sfx_driver);
        pf_dosmem_free(g_snd_sfx_buf_sel);
        g_snd_sfx_ready = 0;
    }
}

extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;


void snd_sfx_play(int a)
{
    int *p; unsigned n; int *d;
    if (g_snd_sfx_ready && g_snd_sfx_enabled) {
        p = res_get(a, g_snd_sfx_res_type);
        n = *p; d = p + 1;
        snd_sfx_stop();
        memcpy(g_snd_sfx_buf, d, n);
        ail_format_voc_file(g_snd_sfx_driver, g_snd_sfx_buf, -1);
        ail_register_sound_buffer(g_snd_sfx_driver, g_snd_sfx_buf, g_snd_sfx_buf_seg, -1);
        ail_start_digital_playback(g_snd_sfx_driver);
    }
}


/* Sound interface wrappers: snd_sfx_shutdown, snd_sfx_stop, snd_sfx_is_playing, snd_sfx_set_enabled, snd_music_set_tempo, snd_sfx_play (music start: the CODE.2 copy of CODE.1 FUN_0001c4e0, snd_sfx_stop expanded inline) */
#include "snd.h"
#include <string.h>
extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;
void snd_sfx_play(int);
void snd_sfx_stop(void)
{
    if (g_snd_sfx_ready) {
        if (ail_digital_playback_status(g_snd_sfx_driver) == 2) ail_stop_digital_playback(g_snd_sfx_driver);
    }
}

/* ---- from build/var/mod/parts/p38020.c */
/* snd_sfx_read_block, snd_music_read_block: read a length-prefixed block from a file into a fresh buffer */
extern void *mem_alloc(int);
extern int g_snd_sfx_ready, g_snd_music_ready;
void *snd_sfx_read_block(int unused, int fd)
{
    int n; void *p;
    if (g_snd_sfx_ready) {
        pf_file_read(&n, 4, fd);
        p = mem_alloc(n + 4);
        *(int *)p = n;
        pf_file_read((char *)p + 4, n, fd);
        return p;
    }
    return 0;
}

/* ---- from build/var/mod/parts/p38078.c */
/* snd_sfx_free_block, snd_music_free_block */
extern void mem_free(void *);
extern int g_snd_sfx_ready, g_snd_music_ready;
void snd_sfx_free_block(void *p) { if (g_snd_sfx_ready && p) mem_free(p); }

/* ---- from build/var/mod/parts/p38098.c */
extern void snd_sfx_play(int a); /* module prototype */
/* Sound interface wrappers: snd_sfx_shutdown, snd_sfx_stop, snd_sfx_is_playing, snd_sfx_set_enabled, snd_music_set_tempo, snd_sfx_play (music start: the CODE.2 copy of CODE.1 FUN_0001c4e0, snd_sfx_stop expanded inline) */
#include "snd.h"
#include <string.h>
extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;


void snd_sfx_set_enabled(unsigned char on)
{
    g_snd_sfx_enabled = on;
    if (g_snd_sfx_ready && on == 0) {
        if (g_snd_sfx_ready) {
            if (ail_digital_playback_status(g_snd_sfx_driver) == 2) ail_stop_digital_playback(g_snd_sfx_driver);
        }
    }
}

/* ---- from build/var/mod/parts/p380dc.c */
/* snd_sfx_set_res_type @ 000380dc: setter */
extern int g_snd_sfx_res_type;
void snd_sfx_set_res_type(int v) { g_snd_sfx_res_type = v; }

/* ---- from build/var/mod/parts/p380e8.c */
extern void snd_sfx_play(int a); /* module prototype */
/* Sound interface wrappers: snd_sfx_shutdown, snd_sfx_stop, snd_sfx_is_playing, snd_sfx_set_enabled, snd_music_set_tempo, snd_sfx_play (music start: the CODE.2 copy of CODE.1 FUN_0001c4e0, snd_sfx_stop expanded inline) */
#include "snd.h"
#include <string.h>
extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;


int snd_sfx_is_playing(void)
{
    if (g_snd_sfx_ready) return ail_digital_playback_status(g_snd_sfx_driver) == 2;
    return 0;
}

/* ---- from build/var/mod/parts/p38110.c */
/* snd_sfx_queue, snd_sfx_queue_pan_stub @ 00038110: queue sound id on channel ch unless a higher-priority one is pending; then the empty stub it falls into */
struct SND { int id, vol, prio; };
extern int g_snd_sfx_ready;
void snd_sfx_queue(int id, int vol, int ch, int prio)
{
    int ok;
    if (!g_snd_sfx_ready) return;
    ok = 1;
    if (((struct SND *)&g_snd_sfx_q0_id)[ch].id != -1 && ((struct SND *)&g_snd_sfx_q0_id)[ch].prio < prio) ok = 0;
    if (ok) {
        ((struct SND *)&g_snd_sfx_q0_id)[ch].id = id;
        ((struct SND *)&g_snd_sfx_q0_id)[ch].vol = vol;
        ((struct SND *)&g_snd_sfx_q0_id)[ch].prio = prio;
    }
}

extern int g_snd_sfx_ready;

void snd_sfx_queue_pan_stub(int a, int b, unsigned char c) {}

/* ---- from build/var/mod/parts/p38168.c */
extern void snd_sfx_play(int a); /* module prototype */
/* Sound interface wrappers: snd_sfx_shutdown, snd_sfx_stop, snd_sfx_is_playing, snd_sfx_set_enabled, snd_music_set_tempo, snd_sfx_play (music start: the CODE.2 copy of CODE.1 FUN_0001c4e0, snd_sfx_stop expanded inline) */
#include "snd.h"
#include <string.h>
extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;


void snd_sfx_flush_queue(void)
{
    if (g_snd_sfx_ready) {
        if (g_snd_sfx_q0_id != -1 && g_snd_sfx_q1_id != -1) {
            if (g_snd_sfx_q0_prio < g_snd_sfx_q1_prio) snd_sfx_play(g_snd_sfx_q0_id);
            else snd_sfx_play(g_snd_sfx_q1_id);
            g_snd_sfx_q1_id = -1;
            g_snd_sfx_q0_id = -1;
            return;
        }
        if (g_snd_sfx_q0_id != -1) { snd_sfx_play(g_snd_sfx_q0_id); g_snd_sfx_q0_id = -1; return; }
        if (g_snd_sfx_q1_id != -1) { snd_sfx_play(g_snd_sfx_q1_id); g_snd_sfx_q1_id = -1; }
    }
}

/* ---- module data _DATA 0005ee40-0005ee74 (docs/data/dataown.CODE2.csv: certain (ref; shared by m23f70 m37d20 m38210 m3e340 m43aa0)), generated by tools/data2c.py */
int g_snd_sfx_ready = 0;
int g_snd_sfx_res_type = 0;
int g_snd_sfx_q0_id = -1;
unsigned char g_snd_sfx_q0_vol[4] = { 0xff, 0xff, 0xff, 0xff };   /* no name in the sources */
int g_snd_sfx_q0_prio = -1;
int g_snd_sfx_q1_id = -1;
unsigned char g_snd_sfx_q1_vol[4] = { 0xff, 0xff, 0xff, 0xff };   /* no name in the sources */
int g_snd_sfx_q1_prio = -1;
void *g_snd_sfx_buf = 0;
int g_snd_sfx_buf_seg = 0;
unsigned short g_snd_sfx_buf_sel = 0;
unsigned char g_pad_5ee6a[2] = { 0x68, 0x79 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int g_snd_sfx_driver = 0;
unsigned char g_snd_sfx_enabled = 1;
/* ---- end of module data _DATA */
