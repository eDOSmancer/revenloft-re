#include "farproc.h"
/* Module: snd_sfx_init, snd_sfx_shutdown, snd_sfx_play, snd_sfx_stop, snd_sfx_read_block, snd_sfx_free_block, snd_sfx_set_enabled,
   snd_sfx_set_res_type, snd_sfx_is_playing, snd_sfx_queue, snd_sfx_queue_pan_stub, snd_sfx_flush_queue */
/* ---- from build/var/mod/parts/p37d20.c */
/* the sound library entry points and ail_lx_load are cdecl (ebx not preserved); that decides the register layout */
/* snd_sfx_init @ 00037d20: load the digital sound driver file and initialise the sound card; sets DAT_0005ee40 on success */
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
extern void *DAT_0005ee60; extern int DAT_0005ee64; extern char DAT_00061e68[];
void snd_sfx_init(char *name, int a, int b, int c, int d)
{
    int fd, r; void *buf;
    if (DAT_0005ee40 == 0) {
        DAT_0005ee60 = pf_dosmem_alloc(0x61e68, &DAT_0005ee64, &DAT_0005ee68);
        if (DAT_0005ee60 != 0) {
            fd = pf_file_open_read(name);
            if (fd == -1) {
                pf_dosmem_free(DAT_0005ee68);
                return;
            }
            buf = mem_alloc(pf_file_size(name));
            if (buf == 0) {
                pf_dosmem_free(DAT_0005ee68);
                return;
            }
            pf_file_read(buf, pf_file_size(name), fd);
            pf_file_close(fd);
            r = ail_lx_load(buf, 5, 0);
            if (r == 0) {
                pf_dosmem_free(DAT_0005ee68);
                mem_free(buf);
                return;
            }
            mem_free(buf);
            ail_startup();
            DAT_0005ee6c = ail_register_driver(r);
            if (DAT_0005ee6c == -1) {
                pf_dosmem_free(DAT_0005ee68);
                ail_shutdown(0);
                return;
            }
            if (ail_describe_driver(DAT_0005ee6c)[1] != 2) {
                ail_shutdown(0);
                pf_dosmem_free(DAT_0005ee68);
                return;
            }
            if (ail_detect_device(DAT_0005ee6c, a, b, c, d) == 0) {
                ail_shutdown(0);
                pf_dosmem_free(DAT_0005ee68);
                return;
            }
            ail_init_driver(DAT_0005ee6c, a, b, c, d);
            DAT_0005ee40 = 1;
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
extern int DAT_0005ee64, DAT_0005ee44;
void snd_sfx_play(int);
void snd_sfx_shutdown(void)
{
    if (DAT_0005ee40) {
        snd_sfx_stop();
        ail_release_driver_handle(DAT_0005ee6c);
        pf_dosmem_free(DAT_0005ee68);
        DAT_0005ee40 = 0;
    }
}

extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
extern int DAT_0005ee64, DAT_0005ee44;


void snd_sfx_play(int a)
{
    int *p; unsigned n; int *d;
    if (DAT_0005ee40 && DAT_0005ee70) {
        p = res_get(a, DAT_0005ee44);
        n = *p; d = p + 1;
        snd_sfx_stop();
        memcpy(DAT_0005ee60, d, n);
        ail_format_voc_file(DAT_0005ee6c, DAT_0005ee60, -1);
        ail_register_sound_buffer(DAT_0005ee6c, DAT_0005ee60, DAT_0005ee64, -1);
        ail_start_digital_playback(DAT_0005ee6c);
    }
}


/* Sound interface wrappers: snd_sfx_shutdown, snd_sfx_stop, snd_sfx_is_playing, snd_sfx_set_enabled, snd_music_set_tempo, snd_sfx_play (music start: the CODE.2 copy of CODE.1 FUN_0001c4e0, snd_sfx_stop expanded inline) */
#include "snd.h"
#include <string.h>
extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern int DAT_0005ee64, DAT_0005ee44;
void snd_sfx_play(int);
void snd_sfx_stop(void)
{
    if (DAT_0005ee40) {
        if (ail_digital_playback_status(DAT_0005ee6c) == 2) ail_stop_digital_playback(DAT_0005ee6c);
    }
}

/* ---- from build/var/mod/parts/p38020.c */
/* snd_sfx_read_block, snd_music_read_block: read a length-prefixed block from a file into a fresh buffer */
extern void *mem_alloc(int);
extern int DAT_0005ee40, DAT_0005ee78;
void *snd_sfx_read_block(int unused, int fd)
{
    int n; void *p;
    if (DAT_0005ee40) {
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
extern int DAT_0005ee40, DAT_0005ee78;
void snd_sfx_free_block(void *p) { if (DAT_0005ee40 && p) mem_free(p); }

/* ---- from build/var/mod/parts/p38098.c */
extern void snd_sfx_play(int a); /* module prototype */
/* Sound interface wrappers: snd_sfx_shutdown, snd_sfx_stop, snd_sfx_is_playing, snd_sfx_set_enabled, snd_music_set_tempo, snd_sfx_play (music start: the CODE.2 copy of CODE.1 FUN_0001c4e0, snd_sfx_stop expanded inline) */
#include "snd.h"
#include <string.h>
extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern int DAT_0005ee64, DAT_0005ee44;


void snd_sfx_set_enabled(unsigned char on)
{
    DAT_0005ee70 = on;
    if (DAT_0005ee40 && on == 0) {
        if (DAT_0005ee40) {
            if (ail_digital_playback_status(DAT_0005ee6c) == 2) ail_stop_digital_playback(DAT_0005ee6c);
        }
    }
}

/* ---- from build/var/mod/parts/p380dc.c */
/* snd_sfx_set_res_type @ 000380dc: setter */
extern int DAT_0005ee44;
void snd_sfx_set_res_type(int v) { DAT_0005ee44 = v; }

/* ---- from build/var/mod/parts/p380e8.c */
extern void snd_sfx_play(int a); /* module prototype */
/* Sound interface wrappers: snd_sfx_shutdown, snd_sfx_stop, snd_sfx_is_playing, snd_sfx_set_enabled, snd_music_set_tempo, snd_sfx_play (music start: the CODE.2 copy of CODE.1 FUN_0001c4e0, snd_sfx_stop expanded inline) */
#include "snd.h"
#include <string.h>
extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern int DAT_0005ee64, DAT_0005ee44;


int snd_sfx_is_playing(void)
{
    if (DAT_0005ee40) return ail_digital_playback_status(DAT_0005ee6c) == 2;
    return 0;
}

/* ---- from build/var/mod/parts/p38110.c */
/* snd_sfx_queue, snd_sfx_queue_pan_stub @ 00038110: queue sound id on channel ch unless a higher-priority one is pending; then the empty stub it falls into */
struct SND { int id, vol, prio; };
extern int DAT_0005ee40;
void snd_sfx_queue(int id, int vol, int ch, int prio)
{
    int ok;
    if (!DAT_0005ee40) return;
    ok = 1;
    if (((struct SND *)&DAT_0005ee48)[ch].id != -1 && ((struct SND *)&DAT_0005ee48)[ch].prio < prio) ok = 0;
    if (ok) {
        ((struct SND *)&DAT_0005ee48)[ch].id = id;
        ((struct SND *)&DAT_0005ee48)[ch].vol = vol;
        ((struct SND *)&DAT_0005ee48)[ch].prio = prio;
    }
}

extern int DAT_0005ee40;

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
extern int DAT_0005ee64, DAT_0005ee44;


void snd_sfx_flush_queue(void)
{
    if (DAT_0005ee40) {
        if (DAT_0005ee48 != -1 && DAT_0005ee54 != -1) {
            if (DAT_0005ee50 < DAT_0005ee5c) snd_sfx_play(DAT_0005ee48);
            else snd_sfx_play(DAT_0005ee54);
            DAT_0005ee54 = -1;
            DAT_0005ee48 = -1;
            return;
        }
        if (DAT_0005ee48 != -1) { snd_sfx_play(DAT_0005ee48); DAT_0005ee48 = -1; return; }
        if (DAT_0005ee54 != -1) { snd_sfx_play(DAT_0005ee54); DAT_0005ee54 = -1; }
    }
}

/* ---- module data _DATA 0005ee40-0005ee74 (docs/data/dataown.CODE2.csv: certain (ref; shared by m23f70 m37d20 m38210 m3e340 m43aa0)), generated by tools/data2c.py */
int DAT_0005ee40 = 0;
int DAT_0005ee44 = 0;
int DAT_0005ee48 = -1;
unsigned char DAT_0005ee4c[4] = { 0xff, 0xff, 0xff, 0xff };   /* no name in the sources */
int DAT_0005ee50 = -1;
int DAT_0005ee54 = -1;
unsigned char DAT_0005ee58[4] = { 0xff, 0xff, 0xff, 0xff };   /* no name in the sources */
int DAT_0005ee5c = -1;
void *DAT_0005ee60 = 0;
int DAT_0005ee64 = 0;
unsigned short DAT_0005ee68 = 0;
unsigned char DAT_0005ee6a[2] = { 0x68, 0x79 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int DAT_0005ee6c = 0;
unsigned char DAT_0005ee70 = 1;
/* ---- end of module data _DATA */
