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
/* snd_music_load_timbres @ 00038210: load the digital sample file SAMPLE.AD into memory (DAT_0005ee8c) and mark sound as loaded */
#include <string.h>
#include <stdio.h>
extern int pf_file_size(char *), pf_file_open_read(char *); extern void *mem_alloc(int);
extern void sys_fatal(char *), pf_file_close(int); extern int pf_file_read(void *, unsigned, int);
extern void *DAT_0005ee8c; extern unsigned char DAT_0005ee88;
void snd_music_load_timbres(void)
{
    char msg[256]; char name[32]; int size; int fh;
    strcpy(name, "SAMPLE.AD");
    size = pf_file_size(name);
    DAT_0005ee8c = mem_alloc(size);
    fh = pf_file_open_read(name);
    if (fh == -1) {
        sprintf(msg, "Timber file \"%s\" not found\n", name);
        sys_fatal(msg);
    }
    pf_file_read(DAT_0005ee8c, size, fh);
    pf_file_close(fh);
    DAT_0005ee88 = 1;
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
extern int DAT_0005ee78, DAT_0005ee94, DAT_0005ee40, DAT_0005ee84, DAT_0005eef8, DAT_0005eebc[], DAT_0005ee80, DAT_0005eef0;
extern unsigned short DAT_0005ee98, DAT_0005eedc[], DAT_0005eef4;
extern void *DAT_0005ee90, *DAT_0005ee9c[], *DAT_0005eeec;
extern char *DAT_0005f050, *B000770f0_a0;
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
    if (DAT_0005ee78) return;
    if ((DAT_0005ee90 = pf_dosmem_alloc(0xc800, &DAT_0005ee94, &DAT_0005ee98)) == 0) return;
    fd = pf_file_open_read(name);
    if (fd == -1) {
        pf_dosmem_free(DAT_0005ee98);
        return;
    }
    buf = mem_alloc(pf_file_size(name));
    if (!buf) {
        pf_dosmem_free(DAT_0005ee98);
        return;
    }
    pf_file_read(buf, pf_file_size(name), fd);
    pf_file_close(fd);
    h = ail_lx_load(buf, 5, 0);
    if (!h) {
        pf_dosmem_free(DAT_0005ee98);
        mem_free(buf);
        return;
    }
    mem_free(buf);
    if (!DAT_0005ee40) ail_startup();
    DAT_0005ee84 = ail_register_driver(h);
    if (DAT_0005ee84 == -1) {
        if (!DAT_0005ee40) ail_shutdown(0);
        pf_dosmem_free(DAT_0005ee98);
        return;
    }
    if (ail_describe_driver(DAT_0005ee84)->type != 3) {
        if (!DAT_0005ee40) ail_shutdown(0);
        pf_dosmem_free(DAT_0005ee98);
        return;
    }
    if (!ail_detect_device(DAT_0005ee84, a, b, c, d)) {
        if (!DAT_0005ee40) ail_shutdown(0);
        pf_dosmem_free(DAT_0005ee98);
        return;
    }
    ail_init_driver(DAT_0005ee84, a, b, c, d);
    DAT_0005eef8 = ail_state_table_size_decl(DAT_0005ee84);
    if (DAT_0005eef8)
        for (k = 0; k < 8; k++)
            if ((DAT_0005ee9c[k] = pf_dosmem_alloc(DAT_0005eef8, &DAT_0005eebc[k], &DAT_0005eedc[k])) == 0) {
                if (!DAT_0005ee40) ail_shutdown(0);
                for (j = 0; j < k; j++) pf_dosmem_free(DAT_0005eedc[j]);
                pf_dosmem_free(DAT_0005ee98);
                return;
            }
    DAT_0005ee80 = ail_timbre_cache_size_decl(DAT_0005ee84);
    if (DAT_0005ee80) {
        if ((DAT_0005eeec = pf_dosmem_alloc(DAT_0005ee80, &DAT_0005eef0, &DAT_0005eef4)) == 0) {
            if (!DAT_0005ee40) ail_shutdown(0);
            for (j = 0; j < 8; j++) pf_dosmem_free(DAT_0005eedc[i]);
            pf_dosmem_free(DAT_0005ee98);
            return;
        }
        ail_define_timbre_cache_decl(DAT_0005ee84, DAT_0005eeec, DAT_0005ee80);
    }
    B000770f0_a0 = DAT_0005f050;
    if (((struct SNDCFG *)B000770f0_a0)->mode && ((struct SNDCFG *)B000770f0_a0)->mode != 3) snd_music_load_timbres();
    DAT_0005ee78 = 1;
}

/* ---- from build/var/mod/parts/p385d4.c */
/* Sound interface wrappers: snd_sfx_shutdown, snd_sfx_stop, snd_sfx_is_playing, snd_sfx_set_enabled, snd_music_set_tempo, snd_sfx_play (music start: the CODE.2 copy of CODE.1 FUN_0001c4e0, snd_sfx_stop expanded inline) */
#include "snd.h"
#include <string.h>
extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern void *DAT_0005ee60; extern int DAT_0005ee64, DAT_0005ee44;
void snd_sfx_play(int);

void snd_music_shutdown(void)
{
    int k;
    if (DAT_0005ee78) {
        snd_music_stop();
        snd_music_release_all();
        ail_release_driver_handle(DAT_0005ee84);
        if (DAT_0005ee80) pf_dosmem_free(DAT_0005eef4);
        if (DAT_0005eef8) for (k = 0; k < 8; k++) pf_dosmem_free(DAT_0005eedc[k]);
        pf_dosmem_free(DAT_0005ee98);
        if (DAT_0005ee88) { mem_free(DAT_0005ee8c); DAT_0005ee88 = 0; }
        DAT_0005ee78 = 0;
    }
}

/* ---- from build/var/mod/parts/p38670.c */
/* snd_music_find_timbre @ 00038670: look up a (b, a) entry in the resource directory at DAT_0005ee8c */

char *snd_music_find_timbre(unsigned short a, unsigned short b)
{
    signed char *p;
    for (p = ((signed char *)DAT_0005ee8c); p[1] != -1; p += 6)
        if (p[1] == a && p[0] == b) return (char *)((signed char *)DAT_0005ee8c) + *(int *)(p + 2);
    return 0;
}

/* ---- from build/var/mod/parts/p386c4.c */
/* snd_music_read_block: read a length-prefixed block from a file into a fresh buffer (twin of snd_sfx_read_block) */
extern void *mem_alloc(int);
extern int DAT_0005ee78;
void *snd_music_read_block(int unused, int fd)
{
    int n; void *p;
    if (DAT_0005ee78) {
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
extern int DAT_0005ee78;
void snd_music_free_block(void *p) { if (DAT_0005ee78 && p) mem_free(p); }

/* ---- from build/var/mod/parts/p3873c.c */
/* snd_music_volume_scaled @ 0003873c: music volume for the driver (90% on driver type 3) */
extern int DAT_0005ef30;
int snd_music_volume_scaled(void)
{
    B000770f0_a0 = DAT_0005f050;
    if (*(short *)(DAT_0005f050 + 0x32) == 3) return (DAT_0005ef30 * 0x5a + 0x32) / 100;
    return DAT_0005ef30;
}

/* ---- from build/var/mod/parts/p3878c.c */
/* snd_music_load_song @ 0003878c: load sound effect k into the driver and register its sub-samples */
#include "snd.h"
void snd_music_load_song(int k)
{
    unsigned short hi, lo; int v, r;
    if (DAT_0005ee78 && DAT_0005ef1c[k] == 0) {
        DAT_0005eefc[k] = ail_register_sequence(DAT_0005ee84, DAT_0005ee90, k, DAT_0005ee9c[k], 0);
        if (DAT_0005eefc[k] != -1) {
            if (DAT_0005ee88) {
                while ((v = (unsigned short)ail_timbre_request(DAT_0005ee84, DAT_0005eefc[k])) != 0xffff) {
                    hi = v / 256;
                    lo = v % 256;
                    r = snd_music_find_timbre(hi, lo);
                    if (r == 0) return;
                    ail_install_timbre(DAT_0005ee84, hi, lo, r);
                }
            }
            DAT_0005ef1c[k] = 1;
        }
    }
}

/* ---- from build/var/mod/parts/p3885c.c */
/* snd_music_release_song @ 0003885c: release song k from the music driver */
#include "snd.h"
void snd_music_release_song(int k) { if (DAT_0005ee78) ail_release_sequence_handle(DAT_0005ee84, DAT_0005eefc[k]); }

/* ---- from build/var/mod/parts/p38884.c */
/* Sound interface wrappers: snd_sfx_shutdown, snd_sfx_stop, snd_sfx_is_playing, snd_sfx_set_enabled, snd_music_set_tempo, snd_sfx_play (music start: the CODE.2 copy of CODE.1 FUN_0001c4e0, snd_sfx_stop expanded inline) */
#include "snd.h"
#include <string.h>
extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern void *DAT_0005ee60; extern int DAT_0005ee64, DAT_0005ee44;
void snd_sfx_play(int);

void snd_music_release_all(void)
{
    int k;
    if (DAT_0005ee78) {
        for (k = 0; k < 8; k++) {
            if (DAT_0005ef1c[k]) {
                int st = ail_sequence_status(DAT_0005ee84, DAT_0005eefc[k]);
                if (st == 0 || st == 2) ail_release_sequence_handle(DAT_0005ee84, DAT_0005eefc[k]);
                DAT_0005ef1c[k] = 0;
            }
        }
    }
}

/* ---- from build/var/mod/parts/p388e4.c */
/* snd_music_set_res_type @ 000388e4: setter */
extern int DAT_0005ee74;
void snd_music_set_res_type(int v) { DAT_0005ee74 = v; }

/* ---- from build/var/mod/parts/p388f0.c */
/* snd_music_set_alt_offset @ 000388f0: setter */
extern int DAT_0005ee7c;
void snd_music_set_alt_offset(int v) { DAT_0005ee7c = v; }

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
extern int DAT_0005ee78, DAT_0005ef2c, DAT_0005ef24, DAT_0005ee84, DAT_0005ef34, DAT_0005ef30, DAT_0005eefc[];
extern unsigned char DAT_0005ef38;
void snd_music_start(int k)
{
    int vol;
    if (!DAT_0005ee78 || !DAT_0005ef38 || k == DAT_0005ef2c) return;
    snd_music_stop();
    snd_music_load_song(k);
    DAT_0005ef2c = k;
    DAT_0005ef24 = DAT_0005eefc[k];
    if (DAT_0005ef24 == -1 || k == -1) return;
    B000770f0_a0 = DAT_0005f050;
    if (*(short *)(DAT_0005f050 + 0x32) == 3) vol = (DAT_0005ef30 * 0x5a + 0x32) / 100;
    else vol = DAT_0005ef30;
    ail_set_sequence_volume(DAT_0005ee84, DAT_0005ef24, vol, 0);
    ail_set_sequence_tempo(DAT_0005ee84, DAT_0005ef24, DAT_0005ef34, 0);
    ail_start_sequence(DAT_0005ee84, DAT_0005ef24);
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
extern int DAT_0005ee78, DAT_0005ef2c, DAT_0005ef24, DAT_0005ee84, DAT_0005ef34, DAT_0005ef30, DAT_0005eefc[];
extern unsigned char DAT_0005ef38;
void snd_music_start_fade_in(int k, int t)
{
    int vol;
    if (!DAT_0005ee78 || !DAT_0005ef38 || k == DAT_0005ef2c) return;
    snd_music_stop();
    snd_music_load_song(k);
    DAT_0005ef2c = k;
    DAT_0005ef24 = DAT_0005eefc[k];
    if (DAT_0005ef24 == -1 || k == -1) return;
    ail_set_sequence_tempo(DAT_0005ee84, DAT_0005ef24, DAT_0005ef34, 0);
    ail_start_sequence(DAT_0005ee84, DAT_0005ef24);
    ail_set_sequence_volume(DAT_0005ee84, DAT_0005ef24, 0, 0);
    B000770f0_a0 = DAT_0005f050;
    if (*(short *)(DAT_0005f050 + 0x32) == 3) vol = (DAT_0005ef30 * 0x5a + 0x32) / 100;
    else vol = DAT_0005ef30;
    ail_set_sequence_volume(DAT_0005ee84, DAT_0005ef24, vol, t);
}

/* ---- from build/var/mod/parts/p38ae0.c */
/* snd_music_switch @ 00038ae0: switch to song k: unloaded songs fade in through snd_music_start_fade_in; loaded ones start at the music volume, or from silence fading in over t */
#include "snd.h"
extern void ail_resume_sequence(int, int);
#pragma aux ail_resume_sequence modify [eax ebx ecx edx];
extern int DAT_0005ef30;
void snd_music_switch(int k, int t)
{
    int vol;
    if (!DAT_0005ee78 || !DAT_0005ef38 || k == DAT_0005ef2c) return;
    snd_music_stop();
    DAT_0005ef2c = k;
    DAT_0005ef24 = DAT_0005eefc[k];
    if (DAT_0005ef24 == -1 || k == -1) return;
    if (!DAT_0005ef1c[k]) {
        snd_music_start_fade_in(k, t);
        return;
    }
    B000770f0_a0 = DAT_0005f050;
    if (*(short *)(DAT_0005f050 + 0x32) == 3) vol = (DAT_0005ef30 * 0x5a + 0x32) / 100;
    else vol = DAT_0005ef30;
    ail_set_sequence_volume(DAT_0005ee84, DAT_0005ef24, vol, 0);
    ail_resume_sequence(DAT_0005ee84, DAT_0005ef24);
    if (t) {
        ail_set_sequence_volume(DAT_0005ee84, DAT_0005ef24, 0, 0);
        B000770f0_a0 = DAT_0005f050;
        if (*(short *)(DAT_0005f050 + 0x32) == 3) vol = (DAT_0005ef30 * 0x5a + 0x32) / 100;
        else vol = DAT_0005ef30;
        ail_set_sequence_volume(DAT_0005ee84, DAT_0005ef24, vol, t);
        return;
    }
    ail_set_sequence_tempo(DAT_0005ee84, DAT_0005ef24, DAT_0005ef34, 0);
}

/* ---- from build/var/mod/parts/p38c54.c */
/* snd_music_play, snd_music_play_fade @ 00038c54: switch the music/ambient sequence (module compiled without -ot) */
#include "snd.h"
void snd_music_play(int a, int b)
{
    int *p;
    if (DAT_0005ee78 && DAT_0005ef38) {
        snd_music_stop();
        snd_music_release_all();
        if (DAT_0005ef28 != a) {
            if (*(short *)(DAT_0005f050 + 0x32) == 3 || *(short *)(DAT_0005f050 + 0x32) == 4) p = res_get(a + DAT_0005ee7c, DAT_0005ee74);
            else p = res_get(a, DAT_0005ee74);
            memmove(DAT_0005ee90, p + 1, *p);
            DAT_0005ef28 = a;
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
extern int DAT_0005ee78, DAT_0005ef2c, DAT_0005ef24, DAT_0005ee84, DAT_0005ef34, DAT_0005ef30, DAT_0005eefc[];
void snd_music_stop(void)
{
    int st;
    if (!DAT_0005ee78 || DAT_0005ef2c == -1) return;
    st = ail_sequence_status(DAT_0005ee84, DAT_0005ef24);
    if (st != 0 && st != 2) ail_stop_sequence(DAT_0005ee84, DAT_0005ef24);
    snd_music_load_song(0);
    DAT_0005ef2c = 0;
    DAT_0005ef24 = DAT_0005eefc[0];
    if (DAT_0005ef24 != -1) {
        ail_set_sequence_volume(DAT_0005ee84, DAT_0005ef24, 0, 0);
        ail_set_sequence_tempo(DAT_0005ee84, DAT_0005ef24, DAT_0005ef34, 0);
        ail_start_sequence(DAT_0005ee84, DAT_0005ef24);
        while (ail_sequence_status(DAT_0005ee84, DAT_0005ef24) != 2) ;
    }
    DAT_0005ef2c = -1;
    DAT_0005ef24 = -1;
}

/* ---- from build/var/mod/parts/p38dcc.c */
/* Sound interface wrappers: snd_sfx_shutdown, snd_sfx_stop, snd_sfx_is_playing, snd_sfx_set_enabled, snd_music_set_tempo, snd_sfx_play (music start: the CODE.2 copy of CODE.1 FUN_0001c4e0, snd_sfx_stop expanded inline) */
#include "snd.h"
#include <string.h>
extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern void *DAT_0005ee60; extern int DAT_0005ee64, DAT_0005ee44;
void snd_sfx_play(int);

void snd_music_fade_out(int a)
{
    if (DAT_0005ee78 && DAT_0005ef2c != -1) {
        int st = ail_sequence_status(DAT_0005ee84, DAT_0005ef24);
        if (st == 0 || st == 2) { DAT_0005ef24 = -1; DAT_0005ef2c = -1; }
        else ail_set_sequence_volume(DAT_0005ee84, DAT_0005ef24, 0, a);
    }
}

/* ---- from build/var/mod/parts/p38e30.c */
extern void snd_music_start_fade_in(int k, int t); /* module prototype */
extern void snd_music_stop(void); /* module prototype */
/* snd_music_fade_to_song @ 00038e30: stop the current song and fade in song k over t */
extern int DAT_0005ee78; extern unsigned char DAT_0005ef38; 
void snd_music_fade_to_song(int k, int t)
{
    if (DAT_0005ee78 && DAT_0005ef38) {
        snd_music_stop();
        snd_music_start_fade_in(k, t);
    }
}

/* ---- from build/var/mod/parts/p38e58.c */
void snd_music_play_fade(int a, int b, int c)
{
    int *p;
    if (DAT_0005ee78 && DAT_0005ef38) {
        snd_music_stop();
        snd_music_release_all();
        if (DAT_0005ef28 != a) {
            if (*(short *)(DAT_0005f050 + 0x32) == 3 || *(short *)(DAT_0005f050 + 0x32) == 4) p = res_get(a + DAT_0005ee7c, DAT_0005ee74);
            else p = res_get(a, DAT_0005ee74);
            memmove(DAT_0005ee90, p + 1, *p);
            DAT_0005ef28 = a;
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
extern void *DAT_0005ee60; extern int DAT_0005ee64, DAT_0005ee44;
void snd_sfx_play(int);

void snd_music_wait_fade(void)
{
    if (DAT_0005ee78 && DAT_0005ef2c != -1) {
        int st = ail_sequence_status(DAT_0005ee84, DAT_0005ef24);
        if (st == 0 || st == 2) { DAT_0005ef2c = -1; DAT_0005ef24 = -1; return; }
        while (ail_sequence_volume(DAT_0005ee84, DAT_0005ef24)) ;
        snd_music_stop();
    }
}

/* ---- from build/var/mod/parts/p38f58.c */
/* snd_music_set_volume @ 00038f58: set the music volume v; tell the driver when music is playing (scaled to 90% on driver type 3) */
#include "snd.h"
extern int DAT_0005ef30, DAT_0005ee78, DAT_0005ef2c, DAT_0005ef24, DAT_0005ee84;
void snd_music_set_volume(int v)
{
    int vol;
    if (DAT_0005ef30 == v) return;
    DAT_0005ef30 = v;
    if (DAT_0005ee78 && DAT_0005ef2c != -1 && ail_sequence_volume(DAT_0005ee84, DAT_0005ef24) == 0x64) {
        B000770f0_a0 = DAT_0005f050;
        if (*(short *)(DAT_0005f050 + 0x32) == 3) vol = (DAT_0005ef30 * 0x5a + 0x32) / 100;
        else vol = DAT_0005ef30;
        ail_set_sequence_volume(DAT_0005ee84, DAT_0005ef24, vol, 0);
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
extern void *DAT_0005ee60; extern int DAT_0005ee64, DAT_0005ee44;
void snd_sfx_play(int);

void snd_music_set_tempo(int v)
{
    if (v != DAT_0005ef34) {
        DAT_0005ef34 = v;
        if (DAT_0005ee78 && DAT_0005ef2c != -1) ail_set_sequence_tempo(DAT_0005ee84, DAT_0005ef24, v, 0);
    }
}

/* ---- from build/var/mod/parts/p39048.c */
/* snd_music_get_song @ 00039048: getter */
extern int DAT_0005ef2c;
int snd_music_get_song(void) { return DAT_0005ef2c; }

/* ---- from build/var/mod/parts/p39050.c */
/* snd_music_get_group @ 00039050: getter */
extern int DAT_0005ef28;
int snd_music_get_group(void) { return DAT_0005ef28; }

/* ---- from build/var/mod/parts/p39058.c */
/* snd_music_is_active @ 00039058: 1 while the current song is playing or paused */
#include "snd.h"
int snd_music_is_active(void)
{
    int r = 0;
    if (DAT_0005ee78 && DAT_0005ef2c != -1) {
        r = ail_sequence_status(DAT_0005ee84, DAT_0005ef24);
        if (r == 0 || r == 2) r = 1;
    }
    return r;
}

/* ---- from build/var/mod/parts/p39098.c */
/* snd_music_get_tempo @ 00039098: getter */
extern int DAT_0005ef34;
int snd_music_get_tempo(void) { return DAT_0005ef34; }

/* ---- from build/var/mod/parts/p390a0.c */
/* snd_music_get_volume @ 000390a0: getter */
extern int DAT_0005ef30;
int snd_music_get_volume(void) { return DAT_0005ef30; }

/* ---- from build/var/mod/parts/p390a8.c */
extern void snd_music_stop(void); /* module prototype */
/* snd_music_set_enabled @ 000390a8: set the music flag; stop the music when it is switched off while playing */
extern unsigned char DAT_0005ef38; extern int DAT_0005ee78; 
void snd_music_set_enabled(int on) { DAT_0005ef38 = on; if (DAT_0005ee78 && !(unsigned char)on) snd_music_stop(); }

/* ---- module data _DATA 0005ee74-0005ef3c (docs/data/dataown.CODE2.csv: certain (ref; some shared)), generated by tools/data2c.py */
int DAT_0005ee74 = 0;
int DAT_0005ee78 = 0;
int DAT_0005ee7c = 0;
int DAT_0005ee80 = 0;
int DAT_0005ee84 = 0;
unsigned char DAT_0005ee88 = 0;
unsigned char DAT_0005ee89[3] = { 0x65, 0x5f, 0x63 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
void *DAT_0005ee8c = 0;
void *DAT_0005ee90 = 0;
int DAT_0005ee94 = 0;
unsigned short DAT_0005ee98 = 0;
unsigned char DAT_0005ee9a[2] = { 0x65, 0x64 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
void *DAT_0005ee9c[8] = { 0 };
int DAT_0005eebc[8] = { 0 };
unsigned short DAT_0005eedc[8] = { 0 };
void *DAT_0005eeec = 0;
int DAT_0005eef0 = 0;
unsigned short DAT_0005eef4 = 0;
unsigned char DAT_0005eef6[2] = { 0, 0 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int DAT_0005eef8 = 0;
int DAT_0005eefc[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
unsigned char DAT_0005ef1c[8] = { 0 };
int DAT_0005ef24 = -1;
int DAT_0005ef28 = -1;
int DAT_0005ef2c = -1;
int DAT_0005ef30 = 0x64;
int DAT_0005ef34 = 0x64;
unsigned char DAT_0005ef38 = 1;
/* ---- end of module data _DATA */
