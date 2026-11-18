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
/* snd_music_load_timbres @ 0001b060: load the digital sample file SAMPLE.AD into memory (g_snd_timbre_bank) and mark sound as loaded (CODE.1 copy of CODE.2 FUN_00038210) */
#include <string.h>
#include <stdio.h>
extern int pf_file_size(char *), pf_file_open_read(char *); extern void *mem_alloc(int);
extern void sys_fatal(char *), pf_file_read(void *, int, int), pf_file_close(int);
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
extern int g_snd_music_ready, g_snd_seq_buf_seg, g_snd_music_driver, g_snd_sfx_ready, g_snd_state_size, g_snd_state_buf_seg[], g_snd_timbre_cache_size, g_snd_timbre_cache_seg;
extern unsigned short g_snd_seq_buf_sel, g_snd_state_buf_sel[], g_snd_timbre_cache_sel;
extern void *g_snd_seq_buf, *g_snd_state_buf[], *g_snd_timbre_cache;
extern struct SNDCFG *g_cfg, *B00038a18_eu;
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
    h = lx_load(buf, 5, 0);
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
    g_snd_state_size = ail_state_table_size(g_snd_music_driver);
    if (g_snd_state_size)
        for (k = 0; k < 8; k++)
            if ((g_snd_state_buf[k] = pf_dosmem_alloc(g_snd_state_size, &g_snd_state_buf_seg[k], &g_snd_state_buf_sel[k])) == 0) {
                if (!g_snd_sfx_ready) ail_shutdown(0);
                for (j = 0; j < k; j++) pf_dosmem_free(g_snd_state_buf_sel[j]);
                pf_dosmem_free(g_snd_seq_buf_sel);
                return;
            }
    g_snd_timbre_cache_size = ail_default_timbre_cache_size(g_snd_music_driver);
    if (g_snd_timbre_cache_size) {
        if ((g_snd_timbre_cache = pf_dosmem_alloc(g_snd_timbre_cache_size, &g_snd_timbre_cache_seg, &g_snd_timbre_cache_sel)) == 0) {
            if (!g_snd_sfx_ready) ail_shutdown(0);
            for (j = 0; j < 8; j++) pf_dosmem_free(g_snd_state_buf_sel[i]);
            pf_dosmem_free(g_snd_seq_buf_sel);
            return;
        }
        ail_define_timbre_cache(g_snd_music_driver, g_snd_timbre_cache, g_snd_timbre_cache_size);
    }
    B00038a18_eu = g_cfg;
    if (g_cfg->mode && g_cfg->mode != 3) snd_music_load_timbres();
    g_snd_music_ready = 1;
}

#undef pf_file_read
/* ---- from build/var/mod/parts/p1b430.c */
extern void snd_music_release_all(void); /* module prototype */
extern void snd_music_stop(void); /* module prototype */
/* snd_music_shutdown */
extern void ail_release_driver_handle(int), pf_dosmem_free(int), mem_free(void *);
#pragma aux ail_release_driver_handle modify [eax ebx ecx edx];
extern int g_snd_music_ready, g_snd_music_driver, g_snd_timbre_cache_size, g_snd_state_size; extern unsigned short g_snd_timbre_cache_sel, g_snd_state_buf_sel[], g_snd_seq_buf_sel; extern unsigned char g_snd_timbres_loaded; extern void *g_snd_timbre_bank;
void snd_music_shutdown(void) { int k; if (g_snd_music_ready) { snd_music_stop(); snd_music_release_all(); ail_release_driver_handle(g_snd_music_driver); if (g_snd_timbre_cache_size) pf_dosmem_free(g_snd_timbre_cache_sel); if (g_snd_state_size) for (k = 0; k < 8; k++) pf_dosmem_free(g_snd_state_buf_sel[k]); pf_dosmem_free(g_snd_seq_buf_sel); if (g_snd_timbres_loaded) { mem_free(g_snd_timbre_bank); g_snd_timbres_loaded = 0; } g_snd_music_ready = 0; } }

/* ---- from build/var/mod/parts/p1b4d4.c */
#define g_snd_timbre_bank (*(signed char **)&g_snd_timbre_bank)
/* snd_music_find_timbre @ 0001b4d4: find entry (a, b) in the sound bank directory and return its data pointer (module compiled with -os) */

char *snd_music_find_timbre(unsigned short a, unsigned short b) { int k; signed char *e, *t = g_snd_timbre_bank; for (k = 0; (e = t + k * 6)[1] != -1; k++) if (e[1] == a && e[0] == b) return *(int *)(e + 2) + (char *)g_snd_timbre_bank; return 0; }

#undef g_snd_timbre_bank
/* ---- from build/var/mod/parts/p1b51c.c */
#define pf_file_read ((int (*)(void *, int, int))pf_file_read)
/* snd_music_read_block */
 extern int *mem_alloc(int); extern int g_snd_music_ready;
int *snd_music_read_block(int a, int f) { volatile int n; int *p; if (g_snd_music_ready) { pf_file_read((void *)&n, 4, f); p = mem_alloc(n + 4); *p = n; pf_file_read(p + 1, n, f); return p; } return 0; }

#undef pf_file_read
/* ---- from build/var/mod/parts/p1b574.c */
#define mem_free ((void (*)(int))mem_free)
/* snd_music_free_block */
 extern int g_snd_music_ready;
void snd_music_free_block(int p) { if (g_snd_music_ready && p) mem_free(p); }

#undef mem_free
/* ---- from build/var/mod/parts/p1b598.c */
#define g_cfg (*(char **)&g_cfg)
#define B00038a18_eu (*(char **)&B00038a18_eu)
/* snd_music_volume_scaled @ 0001b598: current music volume, scaled to 90% in the quiet mode (module compiled for a 486/Pentium target, -5s) */
extern int g_snd_music_volume; 
int snd_music_volume_scaled(void) { int vol; B00038a18_eu = g_cfg; if (*(short *)(g_cfg + 0x32) == 3) vol = (g_snd_music_volume * 0x5a + 0x32) / 100; else vol = g_snd_music_volume; return vol; }

#undef g_cfg
#undef B00038a18_eu
/* ---- from build/var/mod/parts/p1b5e4.c */
extern char *snd_music_find_timbre(unsigned short a, unsigned short b); /* module prototype */
#define g_snd_seq_buf (*(int *)&g_snd_seq_buf)
#define g_snd_state_buf ((int *)g_snd_state_buf)
extern int ail_register_sequence(int, int, int, int, int); extern unsigned short ail_timbre_request(int, int); extern void ail_install_timbre(int, int, int, int); extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[]; extern unsigned char g_snd_song_loaded[], g_snd_timbres_loaded;
void snd_music_load_song(int k) { unsigned short r; int p, t; unsigned short a, b; if (g_snd_music_ready && !g_snd_song_loaded[k]) { if ((g_snd_song_handle[k] = ail_register_sequence(g_snd_music_driver, g_snd_seq_buf, k, g_snd_state_buf[k], 0)) != -1) { if (g_snd_timbres_loaded) while ((r = ail_timbre_request(g_snd_music_driver, g_snd_song_handle[k])) != 0xffff) { t = r; a = t / 256; b = t % 256; p = snd_music_find_timbre(a, b); if (!p) return; ail_install_timbre(g_snd_music_driver, a, b, p); } g_snd_song_loaded[k] = 1; } } }

#undef g_snd_seq_buf
#undef g_snd_state_buf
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
extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[], g_snd_cur_handle, g_snd_cur_group, g_snd_cur_song, g_snd_music_volume, g_snd_music_tempo, g_snd_music_alt_offset, g_snd_music_res_type;
extern unsigned char g_snd_music_enabled, g_snd_song_loaded[];
extern void *g_snd_seq_buf;
/* struct SNDCFG: defined above */
extern struct SNDCFG *g_cfg;


extern int *res_get(int, int);
void *memmove(void *, const void *, unsigned);
void snd_music_release_song(int k)
{
    if (g_snd_music_ready) ail_release_sequence_handle(g_snd_music_driver, g_snd_song_handle[k]);
}

/* ---- from build/var/mod/parts/p1b6ec.c */
/* snd_music_release_all */
extern int ail_sequence_status(int, int); extern void ail_release_sequence_handle(int, int);
#pragma aux ail_sequence_status modify [eax ebx ecx edx];
#pragma aux ail_release_sequence_handle modify [eax ebx ecx edx];
extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[]; extern unsigned char g_snd_song_loaded[];
void snd_music_release_all(void) { int k, r; if (g_snd_music_ready) { for (k = 0; k < 8; k++) if (g_snd_song_loaded[k]) { r = ail_sequence_status(g_snd_music_driver, g_snd_song_handle[k]); if (r == 0 || r == 2) ail_release_sequence_handle(g_snd_music_driver, g_snd_song_handle[k]); g_snd_song_loaded[k] = 0; } } }

/* ---- from build/var/mod/parts/p1b74c.c */
/* snd_music_set_res_type */
extern int g_snd_music_res_type;
void snd_music_set_res_type(int v) { g_snd_music_res_type = v; }

/* ---- from build/var/mod/parts/p1b75c.c */
extern int snd_music_volume_scaled(void); /* module prototype */
extern void snd_music_load_song(int k); /* module prototype */
extern void snd_music_release_all(void); /* module prototype */
extern void snd_music_start_fade_in(int song, int vol); /* module prototype */
extern void snd_music_stop(void); /* module prototype */
extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[], g_snd_cur_handle, g_snd_cur_group, g_snd_cur_song, g_snd_music_volume, g_snd_music_tempo, g_snd_music_alt_offset, g_snd_music_res_type;
extern unsigned char g_snd_music_enabled, g_snd_song_loaded[];
extern void *g_snd_seq_buf;
extern struct SNDCFG *g_cfg;


extern int *res_get(int, int);

void snd_music_set_alt_offset(int v)
{
    g_snd_music_alt_offset = v;
}

extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[], g_snd_cur_handle, g_snd_cur_group, g_snd_cur_song, g_snd_music_volume, g_snd_music_tempo, g_snd_music_alt_offset, g_snd_music_res_type;
extern unsigned char g_snd_music_enabled, g_snd_song_loaded[];
extern void *g_snd_seq_buf;
extern struct SNDCFG *g_cfg;


extern int *res_get(int, int);

void snd_music_start(int k)
{
    if (g_snd_music_ready && g_snd_music_enabled && k != g_snd_cur_song) {
        snd_music_stop();
        snd_music_load_song(k);
        g_snd_cur_handle = g_snd_song_handle[k];
        g_snd_cur_song = k;
        if (g_snd_cur_handle != -1 && g_snd_cur_song != -1) {
            ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, snd_music_volume_scaled(), 0);
            ail_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0);
            ail_start_sequence(g_snd_music_driver, g_snd_cur_handle);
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
extern int g_snd_music_ready, g_snd_cur_song, g_snd_cur_handle, g_snd_song_handle[], g_snd_music_tempo, g_snd_music_driver; extern unsigned char g_snd_music_enabled;
void snd_music_start_fade_in(int song, int vol) { if (g_snd_music_ready && g_snd_music_enabled && song != g_snd_cur_song) { snd_music_stop(); snd_music_load_song(song); g_snd_cur_handle = g_snd_song_handle[song]; g_snd_cur_song = song; if (g_snd_cur_handle != -1 && g_snd_cur_song != -1) { ail_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0); ail_start_sequence(g_snd_music_driver, g_snd_cur_handle); ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, 0); ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, snd_music_volume_scaled(), vol); } } }

/* ---- from build/var/mod/parts/p1b8f4.c */
extern int snd_music_volume_scaled(void); /* module prototype */
extern void snd_music_load_song(int k); /* module prototype */
extern void snd_music_release_all(void); /* module prototype */
extern void snd_music_start_fade_in(int song, int vol); /* module prototype */
extern void snd_music_stop(void); /* module prototype */
extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[], g_snd_cur_handle, g_snd_cur_group, g_snd_cur_song, g_snd_music_volume, g_snd_music_tempo, g_snd_music_alt_offset, g_snd_music_res_type;
extern unsigned char g_snd_music_enabled, g_snd_song_loaded[];
extern void *g_snd_seq_buf;
extern struct SNDCFG *g_cfg;


extern int *res_get(int, int);

void snd_music_switch(int k, int fade)
{
    if (g_snd_music_ready && g_snd_music_enabled && k != g_snd_cur_song) {
        snd_music_stop();
        g_snd_cur_handle = g_snd_song_handle[k];
        g_snd_cur_song = k;
        if (g_snd_cur_handle != -1 && g_snd_cur_song != -1) {
            if (!g_snd_song_loaded[k]) {
                snd_music_start_fade_in(k, fade);
                return;
            }
            ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, snd_music_volume_scaled(), 0);
            ail_resume_sequence(g_snd_music_driver, g_snd_cur_handle);
            if (fade) {
                ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, 0);
                ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, snd_music_volume_scaled(), fade);
            } else ail_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0);
        }
    }
}

extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[], g_snd_cur_handle, g_snd_cur_group, g_snd_cur_song, g_snd_music_volume, g_snd_music_tempo, g_snd_music_alt_offset, g_snd_music_res_type;
extern unsigned char g_snd_music_enabled, g_snd_song_loaded[];
extern void *g_snd_seq_buf;
extern struct SNDCFG *g_cfg;


extern int *res_get(int, int);

void snd_music_play(int bank, int k)
{
    int *p;
    if (g_snd_music_ready && g_snd_music_enabled) {
        snd_music_stop();
        snd_music_release_all();
        if (g_snd_cur_group != bank) {
            if (g_cfg->mode == 3 || g_cfg->mode == 4) p = res_get(bank + g_snd_music_alt_offset, g_snd_music_res_type);
            else p = res_get(bank, g_snd_music_res_type);
            memmove(g_snd_seq_buf, p + 1, *p);
            g_snd_cur_group = bank;
        }
        snd_music_start(k);
    }
}

/* ---- from build/var/mod/parts/p1ba98.c */
extern void snd_music_load_song(int k); /* module prototype */
/* snd_music_stop */
extern int ail_sequence_status(int, int); extern void ail_stop_sequence(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int);
#pragma aux ail_set_sequence_tempo modify [eax ebx ecx edx];
extern int g_snd_music_ready, g_snd_cur_song, g_snd_cur_handle, g_snd_music_driver, g_snd_song_handle[], g_snd_music_tempo;
void snd_music_stop(void) { int r; if (g_snd_music_ready && g_snd_cur_song != -1) { r = ail_sequence_status(g_snd_music_driver, g_snd_cur_handle); if (r != 0 && r != 2) ail_stop_sequence(g_snd_music_driver, g_snd_cur_handle); snd_music_load_song(0); g_snd_cur_handle = g_snd_song_handle[0]; g_snd_cur_song = 0; if (g_snd_cur_handle != -1) { ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, 0); ail_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0); ail_start_sequence(g_snd_music_driver, g_snd_cur_handle); while (ail_sequence_status(g_snd_music_driver, g_snd_cur_handle) != 2); } g_snd_cur_song = -1; g_snd_cur_handle = -1; } }

/* ---- from build/var/mod/parts/p1bb80.c */
extern void snd_music_stop(void); /* module prototype */
/* snd_music_fade_out */
extern int ail_sequence_status(int, int), ail_sequence_volume(int, int); extern void ail_set_sequence_volume(int, int, int, int);
#pragma aux ail_sequence_status modify [eax ebx ecx edx];
#pragma aux ail_sequence_volume modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_volume modify [eax ebx ecx edx];
extern int g_snd_music_ready, g_snd_cur_song, g_snd_cur_handle, g_snd_music_driver;
void snd_music_fade_out(int v) { int r; if (g_snd_music_ready && g_snd_cur_song != -1) { r = ail_sequence_status(g_snd_music_driver, g_snd_cur_handle); if (r == 0 || r == 2) { g_snd_cur_handle = -1; g_snd_cur_song = -1; } else ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, v); } }

/* ---- from build/var/mod/parts/p1bbec.c */
extern int snd_music_volume_scaled(void); /* module prototype */
extern void snd_music_load_song(int k); /* module prototype */
extern void snd_music_release_all(void); /* module prototype */
extern void snd_music_start_fade_in(int song, int vol); /* module prototype */
extern void snd_music_stop(void); /* module prototype */
extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[], g_snd_cur_handle, g_snd_cur_group, g_snd_cur_song, g_snd_music_volume, g_snd_music_tempo, g_snd_music_alt_offset, g_snd_music_res_type;
extern unsigned char g_snd_music_enabled, g_snd_song_loaded[];
extern void *g_snd_seq_buf;
extern struct SNDCFG *g_cfg;


extern int *res_get(int, int);

void snd_music_fade_to_song(int k, int fade)
{
    if (g_snd_music_ready && g_snd_music_enabled) {
        snd_music_stop();
        snd_music_start_fade_in(k, fade);
    }
}

/* ---- from build/var/mod/parts/p1bc1c.c */
extern void snd_music_release_all(void); /* module prototype */
extern void snd_music_start_fade_in(int song, int vol); /* module prototype */
extern void snd_music_stop(void); /* module prototype */
#define g_cfg (*(char **)&g_cfg)
/* snd_music_play_fade */
void *memmove(void *, const void *, unsigned);  extern int *res_get(int, int); extern int g_snd_music_ready, g_snd_cur_group, g_snd_music_alt_offset, g_snd_music_res_type; extern unsigned char g_snd_music_enabled;  extern void *g_snd_seq_buf;
void snd_music_play_fade(int song, int a, int b) { int *p; if (g_snd_music_ready && g_snd_music_enabled) { snd_music_stop(); snd_music_release_all(); if (g_snd_cur_group != song) { if (*(short *)(g_cfg + 0x32) == 3 || *(short *)(g_cfg + 0x32) == 4) p = res_get(song + g_snd_music_alt_offset, g_snd_music_res_type); else p = res_get(song, g_snd_music_res_type); memmove(g_snd_seq_buf, p + 1, *p); g_snd_cur_group = song; } snd_music_start_fade_in(a, b); } }

#undef g_cfg
/* ---- from build/var/mod/parts/p1bcb4.c */
extern void snd_music_stop(void); /* module prototype */
/* snd_music_wait_fade */
extern int ail_sequence_status(int, int), ail_sequence_volume(int, int); extern void ail_set_sequence_volume(int, int, int, int);
#pragma aux ail_sequence_status modify [eax ebx ecx edx];
#pragma aux ail_sequence_volume modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_volume modify [eax ebx ecx edx];
extern int g_snd_music_ready, g_snd_cur_song, g_snd_cur_handle, g_snd_music_driver;
void snd_music_wait_fade(void) { int r; if (g_snd_music_ready && g_snd_cur_song != -1) { r = ail_sequence_status(g_snd_music_driver, g_snd_cur_handle); if (r == 0 || r == 2) { g_snd_cur_song = -1; g_snd_cur_handle = -1; } else { while (ail_sequence_volume(g_snd_music_driver, g_snd_cur_handle)); snd_music_stop(); } } }

/* ---- from build/var/mod/parts/p1bd20.c */
extern int snd_music_volume_scaled(void); /* module prototype */
extern void snd_music_load_song(int k); /* module prototype */
extern void snd_music_release_all(void); /* module prototype */
extern void snd_music_start_fade_in(int song, int vol); /* module prototype */
extern void snd_music_stop(void); /* module prototype */
extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[], g_snd_cur_handle, g_snd_cur_group, g_snd_cur_song, g_snd_music_volume, g_snd_music_tempo, g_snd_music_alt_offset, g_snd_music_res_type;
extern unsigned char g_snd_music_enabled, g_snd_song_loaded[];
extern void *g_snd_seq_buf;
extern struct SNDCFG *g_cfg;


extern int *res_get(int, int);

void snd_music_set_volume(int t)
{
    if (g_snd_music_volume != t) {
        g_snd_music_volume = t;
        if (g_snd_music_ready && g_snd_cur_song != -1 && ail_sequence_volume(g_snd_music_driver, g_snd_cur_handle) == 100) ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, snd_music_volume_scaled(), 0);
    }
}

extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[], g_snd_cur_handle, g_snd_cur_group, g_snd_cur_song, g_snd_music_volume, g_snd_music_tempo, g_snd_music_alt_offset, g_snd_music_res_type;
extern unsigned char g_snd_music_enabled, g_snd_song_loaded[];
extern void *g_snd_seq_buf;
extern struct SNDCFG *g_cfg;


extern int *res_get(int, int);

void snd_music_set_tempo(int v)
{
    if (g_snd_music_tempo != v) {
        g_snd_music_tempo = v;
        if (g_snd_music_ready && g_snd_cur_song != -1) ail_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, v, 0);
    }
}

extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[], g_snd_cur_handle, g_snd_cur_group, g_snd_cur_song, g_snd_music_volume, g_snd_music_tempo, g_snd_music_alt_offset, g_snd_music_res_type;
extern unsigned char g_snd_music_enabled, g_snd_song_loaded[];
extern void *g_snd_seq_buf;
extern struct SNDCFG *g_cfg;


extern int *res_get(int, int);

int snd_music_get_song(void) { return g_snd_cur_song; }

extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[], g_snd_cur_handle, g_snd_cur_group, g_snd_cur_song, g_snd_music_volume, g_snd_music_tempo, g_snd_music_alt_offset, g_snd_music_res_type;
extern unsigned char g_snd_music_enabled, g_snd_song_loaded[];
extern void *g_snd_seq_buf;
extern struct SNDCFG *g_cfg;


extern int *res_get(int, int);

int snd_music_get_group(void) { return g_snd_cur_group; }

extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[], g_snd_cur_handle, g_snd_cur_group, g_snd_cur_song, g_snd_music_volume, g_snd_music_tempo, g_snd_music_alt_offset, g_snd_music_res_type;
extern unsigned char g_snd_music_enabled, g_snd_song_loaded[];
extern void *g_snd_seq_buf;
extern struct SNDCFG *g_cfg;


extern int *res_get(int, int);

int snd_music_is_active(void)
{
    int r, s;
    r = 0;
    if (g_snd_music_ready && g_snd_cur_song != -1) {
        s = r = ail_sequence_status(g_snd_music_driver, g_snd_cur_handle);
        if (s == 0 || s == 2) r = 1;
    }
    return r;
}

extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[], g_snd_cur_handle, g_snd_cur_group, g_snd_cur_song, g_snd_music_volume, g_snd_music_tempo, g_snd_music_alt_offset, g_snd_music_res_type;
extern unsigned char g_snd_music_enabled, g_snd_song_loaded[];
extern void *g_snd_seq_buf;
extern struct SNDCFG *g_cfg;


extern int *res_get(int, int);

int snd_music_get_tempo(void) { return g_snd_music_tempo; }

extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[], g_snd_cur_handle, g_snd_cur_group, g_snd_cur_song, g_snd_music_volume, g_snd_music_tempo, g_snd_music_alt_offset, g_snd_music_res_type;
extern unsigned char g_snd_music_enabled, g_snd_song_loaded[];
extern void *g_snd_seq_buf;
extern struct SNDCFG *g_cfg;


extern int *res_get(int, int);

int snd_music_get_volume(void) { return g_snd_music_volume; }

extern void ail_release_sequence_handle(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int), ail_resume_sequence(int, int);
extern int ail_sequence_volume(int, int), ail_sequence_status(int, int);
extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[], g_snd_cur_handle, g_snd_cur_group, g_snd_cur_song, g_snd_music_volume, g_snd_music_tempo, g_snd_music_alt_offset, g_snd_music_res_type;
extern unsigned char g_snd_music_enabled, g_snd_song_loaded[];
extern void *g_snd_seq_buf;
extern struct SNDCFG *g_cfg;


extern int *res_get(int, int);

void snd_music_set_enabled(unsigned char on)
{
    g_snd_music_enabled = on;
    if (g_snd_music_ready && !g_snd_music_enabled) snd_music_stop();
}

/* ---- module data _DATA 00032b80-00032c48 (docs/data/dataown.CODE1.csv: certain (ref; some shared)), generated by tools/data2c.py */
int g_snd_music_res_type = 0;
int g_snd_music_ready = 0;
int g_snd_music_alt_offset = 0;
int g_snd_timbre_cache_size = 0;
int g_snd_music_driver = 0;
unsigned char g_snd_timbres_loaded = 0;
unsigned char g_pad_00032b95[3] = { 0x75, 0x66, 0x66 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
void *g_snd_timbre_bank = 0;
void *g_snd_seq_buf = 0;
int g_snd_seq_buf_seg = 0;
unsigned short g_snd_seq_buf_sel = 0;
unsigned char g_pad_00032ba6[2] = { 0x76, 0x65 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
void *g_snd_state_buf[8] = { 0 };
int g_snd_state_buf_seg[8] = { 0 };
unsigned short g_snd_state_buf_sel[8] = { 0 };
void *g_snd_timbre_cache = 0;
int g_snd_timbre_cache_seg = 0;
unsigned short g_snd_timbre_cache_sel = 0;
unsigned char g_pad_00032c02[2] = { 0, 0 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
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
