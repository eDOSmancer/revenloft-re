/* BSS: the uninitialised data of this module (tools/bssfit.py, docs/BSS.md). wcc386 emits these objects by size class and, in a class, last declared first; every name lies in one chain of its symbol table, so the declarations run from the highest address down. STANDIN: the names (fitted to the hash) and the F... filler objects (bytes no code names). */
int B00038a1c_eu[3];   /* no code references it */
struct SNDCFG *B00038a18_eu;
/* BSS end */
/* Module: snd_music_load_timbres, snd_music_init, snd_music_shutdown, snd_music_find_timbre, snd_music_read_block, snd_music_free_block, snd_music_volume_scaled,
   snd_music_load_song, snd_music_release_song, snd_music_release_all, snd_music_set_res_type, snd_music_set_alt_offset, snd_music_start, snd_music_start_fade_in,
   snd_music_switch, snd_music_play, snd_music_stop, snd_music_fade_out, snd_music_fade_to_song, snd_music_play_fade, snd_music_wait_fade,
   snd_music_set_volume, snd_music_set_tempo, snd_music_get_song, snd_music_get_group, snd_music_is_active, snd_music_get_tempo, snd_music_get_volume,
   snd_music_set_enabled */
/* ---- from build/var/mod/parts/p1b060.c */
/* snd_music_load_timbres @ 0001b060: load the digital sample file SAMPLE.AD into memory (DAT_00032b98) and mark sound as loaded (CODE.1 copy of CODE.2 FUN_00038210) */
#include <string.h>
#include <stdio.h>
extern int pf_file_size(char *), pf_file_open_read(char *); extern void *mem_alloc(int);
extern void sys_fatal(char *), pf_file_read(void *, int, int), pf_file_close(int);
extern void *DAT_00032b98; extern unsigned char DAT_00032b94;
void snd_music_load_timbres(void)
{
    char msg[256]; char name[32]; int size; int fh;
    strcpy(name, "SAMPLE.AD");
    size = pf_file_size(name);
    DAT_00032b98 = mem_alloc(size);
    fh = pf_file_open_read(name);
    if (fh == -1) {
        sprintf(msg, "Timber file \"%s\" not found\n", name);
        sys_fatal(msg);
    }
    pf_file_read(DAT_00032b98, size, fh);
    pf_file_close(fh);
    DAT_00032b94 = 1;
}

/* ---- from build/var/mod/parts/p1b0f8.c */
extern void snd_music_load_timbres(void); /* module prototype */
#define pf_file_read ((int (*)(void *, int, int))pf_file_read)
/* snd_music_init @ 0001b0f8: load the digital sound driver and allocate its buffers (twin of CODE.2 FUN_000382bc). Round 24: first difference was buf/h in edi/ebx (original esi/edi); cause: ail_startup (the AIL start-up entry, CODE.2 FUN_00046254) is cdecl too and clobbers ebx, so h cannot take ebx; with the twin's statement order and its never-assigned index i the function matches. */
struct DRVINFO { int a, type; };
struct SNDCFG { char pad[0x32]; short mode; };
extern void *pf_dosmem_alloc(int, int *, unsigned short *), *mem_alloc(int), *lx_load(void *, int, int);
extern int pf_file_open_read(char *), pf_file_size(char *), ail_register_driver(void *), ail_detect_device(int, int, int, int, int), ail_state_table_size(int), ail_default_timbre_cache_size(int);
extern struct DRVINFO *ail_describe_driver(int);
extern void pf_dosmem_free(int), pf_file_close(int), mem_free(void *), ail_startup(void), ail_shutdown(int), ail_init_driver(int, int, int, int, int), ail_define_timbre_cache(int, void *, int);
#pragma aux lx_load modify [eax ebx ecx edx];
#pragma aux ail_startup modify [eax ebx ecx edx];
#pragma aux ail_register_driver modify [eax ebx ecx edx];
#pragma aux ail_shutdown modify [eax ebx ecx edx];
#pragma aux ail_describe_driver modify [eax ebx ecx edx];
#pragma aux ail_detect_device modify [eax ebx ecx edx];
#pragma aux ail_init_driver modify [eax ebx ecx edx];
#pragma aux ail_state_table_size modify [eax ebx ecx edx];
#pragma aux ail_default_timbre_cache_size modify [eax ebx ecx edx];
#pragma aux ail_define_timbre_cache modify [eax ebx ecx edx];
extern int DAT_00032b84, DAT_00032ba0, DAT_00032b90, DAT_00032f48, DAT_00032c04, DAT_00032bc8[], DAT_00032b8c, DAT_00032bfc;
extern unsigned short DAT_00032ba4, DAT_00032be8[], DAT_00032c00;
extern void *DAT_00032b9c, *DAT_00032ba8[], *DAT_00032bf8;
extern struct SNDCFG *DAT_00032aa0, *B00038a18_eu;
void snd_music_init(char *name, int a, int b, int c, int d)
{
    int fd; int k; int j; int i; void *buf; void *h;
    if (DAT_00032b84) return;
    if ((DAT_00032b9c = pf_dosmem_alloc(0xc800, &DAT_00032ba0, &DAT_00032ba4)) == 0) return;
    fd = pf_file_open_read(name);
    if (fd == -1) {
        pf_dosmem_free(DAT_00032ba4);
        return;
    }
    buf = mem_alloc(pf_file_size(name));
    if (!buf) {
        pf_dosmem_free(DAT_00032ba4);
        return;
    }
    pf_file_read(buf, pf_file_size(name), fd);
    pf_file_close(fd);
    h = lx_load(buf, 5, 0);
    if (!h) {
        pf_dosmem_free(DAT_00032ba4);
        mem_free(buf);
        return;
    }
    mem_free(buf);
    if (!DAT_00032f48) ail_startup();
    DAT_00032b90 = ail_register_driver(h);
    if (DAT_00032b90 == -1) {
        if (!DAT_00032f48) ail_shutdown(0);
        pf_dosmem_free(DAT_00032ba4);
        return;
    }
    if (ail_describe_driver(DAT_00032b90)->type != 3) {
        if (!DAT_00032f48) ail_shutdown(0);
        pf_dosmem_free(DAT_00032ba4);
        return;
    }
    if (!ail_detect_device(DAT_00032b90, a, b, c, d)) {
        if (!DAT_00032f48) ail_shutdown(0);
        pf_dosmem_free(DAT_00032ba4);
        return;
    }
    ail_init_driver(DAT_00032b90, a, b, c, d);
    DAT_00032c04 = ail_state_table_size(DAT_00032b90);
    if (DAT_00032c04)
        for (k = 0; k < 8; k++)
            if ((DAT_00032ba8[k] = pf_dosmem_alloc(DAT_00032c04, &DAT_00032bc8[k], &DAT_00032be8[k])) == 0) {
                if (!DAT_00032f48) ail_shutdown(0);
                for (j = 0; j < k; j++) pf_dosmem_free(DAT_00032be8[j]);
                pf_dosmem_free(DAT_00032ba4);
                return;
            }
    DAT_00032b8c = ail_default_timbre_cache_size(DAT_00032b90);
    if (DAT_00032b8c) {
        if ((DAT_00032bf8 = pf_dosmem_alloc(DAT_00032b8c, &DAT_00032bfc, &DAT_00032c00)) == 0) {
            if (!DAT_00032f48) ail_shutdown(0);
            for (j = 0; j < 8; j++) pf_dosmem_free(DAT_00032be8[i]);
            pf_dosmem_free(DAT_00032ba4);
            return;
        }
        ail_define_timbre_cache(DAT_00032b90, DAT_00032bf8, DAT_00032b8c);
    }
    B00038a18_eu = DAT_00032aa0;
    if (DAT_00032aa0->mode && DAT_00032aa0->mode != 3) snd_music_load_timbres();
    DAT_00032b84 = 1;
}

#undef pf_file_read
/* ---- from build/var/mod/parts/p1b430.c */
extern void snd_music_release_all(void); /* module prototype */
extern void snd_music_stop(void); /* module prototype */
/* snd_music_shutdown */
extern void ail_release_driver_handle(int), pf_dosmem_free(int), mem_free(void *);
#pragma aux ail_release_driver_handle modify [eax ebx ecx edx];
extern int DAT_00032b84, DAT_00032b90, DAT_00032b8c, DAT_00032c04; extern unsigned short DAT_00032c00, DAT_00032be8[], DAT_00032ba4; extern unsigned char DAT_00032b94; extern void *DAT_00032b98;
void snd_music_shutdown(void) { int k; if (DAT_00032b84) { snd_music_stop(); snd_music_release_all(); ail_release_driver_handle(DAT_00032b90); if (DAT_00032b8c) pf_dosmem_free(DAT_00032c00); if (DAT_00032c04) for (k = 0; k < 8; k++) pf_dosmem_free(DAT_00032be8[k]); pf_dosmem_free(DAT_00032ba4); if (DAT_00032b94) { mem_free(DAT_00032b98); DAT_00032b94 = 0; } DAT_00032b84 = 0; } }

/* ---- from build/var/mod/parts/p1b4d4.c */
#define DAT_00032b98 (*(signed char **)&DAT_00032b98)
/* snd_music_find_timbre @ 0001b4d4: find entry (a, b) in the sound bank directory and return its data pointer (module compiled with -os) */

char *snd_music_find_timbre(unsigned short a, unsigned short b) { int k; signed char *e, *t = DAT_00032b98; for (k = 0; (e = t + k * 6)[1] != -1; k++) if (e[1] == a && e[0] == b) return *(int *)(e + 2) + (char *)DAT_00032b98; return 0; }

#undef DAT_00032b98
/* ---- from build/var/mod/parts/p1b51c.c */
#define pf_file_read ((int (*)(void *, int, int))pf_file_read)
/* snd_music_read_block */
 extern int *mem_alloc(int); extern int DAT_00032b84;
int *snd_music_read_block(int a, int f) { volatile int n; int *p; if (DAT_00032b84) { pf_file_read((void *)&n, 4, f); p = mem_alloc(n + 4); *p = n; pf_file_read(p + 1, n, f); return p; } return 0; }

#undef pf_file_read
/* ---- from build/var/mod/parts/p1b574.c */
#define mem_free ((void (*)(int))mem_free)
/* snd_music_free_block */
 extern int DAT_00032b84;
void snd_music_free_block(int p) { if (DAT_00032b84 && p) mem_free(p); }

#undef mem_free
/* ---- from build/var/mod/parts/p1b598.c */
#define DAT_00032aa0 (*(char **)&DAT_00032aa0)
#define B00038a18_eu (*(char **)&B00038a18_eu)
/* snd_music_volume_scaled @ 0001b598: current music volume, scaled to 90% in the quiet mode (module compiled for a 486/Pentium target, -5s) */
extern int DAT_00032c3c; 
int snd_music_volume_scaled(void) { int vol; B00038a18_eu = DAT_00032aa0; if (*(short *)(DAT_00032aa0 + 0x32) == 3) vol = (DAT_00032c3c * 0x5a + 0x32) / 100; else vol = DAT_00032c3c; return vol; }

#undef DAT_00032aa0
#undef B00038a18_eu
/* ---- from build/var/mod/parts/p1b5e4.c */
extern char *snd_music_find_timbre(unsigned short a, unsigned short b); /* module prototype */
#define DAT_00032b9c (*(int *)&DAT_00032b9c)
#define DAT_00032ba8 ((int *)DAT_00032ba8)
extern int ail_register_sequence(int, int, int, int, int); extern unsigned short ail_timbre_request(int, int); extern void ail_install_timbre(int, int, int, int); extern int DAT_00032b84, DAT_00032b90, DAT_00032c08[]; extern unsigned char DAT_00032c28[], DAT_00032b94;
void snd_music_load_song(int k) { unsigned short r; int p, t; unsigned short a, b; if (DAT_00032b84 && !DAT_00032c28[k]) { if ((DAT_00032c08[k] = ail_register_sequence(DAT_00032b90, DAT_00032b9c, k, DAT_00032ba8[k], 0)) != -1) { if (DAT_00032b94) while ((r = ail_timbre_request(DAT_00032b90, DAT_00032c08[k])) != 0xffff) { t = r; a = t / 256; b = t % 256; p = snd_music_find_timbre(a, b); if (!p) return; ail_install_timbre(DAT_00032b90, a, b, p); } DAT_00032c28[k] = 1; } } }

#undef DAT_00032b9c
#undef DAT_00032ba8
/* ---- from build/var/mod/parts/p1b6c0.c */
extern int snd_music_volume_scaled(void); /* module prototype */
extern void snd_music_load_song(int k); /* module prototype */
extern void snd_music_release_all(void); /* module prototype */
extern void snd_music_start_fade_in(int song, int vol); /* module prototype */
extern void snd_music_stop(void); /* module prototype */
/* sound module helpers (gap functions, not in the Ghidra export): music sequence start/resume/fade, bank load, volume and tempo, status queries */
#pragma aux ail_release_sequence_handle modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_volume modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_tempo modify [eax ebx ecx edx];
#pragma aux ail_start_sequence modify [eax ebx ecx edx];
#pragma aux ail_resume_sequence modify [eax ebx ecx edx];
#pragma aux ail_sequence_volume modify [eax ebx ecx edx];
#pragma aux ail_sequence_status modify [eax ebx ecx edx];
extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int DAT_00032b84, DAT_00032b90, DAT_00032c08[], DAT_00032c30, DAT_00032c34, DAT_00032c38, DAT_00032c3c, DAT_00032c40, DAT_00032b88, DAT_00032b80;
extern unsigned char DAT_00032c44, DAT_00032c28[];
extern void *DAT_00032b9c;
/* struct SNDCFG: defined above */
extern struct SNDCFG *DAT_00032aa0;


extern int *res_get(int, int);
void *memmove(void *, const void *, unsigned);
void snd_music_release_song(int k)
{
    if (DAT_00032b84) ail_release_sequence_handle(DAT_00032b90, DAT_00032c08[k]);
}

/* ---- from build/var/mod/parts/p1b6ec.c */
/* snd_music_release_all */
extern int ail_sequence_status(int, int); extern void ail_release_sequence_handle(int, int);
#pragma aux ail_sequence_status modify [eax ebx ecx edx];
#pragma aux ail_release_sequence_handle modify [eax ebx ecx edx];
extern int DAT_00032b84, DAT_00032b90, DAT_00032c08[]; extern unsigned char DAT_00032c28[];
void snd_music_release_all(void) { int k, r; if (DAT_00032b84) { for (k = 0; k < 8; k++) if (DAT_00032c28[k]) { r = ail_sequence_status(DAT_00032b90, DAT_00032c08[k]); if (r == 0 || r == 2) ail_release_sequence_handle(DAT_00032b90, DAT_00032c08[k]); DAT_00032c28[k] = 0; } } }

/* ---- from build/var/mod/parts/p1b74c.c */
/* snd_music_set_res_type */
extern int DAT_00032b80;
void snd_music_set_res_type(int v) { DAT_00032b80 = v; }

/* ---- from build/var/mod/parts/p1b75c.c */
extern int snd_music_volume_scaled(void); /* module prototype */
extern void snd_music_load_song(int k); /* module prototype */
extern void snd_music_release_all(void); /* module prototype */
extern void snd_music_start_fade_in(int song, int vol); /* module prototype */
extern void snd_music_stop(void); /* module prototype */
extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int DAT_00032b84, DAT_00032b90, DAT_00032c08[], DAT_00032c30, DAT_00032c34, DAT_00032c38, DAT_00032c3c, DAT_00032c40, DAT_00032b88, DAT_00032b80;
extern unsigned char DAT_00032c44, DAT_00032c28[];
extern void *DAT_00032b9c;
extern struct SNDCFG *DAT_00032aa0;


extern int *res_get(int, int);

void snd_music_set_alt_offset(int v)
{
    DAT_00032b88 = v;
}

extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int DAT_00032b84, DAT_00032b90, DAT_00032c08[], DAT_00032c30, DAT_00032c34, DAT_00032c38, DAT_00032c3c, DAT_00032c40, DAT_00032b88, DAT_00032b80;
extern unsigned char DAT_00032c44, DAT_00032c28[];
extern void *DAT_00032b9c;
extern struct SNDCFG *DAT_00032aa0;


extern int *res_get(int, int);

void snd_music_start(int k)
{
    if (DAT_00032b84 && DAT_00032c44 && k != DAT_00032c38) {
        snd_music_stop();
        snd_music_load_song(k);
        DAT_00032c30 = DAT_00032c08[k];
        DAT_00032c38 = k;
        if (DAT_00032c30 != -1 && DAT_00032c38 != -1) {
            ail_set_sequence_volume(DAT_00032b90, DAT_00032c30, snd_music_volume_scaled(), 0);
            ail_set_sequence_tempo(DAT_00032b90, DAT_00032c30, DAT_00032c40, 0);
            ail_start_sequence(DAT_00032b90, DAT_00032c30);
        }
    }
}

/* ---- from build/var/mod/parts/p1b824.c */
extern int snd_music_volume_scaled(void); /* module prototype */
extern void snd_music_load_song(int k); /* module prototype */
extern void snd_music_stop(void); /* module prototype */
/* snd_music_start_fade_in */
extern void ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_set_sequence_volume(int, int, int, int); 
#pragma aux ail_set_sequence_tempo modify [eax ebx ecx edx];
extern int DAT_00032b84, DAT_00032c38, DAT_00032c30, DAT_00032c08[], DAT_00032c40, DAT_00032b90; extern unsigned char DAT_00032c44;
void snd_music_start_fade_in(int song, int vol) { if (DAT_00032b84 && DAT_00032c44 && song != DAT_00032c38) { snd_music_stop(); snd_music_load_song(song); DAT_00032c30 = DAT_00032c08[song]; DAT_00032c38 = song; if (DAT_00032c30 != -1 && DAT_00032c38 != -1) { ail_set_sequence_tempo(DAT_00032b90, DAT_00032c30, DAT_00032c40, 0); ail_start_sequence(DAT_00032b90, DAT_00032c30); ail_set_sequence_volume(DAT_00032b90, DAT_00032c30, 0, 0); ail_set_sequence_volume(DAT_00032b90, DAT_00032c30, snd_music_volume_scaled(), vol); } } }

/* ---- from build/var/mod/parts/p1b8f4.c */
extern int snd_music_volume_scaled(void); /* module prototype */
extern void snd_music_load_song(int k); /* module prototype */
extern void snd_music_release_all(void); /* module prototype */
extern void snd_music_start_fade_in(int song, int vol); /* module prototype */
extern void snd_music_stop(void); /* module prototype */
extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int DAT_00032b84, DAT_00032b90, DAT_00032c08[], DAT_00032c30, DAT_00032c34, DAT_00032c38, DAT_00032c3c, DAT_00032c40, DAT_00032b88, DAT_00032b80;
extern unsigned char DAT_00032c44, DAT_00032c28[];
extern void *DAT_00032b9c;
extern struct SNDCFG *DAT_00032aa0;


extern int *res_get(int, int);

void snd_music_switch(int k, int fade)
{
    if (DAT_00032b84 && DAT_00032c44 && k != DAT_00032c38) {
        snd_music_stop();
        DAT_00032c30 = DAT_00032c08[k];
        DAT_00032c38 = k;
        if (DAT_00032c30 != -1 && DAT_00032c38 != -1) {
            if (!DAT_00032c28[k]) {
                snd_music_start_fade_in(k, fade);
                return;
            }
            ail_set_sequence_volume(DAT_00032b90, DAT_00032c30, snd_music_volume_scaled(), 0);
            ail_resume_sequence(DAT_00032b90, DAT_00032c30);
            if (fade) {
                ail_set_sequence_volume(DAT_00032b90, DAT_00032c30, 0, 0);
                ail_set_sequence_volume(DAT_00032b90, DAT_00032c30, snd_music_volume_scaled(), fade);
            } else ail_set_sequence_tempo(DAT_00032b90, DAT_00032c30, DAT_00032c40, 0);
        }
    }
}

extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int DAT_00032b84, DAT_00032b90, DAT_00032c08[], DAT_00032c30, DAT_00032c34, DAT_00032c38, DAT_00032c3c, DAT_00032c40, DAT_00032b88, DAT_00032b80;
extern unsigned char DAT_00032c44, DAT_00032c28[];
extern void *DAT_00032b9c;
extern struct SNDCFG *DAT_00032aa0;


extern int *res_get(int, int);

void snd_music_play(int bank, int k)
{
    int *p;
    if (DAT_00032b84 && DAT_00032c44) {
        snd_music_stop();
        snd_music_release_all();
        if (DAT_00032c34 != bank) {
            if (DAT_00032aa0->mode == 3 || DAT_00032aa0->mode == 4) p = res_get(bank + DAT_00032b88, DAT_00032b80);
            else p = res_get(bank, DAT_00032b80);
            memmove(DAT_00032b9c, p + 1, *p);
            DAT_00032c34 = bank;
        }
        snd_music_start(k);
    }
}

/* ---- from build/var/mod/parts/p1ba98.c */
extern void snd_music_load_song(int k); /* module prototype */
/* snd_music_stop */
extern int ail_sequence_status(int, int); extern void ail_stop_sequence(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int);
#pragma aux ail_set_sequence_tempo modify [eax ebx ecx edx];
extern int DAT_00032b84, DAT_00032c38, DAT_00032c30, DAT_00032b90, DAT_00032c08[], DAT_00032c40;
void snd_music_stop(void) { int r; if (DAT_00032b84 && DAT_00032c38 != -1) { r = ail_sequence_status(DAT_00032b90, DAT_00032c30); if (r != 0 && r != 2) ail_stop_sequence(DAT_00032b90, DAT_00032c30); snd_music_load_song(0); DAT_00032c30 = DAT_00032c08[0]; DAT_00032c38 = 0; if (DAT_00032c30 != -1) { ail_set_sequence_volume(DAT_00032b90, DAT_00032c30, 0, 0); ail_set_sequence_tempo(DAT_00032b90, DAT_00032c30, DAT_00032c40, 0); ail_start_sequence(DAT_00032b90, DAT_00032c30); while (ail_sequence_status(DAT_00032b90, DAT_00032c30) != 2); } DAT_00032c38 = -1; DAT_00032c30 = -1; } }

/* ---- from build/var/mod/parts/p1bb80.c */
extern void snd_music_stop(void); /* module prototype */
/* snd_music_fade_out */
extern int ail_sequence_status(int, int), ail_sequence_volume(int, int); extern void ail_set_sequence_volume(int, int, int, int);
#pragma aux ail_sequence_status modify [eax ebx ecx edx];
#pragma aux ail_sequence_volume modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_volume modify [eax ebx ecx edx];
extern int DAT_00032b84, DAT_00032c38, DAT_00032c30, DAT_00032b90;
void snd_music_fade_out(int v) { int r; if (DAT_00032b84 && DAT_00032c38 != -1) { r = ail_sequence_status(DAT_00032b90, DAT_00032c30); if (r == 0 || r == 2) { DAT_00032c30 = -1; DAT_00032c38 = -1; } else ail_set_sequence_volume(DAT_00032b90, DAT_00032c30, 0, v); } }

/* ---- from build/var/mod/parts/p1bbec.c */
extern int snd_music_volume_scaled(void); /* module prototype */
extern void snd_music_load_song(int k); /* module prototype */
extern void snd_music_release_all(void); /* module prototype */
extern void snd_music_start_fade_in(int song, int vol); /* module prototype */
extern void snd_music_stop(void); /* module prototype */
extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int DAT_00032b84, DAT_00032b90, DAT_00032c08[], DAT_00032c30, DAT_00032c34, DAT_00032c38, DAT_00032c3c, DAT_00032c40, DAT_00032b88, DAT_00032b80;
extern unsigned char DAT_00032c44, DAT_00032c28[];
extern void *DAT_00032b9c;
extern struct SNDCFG *DAT_00032aa0;


extern int *res_get(int, int);

void snd_music_fade_to_song(int k, int fade)
{
    if (DAT_00032b84 && DAT_00032c44) {
        snd_music_stop();
        snd_music_start_fade_in(k, fade);
    }
}

/* ---- from build/var/mod/parts/p1bc1c.c */
extern void snd_music_release_all(void); /* module prototype */
extern void snd_music_start_fade_in(int song, int vol); /* module prototype */
extern void snd_music_stop(void); /* module prototype */
#define DAT_00032aa0 (*(char **)&DAT_00032aa0)
/* snd_music_play_fade */
void *memmove(void *, const void *, unsigned);  extern int *res_get(int, int); extern int DAT_00032b84, DAT_00032c34, DAT_00032b88, DAT_00032b80; extern unsigned char DAT_00032c44;  extern void *DAT_00032b9c;
void snd_music_play_fade(int song, int a, int b) { int *p; if (DAT_00032b84 && DAT_00032c44) { snd_music_stop(); snd_music_release_all(); if (DAT_00032c34 != song) { if (*(short *)(DAT_00032aa0 + 0x32) == 3 || *(short *)(DAT_00032aa0 + 0x32) == 4) p = res_get(song + DAT_00032b88, DAT_00032b80); else p = res_get(song, DAT_00032b80); memmove(DAT_00032b9c, p + 1, *p); DAT_00032c34 = song; } snd_music_start_fade_in(a, b); } }

#undef DAT_00032aa0
/* ---- from build/var/mod/parts/p1bcb4.c */
extern void snd_music_stop(void); /* module prototype */
/* snd_music_wait_fade */
extern int ail_sequence_status(int, int), ail_sequence_volume(int, int); extern void ail_set_sequence_volume(int, int, int, int);
#pragma aux ail_sequence_status modify [eax ebx ecx edx];
#pragma aux ail_sequence_volume modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_volume modify [eax ebx ecx edx];
extern int DAT_00032b84, DAT_00032c38, DAT_00032c30, DAT_00032b90;
void snd_music_wait_fade(void) { int r; if (DAT_00032b84 && DAT_00032c38 != -1) { r = ail_sequence_status(DAT_00032b90, DAT_00032c30); if (r == 0 || r == 2) { DAT_00032c38 = -1; DAT_00032c30 = -1; } else { while (ail_sequence_volume(DAT_00032b90, DAT_00032c30)); snd_music_stop(); } } }

/* ---- from build/var/mod/parts/p1bd20.c */
extern int snd_music_volume_scaled(void); /* module prototype */
extern void snd_music_load_song(int k); /* module prototype */
extern void snd_music_release_all(void); /* module prototype */
extern void snd_music_start_fade_in(int song, int vol); /* module prototype */
extern void snd_music_stop(void); /* module prototype */
extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int DAT_00032b84, DAT_00032b90, DAT_00032c08[], DAT_00032c30, DAT_00032c34, DAT_00032c38, DAT_00032c3c, DAT_00032c40, DAT_00032b88, DAT_00032b80;
extern unsigned char DAT_00032c44, DAT_00032c28[];
extern void *DAT_00032b9c;
extern struct SNDCFG *DAT_00032aa0;


extern int *res_get(int, int);

void snd_music_set_volume(int t)
{
    if (DAT_00032c3c != t) {
        DAT_00032c3c = t;
        if (DAT_00032b84 && DAT_00032c38 != -1 && ail_sequence_volume(DAT_00032b90, DAT_00032c30) == 100) ail_set_sequence_volume(DAT_00032b90, DAT_00032c30, snd_music_volume_scaled(), 0);
    }
}

extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int DAT_00032b84, DAT_00032b90, DAT_00032c08[], DAT_00032c30, DAT_00032c34, DAT_00032c38, DAT_00032c3c, DAT_00032c40, DAT_00032b88, DAT_00032b80;
extern unsigned char DAT_00032c44, DAT_00032c28[];
extern void *DAT_00032b9c;
extern struct SNDCFG *DAT_00032aa0;


extern int *res_get(int, int);

void snd_music_set_tempo(int v)
{
    if (DAT_00032c40 != v) {
        DAT_00032c40 = v;
        if (DAT_00032b84 && DAT_00032c38 != -1) ail_set_sequence_tempo(DAT_00032b90, DAT_00032c30, v, 0);
    }
}

extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int DAT_00032b84, DAT_00032b90, DAT_00032c08[], DAT_00032c30, DAT_00032c34, DAT_00032c38, DAT_00032c3c, DAT_00032c40, DAT_00032b88, DAT_00032b80;
extern unsigned char DAT_00032c44, DAT_00032c28[];
extern void *DAT_00032b9c;
extern struct SNDCFG *DAT_00032aa0;


extern int *res_get(int, int);

int snd_music_get_song(void) { return DAT_00032c38; }

extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int DAT_00032b84, DAT_00032b90, DAT_00032c08[], DAT_00032c30, DAT_00032c34, DAT_00032c38, DAT_00032c3c, DAT_00032c40, DAT_00032b88, DAT_00032b80;
extern unsigned char DAT_00032c44, DAT_00032c28[];
extern void *DAT_00032b9c;
extern struct SNDCFG *DAT_00032aa0;


extern int *res_get(int, int);

int snd_music_get_group(void) { return DAT_00032c34; }

extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int DAT_00032b84, DAT_00032b90, DAT_00032c08[], DAT_00032c30, DAT_00032c34, DAT_00032c38, DAT_00032c3c, DAT_00032c40, DAT_00032b88, DAT_00032b80;
extern unsigned char DAT_00032c44, DAT_00032c28[];
extern void *DAT_00032b9c;
extern struct SNDCFG *DAT_00032aa0;


extern int *res_get(int, int);

int snd_music_is_active(void)
{
    int r, s;
    r = 0;
    if (DAT_00032b84 && DAT_00032c38 != -1) {
        s = r = ail_sequence_status(DAT_00032b90, DAT_00032c30);
        if (s == 0 || s == 2) r = 1;
    }
    return r;
}

extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int DAT_00032b84, DAT_00032b90, DAT_00032c08[], DAT_00032c30, DAT_00032c34, DAT_00032c38, DAT_00032c3c, DAT_00032c40, DAT_00032b88, DAT_00032b80;
extern unsigned char DAT_00032c44, DAT_00032c28[];
extern void *DAT_00032b9c;
extern struct SNDCFG *DAT_00032aa0;


extern int *res_get(int, int);

int snd_music_get_tempo(void) { return DAT_00032c40; }

extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int DAT_00032b84, DAT_00032b90, DAT_00032c08[], DAT_00032c30, DAT_00032c34, DAT_00032c38, DAT_00032c3c, DAT_00032c40, DAT_00032b88, DAT_00032b80;
extern unsigned char DAT_00032c44, DAT_00032c28[];
extern void *DAT_00032b9c;
extern struct SNDCFG *DAT_00032aa0;


extern int *res_get(int, int);

int snd_music_get_volume(void) { return DAT_00032c3c; }

extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int DAT_00032b84, DAT_00032b90, DAT_00032c08[], DAT_00032c30, DAT_00032c34, DAT_00032c38, DAT_00032c3c, DAT_00032c40, DAT_00032b88, DAT_00032b80;
extern unsigned char DAT_00032c44, DAT_00032c28[];
extern void *DAT_00032b9c;
extern struct SNDCFG *DAT_00032aa0;


extern int *res_get(int, int);

void snd_music_set_enabled(unsigned char on)
{
    DAT_00032c44 = on;
    if (DAT_00032b84 && !DAT_00032c44) snd_music_stop();
}

/* ---- module data _DATA 00032b80-00032c48 (docs/data/dataown.CODE1.csv: certain (ref; some shared)), generated by tools/data2c.py */
int DAT_00032b80 = 0;
int DAT_00032b84 = 0;
int DAT_00032b88 = 0;
int DAT_00032b8c = 0;
int DAT_00032b90 = 0;
unsigned char DAT_00032b94 = 0;
unsigned char DAT_00032b95[3] = { 0x75, 0x66, 0x66 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
void *DAT_00032b98 = 0;
void *DAT_00032b9c = 0;
int DAT_00032ba0 = 0;
unsigned short DAT_00032ba4 = 0;
unsigned char DAT_00032ba6[2] = { 0x76, 0x65 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
void *DAT_00032ba8[8] = { 0 };
int DAT_00032bc8[8] = { 0 };
unsigned short DAT_00032be8[8] = { 0 };
void *DAT_00032bf8 = 0;
int DAT_00032bfc = 0;
unsigned short DAT_00032c00 = 0;
unsigned char DAT_00032c02[2] = { 0, 0 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int DAT_00032c04 = 0;
int DAT_00032c08[8] = { -1, -1, -1, -1, -1, -1, -1, -1 };
unsigned char DAT_00032c28[8] = { 0 };
int DAT_00032c30 = -1;
int DAT_00032c34 = -1;
int DAT_00032c38 = -1;
int DAT_00032c3c = 0x64;
int DAT_00032c40 = 0x64;
unsigned char DAT_00032c44 = 1;
/* ---- end of module data _DATA */
