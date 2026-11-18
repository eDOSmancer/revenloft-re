#include "c1ail.h"
#include "c1pf.h"
#include "c1snd.h"
/* Digital sound effects of the title / character creation program, played through the AIL sound library:
   driver start-up and shutdown, playing and stopping a sample, reading sample blocks from resource files and
   a two-slot priority queue of pending effects. Main entry points: snd_sfx_init, snd_sfx_play,
   snd_sfx_queue / snd_sfx_flush_queue, snd_sfx_shutdown.
   NOTE: the database names of several globals at the end of the file do not fit their use:
   g_snd_sfx_q0_prio is the DOS sample buffer (linear address), g_snd_sfx_q1_id its real-mode address,
   g_snd_sfx_q1_prio its selector, g_snd_sfx_buf the AIL driver handle and g_snd_sfx_buf_seg the
   "effects enabled" flag; g_snd_sfx_q0_id[] is the queue. */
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
#pragma aux ail_startup modify [eax ebx ecx edx];
#pragma aux ail_register_driver modify [eax ebx ecx edx];
#pragma aux ail_shutdown modify [eax ebx ecx edx];
#pragma aux ail_describe_driver modify [eax ebx ecx edx];
#pragma aux ail_detect_device modify [eax ebx ecx edx];
#pragma aux ail_init_driver modify [eax ebx ecx edx];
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
    if (!g_snd_sfx_ready && (g_snd_sfx_q0_prio = pf_dosmem_alloc(SFX_BUFFER_SIZE, &g_snd_sfx_q1_id, &g_snd_sfx_q1_prio)) != 0) {
        fd = pf_file_open_read(name);
        if (fd == -1) pf_dosmem_free(g_snd_sfx_q1_prio);
        else {
            file_image = mem_alloc(pf_file_size(name));
            if (!file_image) {
                pf_dosmem_free(g_snd_sfx_q1_prio);
                return;
            }
            pf_file_read(file_image, pf_file_size(name), fd);
            pf_file_close(fd);
            driver_image = lx_load(file_image, 5, 0);
            if (!driver_image) {
                pf_dosmem_free(g_snd_sfx_q1_prio);
                mem_free(file_image);
                return;
            }
            mem_free(file_image);
            ail_startup();
            g_snd_sfx_buf = ail_register_driver(driver_image);
            if (g_snd_sfx_buf == -1) {
                pf_dosmem_free(g_snd_sfx_q1_prio);
                ail_shutdown(0);
                return;
            }
            if (ail_describe_driver(g_snd_sfx_buf)->type != AIL_TYPE_DIGITAL) {
                ail_shutdown(0);
                pf_dosmem_free(g_snd_sfx_q1_prio);
                return;
            }
            if (!ail_detect_device(g_snd_sfx_buf, io_addr, irq, dma, drq)) {
                ail_shutdown(0);
                pf_dosmem_free(g_snd_sfx_q1_prio);
                return;
            }
            ail_init_driver(g_snd_sfx_buf, io_addr, irq, dma, drq);
            g_snd_sfx_ready = 1;
        }
    }
}

/* Shuts the sound effects down if they are running: stops the sample, releases the driver handle,
   frees the DOS sample buffer and clears g_snd_sfx_ready. */
extern void pf_dosmem_free(int);
#pragma aux ail_release_driver_handle modify [eax ebx ecx edx];
extern int g_snd_sfx_ready, g_snd_sfx_buf; extern unsigned short g_snd_sfx_q1_prio;
void snd_sfx_shutdown(void) { if (g_snd_sfx_ready) { snd_sfx_stop(); ail_release_driver_handle(g_snd_sfx_buf); pf_dosmem_free(g_snd_sfx_q1_prio); g_snd_sfx_ready = 0; } }

/* Plays the sound effect resource `sound` (of type g_snd_sfx_res_type: a size word followed by the VOC
   data) if effects are running and enabled: stops the current sample, copies the data into the DOS sample
   buffer, formats it as a VOC file for the driver, registers the buffer and starts the playback. */
void *memcpy(void *, const void *, unsigned);
extern int *res_get(int, int); extern void snd_sfx_stop(void);

#pragma aux ail_format_voc_file modify [eax ebx ecx edx];
#pragma aux ail_register_sound_buffer modify [eax ebx ecx edx];
#pragma aux ail_start_digital_playback modify [eax ebx ecx edx];
extern int g_snd_sfx_ready, g_snd_sfx_res_type, g_snd_sfx_buf, g_snd_sfx_q1_id; extern char g_snd_sfx_buf_seg; extern void *g_snd_sfx_q0_prio;
void snd_sfx_play(int sound)
{
    int *data; int *block; int size;
    if (g_snd_sfx_ready && g_snd_sfx_buf_seg) {
        block = res_get(sound, g_snd_sfx_res_type);
        size = *block; data = block + 1;
        snd_sfx_stop();
        memcpy(g_snd_sfx_q0_prio, data, size);
        ail_format_voc_file(g_snd_sfx_buf, g_snd_sfx_q0_prio, -1);
        ail_register_sound_buffer(g_snd_sfx_buf, g_snd_sfx_q0_prio, g_snd_sfx_q1_id, -1);
        ail_start_digital_playback(g_snd_sfx_buf);
    }
}

/* Stops the sample that is playing, if any (effects running and the driver reports status 2). */
extern int ail_digital_playback_status(int); extern void ail_stop_digital_playback(int);
#pragma aux ail_digital_playback_status modify [eax ebx ecx edx];
#pragma aux ail_stop_digital_playback modify [eax ebx ecx edx];

void snd_sfx_stop(void) { if (g_snd_sfx_ready && ail_digital_playback_status(g_snd_sfx_buf) == AIL_DIGITAL_PLAYING) ail_stop_digital_playback(g_snd_sfx_buf); }

/* Reads a sound block from the file `fd`: a size word, then that many bytes of data. Allocates size + 4
   bytes, stores the size in the first word and the data behind it. Returns the block, or 0 when the
   effects are not running (nothing is read then). `res` (the resource entry) is unused. */
extern int pf_file_read(void *, int, int); extern int *mem_alloc(int); extern int g_snd_sfx_ready;
int *snd_sfx_read_block(int res, int fd) { volatile int size; int *block; if (g_snd_sfx_ready) { pf_file_read((void *)&size, 4, fd); block = mem_alloc(size + 4); *block = size; pf_file_read(block + 1, size, fd); return block; } return 0; }

/* Frees a sound block from snd_sfx_read_block (only when the effects are running and `block` is not 0). */
void snd_sfx_free_block(int block) { if (g_snd_sfx_ready && block) mem_free((void *)block); }

#pragma aux ail_digital_playback_status modify [eax ebx ecx edx];

extern int g_snd_sfx_ready, g_snd_sfx_buf; extern unsigned char g_snd_sfx_buf_seg;
/* One slot of the two-slot effect queue: the sound resource (SFX_NONE = empty), an argument of snd_sfx_queue
   of unknown purpose, and the priority (a smaller number wins). */
struct sfx_queue_entry { int sound, unk_04, priority; }; extern struct sfx_queue_entry g_snd_sfx_q0_id[];

/* Enables (`on` != 0) or disables the sound effects; disabling stops a sample that is playing. */
void snd_sfx_set_enabled(unsigned char on)
{
    g_snd_sfx_buf_seg = on;
    if (g_snd_sfx_ready && !g_snd_sfx_buf_seg) snd_sfx_stop();
}

/* Sets the resource type under which snd_sfx_play looks up sound effect blocks. */
void snd_sfx_set_res_type(int res_type) { g_snd_sfx_res_type = res_type; }

/* Returns non-zero while a sample is playing (0 when the effects are not running). */
int snd_sfx_is_playing(void)
{
    if (g_snd_sfx_ready) return ail_digital_playback_status(g_snd_sfx_buf) == AIL_DIGITAL_PLAYING;
    return 0;
}

/* Queues the sound `sound` in queue slot `slot` (0 or 1) with priority `priority`, unless the slot already
   holds a sound of a smaller priority number (higher priority); an equal or larger one is replaced.
   `unk_b` is stored in the slot as is. Does nothing when the effects are not running. */
void snd_sfx_queue(int sound, int unk_b, int slot, int priority)
{
    int ok;
    if (g_snd_sfx_ready) {
        ok = 1;
        if (g_snd_sfx_q0_id[slot].sound != SFX_NONE && g_snd_sfx_q0_id[slot].priority < priority) ok = 0;
        if (ok) {
            g_snd_sfx_q0_id[slot].sound = sound;
            g_snd_sfx_q0_id[slot].unk_04 = unk_b;
            g_snd_sfx_q0_id[slot].priority = priority;
        }
    }
}

/* Empty function (apparently a stub for queueing with a stereo position). */
void snd_sfx_queue_pan_stub(void)
{
}

/* Plays the queued sound effects and empties the queue: if both slots are filled the one with the smaller
   priority number is played (slot 1 on a tie), if only one slot is filled that one. Does nothing when
   the effects are not running. */
void snd_sfx_flush_queue(void)
{
    if (g_snd_sfx_ready) {
        if (g_snd_sfx_q0_id[0].sound != SFX_NONE && g_snd_sfx_q0_id[1].sound != SFX_NONE) {
            if (g_snd_sfx_q0_id[0].priority < g_snd_sfx_q0_id[1].priority) snd_sfx_play(g_snd_sfx_q0_id[0].sound);
            else snd_sfx_play(g_snd_sfx_q0_id[1].sound);
            g_snd_sfx_q0_id[1].sound = SFX_NONE;
            g_snd_sfx_q0_id[0].sound = SFX_NONE;
        } else if (g_snd_sfx_q0_id[0].sound != SFX_NONE) {
            snd_sfx_play(g_snd_sfx_q0_id[0].sound);
            g_snd_sfx_q0_id[0].sound = SFX_NONE;
        } else if (g_snd_sfx_q0_id[1].sound != SFX_NONE) {
            snd_sfx_play(g_snd_sfx_q0_id[1].sound);
            g_snd_sfx_q0_id[1].sound = SFX_NONE;
        }
    }
}

int g_snd_sfx_ready = 0;
int g_snd_sfx_res_type = 0;
struct sfx_queue_entry g_snd_sfx_q0_id[2] = { -1, -1, -1, -1, -1, -1 };
void *g_snd_sfx_q0_prio = 0;
int g_snd_sfx_q1_id = 0;
unsigned short g_snd_sfx_q1_prio = 0;
unsigned char g_pad_00032f72[2] = { 0x20, 0x75 };   /* STANDIN: two filler bytes before the next object (alignment padding in the original image; they hold leftover compiler buffer contents) */
int g_snd_sfx_buf = 0;
char g_snd_sfx_buf_seg = 1;
unsigned char g_snd_sfx_buf_sel[15] = { 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0 };   /* no name in the sources: 15 bytes after the driver handle, never referenced */
