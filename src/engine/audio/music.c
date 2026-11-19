/* @modular CODE1 */
extern struct SNDCFG *g_snd_cfg;
/* @fragment CODE1:m1b060:3 */
#include "c1ail.h"
#include "c1eng.h"
#include "c1pf.h"
#include "c1snd.h"
/* Music playback (Miles AIL/32 XMIDI sequencer; the CODE.1 copy of the module that CODE.2 has too): driver loading,
   song groups, per-song sequence slots, volume, tempo, fades. A "group" is one resource holding the XMIDI
   sequences of a scene; it is copied into g_snd_seq_buf and its songs (0..7) are registered on demand as sequence
   slots with their own state buffer.
   Entry points: snd_music_init, snd_music_shutdown, snd_music_play, snd_music_play_fade, snd_music_start,
   snd_music_switch, snd_music_stop, snd_music_fade_out, snd_music_set_volume, snd_music_set_enabled. */

#include "codes.h"
#define SND_SEQ_BUF_SIZE 0xc800     /* size of the DOS-memory buffer that holds the current group */
#define TIMBRE_ENTRY_SIZE 6         /* timbre bank directory entry: patch, bank, 32-bit offset */
#define AIL_SEQ_FREE 0              /* AIL sequence status: slot free */
#define AIL_SEQ_DONE 2              /* AIL sequence status: finished playing */

/* Load the timbre bank file SAMPLE.AD (FM instrument patches) into memory (g_snd_timbre_bank) and mark it loaded.
   Terminates the program through sys_fatal when the file is missing. */
#include <string.h>
/* @modular CODE2 */
#include "farproc.h"
extern char *g_snd_cfg;
/* @fragment CODE2:m38210:3 */
#include "c2ail.h"
#include "c2pf.h"
#include "c2snd.h"
/* Music playback (Miles AIL/32 XMIDI sequencer): driver loading, song groups, per-song sequence slots, volume,
   tempo, fades. A "group" is one resource holding the XMIDI sequences of a scene; it is copied into g_snd_seq_buf
   and its songs (0..7) are registered on demand as sequence slots with their own state buffer.
   Entry points: snd_music_init, snd_music_shutdown, snd_music_play, snd_music_play_fade, snd_music_start,
   snd_music_switch, snd_music_stop, snd_music_fade_out, snd_music_set_volume, snd_music_set_enabled. */

/* Number of sequence slots (songs per group). */
#include "codes.h"

/* Load the timbre bank file SAMPLE.AD (FM instrument patches, "GTL" format) into memory (g_snd_timbre_bank) and mark
   it loaded. Terminates the program through sys_fatal when the file is missing. */
#include <string.h>
/* @fragment CODE1:m1b060:4 CODE2:m38210:4 */
#include <stdio.h>
extern int pf_file_size(char *), pf_file_open_read(char *); extern void *mem_alloc(int);
/* @fragment CODE1:m1b060:5 */
extern void pf_file_read(void *, int, int);
/* @fragment CODE2:m38210:5 */
extern void sys_fatal(char *), pf_file_close(int); extern int pf_file_read(void *, unsigned, int);
/* @fragment CODE1:m1b060:6 CODE2:m38210:6 */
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
/* @fragment CODE1:m1b060:7 */

/* STANDIN: pf_file_read is re-typed here (result int) to reproduce the original code generation. */
#define pf_file_read ((int (*)(void *, int, int))pf_file_read)
/* Driver info as returned by ail_describe_driver. */
struct DRVINFO { int min_api_version, type; };
/* The sound configuration record (from SOUND.CFG); only the music device word at +0x32 is used here. */
struct SNDCFG { char pad[0x32]; short mode; };
extern void *pf_dosmem_alloc(int, int *, unsigned short *), *mem_alloc(int), *lx_load(void *, int, int);
extern int pf_file_size(char *);
/* @fragment CODE2:m38210:7 */

/* The sound library entry points are cdecl (ebx not preserved); that decides the register layout. */

struct DRVINFO { int min_api_version, type; };
struct SNDCFG { char pad[0x32]; short mode; };
extern void *pf_dosmem_alloc(int, int *, unsigned short *), *mem_alloc(int), *ail_lx_load(void *, int, int);
extern int pf_file_open_read(char *), pf_file_size(char *), ail_register_driver(void *), ail_state_table_size_decl(int), ail_timbre_cache_size_decl(int);
/* @fragment CODE1:m1b060:8 CODE2:m38210:8 */
extern struct DRVINFO *ail_describe_driver(int);
/* @fragment CODE1:m1b060:9 */
extern void pf_dosmem_free(int), mem_free(void *);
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
/* @fragment CODE2:m38210:9 */
extern int pf_file_read(void *, unsigned, int); extern void pf_file_close(int), mem_free(void *), ail_startup(void), ail_shutdown(int), ail_init_driver(int, int, int, int, int), ail_define_timbre_cache_decl(int, void *, int);
/* @fragment CODE1:m1b060:10 CODE2:m38210:10 */
extern int g_snd_state_buf_seg[];
extern unsigned short g_snd_state_buf_sel[];
extern void *g_snd_state_buf[];
/* @fragment CODE1:m1b060:11 */
extern struct SNDCFG *g_cfg, *g_snd_cfg;
/* Load the music driver file `name`, initialise the sound card (io_addr, irq, dma, drq from the setup program),
   allocate the DOS-memory sequence buffer, one state buffer per song slot and the timbre cache, and load SAMPLE.AD
   when the configured device needs a timbre bank (device not 0 and not 3). Sets g_snd_music_ready on success; on
   failure everything is released again. Shares the AIL startup with the sound effects (g_snd_sfx_ready).
   NOTE (original behaviour): the cleanup after a failed timbre-cache allocation frees g_snd_state_buf_sel[i] with
   `i` never assigned, so it frees one arbitrary entry eight times instead of all eight. */
void snd_music_init(char *name, int io_addr, int irq, int dma, int drq)
{
    int fd; int k; int j; int i; void *file_image; void *driver_code;
    if (g_snd_music_ready) return;
    if ((g_snd_seq_buf = pf_dosmem_alloc(SND_SEQ_BUF_SIZE, &g_snd_seq_buf_seg, &g_snd_seq_buf_sel)) == 0) return;
    fd = pf_file_open_read(name);
    if (fd == -1) {
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    file_image = mem_alloc(pf_file_size(name));
    if (!file_image) {
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    pf_file_read(file_image, pf_file_size(name), fd);
    pf_file_close(fd);
    driver_code = lx_load(file_image, 5, 0);
    if (!driver_code) {
        pf_dosmem_free(g_snd_seq_buf_sel);
        mem_free(file_image);
        return;
    }
    mem_free(file_image);
    if (!g_snd_sfx_ready) ail_startup();
    g_snd_music_driver = ail_register_driver(driver_code);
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
    if (!ail_detect_device(g_snd_music_driver, io_addr, irq, dma, drq)) {
        if (!g_snd_sfx_ready) ail_shutdown(0);
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    ail_init_driver(g_snd_music_driver, io_addr, irq, dma, drq);
    g_snd_state_size = ail_state_table_size(g_snd_music_driver);
    if (g_snd_state_size)
        for (k = 0; k < SND_SONG_SLOTS; k++)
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
            for (j = 0; j < SND_SONG_SLOTS; j++) pf_dosmem_free(g_snd_state_buf_sel[i]);
            pf_dosmem_free(g_snd_seq_buf_sel);
            return;
        }
        ail_define_timbre_cache(g_snd_music_driver, g_snd_timbre_cache, g_snd_timbre_cache_size);
    }
    g_snd_cfg = g_cfg;
    if (g_cfg->mode && g_cfg->mode != 3) snd_music_load_timbres();
    g_snd_music_ready = 1;
}
/* @fragment CODE2:m38210:11 */
extern char *g_cfg;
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
/* Load the music driver file `name`, initialise the sound card (io_addr, irq, dma, drq from the setup program),
   allocate the DOS-memory sequence buffer, one state buffer per song slot and the timbre cache, and load SAMPLE.AD
   when the configured device needs a timbre bank (device not 0 and not 3). Sets g_snd_music_ready on success; on
   failure everything is released again. Shares the AIL startup with the sound effects (g_snd_sfx_ready).
   NOTE (original behaviour): the cleanup after a failed timbre-cache allocation frees g_snd_state_buf_sel[i] with
   `i` never assigned, so it frees one arbitrary (stale register) entry eight times instead of all eight. */
void snd_music_init(char *name, int io_addr, int irq, int dma, int drq)
{
    int fd; int k; int j; int i; void *file_image; void *driver_code;
    if (g_snd_music_ready) return;
    if ((g_snd_seq_buf = pf_dosmem_alloc(0xc800, &g_snd_seq_buf_seg, &g_snd_seq_buf_sel)) == 0) return;
    fd = pf_file_open_read(name);
    if (fd == -1) {
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    file_image = mem_alloc(pf_file_size(name));
    if (!file_image) {
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    pf_file_read(file_image, pf_file_size(name), fd);
    pf_file_close(fd);
    driver_code = ail_lx_load(file_image, 5, 0);
    if (!driver_code) {
        pf_dosmem_free(g_snd_seq_buf_sel);
        mem_free(file_image);
        return;
    }
    mem_free(file_image);
    if (!g_snd_sfx_ready) ail_startup();
    g_snd_music_driver = ail_register_driver(driver_code);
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
    if (!ail_detect_device(g_snd_music_driver, io_addr, irq, dma, drq)) {
        if (!g_snd_sfx_ready) ail_shutdown(0);
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    ail_init_driver(g_snd_music_driver, io_addr, irq, dma, drq);
    g_snd_state_size = ail_state_table_size_decl(g_snd_music_driver);
    if (g_snd_state_size)
        for (k = 0; k < SND_SONG_SLOTS; k++)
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
            for (j = 0; j < SND_SONG_SLOTS; j++) pf_dosmem_free(g_snd_state_buf_sel[i]);
            pf_dosmem_free(g_snd_seq_buf_sel);
            return;
        }
        ail_define_timbre_cache_decl(g_snd_music_driver, g_snd_timbre_cache, g_snd_timbre_cache_size);
    }
    g_snd_cfg = g_cfg;
    if (((struct SNDCFG *)g_snd_cfg)->mode && ((struct SNDCFG *)g_snd_cfg)->mode != 3) snd_music_load_timbres();
    g_snd_music_ready = 1;
}
/* @fragment CODE1:m1b060:12 */

#undef pf_file_read
/* Stop the music, release all songs and the driver handle, free the DOS-memory buffers and the timbre bank. */
extern void pf_dosmem_free(int), mem_free(void *);
#pragma aux ail_release_driver_handle modify [eax ebx ecx edx];
extern int g_snd_music_ready, g_snd_music_driver, g_snd_timbre_cache_size, g_snd_state_size; extern unsigned short g_snd_timbre_cache_sel, g_snd_state_buf_sel[], g_snd_seq_buf_sel; extern unsigned char g_snd_timbres_loaded; extern void *g_snd_timbre_bank;
void snd_music_shutdown(void) { int k; if (g_snd_music_ready) { snd_music_stop(); snd_music_release_all(); ail_release_driver_handle(g_snd_music_driver); if (g_snd_timbre_cache_size) pf_dosmem_free(g_snd_timbre_cache_sel); if (g_snd_state_size) for (k = 0; k < SND_SONG_SLOTS; k++) pf_dosmem_free(g_snd_state_buf_sel[k]); pf_dosmem_free(g_snd_seq_buf_sel); if (g_snd_timbres_loaded) { mem_free(g_snd_timbre_bank); g_snd_timbres_loaded = 0; } g_snd_music_ready = 0; } }
/* @fragment CODE2:m38210:12 */

#include "snd.h"
#include <string.h>

#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern void *g_snd_sfx_buf; extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;
void snd_sfx_play(int);

/* Stop the music, release all songs and the driver handle, free the DOS-memory buffers and the timbre bank. */
void snd_music_shutdown(void)
{
    int k;
    if (g_snd_music_ready) {
        snd_music_stop();
        snd_music_release_all();
        ail_release_driver_handle(g_snd_music_driver);
        if (g_snd_timbre_cache_size) pf_dosmem_free(g_snd_timbre_cache_sel);
        if (g_snd_state_size) for (k = 0; k < SND_SONG_SLOTS; k++) pf_dosmem_free(g_snd_state_buf_sel[k]);
        pf_dosmem_free(g_snd_seq_buf_sel);
        if (g_snd_timbres_loaded) { mem_free(g_snd_timbre_bank); g_snd_timbres_loaded = 0; }
        g_snd_music_ready = 0;
    }
}
/* @fragment CODE1:m1b060:13 */

/* STANDIN: the timbre bank pointer is viewed as signed char * to reproduce the original code generation. */
#define g_snd_timbre_bank (*(signed char **)&g_snd_timbre_bank)
/* Look up the timbre (bank, patch) in the directory at the start of the timbre bank: 6-byte entries (patch, bank,
   32-bit offset), ended by bank -1. Returns the address of the timbre data, or 0 when it is not in the file. */
char *snd_music_find_timbre(unsigned short bank, unsigned short patch) { int k; signed char *entry, *directory = g_snd_timbre_bank; for (k = 0; (entry = directory + k * TIMBRE_ENTRY_SIZE)[1] != -1; k++) if (entry[1] == bank && entry[0] == patch) return *(int *)(entry + 2) + (char *)g_snd_timbre_bank; return 0; }
/* @fragment CODE2:m38210:13 */

/* Look up the timbre (bank, patch) in the directory at the start of the timbre bank: 6-byte entries (patch, bank,
   32-bit offset), ended by bank -1. Returns the address of the timbre data, or 0 when it is not in the file. */
char *snd_music_find_timbre(unsigned short bank, unsigned short patch)
{
    signed char *entry;
    for (entry = ((signed char *)g_snd_timbre_bank); entry[1] != -1; entry += 6)
        if (entry[1] == bank && entry[0] == patch) return (char *)((signed char *)g_snd_timbre_bank) + *(int *)(entry + 2);
    return 0;
}
/* @fragment CODE1:m1b060:14 */

#undef g_snd_timbre_bank
/* STANDIN: pf_file_read is re-typed here (result int) to reproduce the original code generation. */
#define pf_file_read ((int (*)(void *, int, int))pf_file_read)
/* Read a block stored as a 4-byte length followed by that many bytes from file `fd` into a new heap buffer (length
   kept in its first 4 bytes). Returns 0 when music is not ready. The first parameter is unused.
   STANDIN: `length` is volatile, only to reproduce the original code generation. */
extern int *mem_alloc(int); extern int g_snd_music_ready;
int *snd_music_read_block(int unused, int fd) { volatile int length; int *block; if (g_snd_music_ready) { pf_file_read((void *)&length, 4, fd); block = mem_alloc(length + 4); *block = length; pf_file_read(block + 1, length, fd); return block; } return 0; }
/* @fragment CODE2:m38210:14 */

extern void *mem_alloc(int);

/* Read a block stored as a 4-byte length followed by that many bytes from file `fd` into a new heap buffer (length
   kept in its first 4 bytes). Returns 0 when music is not ready. Same as snd_sfx_read_block; the first parameter is
   unused. */
void *snd_music_read_block(int unused, int fd)
{
    int length; void *block;
    if (g_snd_music_ready) {
        pf_file_read(&length, 4, fd);
        block = mem_alloc(length + 4);
        *(int *)block = length;
        pf_file_read((char *)block + 4, length, fd);
        return block;
    }
    return 0;
}
/* @fragment CODE1:m1b060:15 */

#undef pf_file_read
/* STANDIN: mem_free is re-typed here (block passed as int) to reproduce the original code generation. */
#define mem_free ((void (*)(int))mem_free)
/* Free a block made by snd_music_read_block (only when music is ready). */
void snd_music_free_block(int block) { if (g_snd_music_ready && block) mem_free(block); }
/* @fragment CODE2:m38210:15 */

/* Free a block made by snd_music_read_block (only when music is ready). */
void snd_music_free_block(void *block) { if (g_snd_music_ready && block) mem_free(block); }
/* @fragment CODE1:m1b060:16 */

#undef mem_free
/* STANDIN: the configuration pointers are viewed as char * so that the device word is read at byte offset 0x32. */
#define g_cfg (*(char **)&g_cfg)
#define g_snd_cfg (*(char **)&g_snd_cfg)
/* Music volume as sent to the driver: the user volume (0..100), scaled to 90% (rounded) when the configured music
   device (config word +0x32) is 3. */
int snd_music_volume_scaled(void) { int volume; g_snd_cfg = g_cfg; if (*(short *)(g_cfg + 0x32) == 3) volume = (g_snd_music_volume * 0x5a + 0x32) / 100; else volume = g_snd_music_volume; return volume; }
/* @fragment CODE2:m38210:16 */

/* Music volume as sent to the driver: the user volume (0..100), scaled to 90% (rounded) when the configured music
   device (config byte +0x32) is 3. */

int snd_music_volume_scaled(void)
{
    g_snd_cfg = g_cfg;
    if (*(short *)(g_cfg + 0x32) == 3) return (g_snd_music_volume * 0x5a + 0x32) / 100;
    return g_snd_music_volume;
}
/* @fragment CODE1:m1b060:17 */

#undef g_cfg
#undef g_snd_cfg
/* STANDIN: the sequence buffer and the state buffer table are viewed as int / int[] so that they pass as ints, as in the original. */
#define g_snd_seq_buf (*(int *)&g_snd_seq_buf)
#define g_snd_state_buf ((int *)g_snd_state_buf)
/* Register song slot `k` of the current group with the driver (once) and install every timbre the sequence asks for
   from the timbre bank. When a requested timbre is missing from the bank the song stays unloaded (the request is
   copied into an int first: STANDIN, to reproduce the original code generation). */
extern int ail_register_sequence(int, int, int, int, int); extern unsigned short ail_timbre_request(int, int); extern void ail_install_timbre(int, int, int, int); extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[]; extern unsigned char g_snd_song_loaded[], g_snd_timbres_loaded;
void snd_music_load_song(int k) { unsigned short request; int timbre, request_copy; unsigned short bank, patch; if (g_snd_music_ready && !g_snd_song_loaded[k]) { if ((g_snd_song_handle[k] = ail_register_sequence(g_snd_music_driver, g_snd_seq_buf, k, g_snd_state_buf[k], 0)) != -1) { if (g_snd_timbres_loaded) while ((request = ail_timbre_request(g_snd_music_driver, g_snd_song_handle[k])) != 0xffff) { request_copy = request; bank = request_copy / 256; patch = request_copy % 256; timbre = snd_music_find_timbre(bank, patch); if (!timbre) return; ail_install_timbre(g_snd_music_driver, bank, patch, timbre); } g_snd_song_loaded[k] = 1; } } }
/* @fragment CODE2:m38210:17 */

#include "snd.h"
/* Register song slot `k` of the current group with the driver (once) and install every timbre the sequence asks for
   from the timbre bank. When a requested timbre is missing from the bank the song stays unloaded. */
void snd_music_load_song(int k)
{
    unsigned short bank, patch; int request, timbre;
    if (g_snd_music_ready && g_snd_song_loaded[k] == 0) {
        g_snd_song_handle[k] = ail_register_sequence(g_snd_music_driver, g_snd_seq_buf, k, g_snd_state_buf[k], 0);
        if (g_snd_song_handle[k] != -1) {
            if (g_snd_timbres_loaded) {
                while ((request = (unsigned short)ail_timbre_request(g_snd_music_driver, g_snd_song_handle[k])) != 0xffff) {
                    bank = request / 256;
                    patch = request % 256;
                    timbre = snd_music_find_timbre(bank, patch);
                    if (timbre == 0) return;
                    ail_install_timbre(g_snd_music_driver, bank, patch, timbre);
                }
            }
            g_snd_song_loaded[k] = 1;
        }
    }
}
/* @fragment CODE1:m1b060:18 */

#undef g_snd_seq_buf
#undef g_snd_state_buf
#pragma aux ail_release_sequence_handle modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_volume modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_tempo modify [eax ebx ecx edx];
#pragma aux ail_start_sequence modify [eax ebx ecx edx];
#pragma aux ail_resume_sequence modify [eax ebx ecx edx];
#pragma aux ail_sequence_volume modify [eax ebx ecx edx];
#pragma aux ail_sequence_status modify [eax ebx ecx edx];


extern int g_snd_song_handle[];
extern unsigned char g_snd_song_loaded[];

extern struct SNDCFG *g_cfg;


extern int *res_get(int, int);
void *memmove(void *, const void *, unsigned);
/* Give the sequence handle of song slot `k` back to the driver. */
void snd_music_release_song(int k)
{
    if (g_snd_music_ready) ail_release_sequence_handle(g_snd_music_driver, g_snd_song_handle[k]);
}
/* @fragment CODE2:m38210:18 */

#include "snd.h"
/* Give the sequence handle of song slot `k` back to the driver. */
void snd_music_release_song(int k) { if (g_snd_music_ready) ail_release_sequence_handle(g_snd_music_driver, g_snd_song_handle[k]); }
/* @fragment CODE1:m1b060:19 */

/* Release every loaded song slot whose sequence is not currently playing (status 0 = free, 2 = done) and mark all
   slots unloaded. */
extern int ail_sequence_status(int, int); extern void ail_release_sequence_handle(int, int);
#pragma aux ail_sequence_status modify [eax ebx ecx edx];
#pragma aux ail_release_sequence_handle modify [eax ebx ecx edx];
extern int g_snd_music_ready, g_snd_music_driver, g_snd_song_handle[]; extern unsigned char g_snd_song_loaded[];
void snd_music_release_all(void) { int k, status; if (g_snd_music_ready) { for (k = 0; k < SND_SONG_SLOTS; k++) if (g_snd_song_loaded[k]) { status = ail_sequence_status(g_snd_music_driver, g_snd_song_handle[k]); if (status == AIL_SEQ_FREE || status == AIL_SEQ_DONE) ail_release_sequence_handle(g_snd_music_driver, g_snd_song_handle[k]); g_snd_song_loaded[k] = 0; } } }
/* @fragment CODE2:m38210:19 */

#include "snd.h"
#include <string.h>

#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern void *g_snd_sfx_buf; extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;
void snd_sfx_play(int);

/* Release every loaded song slot whose sequence is not currently playing (status 0 = free, 2 = done) and mark all
   slots unloaded. */
void snd_music_release_all(void)
{
    int k;
    if (g_snd_music_ready) {
        for (k = 0; k < SND_SONG_SLOTS; k++) {
            if (g_snd_song_loaded[k]) {
                int status = ail_sequence_status(g_snd_music_driver, g_snd_song_handle[k]);
                if (status == 0 || status == 2) ail_release_sequence_handle(g_snd_music_driver, g_snd_song_handle[k]);
                g_snd_song_loaded[k] = 0;
            }
        }
    }
}
/* @fragment CODE1:m1b060:20 CODE2:m38210:20 */

/* Select the resource type that holds the song groups. */
void snd_music_set_res_type(int res_type) { g_snd_music_res_type = res_type; }
/* @fragment CODE1:m1b060:21 */

/* Set the resource id offset of the alternate song groups used for music devices 3 and 4. */
void snd_music_set_alt_offset(int offset)
{
    g_snd_music_alt_offset = offset;
}
/* @fragment CODE2:m38210:21 */

/* Set the resource id offset of the alternate song groups used for music devices 3 and 4. */
void snd_music_set_alt_offset(int offset) { g_snd_music_alt_offset = offset; }
/* @fragment CODE1:m1b060:22 */

/* Start song `k` of the current group at the music volume, unless music is off or it already plays. The previous
   song is stopped and the new one registered first. */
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
/* @fragment CODE2:m38210:22 */

extern int ail_sequence_status(int, int); extern void ail_stop_sequence(int, int), ail_start_sequence(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int);
#pragma aux ail_sequence_status modify [eax ebx ecx edx];
#pragma aux ail_stop_sequence modify [eax ebx ecx edx];
#pragma aux ail_start_sequence modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_volume modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_tempo modify [eax ebx ecx edx];
extern int g_snd_song_handle[];

/* Start song `k` of the current group at the music volume, unless music is off or it already plays. The previous
   song is stopped and the new one registered first. */
void snd_music_start(int k)
{
    int vol;
    if (!g_snd_music_ready || !g_snd_music_enabled || k == g_snd_cur_song) return;
    snd_music_stop();
    snd_music_load_song(k);
    g_snd_cur_song = k;
    g_snd_cur_handle = g_snd_song_handle[k];
    if (g_snd_cur_handle == -1 || k == -1) return;
    g_snd_cfg = g_cfg;
    if (*(short *)(g_cfg + 0x32) == 3) vol = (g_snd_music_volume * 0x5a + 0x32) / 100;
    else vol = g_snd_music_volume;
    ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, vol, 0);
    ail_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0);
    ail_start_sequence(g_snd_music_driver, g_snd_cur_handle);
}
/* @fragment CODE1:m1b060:23 */

/* Start song `song` silently and fade it in to the music volume over `fade_time` (driver ticks; 0 = at once). */
#pragma aux ail_set_sequence_tempo modify [eax ebx ecx edx];
extern int g_snd_music_ready, g_snd_cur_song, g_snd_cur_handle, g_snd_song_handle[], g_snd_music_tempo, g_snd_music_driver; extern unsigned char g_snd_music_enabled;
void snd_music_start_fade_in(int song, int fade_time) { if (g_snd_music_ready && g_snd_music_enabled && song != g_snd_cur_song) { snd_music_stop(); snd_music_load_song(song); g_snd_cur_handle = g_snd_song_handle[song]; g_snd_cur_song = song; if (g_snd_cur_handle != -1 && g_snd_cur_song != -1) { ail_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0); ail_start_sequence(g_snd_music_driver, g_snd_cur_handle); ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, 0); ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, snd_music_volume_scaled(), fade_time); } } }
/* @fragment CODE2:m38210:23 */

extern int ail_sequence_status(int, int); extern void ail_stop_sequence(int, int), ail_start_sequence(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int);
#pragma aux ail_sequence_status modify [eax ebx ecx edx];
#pragma aux ail_stop_sequence modify [eax ebx ecx edx];
#pragma aux ail_start_sequence modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_volume modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_tempo modify [eax ebx ecx edx];
extern int g_snd_song_handle[];

/* Start song `k` silently and fade it in to the music volume over `fade_time` (driver ticks; 0 = at once). */
void snd_music_start_fade_in(int k, int fade_time)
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
    g_snd_cfg = g_cfg;
    if (*(short *)(g_cfg + 0x32) == 3) vol = (g_snd_music_volume * 0x5a + 0x32) / 100;
    else vol = g_snd_music_volume;
    ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, vol, fade_time);
}
/* @fragment CODE1:m1b060:24 */

/* Switch to song `k`: a song not yet loaded fades in through snd_music_start_fade_in; a loaded one is resumed at
   the music volume, or from silence fading in over `fade_time` when that is nonzero. */
void snd_music_switch(int k, int fade_time)
{
    if (g_snd_music_ready && g_snd_music_enabled && k != g_snd_cur_song) {
        snd_music_stop();
        g_snd_cur_handle = g_snd_song_handle[k];
        g_snd_cur_song = k;
        if (g_snd_cur_handle != -1 && g_snd_cur_song != -1) {
            if (!g_snd_song_loaded[k]) {
                snd_music_start_fade_in(k, fade_time);
                return;
            }
            ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, snd_music_volume_scaled(), 0);
            ail_resume_sequence(g_snd_music_driver, g_snd_cur_handle);
            if (fade_time) {
                ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, 0);
                ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, snd_music_volume_scaled(), fade_time);
            } else ail_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0);
        }
    }
}
/* @fragment CODE2:m38210:24 */

#include "snd.h"

#pragma aux ail_resume_sequence modify [eax ebx ecx edx];

/* Switch to song `k`: a song not yet loaded fades in through snd_music_start_fade_in; a loaded one is resumed at
   the music volume, or from silence fading in over `fade_time` when that is nonzero. */
void snd_music_switch(int k, int fade_time)
{
    int vol;
    if (!g_snd_music_ready || !g_snd_music_enabled || k == g_snd_cur_song) return;
    snd_music_stop();
    g_snd_cur_song = k;
    g_snd_cur_handle = g_snd_song_handle[k];
    if (g_snd_cur_handle == -1 || k == -1) return;
    if (!g_snd_song_loaded[k]) {
        snd_music_start_fade_in(k, fade_time);
        return;
    }
    g_snd_cfg = g_cfg;
    if (*(short *)(g_cfg + 0x32) == 3) vol = (g_snd_music_volume * 0x5a + 0x32) / 100;
    else vol = g_snd_music_volume;
    ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, vol, 0);
    ail_resume_sequence(g_snd_music_driver, g_snd_cur_handle);
    if (fade_time) {
        ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, 0);
        g_snd_cfg = g_cfg;
        if (*(short *)(g_cfg + 0x32) == 3) vol = (g_snd_music_volume * 0x5a + 0x32) / 100;
        else vol = g_snd_music_volume;
        ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, vol, fade_time);
        return;
    }
    ail_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0);
}
/* @fragment CODE1:m1b060:25 */

/* Play song `song` of song group `group` (a resource): stops the music, and when the group is not the current one
   copies its XMIDI data (length-prefixed) into the sequence buffer; music devices 3 and 4 use the alternate group
   g_snd_music_alt_offset higher. Does nothing when music is off. */
void snd_music_play(int group, int song)
{
    int *res_data;
    if (g_snd_music_ready && g_snd_music_enabled) {
        snd_music_stop();
        snd_music_release_all();
        if (g_snd_cur_group != group) {
            if (g_cfg->mode == 3 || g_cfg->mode == 4) res_data = res_get(group + g_snd_music_alt_offset, g_snd_music_res_type);
            else res_data = res_get(group, g_snd_music_res_type);
            memmove(g_snd_seq_buf, res_data + 1, *res_data);
            g_snd_cur_group = group;
        }
        snd_music_start(song);
    }
}
/* @fragment CODE2:m38210:25 */

#include "snd.h"
/* Play song `song` of song group `group` (a resource): stops the music, and when the group is not the current one
   copies its XMIDI data (length-prefixed) into the sequence buffer; music devices 3 and 4 use the alternate group
   g_snd_music_alt_offset higher. Does nothing when music is off. */
void snd_music_play(int group, int song)
{
    int *res_data;
    if (g_snd_music_ready && g_snd_music_enabled) {
        snd_music_stop();
        snd_music_release_all();
        if (g_snd_cur_group != group) {
            if (*(short *)(g_cfg + 0x32) == 3 || *(short *)(g_cfg + 0x32) == 4) res_data = res_get(group + g_snd_music_alt_offset, g_snd_music_res_type);
            else res_data = res_get(group, g_snd_music_res_type);
            memmove(g_snd_seq_buf, res_data + 1, *res_data);
            g_snd_cur_group = group;
        }
        snd_music_start(song);
    }
}
/* @fragment CODE1:m1b060:26 */

/* Stop the current song: halt it if it still plays, then run the silent song 0 and wait until it has finished (so
   the driver is quiet), and forget the current song. */
extern int ail_sequence_status(int, int); extern void ail_stop_sequence(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int), ail_start_sequence(int, int);
/* @fragment CODE2:m38210:26 */

extern int ail_sequence_status(int, int); extern void ail_stop_sequence(int, int), ail_start_sequence(int, int), ail_set_sequence_volume(int, int, int, int), ail_set_sequence_tempo(int, int, int, int);
#pragma aux ail_sequence_status modify [eax ebx ecx edx];
#pragma aux ail_stop_sequence modify [eax ebx ecx edx];
#pragma aux ail_start_sequence modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_volume modify [eax ebx ecx edx];
/* @fragment CODE1:m1b060:27 CODE2:m38210:27 */
#pragma aux ail_set_sequence_tempo modify [eax ebx ecx edx];
extern int g_snd_song_handle[];
/* @fragment CODE1:m1b060:28 */
void snd_music_stop(void) { int status; if (g_snd_music_ready && g_snd_cur_song != -1) { status = ail_sequence_status(g_snd_music_driver, g_snd_cur_handle); if (status != AIL_SEQ_FREE && status != AIL_SEQ_DONE) ail_stop_sequence(g_snd_music_driver, g_snd_cur_handle); snd_music_load_song(0); g_snd_cur_handle = g_snd_song_handle[0]; g_snd_cur_song = 0; if (g_snd_cur_handle != -1) { ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, 0); ail_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0); ail_start_sequence(g_snd_music_driver, g_snd_cur_handle); while (ail_sequence_status(g_snd_music_driver, g_snd_cur_handle) != AIL_SEQ_DONE); } g_snd_cur_song = -1; g_snd_cur_handle = -1; } }
/* @fragment CODE2:m38210:28 */
/* Stop the current song: halt it if it still plays, then run the silent song 0 and wait until it has started (so
   the driver is quiet), and forget the current song. */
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
/* @fragment CODE1:m1b060:29 */

/* Fade the current song out over `fade_time` (driver ticks); a song that is not playing is just forgotten. */
extern int ail_sequence_status(int, int), ail_sequence_volume(int, int); extern void ail_set_sequence_volume(int, int, int, int);
#pragma aux ail_sequence_status modify [eax ebx ecx edx];
#pragma aux ail_sequence_volume modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_volume modify [eax ebx ecx edx];

void snd_music_fade_out(int fade_time) { int status; if (g_snd_music_ready && g_snd_cur_song != -1) { status = ail_sequence_status(g_snd_music_driver, g_snd_cur_handle); if (status == AIL_SEQ_FREE || status == AIL_SEQ_DONE) { g_snd_cur_handle = -1; g_snd_cur_song = -1; } else ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, fade_time); } }
/* @fragment CODE2:m38210:29 */

#include "snd.h"
#include <string.h>

#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern void *g_snd_sfx_buf; extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;
void snd_sfx_play(int);

/* Fade the current song out over `fade_time` (driver ticks); a song that is not playing is just forgotten. */
void snd_music_fade_out(int fade_time)
{
    if (g_snd_music_ready && g_snd_cur_song != -1) {
        int st = ail_sequence_status(g_snd_music_driver, g_snd_cur_handle);
        if (st == 0 || st == 2) { g_snd_cur_handle = -1; g_snd_cur_song = -1; }
        else ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, fade_time);
    }
}
/* @fragment CODE1:m1b060:30 */

/* Stop the current song and fade in song `k` of the current group over `fade_time`. */
void snd_music_fade_to_song(int k, int fade_time)
{
    if (g_snd_music_ready && g_snd_music_enabled) {
        snd_music_stop();
        snd_music_start_fade_in(k, fade_time);
    }
}
/* @fragment CODE2:m38210:30 */

extern int g_snd_music_ready; extern unsigned char g_snd_music_enabled; 
/* Stop the current song and fade in song `k` of the current group over `fade_time`. */
void snd_music_fade_to_song(int k, int fade_time)
{
    if (g_snd_music_ready && g_snd_music_enabled) {
        snd_music_stop();
        snd_music_start_fade_in(k, fade_time);
    }
}
/* @fragment CODE1:m1b060:31 */

/* STANDIN: the configuration pointer is viewed as char * so that the device word is read at byte offset 0x32. */
#define g_cfg (*(char **)&g_cfg)
/* Like snd_music_play, but song `song` of group `group` fades in over `fade_time`. */
void *memmove(void *, const void *, unsigned);  extern int *res_get(int, int); extern int g_snd_music_ready, g_snd_cur_group, g_snd_music_alt_offset, g_snd_music_res_type; extern unsigned char g_snd_music_enabled;  extern void *g_snd_seq_buf;
void snd_music_play_fade(int group, int song, int fade_time) { int *res_data; if (g_snd_music_ready && g_snd_music_enabled) { snd_music_stop(); snd_music_release_all(); if (g_snd_cur_group != group) { if (*(short *)(g_cfg + 0x32) == 3 || *(short *)(g_cfg + 0x32) == 4) res_data = res_get(group + g_snd_music_alt_offset, g_snd_music_res_type); else res_data = res_get(group, g_snd_music_res_type); memmove(g_snd_seq_buf, res_data + 1, *res_data); g_snd_cur_group = group; } snd_music_start_fade_in(song, fade_time); } }
/* @fragment CODE2:m38210:31 */

/* Like snd_music_play, but song `song` of group `group` fades in over `fade_time`. */
void snd_music_play_fade(int group, int song, int fade_time)
{
    int *res_data;
    if (g_snd_music_ready && g_snd_music_enabled) {
        snd_music_stop();
        snd_music_release_all();
        if (g_snd_cur_group != group) {
            if (*(short *)(g_cfg + 0x32) == 3 || *(short *)(g_cfg + 0x32) == 4) res_data = res_get(group + g_snd_music_alt_offset, g_snd_music_res_type);
            else res_data = res_get(group, g_snd_music_res_type);
            memmove(g_snd_seq_buf, res_data + 1, *res_data);
            g_snd_cur_group = group;
        }
        snd_music_start_fade_in(song, fade_time);
    }
}
/* @fragment CODE1:m1b060:32 */

#undef g_cfg
/* Wait until the fade-out of the current song has finished (volume 0), then stop it. */
extern int ail_sequence_status(int, int), ail_sequence_volume(int, int); extern void ail_set_sequence_volume(int, int, int, int);
#pragma aux ail_sequence_status modify [eax ebx ecx edx];
#pragma aux ail_sequence_volume modify [eax ebx ecx edx];
#pragma aux ail_set_sequence_volume modify [eax ebx ecx edx];

void snd_music_wait_fade(void) { int status; if (g_snd_music_ready && g_snd_cur_song != -1) { status = ail_sequence_status(g_snd_music_driver, g_snd_cur_handle); if (status == AIL_SEQ_FREE || status == AIL_SEQ_DONE) { g_snd_cur_song = -1; g_snd_cur_handle = -1; } else { while (ail_sequence_volume(g_snd_music_driver, g_snd_cur_handle)); snd_music_stop(); } } }
/* @fragment CODE2:m38210:32 */

#include "snd.h"
#include <string.h>

#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern void *g_snd_sfx_buf; extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;
void snd_sfx_play(int);

/* Wait until the fade-out of the current song has finished (volume 0), then stop it. */
void snd_music_wait_fade(void)
{
    if (g_snd_music_ready && g_snd_cur_song != -1) {
        int st = ail_sequence_status(g_snd_music_driver, g_snd_cur_handle);
        if (st == 0 || st == 2) { g_snd_cur_song = -1; g_snd_cur_handle = -1; return; }
        while (ail_sequence_volume(g_snd_music_driver, g_snd_cur_handle)) ;
        snd_music_stop();
    }
}
/* @fragment CODE1:m1b060:33 */

/* Set the music volume (0..100); when a song plays at full sequence volume the driver is told the new value too
   (scaled as in snd_music_volume_scaled). */
void snd_music_set_volume(int volume)
{
    if (g_snd_music_volume != volume) {
        g_snd_music_volume = volume;
        if (g_snd_music_ready && g_snd_cur_song != -1 && ail_sequence_volume(g_snd_music_driver, g_snd_cur_handle) == 100) ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, snd_music_volume_scaled(), 0);
    }
}
/* @fragment CODE2:m38210:33 */

#include "snd.h"

/* Set the music volume (0..100); when a song plays at full sequence volume the driver is told the new value too
   (scaled as in snd_music_volume_scaled). */
void snd_music_set_volume(int volume)
{
    int vol;
    if (g_snd_music_volume == volume) return;
    g_snd_music_volume = volume;
    if (g_snd_music_ready && g_snd_cur_song != -1 && ail_sequence_volume(g_snd_music_driver, g_snd_cur_handle) == 0x64) {
        g_snd_cfg = g_cfg;
        if (*(short *)(g_cfg + 0x32) == 3) vol = (g_snd_music_volume * 0x5a + 0x32) / 100;
        else vol = g_snd_music_volume;
        ail_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, vol, 0);
    }
}
/* @fragment CODE1:m1b060:34 */

/* Set the music tempo (percent, 100 = as composed); applied to the current song at once. */
void snd_music_set_tempo(int tempo)
{
    if (g_snd_music_tempo != tempo) {
        g_snd_music_tempo = tempo;
        if (g_snd_music_ready && g_snd_cur_song != -1) ail_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, tempo, 0);
    }
}
/* @fragment CODE2:m38210:34 */

#include "snd.h"
#include <string.h>

#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern void *g_snd_sfx_buf; extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;
void snd_sfx_play(int);

/* Set the music tempo (percent, 100 = as composed); applied to the current song at once. */
void snd_music_set_tempo(int tempo)
{
    if (tempo != g_snd_music_tempo) {
        g_snd_music_tempo = tempo;
        if (g_snd_music_ready && g_snd_cur_song != -1) ail_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, tempo, 0);
    }
}
/* @fragment CODE1:m1b060:35 CODE2:m38210:35 */

/* Current song slot, -1 when none. */
int snd_music_get_song(void) { return g_snd_cur_song; }

/* Current song group (resource id), -1 when none loaded. */
int snd_music_get_group(void) { return g_snd_cur_group; }
/* @fragment CODE1:m1b060:36 */

/* 1 while the current song is playing or paused (sequence status 0 or 2), otherwise the raw status or 0. */
int snd_music_is_active(void)
{
    int result, status;
    result = 0;
    if (g_snd_music_ready && g_snd_cur_song != -1) {
        status = result = ail_sequence_status(g_snd_music_driver, g_snd_cur_handle);
        if (status == AIL_SEQ_FREE || status == AIL_SEQ_DONE) result = 1;
    }
    return result;
}
/* @fragment CODE2:m38210:36 */

#include "snd.h"
/* 1 while the current song is playing or paused (sequence status 0 or 2), otherwise the raw status or 0. */
int snd_music_is_active(void)
{
    int r = 0;
    if (g_snd_music_ready && g_snd_cur_song != -1) {
        r = ail_sequence_status(g_snd_music_driver, g_snd_cur_handle);
        if (r == 0 || r == 2) r = 1;
    }
    return r;
}
/* @fragment CODE1:m1b060:37 CODE2:m38210:37 */

/* Current music tempo in percent. */
int snd_music_get_tempo(void) { return g_snd_music_tempo; }

/* Current music volume (0..100). */
int snd_music_get_volume(void) { return g_snd_music_volume; }
/* @fragment CODE1:m1b060:38 */

/* Switch music on or off; switching it off stops the current song. */
void snd_music_set_enabled(unsigned char on)
{
    g_snd_music_enabled = on;
    if (g_snd_music_ready && !g_snd_music_enabled) snd_music_stop();
}
/* @fragment CODE2:m38210:38 */

/* Switch music on or off; switching it off stops the current song. */
extern unsigned char g_snd_music_enabled; extern int g_snd_music_ready; 
void snd_music_set_enabled(int on) { g_snd_music_enabled = on; if (g_snd_music_ready && !(unsigned char)on) snd_music_stop(); }
