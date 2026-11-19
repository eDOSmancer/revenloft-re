/* @fragment CODE1:m1c2d0:1 */
#include "c1ail.h"
#include "c1pf.h"
#include "c1snd.h"
/* Digital sound effects of the title / character creation program, played through the AIL sound library:
   driver start-up and shutdown, playing and stopping a sample, reading sample blocks from resource files and
   a two-slot priority queue of pending effects. Main entry points: snd_sfx_init, snd_sfx_play,
   snd_sfx_queue / snd_sfx_flush_queue, snd_sfx_shutdown.
   The objects at the end of the file: g_snd_sfx_queue[] (the queue), g_snd_sfx_buf / _seg / _sel (the DOS sample
   buffer: linear address, real-mode address, selector), g_snd_sfx_driver (AIL driver handle), g_snd_sfx_enabled. */
#define SFX_BUFFER_SIZE 0x612b0 /* bytes of the DOS memory buffer the sample is played from */
#define SFX_NONE (-1) /* empty queue slot (no sound) */
#define AIL_TYPE_DIGITAL 2 /* ail_describe_driver()->type of a digital sound driver */
#define AIL_DIGITAL_PLAYING 2 /* ail_digital_playback_status() while a sample plays */
struct ail_driver_info { int unk_00, type; };
extern void *pf_dosmem_alloc(int, int *, unsigned short *), *mem_alloc(int), *lx_load(void *, int, int);
extern int pf_file_size(char *), pf_file_read(void *, int, int);
extern struct ail_driver_info *ail_describe_driver(int);
extern void pf_dosmem_free(int), mem_free(void *);



#pragma aux lx_load modify [eax ebx ecx edx];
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
/* @fragment CODE1:m1c2d0:2 CODE2:m37d20:2 */
#pragma aux ail_startup modify [eax ebx ecx edx];
#pragma aux ail_register_driver modify [eax ebx ecx edx];
/* @fragment CODE1:m1c2d0:3 */
#pragma aux ail_shutdown modify [eax ebx ecx edx];
/* @fragment CODE1:m1c2d0:4 CODE2:m37d20:3 */
#pragma aux ail_describe_driver modify [eax ebx ecx edx];
#pragma aux ail_detect_device modify [eax ebx ecx edx];
#pragma aux ail_init_driver modify [eax ebx ecx edx];
/* @fragment CODE1:m1c2d0:5 */
/* Starts the digital sound driver: allocates the DOS sample buffer, reads the driver file `name`
   (an LX executable) into memory, loads it (lx_load with flags 5: image in memory, allocate), starts the
   AIL library, registers the driver, checks that it is a digital driver, detects the device with the
   hardware parameters (io_addr, irq, dma, drq) and initialises it; g_snd_sfx_ready is set on success.
   Every failure frees what was allocated so far and leaves the effects disabled. Does nothing if the
   effects are already running. */
void snd_sfx_init(char *name, int io_addr, int irq, int dma, int drq)
{
    int fd;
    void *file_image, *driver_image;
    if (!g_snd_sfx_ready && (g_snd_sfx_buf = pf_dosmem_alloc(SFX_BUFFER_SIZE, &g_snd_sfx_buf_seg, &g_snd_sfx_buf_sel)) != 0) {
        fd = pf_file_open_read(name);
        if (fd == -1) pf_dosmem_free(g_snd_sfx_buf_sel);
        else {
            file_image = mem_alloc(pf_file_size(name));
            if (!file_image) {
                pf_dosmem_free(g_snd_sfx_buf_sel);
                return;
            }
            pf_file_read(file_image, pf_file_size(name), fd);
            pf_file_close(fd);
            driver_image = lx_load(file_image, 5, 0);
            if (!driver_image) {
                pf_dosmem_free(g_snd_sfx_buf_sel);
                mem_free(file_image);
                return;
            }
            mem_free(file_image);
            ail_startup();
            g_snd_sfx_driver = ail_register_driver(driver_image);
            if (g_snd_sfx_driver == -1) {
                pf_dosmem_free(g_snd_sfx_buf_sel);
                ail_shutdown(0);
                return;
            }
            if (ail_describe_driver(g_snd_sfx_driver)->type != AIL_TYPE_DIGITAL) {
                ail_shutdown(0);
                pf_dosmem_free(g_snd_sfx_buf_sel);
                return;
            }
            if (!ail_detect_device(g_snd_sfx_driver, io_addr, irq, dma, drq)) {
                ail_shutdown(0);
                pf_dosmem_free(g_snd_sfx_buf_sel);
                return;
            }
            ail_init_driver(g_snd_sfx_driver, io_addr, irq, dma, drq);
            g_snd_sfx_ready = 1;
        }
    }
}
/* @fragment CODE2:m37d20:4 */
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
/* @fragment CODE1:m1c2d0:6 */

/* Shuts the sound effects down if they are running: stops the sample, releases the driver handle,
   frees the DOS sample buffer and clears g_snd_sfx_ready. */
extern void pf_dosmem_free(int);
#pragma aux ail_release_driver_handle modify [eax ebx ecx edx];
extern int g_snd_sfx_ready, g_snd_sfx_driver; extern unsigned short g_snd_sfx_buf_sel;
void snd_sfx_shutdown(void) { if (g_snd_sfx_ready) { snd_sfx_stop(); ail_release_driver_handle(g_snd_sfx_driver); pf_dosmem_free(g_snd_sfx_buf_sel); g_snd_sfx_ready = 0; } }
/* @fragment CODE2:m37d20:5 */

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
/* @fragment CODE1:m1c2d0:7 */

/* Plays the sound effect resource `sound` (of type g_snd_sfx_res_type: a size word followed by the VOC
   data) if effects are running and enabled: stops the current sample, copies the data into the DOS sample
   buffer, formats it as a VOC file for the driver, registers the buffer and starts the playback. */
void *memcpy(void *, const void *, unsigned);
extern int *res_get(int, int); extern void snd_sfx_stop(void);

#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern int g_snd_sfx_ready, g_snd_sfx_res_type, g_snd_sfx_driver, g_snd_sfx_buf_seg; extern char g_snd_sfx_enabled; extern void *g_snd_sfx_buf;
void snd_sfx_play(int sound)
{
    int *data; int *block; int size;
    if (g_snd_sfx_ready && g_snd_sfx_enabled) {
        block = res_get(sound, g_snd_sfx_res_type);
        size = *block; data = block + 1;
        snd_sfx_stop();
        memcpy(g_snd_sfx_buf, data, size);
        ail_format_voc_file(g_snd_sfx_driver, g_snd_sfx_buf, -1);
        ail_register_sound_buffer(g_snd_sfx_driver, g_snd_sfx_buf, g_snd_sfx_buf_seg, -1);
        ail_start_digital_playback(g_snd_sfx_driver);
    }
}
/* @fragment CODE2:m37d20:6 */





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
/* @fragment CODE1:m1c2d0:8 */

/* Stops the sample that is playing, if any (effects running and the driver reports status 2). */
extern int ail_digital_playback_status(int); extern void ail_stop_digital_playback(int);
#pragma aux ail_digital_playback_status modify [eax ebx ecx edx];
#pragma aux ail_stop_digital_playback modify [eax ebx ecx edx];

void snd_sfx_stop(void) { if (g_snd_sfx_ready && ail_digital_playback_status(g_snd_sfx_driver) == AIL_DIGITAL_PLAYING) ail_stop_digital_playback(g_snd_sfx_driver); }
/* @fragment CODE2:m37d20:7 */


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
/* @fragment CODE1:m1c2d0:9 */

/* Reads a sound block from the file `fd`: a size word, then that many bytes of data. Allocates size + 4
   bytes, stores the size in the first word and the data behind it. Returns the block, or 0 when the
   effects are not running (nothing is read then). `res` (the resource entry) is unused. */
extern int pf_file_read(void *, int, int); extern int *mem_alloc(int); extern int g_snd_sfx_ready;
int *snd_sfx_read_block(int res, int fd) { volatile int size; int *block; if (g_snd_sfx_ready) { pf_file_read((void *)&size, 4, fd); block = mem_alloc(size + 4); *block = size; pf_file_read(block + 1, size, fd); return block; } return 0; }
/* @fragment CODE2:m37d20:8 */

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
/* @fragment CODE1:m1c2d0:10 */

/* Frees a sound block from snd_sfx_read_block (only when the effects are running and `block` is not 0). */
void snd_sfx_free_block(int block) { if (g_snd_sfx_ready && block) mem_free((void *)block); }
/* @fragment CODE2:m37d20:9 */

/* Free a block made by snd_sfx_read_block (only when sound is ready). */
void snd_sfx_free_block(void *p) { if (g_snd_sfx_ready && p) mem_free(p); }
/* @fragment CODE1:m1c2d0:11 */

#pragma aux ail_digital_playback_status modify [eax ebx ecx edx];

extern int g_snd_sfx_ready, g_snd_sfx_driver; extern unsigned char g_snd_sfx_enabled;
/* One slot of the two-slot effect queue: the sound resource (SFX_NONE = empty), an argument of snd_sfx_queue
   of unknown purpose, and the priority (a smaller number wins). */
struct sfx_queue_entry { int sound, unk_04, priority; }; extern struct sfx_queue_entry g_snd_sfx_queue[];

/* Enables (`on` != 0) or disables the sound effects; disabling stops a sample that is playing. */
void snd_sfx_set_enabled(unsigned char on)
{
    g_snd_sfx_enabled = on;
    if (g_snd_sfx_ready && !g_snd_sfx_enabled) snd_sfx_stop();
}
/* @fragment CODE2:m37d20:10 */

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
/* @fragment CODE1:m1c2d0:12 */

/* Sets the resource type under which snd_sfx_play looks up sound effect blocks. */
void snd_sfx_set_res_type(int res_type) { g_snd_sfx_res_type = res_type; }
/* @fragment CODE2:m37d20:11 */

/* Select the resource type from which snd_sfx_play fetches samples. */
void snd_sfx_set_res_type(int res_type) { g_snd_sfx_res_type = res_type; }
/* @fragment CODE1:m1c2d0:13 */

/* Returns non-zero while a sample is playing (0 when the effects are not running). */
int snd_sfx_is_playing(void)
{
    if (g_snd_sfx_ready) return ail_digital_playback_status(g_snd_sfx_driver) == AIL_DIGITAL_PLAYING;
    return 0;
}
/* @fragment CODE2:m37d20:12 */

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
/* @fragment CODE1:m1c2d0:14 */

/* Queues the sound `sound` in queue slot `slot` (0 or 1) with priority `priority`, unless the slot already
   holds a sound of a smaller priority number (higher priority); an equal or larger one is replaced.
   `unk_b` is stored in the slot as is. Does nothing when the effects are not running. */
void snd_sfx_queue(int sound, int unk_b, int slot, int priority)
{
    int ok;
    if (g_snd_sfx_ready) {
        ok = 1;
        if (g_snd_sfx_queue[slot].sound != SFX_NONE && g_snd_sfx_queue[slot].priority < priority) ok = 0;
        if (ok) {
            g_snd_sfx_queue[slot].sound = sound;
            g_snd_sfx_queue[slot].unk_04 = unk_b;
            g_snd_sfx_queue[slot].priority = priority;
        }
    }
}
/* @fragment CODE2:m37d20:13 */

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
/* @fragment CODE1:m1c2d0:15 */

/* Empty function (apparently a stub for queueing with a stereo position). */
void snd_sfx_queue_pan_stub(void)
{
}
/* @fragment CODE2:m37d20:14 */



/* Empty stub (a pan control that does nothing in this build). */
void snd_sfx_queue_pan_stub(int a, int b, unsigned char c) {}
/* @fragment CODE1:m1c2d0:16 */

/* Plays the queued sound effects and empties the queue: if both slots are filled the one with the smaller
   priority number is played (slot 1 on a tie), if only one slot is filled that one. Does nothing when
   the effects are not running. */
void snd_sfx_flush_queue(void)
{
    if (g_snd_sfx_ready) {
        if (g_snd_sfx_queue[0].sound != SFX_NONE && g_snd_sfx_queue[1].sound != SFX_NONE) {
            if (g_snd_sfx_queue[0].priority < g_snd_sfx_queue[1].priority) snd_sfx_play(g_snd_sfx_queue[0].sound);
            else snd_sfx_play(g_snd_sfx_queue[1].sound);
            g_snd_sfx_queue[1].sound = SFX_NONE;
            g_snd_sfx_queue[0].sound = SFX_NONE;
        } else if (g_snd_sfx_queue[0].sound != SFX_NONE) {
            snd_sfx_play(g_snd_sfx_queue[0].sound);
            g_snd_sfx_queue[0].sound = SFX_NONE;
        } else if (g_snd_sfx_queue[1].sound != SFX_NONE) {
            snd_sfx_play(g_snd_sfx_queue[1].sound);
            g_snd_sfx_queue[1].sound = SFX_NONE;
        }
    }
}
/* @fragment CODE2:m37d20:15 */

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
