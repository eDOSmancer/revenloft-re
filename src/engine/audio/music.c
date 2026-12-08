/* @modular CODE1 */
/* @fragment CODE1:m1b060:3 */
#include "c1ail.h"
#include "c1eng.h"
#include "c1pf.h"
#include "c1snd.h"
#include "c1res.h"
/* Music playback (Miles AIL/32 XMIDI sequencer; the CODE.1 copy of the module that CODE.2 has too): driver loading,
   song groups, per-song sequence slots, volume, tempo, fades. A "group" is one resource holding the XMIDI
   sequences of a scene; it is copied into g_snd_seq_buf and its songs (0..7) are registered on demand as sequence
   slots with their own state buffer.
   Entry points: snd_music_init, snd_music_shutdown, snd_music_play, snd_music_play_fade, snd_music_start,
   snd_music_switch, snd_music_stop, snd_music_fade_out, snd_music_set_volume, snd_music_set_enabled. */

#include "codes.h"
#define SND_SEQ_BUF_SIZE 0xc800     /* size of the DOS-memory buffer that holds the current group */
#define TIMBRE_ENTRY_SIZE 6         /* timbre bank directory entry: patch, bank, 32-bit offset */

/* Load the timbre bank file SAMPLE.AD (FM instrument patches) into memory (g_snd_timbre_bank) and mark it loaded.
   Terminates the program through sys_fatal when the file is missing. */
#include <string.h>
/* @modular CODE2 */
/* @fragment CODE2:m38210:3 */
#include "c2ail.h"
#include "c2eng.h"
#include "c2pf.h"
#include "c2snd.h"
#include "c2res.h"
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
/* @fragment CODE1:m1b060:5 */
/* @fragment CODE2:m38210:5 */
extern void pf_file_close(int);
/* @fragment CODE1:m1b060:6 CODE2:m38210:6 */
extern P32T(void) g_snd_timbre_bank; extern unsigned char g_snd_timbres_loaded;
void snd_music_load_timbres(void)
{
    char msg[256]; char name[32]; int size; int fh;
    strcpy(name, "SAMPLE.AD");
    size = pf_file_size(name);
    P32_SET(g_snd_timbre_bank, pf_mem_alloc(size));
    fh = pf_file_open_read(name);
    if (fh == -1) {
        sprintf(msg, "Timber file \"%s\" not found\n", name);
        sys_fatal(msg);
    }
    pf_file_read(P32_GET(g_snd_timbre_bank), size, fh);
    pf_file_close(fh);
    g_snd_timbres_loaded = 1;
}
/* @fragment CODE1:m1b060:7 */

#include "records.h"   /* struct game_config: the configuration record (SOUND.CFG and the program switches) */
/* @fragment CODE2:m38210:7 */

/* The sound library entry points are cdecl (ebx not preserved); that decides the register layout. */

#include "records.h"
extern int pf_audio_state_table_size(int), pf_audio_timbre_cache_size(int);
/* @fragment CODE1:m1b060:8 CODE2:m38210:8 */
extern struct pf_audio_driver_info *pf_audio_describe_driver(int);   /* struct pf_audio_driver_info: pf_audio.h */
/* @fragment CODE1:m1b060:9 */
#pragma aux pf_audio_load_driver modify [eax ebx ecx edx];
#pragma aux pf_audio_startup modify [eax ebx ecx edx];
#pragma aux pf_audio_register_driver modify [eax ebx ecx edx];
#pragma aux pf_audio_shutdown modify [eax ebx ecx edx];
#pragma aux pf_audio_describe_driver modify [eax ebx ecx edx];
#pragma aux pf_audio_detect_device modify [eax ebx ecx edx];
#pragma aux pf_audio_init_driver modify [eax ebx ecx edx];
#pragma aux pf_audio_state_table_size modify [eax ebx ecx edx];
#pragma aux pf_audio_timbre_cache_size modify [eax ebx ecx edx];
#pragma aux pf_audio_define_timbre_cache modify [eax ebx ecx edx];
/* @fragment CODE2:m38210:9 */
extern void pf_file_close(int), pf_mem_free(void *), pf_audio_startup(void), pf_audio_shutdown(int), pf_audio_init_driver(int, int, int, int, int), pf_audio_define_timbre_cache(int, void *, int);
/* @fragment CODE1:m1b060:10 CODE2:m38210:10 */
/* @fragment CODE1:m1b060:11 */
/* Load the music driver file `name`, initialise the sound card (io_addr, irq, dma, drq from the setup program),
   allocate the DOS-memory sequence buffer, one state buffer per song slot and the timbre cache, and load SAMPLE.AD
   when the configured device needs a timbre bank (device not 0 and not 3). Sets g_snd_music_ready on success; on
   failure everything is released again. Shares the AIL startup with the sound effects (g_snd_sfx_ready).
   NOTE (original behaviour): the cleanup after a failed timbre-cache allocation frees g_snd_state_buf_sel[i] with
   `i` never assigned, so it frees one arbitrary entry eight times instead of all eight (B022, kept: the one warning
   of this file under -wx, "'i' has been referenced but never assigned a value"). */
void snd_music_init(char *name, int io_addr, int irq, int dma, int drq)
{
    int fd; int k; int j; int i; void *file_image; void *driver_code;
    if (g_snd_music_ready) return;
    if ((P32_SET(g_snd_seq_buf, pf_dosmem_alloc(SND_SEQ_BUF_SIZE, &g_snd_seq_buf_seg, &g_snd_seq_buf_sel))) == 0) return;
    fd = pf_file_open_read(name);
    if (fd == -1) {
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    file_image = pf_mem_alloc(pf_file_size(name));
    if (!file_image) {
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    pf_file_read(file_image, pf_file_size(name), fd);
    pf_file_close(fd);
    driver_code = pf_audio_load_driver(file_image, 5, 0);
    if (!driver_code) {
        pf_dosmem_free(g_snd_seq_buf_sel);
        pf_mem_free(file_image);
        return;
    }
    pf_mem_free(file_image);
    if (!g_snd_sfx_ready) pf_audio_startup();
    g_snd_music_driver = pf_audio_register_driver(driver_code);
    if (g_snd_music_driver == -1) {
        if (!g_snd_sfx_ready) pf_audio_shutdown(0);
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    if (pf_audio_describe_driver(g_snd_music_driver)->type != 3) {
        if (!g_snd_sfx_ready) pf_audio_shutdown(0);
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    if (!pf_audio_detect_device(g_snd_music_driver, io_addr, irq, dma, drq)) {
        if (!g_snd_sfx_ready) pf_audio_shutdown(0);
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    pf_audio_init_driver(g_snd_music_driver, io_addr, irq, dma, drq);
    g_snd_state_size = pf_audio_state_table_size(g_snd_music_driver);
    if (g_snd_state_size)
        for (k = 0; k < SND_SONG_SLOTS; k++)
            if ((P32_SET(g_snd_state_buf[k], pf_dosmem_alloc(g_snd_state_size, &g_snd_state_buf_seg[k], &g_snd_state_buf_sel[k]))) == 0) {
                if (!g_snd_sfx_ready) pf_audio_shutdown(0);
                for (j = 0; j < k; j++) pf_dosmem_free(g_snd_state_buf_sel[j]);
                pf_dosmem_free(g_snd_seq_buf_sel);
                return;
            }
    g_snd_timbre_cache_size = pf_audio_timbre_cache_size(g_snd_music_driver);
    if (g_snd_timbre_cache_size) {
        if ((P32_SET(g_snd_timbre_cache, pf_dosmem_alloc(g_snd_timbre_cache_size, &g_snd_timbre_cache_seg, &g_snd_timbre_cache_sel))) == 0) {
            if (!g_snd_sfx_ready) pf_audio_shutdown(0);
            for (j = 0; j < SND_SONG_SLOTS; j++) pf_dosmem_free(g_snd_state_buf_sel[i]);
            pf_dosmem_free(g_snd_seq_buf_sel);
            return;
        }
        pf_audio_define_timbre_cache(g_snd_music_driver, P32_GET(g_snd_timbre_cache), g_snd_timbre_cache_size);
    }
    P32_SET(g_snd_cfg, P32_GET(g_cfg));
    if (P32_GET(g_cfg)->mode && P32_GET(g_cfg)->mode != 3) snd_music_load_timbres();
    g_snd_music_ready = 1;
}
/* @fragment CODE2:m38210:11 */
#pragma aux (cdecl) pf_audio_load_driver;
#pragma aux (cdecl) pf_audio_startup;
#pragma aux (cdecl) pf_audio_shutdown;
#pragma aux (cdecl) pf_audio_register_driver;
#pragma aux (cdecl) pf_audio_describe_driver;
#pragma aux (cdecl) pf_audio_detect_device;
#pragma aux (cdecl) pf_audio_init_driver;
#pragma aux (cdecl) pf_audio_state_table_size;
#pragma aux (cdecl) pf_audio_timbre_cache_size;
#pragma aux (cdecl) pf_audio_define_timbre_cache;
/* Load the music driver file `name`, initialise the sound card (io_addr, irq, dma, drq from the setup program),
   allocate the DOS-memory sequence buffer, one state buffer per song slot and the timbre cache, and load SAMPLE.AD
   when the configured device needs a timbre bank (device not 0 and not 3). Sets g_snd_music_ready on success; on
   failure everything is released again. Shares the AIL startup with the sound effects (g_snd_sfx_ready).
   NOTE (original behaviour): the cleanup after a failed timbre-cache allocation frees g_snd_state_buf_sel[i] with
   `i` never assigned, so it frees one arbitrary (stale register) entry eight times instead of all eight (B088, kept:
   the one warning of this file under -wx, "'i' has been referenced but never assigned a value"). */
void snd_music_init(char *name, int io_addr, int irq, int dma, int drq)
{
    int fd; int k; int j; int i; void *file_image; void *driver_code;
    if (g_snd_music_ready) return;
    if ((P32_SET(g_snd_seq_buf, pf_dosmem_alloc(0xc800, &g_snd_seq_buf_seg, &g_snd_seq_buf_sel))) == 0) return;
    fd = pf_file_open_read(name);
    if (fd == -1) {
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    file_image = pf_mem_alloc(pf_file_size(name));
    if (!file_image) {
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    pf_file_read(file_image, pf_file_size(name), fd);
    pf_file_close(fd);
    driver_code = pf_audio_load_driver(file_image, 5, 0);
    if (!driver_code) {
        pf_dosmem_free(g_snd_seq_buf_sel);
        pf_mem_free(file_image);
        return;
    }
    pf_mem_free(file_image);
    if (!g_snd_sfx_ready) pf_audio_startup();
    g_snd_music_driver = pf_audio_register_driver(driver_code);
    if (g_snd_music_driver == -1) {
        if (!g_snd_sfx_ready) pf_audio_shutdown(0);
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    if (pf_audio_describe_driver(g_snd_music_driver)->type != 3) {
        if (!g_snd_sfx_ready) pf_audio_shutdown(0);
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    if (!pf_audio_detect_device(g_snd_music_driver, io_addr, irq, dma, drq)) {
        if (!g_snd_sfx_ready) pf_audio_shutdown(0);
        pf_dosmem_free(g_snd_seq_buf_sel);
        return;
    }
    pf_audio_init_driver(g_snd_music_driver, io_addr, irq, dma, drq);
    g_snd_state_size = pf_audio_state_table_size(g_snd_music_driver);
    if (g_snd_state_size)
        for (k = 0; k < SND_SONG_SLOTS; k++)
            if ((P32_SET(g_snd_state_buf[k], pf_dosmem_alloc(g_snd_state_size, &g_snd_state_buf_seg[k], &g_snd_state_buf_sel[k]))) == 0) {
                if (!g_snd_sfx_ready) pf_audio_shutdown(0);
                for (j = 0; j < k; j++) pf_dosmem_free(g_snd_state_buf_sel[j]);
                pf_dosmem_free(g_snd_seq_buf_sel);
                return;
            }
    g_snd_timbre_cache_size = pf_audio_timbre_cache_size(g_snd_music_driver);
    if (g_snd_timbre_cache_size) {
        if ((P32_SET(g_snd_timbre_cache, pf_dosmem_alloc(g_snd_timbre_cache_size, &g_snd_timbre_cache_seg, &g_snd_timbre_cache_sel))) == 0) {
            if (!g_snd_sfx_ready) pf_audio_shutdown(0);
            for (j = 0; j < SND_SONG_SLOTS; j++) pf_dosmem_free(g_snd_state_buf_sel[i]);
            pf_dosmem_free(g_snd_seq_buf_sel);
            return;
        }
        pf_audio_define_timbre_cache(g_snd_music_driver, P32_GET(g_snd_timbre_cache), g_snd_timbre_cache_size);
    }
    P32_SET(g_snd_cfg, P32_GET(g_cfg));
    if (P32_GET(g_snd_cfg)->mode && P32_GET(g_snd_cfg)->mode != 3) snd_music_load_timbres();
    g_snd_music_ready = 1;
}
/* @fragment CODE1:m1b060:12 */

/* Stop the music, release all songs and the driver handle, free the DOS-memory buffers and the timbre bank. */
#pragma aux pf_audio_release_driver modify [eax ebx ecx edx];
extern int g_snd_music_ready, g_snd_music_driver, g_snd_timbre_cache_size, g_snd_state_size; extern unsigned short g_snd_timbre_cache_sel, g_snd_seq_buf_sel; extern unsigned char g_snd_timbres_loaded; extern P32T(void) g_snd_timbre_bank;
void snd_music_shutdown(void) { int k; if (g_snd_music_ready) { snd_music_stop(); snd_music_release_all(); pf_audio_release_driver(g_snd_music_driver); if (g_snd_timbre_cache_size) pf_dosmem_free(g_snd_timbre_cache_sel); if (g_snd_state_size) for (k = 0; k < SND_SONG_SLOTS; k++) pf_dosmem_free(g_snd_state_buf_sel[k]); pf_dosmem_free(g_snd_seq_buf_sel); if (g_snd_timbres_loaded) { pf_mem_free(P32_GET(g_snd_timbre_bank)); g_snd_timbres_loaded = 0; } g_snd_music_ready = 0; } }
/* @fragment CODE2:m38210:12 */

#include "snd.h"
#include <string.h>

#pragma aux pf_audio_format_voc_file modify [eax ebx ecx edx];
#pragma aux pf_audio_play_voc_file modify [eax ebx ecx edx];
#pragma aux pf_audio_start_digital modify [eax ebx ecx edx];
extern P32T(void) g_snd_sfx_buf; extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;
void snd_sfx_play(int);

/* Stop the music, release all songs and the driver handle, free the DOS-memory buffers and the timbre bank. */
void snd_music_shutdown(void)
{
    int k;
    if (g_snd_music_ready) {
        snd_music_stop();
        snd_music_release_all();
        pf_audio_release_driver(g_snd_music_driver);
        if (g_snd_timbre_cache_size) pf_dosmem_free(g_snd_timbre_cache_sel);
        if (g_snd_state_size) for (k = 0; k < SND_SONG_SLOTS; k++) pf_dosmem_free(g_snd_state_buf_sel[k]);
        pf_dosmem_free(g_snd_seq_buf_sel);
        if (g_snd_timbres_loaded) { pf_mem_free(P32_GET(g_snd_timbre_bank)); g_snd_timbres_loaded = 0; }
        g_snd_music_ready = 0;
    }
}
/* @fragment CODE1:m1b060:13 */

/* Look up the timbre (bank, patch) in the directory at the start of the timbre bank: 6-byte entries (patch, bank,
   32-bit offset), ended by bank -1. Returns the address of the timbre data, or 0 when it is not in the file. */
char *snd_music_find_timbre(unsigned short bank, unsigned short patch) { int k; signed char *entry, *directory = P32_GET(g_snd_timbre_bank); for (k = 0; (entry = directory + k * TIMBRE_ENTRY_SIZE)[1] != -1; k++) if (entry[1] == bank && entry[0] == patch) return *(int *)(entry + 2) + (char *)P32_GET(g_snd_timbre_bank); return 0; }
/* @fragment CODE2:m38210:13 */

/* Look up the timbre (bank, patch) in the directory at the start of the timbre bank: 6-byte entries (patch, bank,
   32-bit offset), ended by bank -1. Returns the address of the timbre data, or 0 when it is not in the file. */
char *snd_music_find_timbre(unsigned short bank, unsigned short patch)
{
    signed char *entry;
    for (entry = ((signed char *)P32_GET(g_snd_timbre_bank)); entry[1] != -1; entry += 6)
        if (entry[1] == bank && entry[0] == patch) return (char *)((signed char *)P32_GET(g_snd_timbre_bank)) + *(int *)(entry + 2);
    return 0;
}
/* @fragment CODE1:m1b060:14 */

/* Read a block stored as a 4-byte length followed by that many bytes from file `fd` into a new heap buffer (length
   kept in its first 4 bytes). Returns 0 when music is not ready. The first parameter is unused. */
extern int g_snd_music_ready;
void *snd_music_read_block(void *unused, int fd)
{
    int length; int *block;
    (void)unused;
    if (g_snd_music_ready) {
        pf_file_read(&length, 4, fd);
        block = pf_mem_alloc(length + 4);
        *block = length;
        pf_file_read(block + 1, length, fd);
        return block;
    }
    return 0;
}
/* @fragment CODE2:m38210:14 */


/* Read a block stored as a 4-byte length followed by that many bytes from file `fd` into a new heap buffer (length
   kept in its first 4 bytes). Returns 0 when music is not ready. Same as snd_sfx_read_block; the first parameter is
   unused. */
void *snd_music_read_block(void *unused, int fd)
{
    int length; void *block;
    (void)unused;
    if (g_snd_music_ready) {
        pf_file_read(&length, 4, fd);
        block = pf_mem_alloc(length + 4);
        *(int *)block = length;
        pf_file_read((char *)block + 4, length, fd);
        return block;
    }
    return 0;
}
/* @fragment CODE1:m1b060:15 */

/* Free a block made by snd_music_read_block (only when music is ready). */
void snd_music_free_block(void *block) { if (g_snd_music_ready && block) pf_mem_free(block); }
/* @fragment CODE2:m38210:15 */

/* Free a block made by snd_music_read_block (only when music is ready). */
void snd_music_free_block(void *block) { if (g_snd_music_ready && block) pf_mem_free(block); }
/* @fragment CODE1:m1b060:16 */

/* Music volume as sent to the driver: the user volume (0..100), scaled to 90% (rounded) when the configured music
   device (config word +0x32) is 3. */
int snd_music_volume_scaled(void) { int volume; P32_SET(g_snd_cfg, P32_GET(g_cfg)); if (P32_GET(g_cfg)->mode == 3) volume = (g_snd_music_volume * 0x5a + 0x32) / 100; else volume = g_snd_music_volume; return volume; }
/* @fragment CODE2:m38210:16 */

/* Music volume as sent to the driver: the user volume (0..100), scaled to 90% (rounded) when the configured music
   device (config byte +0x32) is 3. */

int snd_music_volume_scaled(void)
{
    P32_SET(g_snd_cfg, P32_GET(g_cfg));
    if (P32_GET(g_cfg)->mode == 3) return (g_snd_music_volume * 0x5a + 0x32) / 100;
    return g_snd_music_volume;
}
/* @fragment CODE1:m1b060:17 */

/* Register song slot `k` of the current group with the driver (once) and install every timbre the sequence asks for
   from the timbre bank. When a requested timbre is missing from the bank the song stays unloaded.  The sound
   library's prototypes (c1ail.h) take the buffers and the timbre address as 32-bit integers. */
extern int pf_audio_register_sequence(int, void *, int, void *, int); extern unsigned short pf_audio_timbre_request(int, int); extern void pf_audio_install_timbre(int, int, int, void *); extern int g_snd_music_ready, g_snd_music_driver; extern unsigned char g_snd_timbres_loaded;
void snd_music_load_song(int k)
{
    unsigned short request, bank, patch; char *timbre;
    if (g_snd_music_ready && !g_snd_song_loaded[k]) {
        g_snd_song_handle[k] = pf_audio_register_sequence(g_snd_music_driver, P32_GET(g_snd_seq_buf), k, P32_GET(g_snd_state_buf[k]), 0);
        if (g_snd_song_handle[k] != -1) {
            if (g_snd_timbres_loaded) {
                while ((request = pf_audio_timbre_request(g_snd_music_driver, g_snd_song_handle[k])) != 0xffff) {
                    bank = request / 256;
                    patch = request % 256;
                    timbre = snd_music_find_timbre(bank, patch);
                    if (!timbre) return;
                    pf_audio_install_timbre(g_snd_music_driver, bank, patch, timbre);
                }
            }
            g_snd_song_loaded[k] = 1;
        }
    }
}
/* @fragment CODE2:m38210:17 */

#include "snd.h"
/* Register song slot `k` of the current group with the driver (once) and install every timbre the sequence asks for
   from the timbre bank. When a requested timbre is missing from the bank the song stays unloaded. */
void snd_music_load_song(int k)
{
    unsigned short bank, patch; int request; char *timbre;
    if (g_snd_music_ready && g_snd_song_loaded[k] == 0) {
        g_snd_song_handle[k] = pf_audio_register_sequence(g_snd_music_driver, P32_GET(g_snd_seq_buf), k, P32_GET(g_snd_state_buf[k]), 0);
        if (g_snd_song_handle[k] != -1) {
            if (g_snd_timbres_loaded) {
                while ((request = (unsigned short)pf_audio_timbre_request(g_snd_music_driver, g_snd_song_handle[k])) != 0xffff) {
                    bank = request / 256;
                    patch = request % 256;
                    timbre = snd_music_find_timbre(bank, patch);
                    if (timbre == 0) return;
                    pf_audio_install_timbre(g_snd_music_driver, bank, patch, timbre);
                }
            }
            g_snd_song_loaded[k] = 1;
        }
    }
}
/* @fragment CODE1:m1b060:18 */

#pragma aux pf_audio_release_sequence modify [eax ebx ecx edx];
#pragma aux pf_audio_set_sequence_volume modify [eax ebx ecx edx];
#pragma aux pf_audio_set_sequence_tempo modify [eax ebx ecx edx];
#pragma aux pf_audio_start_sequence modify [eax ebx ecx edx];
#pragma aux pf_audio_resume_sequence modify [eax ebx ecx edx];
#pragma aux pf_audio_sequence_volume modify [eax ebx ecx edx];
#pragma aux pf_audio_sequence_status modify [eax ebx ecx edx];




/* Give the sequence handle of song slot `k` back to the driver. */
void snd_music_release_song(int k)
{
    if (g_snd_music_ready) pf_audio_release_sequence(g_snd_music_driver, g_snd_song_handle[k]);
}
/* @fragment CODE2:m38210:18 */

#include "snd.h"
/* Give the sequence handle of song slot `k` back to the driver. */
void snd_music_release_song(int k) { if (g_snd_music_ready) pf_audio_release_sequence(g_snd_music_driver, g_snd_song_handle[k]); }
/* @fragment CODE1:m1b060:19 */

/* Release every loaded song slot whose sequence is not currently playing (status 0 = free, 2 = done) and mark all
   slots unloaded. */
extern int pf_audio_sequence_status(int, int); extern void pf_audio_release_sequence(int, int);
#pragma aux pf_audio_sequence_status modify [eax ebx ecx edx];
#pragma aux pf_audio_release_sequence modify [eax ebx ecx edx];
extern int g_snd_music_ready, g_snd_music_driver;
void snd_music_release_all(void) { int k, status; if (g_snd_music_ready) { for (k = 0; k < SND_SONG_SLOTS; k++) if (g_snd_song_loaded[k]) { status = pf_audio_sequence_status(g_snd_music_driver, g_snd_song_handle[k]); if (status == PF_AUDIO_SEQ_STOPPED || status == PF_AUDIO_SEQ_DONE) pf_audio_release_sequence(g_snd_music_driver, g_snd_song_handle[k]); g_snd_song_loaded[k] = 0; } } }
/* @fragment CODE2:m38210:19 */

#include "snd.h"
#include <string.h>

#pragma aux pf_audio_format_voc_file modify [eax ebx ecx edx];
#pragma aux pf_audio_play_voc_file modify [eax ebx ecx edx];
#pragma aux pf_audio_start_digital modify [eax ebx ecx edx];
extern P32T(void) g_snd_sfx_buf; extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;
void snd_sfx_play(int);

/* Release every loaded song slot whose sequence is not currently playing (status 0 = free, 2 = done) and mark all
   slots unloaded. */
void snd_music_release_all(void)
{
    int k;
    if (g_snd_music_ready) {
        for (k = 0; k < SND_SONG_SLOTS; k++) {
            if (g_snd_song_loaded[k]) {
                int status = pf_audio_sequence_status(g_snd_music_driver, g_snd_song_handle[k]);
                if (status == 0 || status == 2) pf_audio_release_sequence(g_snd_music_driver, g_snd_song_handle[k]);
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
            pf_audio_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, snd_music_volume_scaled(), 0);
            pf_audio_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0);
            pf_audio_start_sequence(g_snd_music_driver, g_snd_cur_handle);
        }
    }
}
/* @fragment CODE2:m38210:22 */

extern int pf_audio_sequence_status(int, int); extern void pf_audio_stop_sequence(int, int), pf_audio_start_sequence(int, int), pf_audio_set_sequence_volume(int, int, int, int), pf_audio_set_sequence_tempo(int, int, int, int);
#pragma aux pf_audio_sequence_status modify [eax ebx ecx edx];
#pragma aux pf_audio_stop_sequence modify [eax ebx ecx edx];
#pragma aux pf_audio_start_sequence modify [eax ebx ecx edx];
#pragma aux pf_audio_set_sequence_volume modify [eax ebx ecx edx];
#pragma aux pf_audio_set_sequence_tempo modify [eax ebx ecx edx];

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
    P32_SET(g_snd_cfg, P32_GET(g_cfg));
    if (P32_GET(g_cfg)->mode == 3) vol = (g_snd_music_volume * 0x5a + 0x32) / 100;
    else vol = g_snd_music_volume;
    pf_audio_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, vol, 0);
    pf_audio_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0);
    pf_audio_start_sequence(g_snd_music_driver, g_snd_cur_handle);
}
/* @fragment CODE1:m1b060:23 */

/* Start song `song` silently and fade it in to the music volume over `fade_time` (driver ticks; 0 = at once). */
#pragma aux pf_audio_set_sequence_tempo modify [eax ebx ecx edx];
extern int g_snd_music_ready, g_snd_cur_song, g_snd_cur_handle, g_snd_music_tempo, g_snd_music_driver; extern unsigned char g_snd_music_enabled;
void snd_music_start_fade_in(int song, int fade_time) { if (g_snd_music_ready && g_snd_music_enabled && song != g_snd_cur_song) { snd_music_stop(); snd_music_load_song(song); g_snd_cur_handle = g_snd_song_handle[song]; g_snd_cur_song = song; if (g_snd_cur_handle != -1 && g_snd_cur_song != -1) { pf_audio_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0); pf_audio_start_sequence(g_snd_music_driver, g_snd_cur_handle); pf_audio_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, 0); pf_audio_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, snd_music_volume_scaled(), fade_time); } } }
/* @fragment CODE2:m38210:23 */

extern int pf_audio_sequence_status(int, int); extern void pf_audio_stop_sequence(int, int), pf_audio_start_sequence(int, int), pf_audio_set_sequence_volume(int, int, int, int), pf_audio_set_sequence_tempo(int, int, int, int);
#pragma aux pf_audio_sequence_status modify [eax ebx ecx edx];
#pragma aux pf_audio_stop_sequence modify [eax ebx ecx edx];
#pragma aux pf_audio_start_sequence modify [eax ebx ecx edx];
#pragma aux pf_audio_set_sequence_volume modify [eax ebx ecx edx];
#pragma aux pf_audio_set_sequence_tempo modify [eax ebx ecx edx];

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
    pf_audio_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0);
    pf_audio_start_sequence(g_snd_music_driver, g_snd_cur_handle);
    pf_audio_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, 0);
    P32_SET(g_snd_cfg, P32_GET(g_cfg));
    if (P32_GET(g_cfg)->mode == 3) vol = (g_snd_music_volume * 0x5a + 0x32) / 100;
    else vol = g_snd_music_volume;
    pf_audio_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, vol, fade_time);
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
            pf_audio_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, snd_music_volume_scaled(), 0);
            pf_audio_resume_sequence(g_snd_music_driver, g_snd_cur_handle);
            if (fade_time) {
                pf_audio_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, 0);
                pf_audio_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, snd_music_volume_scaled(), fade_time);
            } else pf_audio_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0);
        }
    }
}
/* @fragment CODE2:m38210:24 */

#include "snd.h"

#pragma aux pf_audio_resume_sequence modify [eax ebx ecx edx];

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
    P32_SET(g_snd_cfg, P32_GET(g_cfg));
    if (P32_GET(g_cfg)->mode == 3) vol = (g_snd_music_volume * 0x5a + 0x32) / 100;
    else vol = g_snd_music_volume;
    pf_audio_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, vol, 0);
    pf_audio_resume_sequence(g_snd_music_driver, g_snd_cur_handle);
    if (fade_time) {
        pf_audio_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, 0);
        P32_SET(g_snd_cfg, P32_GET(g_cfg));
        if (P32_GET(g_cfg)->mode == 3) vol = (g_snd_music_volume * 0x5a + 0x32) / 100;
        else vol = g_snd_music_volume;
        pf_audio_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, vol, fade_time);
        return;
    }
    pf_audio_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0);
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
            if (P32_GET(g_cfg)->mode == 3 || P32_GET(g_cfg)->mode == 4) res_data = res_get(group + g_snd_music_alt_offset, g_snd_music_res_type);
            else res_data = res_get(group, g_snd_music_res_type);
            memmove(P32_GET(g_snd_seq_buf), res_data + 1, *res_data);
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
            if (P32_GET(g_cfg)->mode == 3 || P32_GET(g_cfg)->mode == 4) res_data = res_get(group + g_snd_music_alt_offset, g_snd_music_res_type);
            else res_data = res_get(group, g_snd_music_res_type);
            memmove(P32_GET(g_snd_seq_buf), res_data + 1, *res_data);
            g_snd_cur_group = group;
        }
        snd_music_start(song);
    }
}
/* @fragment CODE1:m1b060:26 */

/* Stop the current song: halt it if it still plays, then run the silent song 0 and wait until it has finished (so
   the driver is quiet), and forget the current song. */
extern int pf_audio_sequence_status(int, int); extern void pf_audio_stop_sequence(int, int), pf_audio_set_sequence_volume(int, int, int, int), pf_audio_set_sequence_tempo(int, int, int, int), pf_audio_start_sequence(int, int);
/* @fragment CODE2:m38210:26 */

extern int pf_audio_sequence_status(int, int); extern void pf_audio_stop_sequence(int, int), pf_audio_start_sequence(int, int), pf_audio_set_sequence_volume(int, int, int, int), pf_audio_set_sequence_tempo(int, int, int, int);
#pragma aux pf_audio_sequence_status modify [eax ebx ecx edx];
#pragma aux pf_audio_stop_sequence modify [eax ebx ecx edx];
#pragma aux pf_audio_start_sequence modify [eax ebx ecx edx];
#pragma aux pf_audio_set_sequence_volume modify [eax ebx ecx edx];
/* @fragment CODE1:m1b060:27 CODE2:m38210:27 */
#pragma aux pf_audio_set_sequence_tempo modify [eax ebx ecx edx];
/* @fragment CODE1:m1b060:28 */
void snd_music_stop(void) { int status; if (g_snd_music_ready && g_snd_cur_song != -1) { status = pf_audio_sequence_status(g_snd_music_driver, g_snd_cur_handle); if (status != PF_AUDIO_SEQ_STOPPED && status != PF_AUDIO_SEQ_DONE) pf_audio_stop_sequence(g_snd_music_driver, g_snd_cur_handle); snd_music_load_song(0); g_snd_cur_handle = g_snd_song_handle[0]; g_snd_cur_song = 0; if (g_snd_cur_handle != -1) { pf_audio_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, 0); pf_audio_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0); pf_audio_start_sequence(g_snd_music_driver, g_snd_cur_handle); while (pf_audio_sequence_status(g_snd_music_driver, g_snd_cur_handle) != PF_AUDIO_SEQ_DONE); } g_snd_cur_song = -1; g_snd_cur_handle = -1; } }
/* @fragment CODE2:m38210:28 */
/* Stop the current song: halt it if it still plays, then run the silent song 0 and wait until it has started (so
   the driver is quiet), and forget the current song. */
void snd_music_stop(void)
{
    int st;
    if (!g_snd_music_ready || g_snd_cur_song == -1) return;
    st = pf_audio_sequence_status(g_snd_music_driver, g_snd_cur_handle);
    if (st != 0 && st != 2) pf_audio_stop_sequence(g_snd_music_driver, g_snd_cur_handle);
    snd_music_load_song(0);
    g_snd_cur_song = 0;
    g_snd_cur_handle = g_snd_song_handle[0];
    if (g_snd_cur_handle != -1) {
        pf_audio_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, 0);
        pf_audio_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, g_snd_music_tempo, 0);
        pf_audio_start_sequence(g_snd_music_driver, g_snd_cur_handle);
        while (pf_audio_sequence_status(g_snd_music_driver, g_snd_cur_handle) != 2) ;
    }
    g_snd_cur_song = -1;
    g_snd_cur_handle = -1;
}
/* @fragment CODE1:m1b060:29 */

/* Fade the current song out over `fade_time` (driver ticks); a song that is not playing is just forgotten. */
extern int pf_audio_sequence_status(int, int), pf_audio_sequence_volume(int, int); extern void pf_audio_set_sequence_volume(int, int, int, int);
#pragma aux pf_audio_sequence_status modify [eax ebx ecx edx];
#pragma aux pf_audio_sequence_volume modify [eax ebx ecx edx];
#pragma aux pf_audio_set_sequence_volume modify [eax ebx ecx edx];

void snd_music_fade_out(int fade_time) { int status; if (g_snd_music_ready && g_snd_cur_song != -1) { status = pf_audio_sequence_status(g_snd_music_driver, g_snd_cur_handle); if (status == PF_AUDIO_SEQ_STOPPED || status == PF_AUDIO_SEQ_DONE) { g_snd_cur_handle = -1; g_snd_cur_song = -1; } else pf_audio_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, fade_time); } }
/* @fragment CODE2:m38210:29 */

#include "snd.h"
#include <string.h>

#pragma aux pf_audio_format_voc_file modify [eax ebx ecx edx];
#pragma aux pf_audio_play_voc_file modify [eax ebx ecx edx];
#pragma aux pf_audio_start_digital modify [eax ebx ecx edx];
extern P32T(void) g_snd_sfx_buf; extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;
void snd_sfx_play(int);

/* Fade the current song out over `fade_time` (driver ticks); a song that is not playing is just forgotten. */
void snd_music_fade_out(int fade_time)
{
    if (g_snd_music_ready && g_snd_cur_song != -1) {
        int st = pf_audio_sequence_status(g_snd_music_driver, g_snd_cur_handle);
        if (st == 0 || st == 2) { g_snd_cur_handle = -1; g_snd_cur_song = -1; }
        else pf_audio_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, 0, fade_time);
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

/* Like snd_music_play, but song `song` of group `group` fades in over `fade_time`. */
extern int g_snd_music_ready, g_snd_cur_group, g_snd_music_alt_offset, g_snd_music_res_type; extern unsigned char g_snd_music_enabled;  extern P32T(void) g_snd_seq_buf;
void snd_music_play_fade(int group, int song, int fade_time) { int *res_data; if (g_snd_music_ready && g_snd_music_enabled) { snd_music_stop(); snd_music_release_all(); if (g_snd_cur_group != group) { if (P32_GET(g_cfg)->mode == 3 || P32_GET(g_cfg)->mode == 4) res_data = res_get(group + g_snd_music_alt_offset, g_snd_music_res_type); else res_data = res_get(group, g_snd_music_res_type); memmove(P32_GET(g_snd_seq_buf), res_data + 1, *res_data); g_snd_cur_group = group; } snd_music_start_fade_in(song, fade_time); } }
/* @fragment CODE2:m38210:31 */

/* Like snd_music_play, but song `song` of group `group` fades in over `fade_time`. */
void snd_music_play_fade(int group, int song, int fade_time)
{
    int *res_data;
    if (g_snd_music_ready && g_snd_music_enabled) {
        snd_music_stop();
        snd_music_release_all();
        if (g_snd_cur_group != group) {
            if (P32_GET(g_cfg)->mode == 3 || P32_GET(g_cfg)->mode == 4) res_data = res_get(group + g_snd_music_alt_offset, g_snd_music_res_type);
            else res_data = res_get(group, g_snd_music_res_type);
            memmove(P32_GET(g_snd_seq_buf), res_data + 1, *res_data);
            g_snd_cur_group = group;
        }
        snd_music_start_fade_in(song, fade_time);
    }
}
/* @fragment CODE1:m1b060:32 */

/* Wait until the fade-out of the current song has finished (volume 0), then stop it. */
extern int pf_audio_sequence_status(int, int), pf_audio_sequence_volume(int, int); extern void pf_audio_set_sequence_volume(int, int, int, int);
#pragma aux pf_audio_sequence_status modify [eax ebx ecx edx];
#pragma aux pf_audio_sequence_volume modify [eax ebx ecx edx];
#pragma aux pf_audio_set_sequence_volume modify [eax ebx ecx edx];

void snd_music_wait_fade(void) { int status; if (g_snd_music_ready && g_snd_cur_song != -1) { status = pf_audio_sequence_status(g_snd_music_driver, g_snd_cur_handle); if (status == PF_AUDIO_SEQ_STOPPED || status == PF_AUDIO_SEQ_DONE) { g_snd_cur_song = -1; g_snd_cur_handle = -1; } else { while (pf_audio_sequence_volume(g_snd_music_driver, g_snd_cur_handle)); snd_music_stop(); } } }
/* @fragment CODE2:m38210:32 */

#include "snd.h"
#include <string.h>

#pragma aux pf_audio_format_voc_file modify [eax ebx ecx edx];
#pragma aux pf_audio_play_voc_file modify [eax ebx ecx edx];
#pragma aux pf_audio_start_digital modify [eax ebx ecx edx];
extern P32T(void) g_snd_sfx_buf; extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;
void snd_sfx_play(int);

/* Wait until the fade-out of the current song has finished (volume 0), then stop it. */
void snd_music_wait_fade(void)
{
    if (g_snd_music_ready && g_snd_cur_song != -1) {
        int st = pf_audio_sequence_status(g_snd_music_driver, g_snd_cur_handle);
        if (st == 0 || st == 2) { g_snd_cur_song = -1; g_snd_cur_handle = -1; return; }
        while (pf_audio_sequence_volume(g_snd_music_driver, g_snd_cur_handle)) ;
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
        if (g_snd_music_ready && g_snd_cur_song != -1 && pf_audio_sequence_volume(g_snd_music_driver, g_snd_cur_handle) == 100) pf_audio_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, snd_music_volume_scaled(), 0);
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
    if (g_snd_music_ready && g_snd_cur_song != -1 && pf_audio_sequence_volume(g_snd_music_driver, g_snd_cur_handle) == 0x64) {
        P32_SET(g_snd_cfg, P32_GET(g_cfg));
        if (P32_GET(g_cfg)->mode == 3) vol = (g_snd_music_volume * 0x5a + 0x32) / 100;
        else vol = g_snd_music_volume;
        pf_audio_set_sequence_volume(g_snd_music_driver, g_snd_cur_handle, vol, 0);
    }
}
/* @fragment CODE1:m1b060:34 */

/* Set the music tempo (percent, 100 = as composed); applied to the current song at once. */
void snd_music_set_tempo(int tempo)
{
    if (g_snd_music_tempo != tempo) {
        g_snd_music_tempo = tempo;
        if (g_snd_music_ready && g_snd_cur_song != -1) pf_audio_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, tempo, 0);
    }
}
/* @fragment CODE2:m38210:34 */

#include "snd.h"
#include <string.h>

#pragma aux pf_audio_format_voc_file modify [eax ebx ecx edx];
#pragma aux pf_audio_play_voc_file modify [eax ebx ecx edx];
#pragma aux pf_audio_start_digital modify [eax ebx ecx edx];
extern P32T(void) g_snd_sfx_buf; extern int g_snd_sfx_buf_seg, g_snd_sfx_res_type;
void snd_sfx_play(int);

/* Set the music tempo (percent, 100 = as composed); applied to the current song at once. */
void snd_music_set_tempo(int tempo)
{
    if (tempo != g_snd_music_tempo) {
        g_snd_music_tempo = tempo;
        if (g_snd_music_ready && g_snd_cur_song != -1) pf_audio_set_sequence_tempo(g_snd_music_driver, g_snd_cur_handle, tempo, 0);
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
        status = result = pf_audio_sequence_status(g_snd_music_driver, g_snd_cur_handle);
        if (status == PF_AUDIO_SEQ_STOPPED || status == PF_AUDIO_SEQ_DONE) result = 1;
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
        r = pf_audio_sequence_status(g_snd_music_driver, g_snd_cur_handle);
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
