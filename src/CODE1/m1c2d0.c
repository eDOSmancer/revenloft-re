/* Module: snd_sfx_init, snd_sfx_shutdown, snd_sfx_play, snd_sfx_stop, snd_sfx_read_block, snd_sfx_free_block, snd_sfx_set_enabled, snd_sfx_set_res_type, snd_sfx_is_playing, snd_sfx_queue, snd_sfx_queue_pan_stub, snd_sfx_flush_queue */
/* ---- from build/var/mod/parts/p1c2d0.c */
/* snd_sfx_init: load and start the sound driver (CODE.1 menu version): DOS buffer, read the driver, install, check the type, init; each failure frees what was allocated */
struct DRVINFO { int a, type; };
extern void *pf_dosmem_alloc(int, int *, unsigned short *), *mem_alloc(int), *lx_load(void *, int, int);
extern int pf_file_open_read(char *), pf_file_size(char *), pf_file_read(void *, int, int), ail_register_driver(void *), ail_detect_device(int, int, int, int, int);
extern struct DRVINFO *ail_describe_driver(int);
extern void pf_dosmem_free(int), pf_file_close(int), mem_free(void *), ail_startup(void), ail_shutdown(int), ail_init_driver(int, int, int, int, int);
extern int DAT_00032f48, DAT_00032f6c, DAT_00032f74;
extern unsigned short DAT_00032f70;
extern void *DAT_00032f68;
#pragma aux lx_load modify [eax ebx ecx edx];
#pragma aux ail_startup modify [eax ebx ecx edx];
#pragma aux ail_register_driver modify [eax ebx ecx edx];
#pragma aux ail_shutdown modify [eax ebx ecx edx];
#pragma aux ail_describe_driver modify [eax ebx ecx edx];
#pragma aux ail_detect_device modify [eax ebx ecx edx];
#pragma aux ail_init_driver modify [eax ebx ecx edx];
void snd_sfx_init(char *name, int a, int b, int c, int d)
{
    int fd;
    void *buf, *h;
    if (!DAT_00032f48 && (DAT_00032f68 = pf_dosmem_alloc(0x612b0, &DAT_00032f6c, &DAT_00032f70)) != 0) {
        fd = pf_file_open_read(name);
        if (fd == -1) pf_dosmem_free(DAT_00032f70);
        else {
            buf = mem_alloc(pf_file_size(name));
            if (!buf) {
                pf_dosmem_free(DAT_00032f70);
                return;
            }
            pf_file_read(buf, pf_file_size(name), fd);
            pf_file_close(fd);
            h = lx_load(buf, 5, 0);
            if (!h) {
                pf_dosmem_free(DAT_00032f70);
                mem_free(buf);
                return;
            }
            mem_free(buf);
            ail_startup();
            DAT_00032f74 = ail_register_driver(h);
            if (DAT_00032f74 == -1) {
                pf_dosmem_free(DAT_00032f70);
                ail_shutdown(0);
                return;
            }
            if (ail_describe_driver(DAT_00032f74)->type != 2) {
                ail_shutdown(0);
                pf_dosmem_free(DAT_00032f70);
                return;
            }
            if (!ail_detect_device(DAT_00032f74, a, b, c, d)) {
                ail_shutdown(0);
                pf_dosmem_free(DAT_00032f70);
                return;
            }
            ail_init_driver(DAT_00032f74, a, b, c, d);
            DAT_00032f48 = 1;
        }
    }
}

/* ---- from build/var/mod/parts/p1c4a0.c */
/* snd_sfx_shutdown */
extern void snd_sfx_stop(void), ail_release_driver_handle(int), pf_dosmem_free(int);
#pragma aux ail_release_driver_handle modify [eax ebx ecx edx];
extern int DAT_00032f48, DAT_00032f74; extern unsigned short DAT_00032f70;
void snd_sfx_shutdown(void) { if (DAT_00032f48) { snd_sfx_stop(); ail_release_driver_handle(DAT_00032f74); pf_dosmem_free(DAT_00032f70); DAT_00032f48 = 0; } }

/* ---- from build/var/mod/parts/p1c4e0.c */
/* snd_sfx_play @ 0001c4e0: start music sequence a: copy its data into the sequence buffer, hand it to the driver as a far pointer and start it */
void *memcpy(void *, const void *, unsigned);
extern int *res_get(int, int); extern void snd_sfx_stop(void);
extern void ail_format_voc_file(int, void __far *, int), ail_register_sound_buffer(int, void __far *, int, int), ail_start_digital_playback(int);
#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern int DAT_00032f48, DAT_00032f4c, DAT_00032f74, DAT_00032f6c; extern char DAT_00032f78; extern void *DAT_00032f68;
void snd_sfx_play(int a)
{
    int *d; int *p; int n;
    if (DAT_00032f48 && DAT_00032f78) {
        p = res_get(a, DAT_00032f4c);
        n = *p; d = p + 1;
        snd_sfx_stop();
        memcpy(DAT_00032f68, d, n);
        ail_format_voc_file(DAT_00032f74, DAT_00032f68, -1);
        ail_register_sound_buffer(DAT_00032f74, DAT_00032f68, DAT_00032f6c, -1);
        ail_start_digital_playback(DAT_00032f74);
    }
}

/* ---- from build/var/mod/parts/p1c57c.c */
/* snd_sfx_stop */
extern int ail_digital_playback_status(int); extern void ail_stop_digital_playback(int);
#pragma aux ail_digital_playback_status modify [eax ebx ecx edx];
#pragma aux ail_stop_digital_playback modify [eax ebx ecx edx];
extern int DAT_00032f48, DAT_00032f74;
void snd_sfx_stop(void) { if (DAT_00032f48 && ail_digital_playback_status(DAT_00032f74) == 2) ail_stop_digital_playback(DAT_00032f74); }

/* ---- from build/var/mod/parts/p1c5b0.c */
/* snd_sfx_read_block */
extern int pf_file_read(void *, int, int); extern int *mem_alloc(int); extern int DAT_00032f48;
int *snd_sfx_read_block(int a, int f) { volatile int n; int *p; if (DAT_00032f48) { pf_file_read((void *)&n, 4, f); p = mem_alloc(n + 4); *p = n; pf_file_read(p + 1, n, f); return p; } return 0; }

/* ---- from build/var/mod/parts/p1c608.c */
/* snd_sfx_free_block */
extern int DAT_00032f48;
void snd_sfx_free_block(int p) { if (DAT_00032f48 && p) mem_free((void *)p); }

/* ---- from build/var/mod/parts/p1c62c.c */
/* sound effect module gap functions: enable flag, playing query, two-slot priority queue, flush */
#pragma aux ail_digital_playback_status modify [eax ebx ecx edx];
extern int ail_digital_playback_status(int);
extern int DAT_00032f48, DAT_00032f74; extern unsigned char DAT_00032f78;
struct SFX { int h, b, pri; }; extern struct SFX DAT_00032f50[];
extern void snd_sfx_stop(void), snd_sfx_play(int);
void snd_sfx_set_enabled(unsigned char on)
{
    DAT_00032f78 = on;
    if (DAT_00032f48 && !DAT_00032f78) snd_sfx_stop();
}

/* ---- from build/var/mod/parts/p1c650.c */
/* snd_sfx_set_res_type */
extern int DAT_00032f4c;
void snd_sfx_set_res_type(int v) { DAT_00032f4c = v; }

/* ---- from build/var/mod/parts/p1c660.c */
int snd_sfx_is_playing(void)
{
    if (DAT_00032f48) return ail_digital_playback_status(DAT_00032f74) == 2;
    return 0;
}

/* ---- from build/var/mod/parts/p1c690.c */
void snd_sfx_queue(int h, int b, int slot, int pri)
{
    int ok;
    if (DAT_00032f48) {
        ok = 1;
        if (DAT_00032f50[slot].h != -1 && DAT_00032f50[slot].pri < pri) ok = 0;
        if (ok) {
            DAT_00032f50[slot].h = h;
            DAT_00032f50[slot].b = b;
            DAT_00032f50[slot].pri = pri;
        }
    }
}

/* ---- from build/var/mod/parts/p1c6f0.c */
void snd_sfx_queue_pan_stub(void)
{
}

/* ---- from build/var/mod/parts/p1c6f8.c */
void snd_sfx_flush_queue(void)
{
    if (DAT_00032f48) {
        if (DAT_00032f50[0].h != -1 && DAT_00032f50[1].h != -1) {
            if (DAT_00032f50[0].pri < DAT_00032f50[1].pri) snd_sfx_play(DAT_00032f50[0].h);
            else snd_sfx_play(DAT_00032f50[1].h);
            DAT_00032f50[1].h = -1;
            DAT_00032f50[0].h = -1;
        } else if (DAT_00032f50[0].h != -1) {
            snd_sfx_play(DAT_00032f50[0].h);
            DAT_00032f50[0].h = -1;
        } else if (DAT_00032f50[1].h != -1) {
            snd_sfx_play(DAT_00032f50[1].h);
            DAT_00032f50[1].h = -1;
        }
    }
}

/* ---- module data _DATA 00032f48-00032f88 (docs/data/dataown.CODE1.csv: inferred (ref; shared by m184d0 m1b060 m1c2d0 m1cef0)), generated by tools/data2c.py */
int DAT_00032f48 = 0;
int DAT_00032f4c = 0;
struct SFX DAT_00032f50[2] = { -1, -1, -1, -1, -1, -1 };
void *DAT_00032f68 = 0;
int DAT_00032f6c = 0;
unsigned short DAT_00032f70 = 0;
unsigned char DAT_00032f72[2] = { 0x20, 0x75 };   /* bytes before the next name (alignment in the original: compiler buffer contents; STANDIN) */
int DAT_00032f74 = 0;
char DAT_00032f78 = 1;
unsigned char DAT_00032f79[15] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources */
/* ---- end of module data _DATA */
