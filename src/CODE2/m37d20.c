/* @fragment CODE2:m37d20:1 */
#include "farproc.h"
#include "c2ail.h"
#include "c2pf.h"
#include "c2snd.h"
/* Digital sound effects (Miles AIL/32 digital driver): driver loading, playing one VOC sample at a time from a
   resource, and a two-slot request queue that keeps the sample with the better (lower) priority.
   Entry points: snd_sfx_init, snd_sfx_shutdown, snd_sfx_play, snd_sfx_stop, snd_sfx_queue, snd_sfx_flush_queue. */
/* The sound library entry points and ail_lx_load are cdecl (ebx not preserved); that decides the register layout. */

/* Load the digital sound driver file `name` and initialise the sound card (io_addr, irq, dma, drq as detected by the
   setup program). Allocates the 0x61e68-byte DOS-memory sample buffer. On success sets g_snd_sfx_ready; on any
   failure everything is released again and the effects stay disabled. */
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
void snd_sfx_init(char *name, int io_addr, int irq, int dma, int drq)
{
    int fd, driver_code; void *file_image;
    if (g_snd_sfx_ready == 0) {
        g_snd_sfx_buf = pf_dosmem_alloc(0x61e68, &g_snd_sfx_buf_seg, &g_snd_sfx_buf_sel);
        if (g_snd_sfx_buf != 0) {
            fd = pf_file_open_read(name);
            if (fd == -1) {
                pf_dosmem_free(g_snd_sfx_buf_sel);
                return;
            }
            file_image = mem_alloc(pf_file_size(name));
            if (file_image == 0) {
                pf_dosmem_free(g_snd_sfx_buf_sel);
                return;
            }
            pf_file_read(file_image, pf_file_size(name), fd);
            pf_file_close(fd);
            driver_code = ail_lx_load(file_image, 5, 0);
            if (driver_code == 0) {
                pf_dosmem_free(g_snd_sfx_buf_sel);
                mem_free(file_image);
                return;
            }
            mem_free(file_image);
            ail_startup();
            g_snd_sfx_driver = ail_register_driver(driver_code);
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
            if (ail_detect_device(g_snd_sfx_driver, io_addr, irq, dma, drq) == 0) {
                ail_shutdown(0);
                pf_dosmem_free(g_snd_sfx_buf_sel);
                return;
            }
            ail_init_driver(g_snd_sfx_driver, io_addr, irq, dma, drq);
            g_snd_sfx_ready = 1;
        }
    }
}

#include "snd.h"
#include <string.h>

#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];

void snd_sfx_play(int);
/* Stop any sample, give the driver handle back and free the DOS-memory buffer (no-op when sound is not ready). */
void snd_sfx_shutdown(void)
{
    if (g_snd_sfx_ready) {
        snd_sfx_stop();
        ail_release_driver_handle(g_snd_sfx_driver);
        pf_dosmem_free(g_snd_sfx_buf_sel);
        g_snd_sfx_ready = 0;
    }
}





/* Play sound effect `sfx_id` (a resource of type g_snd_sfx_res_type holding a length-prefixed VOC sample): stops
   the current sample, copies the new one into the DOS-memory buffer and starts digital playback. Does nothing when
   sound is not ready or effects are switched off. */
void snd_sfx_play(int sfx_id)
{
    int *res_data; unsigned length; int *voc_data;
    if (g_snd_sfx_ready && g_snd_sfx_enabled) {
        res_data = res_get(sfx_id, g_snd_sfx_res_type);
        length = *res_data; voc_data = res_data + 1;
        snd_sfx_stop();
        memcpy(g_snd_sfx_buf, voc_data, length);
        ail_format_voc_file(g_snd_sfx_driver, g_snd_sfx_buf, -1);
        ail_register_sound_buffer(g_snd_sfx_driver, g_snd_sfx_buf, g_snd_sfx_buf_seg, -1);
        ail_start_digital_playback(g_snd_sfx_driver);
    }
}


#include "snd.h"
#include <string.h>

#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];

void snd_sfx_play(int);
/* Stop the sample that is playing, if any (status 2 = playing). */
void snd_sfx_stop(void)
{
    if (g_snd_sfx_ready) {
        if (ail_digital_playback_status(g_snd_sfx_driver) == 2) ail_stop_digital_playback(g_snd_sfx_driver);
    }
}

extern void *mem_alloc(int);

/* Read a block stored as a 4-byte length followed by that many bytes from file `fd` into a new heap buffer
   (length stored in the first 4 bytes of the buffer). Returns 0 when sound is not ready. The first parameter is
   unused. */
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

/* Free a block made by snd_sfx_read_block (only when sound is ready). */
void snd_sfx_free_block(void *p) { if (g_snd_sfx_ready && p) mem_free(p); }

#include "snd.h"
#include <string.h>

#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];



/* Switch sound effects on or off; switching them off also stops the sample that is playing. */
void snd_sfx_set_enabled(unsigned char on)
{
    g_snd_sfx_enabled = on;
    if (g_snd_sfx_ready && on == 0) {
        if (g_snd_sfx_ready) {
            if (ail_digital_playback_status(g_snd_sfx_driver) == 2) ail_stop_digital_playback(g_snd_sfx_driver);
        }
    }
}

/* Select the resource type from which snd_sfx_play fetches samples. */
void snd_sfx_set_res_type(int res_type) { g_snd_sfx_res_type = res_type; }

#include "snd.h"
#include <string.h>

#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];



/* Nonzero while a sample is playing. */
int snd_sfx_is_playing(void)
{
    if (g_snd_sfx_ready) return ail_digital_playback_status(g_snd_sfx_driver) == 2;
    return 0;
}

/* One slot of the two-slot request queue (g_snd_sfx_q0_*, g_snd_sfx_q1_*). */
struct SND { int id, vol, prio; };

/* Request sound `sound_id` in queue slot `slot` (0 or 1) with volume `vol`. A pending request in the slot with a
   lower priority number (= more important) is kept; otherwise it is replaced. snd_sfx_flush_queue plays the result. */
void snd_sfx_queue(int sound_id, int vol, int slot, int prio)
{
    int ok;
    if (!g_snd_sfx_ready) return;
    ok = 1;
    if (((struct SND *)&g_snd_sfx_q0_id)[slot].id != -1 && ((struct SND *)&g_snd_sfx_q0_id)[slot].prio < prio) ok = 0;
    if (ok) {
        ((struct SND *)&g_snd_sfx_q0_id)[slot].id = sound_id;
        ((struct SND *)&g_snd_sfx_q0_id)[slot].vol = vol;
        ((struct SND *)&g_snd_sfx_q0_id)[slot].prio = prio;
    }
}



/* Empty stub (a pan control that does nothing in this build). */
void snd_sfx_queue_pan_stub(int a, int b, unsigned char c) {}

#include "snd.h"
#include <string.h>

#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];



/* Play the queued sound effects: when both slots hold a request only the one with the lower priority number is
   played; both slots are emptied. */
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

/* Module data (sound effect state; also used by other modules). */
int g_snd_sfx_ready = 0;
int g_snd_sfx_res_type = 0;
int g_snd_sfx_q0_id = -1;
unsigned char g_snd_sfx_q0_vol[4] = { 0xff, 0xff, 0xff, 0xff };   /* volume bytes of the queue slot, set via snd_sfx_queue */
int g_snd_sfx_q0_prio = -1;
int g_snd_sfx_q1_id = -1;
unsigned char g_snd_sfx_q1_vol[4] = { 0xff, 0xff, 0xff, 0xff };   /* volume bytes of the queue slot, set via snd_sfx_queue */
int g_snd_sfx_q1_prio = -1;
void *g_snd_sfx_buf = 0;
int g_snd_sfx_buf_seg = 0;
unsigned short g_snd_sfx_buf_sel = 0;
unsigned char g_pad_5ee6a[2] = { 0x68, 0x79 };   /* STANDIN: filler bytes (alignment in the original, compiler buffer contents) that keep the data layout */
int g_snd_sfx_driver = 0;
unsigned char g_snd_sfx_enabled = 1;

