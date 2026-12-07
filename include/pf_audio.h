/* pf_audio.h - the platform interface: sound (docs/REFACTOR.md 4.3; phase 3 step 3.1, phase 5 lane 5.N).

   The music and sound-effect modules (src/engine/audio/music.c, sfx.c; sys.c and the DOS mouse reset call shutdown)
   ask for sound at the level of the AIL/32 driver calls the game was written against (Miles Design's Audio Interface
   Library, version 2): one call of this interface is one call of AIL's API, with AIL's arguments, results and order.
   Owner's decision of 2026-12-07: the interface models that call level, so every backend maps it one to one:
     DOS     the AIL/32 run-time itself (src/thirdparty/ail/ail.asm, CODE.1's driver loader src/thirdparty/ail/lx.c):
             its entry points carry these names (link/modular/renames.txt, step 5.N), so the game's objects are the
             original's; each entry puts the driver function number in eax and calls the loaded driver;
     SDL     src/platform/sdl/pfaudio.c on the portable audio engine (src/platform/audio, pfa_*), compiled once per
             program, for the machine and the direct build alike;
     fake    the unit tests' logged fakes (tests/engine/audio/t_snd.c, t_sys2.c, ...: one log line per call, with the
             AIL call names of tests/expected/<prog>/snd.txt); the integration and host runs configure no sound device,
             so no call is made.

   Declarations: the symbol database gives each name an original per program, and a header both programs include may
   only hold names that mean one symbol (names.py check; as pf_video.h): the calls are declared per program in c1ail.h /
   c2ail.h (which include this header), with each program's type; the calling convention pragmas (`#pragma aux ...
   modify [eax ebx ecx edx]`, CODE.2's cdecl entries) stay with the callers - they are the DOS build's, and the original
   objects depend on them.  This header holds the contract, the values and the record.

   Units and conventions (AIL's):
   - drv: a driver handle, 0..15, from pf_audio_register_driver; -1 = refused.  The game registers at most two: the
     digital driver (sound effects, first when configured) and the XMIDI music driver.
   - seq: a sequence handle from pf_audio_register_sequence, valid until pf_audio_release_sequence; the game keeps one
     per song slot (8).  The XMIDI data and the state table passed at registration stay in place while the handle lives
     (the game keeps them in DOS memory, pf_dosmem_alloc).
   - volume: percent, 0..127 (100 = the song's own level); tempo: percent (100 = the song's own); ms: the time over
     which a new volume / tempo is reached, 0 = at once.
   - a VOC image stays in place while it plays (the game's sample buffer).
   - status: PF_AUDIO_SEQ_* / PF_AUDIO_DAC_* below.  A sequence that played to its end reports DONE until it is
     started again; one registered and not started, or stopped, STOPPED.
   - context: every call is made from the program's thread, never from the tick or another interrupt context (the game
     makes none from clock_on_tick / mouse_on_event).  On DOS AIL's own timer interrupt services the drivers, so a
     status read in a loop changes while the loop runs: the four waits of music.c (`while (status != DONE)`, `while
     (volume)`, both programs) and the voice waits (snd_sfx_is_playing) rely on it.  A backend must let them end: the
     SDL implementation renders on its audio thread, and every call that reads the engine takes its lock with the
     event delivery held and releases both - an entry point of the delivery on every pass.

   The calls (types as both programs declare them; the two that differ are marked):

   the run-time and the drivers
     void *pf_audio_load_driver(image, int flags, dst)   make a driver image (an LX executable, A32*.DLL, read into
                     memory by the caller) ready to register; flags 5 = image in memory, allocate the destination;
                     returns the loaded image, 0 on failure.  CODE.1 (char *, int, char *): the C loader lx.c; CODE.2
                     (void *, int, int): ail.asm's loader.  Elsewhere a stand-in image (no driver code runs).
     void pf_audio_startup(void)                         start the run-time (before the first registration)
     void pf_audio_shutdown(int msg)                     shut every driver down, stop the run-time; msg 0
     int  pf_audio_register_driver(void *image)          a driver handle, -1 refused
     void pf_audio_release_driver(int drv)               stop what plays on it; the handle is free again
     struct pf_audio_driver_info *pf_audio_describe_driver(int drv)     the driver's record (lives with the driver)
     int  pf_audio_detect_device(int drv, int io, int irq, int dma, int drq)   non-zero: the device answers there
     void pf_audio_init_driver(int drv, int io, int irq, int dma, int drq)     start the driver on it
   music: XMIDI sequences
     int  pf_audio_state_table_size(int drv)             bytes of one sequence state table (the caller allocates)
     int  pf_audio_timbre_cache_size(int drv)            bytes the driver wants for its timbre cache, 0 = none
     void pf_audio_define_timbre_cache(int drv, void *cache, int size)  hand it that cache
     int  pf_audio_register_sequence(int drv, void *xmidi, int seq_num, void *state, int ctrl)
                                                         sequence seq_num of the XMIDI file: a handle, -1 refused
     void pf_audio_release_sequence(int drv, int seq)    the handle is free (its data may go)
     pf_audio_timbre_request(int drv, int seq)           the next timbre the sequence needs that the driver does not
                     hold, bank << 8 | patch; PF_AUDIO_TIMBRE_NONE when none is missing.  CODE.1 unsigned short,
                     CODE.2 int.  The game asks until NONE and installs each from its timbre library (the request /
                     install loop of snd_music_load_song), before the sequence starts.
     void pf_audio_install_timbre(int drv, int bank, int patch, void *timbre)  copied by the driver
     void pf_audio_start_sequence(int drv, int seq)      from the beginning
     void pf_audio_stop_sequence(int drv, int seq)       notes off; the position is kept
     void pf_audio_resume_sequence(int drv, int seq)     go on after a stop
     int  pf_audio_sequence_status(int drv, int seq)     PF_AUDIO_SEQ_*
     int  pf_audio_sequence_volume(int drv, int seq)     the current volume (during a ramp: where it is)
     void pf_audio_set_sequence_volume(int drv, int seq, int volume, int ms)
     void pf_audio_set_sequence_tempo(int drv, int seq, int tempo, int ms)
   digital sound: VOC files
     void pf_audio_format_voc_file(int drv, void __far *voc, int block)   prepare the image (block -1: all)
     void pf_audio_play_voc_file(int drv, void __far *voc, int seg, int block)   AIL's play_VOC_file (driver
                     function 7Bh): load the image for playback from block (-1: the first); seg = its real-mode
                     segment (the game's DOS block); not started; status STOPPED
     void pf_audio_start_digital(int drv)                start what play_voc_file loaded
     void pf_audio_stop_digital(int drv)
     int  pf_audio_digital_status(int drv)               PF_AUDIO_DAC_* */
#ifndef PF_AUDIO_H
#define PF_AUDIO_H

/* ---- the machine: speaker and mixer (lane 3.1) ----------------------------------------------------------------- */
extern void pf_speaker_on(unsigned hz);                    /* PC speaker tone (the beep) */
extern void pf_speaker_off(void);
extern void pf_mixer_write(int io_base, int reg, int value);   /* a mixer register of the sound card at io_base */

/* ---- values -------------------------------------------------------------------------------------------------------- */
#define PF_AUDIO_SEQ_STOPPED  0         /* pf_audio_sequence_status: registered and not started, or stopped */
#define PF_AUDIO_SEQ_PLAYING  1         /* playing */
#define PF_AUDIO_SEQ_DONE     2         /* played to its end */
#define PF_AUDIO_DAC_STOPPED  0         /* pf_audio_digital_status: loaded and not started, stopped, or nothing loaded */
#define PF_AUDIO_DAC_PAUSED   1         /* paused (AIL's pause call; the game never makes it) */
#define PF_AUDIO_DAC_PLAYING  2         /* playing */
#define PF_AUDIO_DAC_DONE     3         /* played to its end */
#define PF_AUDIO_DRIVER_DIGITAL 2       /* pf_audio_describe_driver()->type: a digital (VOC) driver */
#define PF_AUDIO_DRIVER_XMIDI   3       /* an XMIDI music driver */
#define PF_AUDIO_TIMBRE_NONE  0xffff    /* pf_audio_timbre_request: no timbre missing */

/* what pf_audio_describe_driver returns (AIL's driver description; the game reads `type`; lane 4.T4's record) */
struct pf_audio_driver_info { int min_api_version, type; };

#endif
