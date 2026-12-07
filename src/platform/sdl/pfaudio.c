/* @host */
/* pfaudio.c - the sound interface include/pf_audio.h on the portable audio engine (lanes 5.F, 5.N; src/platform/audio,
   pfa_*).  Compiled once per program with the program's names (tools/port/sdlprog.py, as glue.c and native.c), so each
   pf_audio_ function here is the function the game's music and sound-effect modules call (src/engine/audio/music.c,
   sfx.c); no symbol is renamed after the compile.  The state the two programs share - the engine, its lock, the
   drivers the running program registered, the trace - is pfaudio_core.c's (linked once).  Each call maps one to one:

     pf_audio_startup / pf_audio_shutdown         -                     (the engine runs from the program's start)
     pf_audio_register_driver                     -                     a handle: the program's first registration is
                                                                        the digital driver when the configuration has
                                                                        one (sys_init initialises sound effects first),
                                                                        the next the music driver
     pf_audio_describe_driver                     -                     type 2 (digital) / 3 (XMIDI)
     pf_audio_detect_device / pf_audio_init_driver  -                   found / nothing to do
     pf_audio_release_driver                      pfa_seq_stop / pfa_voc_stop of what plays on it
     pf_audio_state_table_size                    -                     0x100 (the game allocates it, the engine keeps
                                                                        its own state)
     pf_audio_timbre_cache_size                   -                     3584 (AIL's DEF_TC_SIZE: the engine's cache)
     pf_audio_define_timbre_cache                 -
     pf_audio_register_sequence                   pfa_seq_register      the XMIDI file's size from its IFF chunks
     pf_audio_release_sequence                    pfa_seq_release
     pf_audio_timbre_request / _install_timbre    pfa_timbre_request / pfa_timbre_install
     pf_audio_start / stop / resume_sequence      pfa_seq_start / pfa_seq_stop / pfa_seq_resume
     pf_audio_sequence_status / _sequence_volume  pfa_seq_status / pfa_seq_volume
     pf_audio_set_sequence_volume / _tempo        pfa_seq_set_volume / pfa_seq_set_tempo
     pf_audio_format_voc_file                     -                     (the engine reads the file as it is)
     pf_audio_play_voc_file                       pfa_voc_load          AIL's play_VOC_file (driver function 7Bh); the
                                                                        file's extent: its DOS memory block
     pf_audio_start / stop_digital                pfa_voc_start / pfa_voc_stop
     pf_audio_digital_status                      pfa_voc_status
     pf_audio_load_driver                         -                     a stand-in image (nothing of the driver runs;
                                                                        on DOS CODE.1's lx.c / CODE.2's ail.asm loader)

   Every call that touches the engine takes the engine's lock with the event delivery held (pfsdl_audio_enter: on the
   machine the interrupt flag cleared, on the direct backend a held section whose end is an entry point of the
   delivery - so the busy waits of music.c on a status reach one on every pass); without an engine (no audio device)
   the calls answer as a driver that plays nothing and ends at once.  A trace (pfsdl_audio_trace) gets one line per
   call. */
#include <stddef.h>
#include "pfa.h"
#include "pfaudio.h"
/* the program's declarations of the calls (c1ail.h / c2ail.h, which include pf_audio.h): the definitions below are
   checked against them; the two calls whose type differs per program get the program's type */
#if PF_PROG == 1
#include "c1ail.h"
#define TIMBRE_T unsigned short
#define LOADER_ARGS char *image, int flags, char *dst
#else
#include "c2ail.h"
#define TIMBRE_T int
#define LOADER_ARGS void *image, int flags, int dst
#endif

#define A (pfsdl_audio.engine)
static struct pf_audio_driver_info info[2] = { { 0x200, PF_AUDIO_DRIVER_DIGITAL }, { 0x200, PF_AUDIO_DRIVER_XMIDI } };
static int stand_in[4];                     /* what pf_audio_load_driver returns: an image nothing runs */

void pf_audio_startup(void) { pfsdl_audio_tr("pf_audio_startup", 0, 0, 0, 0, 0); }
void pf_audio_shutdown(int msg) { pfsdl_audio_tr("pf_audio_shutdown %ld", msg, 0, 0, 0, 0); }
void *pf_audio_load_driver(LOADER_ARGS) { (void)image; (void)flags; (void)dst; return stand_in; }
int pf_audio_register_driver(void *image)
{
    int h = pfsdl_audio.nreg++;
    (void)image;
    if (h == 0 && pfsdl_audio.config && (pfsdl_audio.config[0x14] | pfsdl_audio.config[0x15])) pfsdl_audio.sfx_handle = h; else pfsdl_audio.music_handle = h;
    pfsdl_audio_tr(h == pfsdl_audio.sfx_handle ? "pf_audio_register_driver -> %ld (digital)" : "pf_audio_register_driver -> %ld (music)", h, 0, 0, 0, 0);
    return h;
}
struct pf_audio_driver_info *pf_audio_describe_driver(int h) { return &info[h == pfsdl_audio.sfx_handle ? 0 : 1]; }
int pf_audio_detect_device(int h, int io, int irq, int dma, int drq) { (void)h; (void)io; (void)irq; (void)dma; (void)drq; return 1; }
void pf_audio_init_driver(int h, int io, int irq, int dma, int drq) { (void)io; (void)irq; (void)dma; (void)drq; pfsdl_audio_tr("pf_audio_init_driver %ld", h, 0, 0, 0, 0); }
void pf_audio_release_driver(int h)
{
    unsigned f = pfsdl_audio_enter(); int k;
    if (A && h == pfsdl_audio.music_handle) for (k = 0; k < PFA_NSEQS; k++) pfa_seq_stop(A, k);
    if (A && h == pfsdl_audio.sfx_handle) pfa_voc_stop(A);
    pfsdl_audio_leave(f);
    pfsdl_audio_tr("pf_audio_release_driver %ld", h, 0, 0, 0, 0);
}
int pf_audio_state_table_size(int h) { (void)h; return 0x100; }
int pf_audio_timbre_cache_size(int h) { (void)h; return 3584; }
void pf_audio_define_timbre_cache(int h, void *cache, int size) { (void)h; (void)cache; (void)size; }

int pf_audio_register_sequence(int drv, void *xmidi, int seq_num, void *state, int ctrl)
{
    unsigned f = pfsdl_audio_enter(); int h = -1;
    (void)state; (void)ctrl;
    if (A) h = pfa_seq_register(A, xmidi, pfsdl_iff_size(xmidi, pfsdl_audio_extent(xmidi)), seq_num);
    pfsdl_audio_leave(f);
    pfsdl_audio_tr("pf_audio_register_sequence %ld %ld -> pfa_seq_register = %ld", drv, seq_num, h, 0, 0);
    return h;
}
/* the four sequence calls without a result (each name written out: the build translates whole names to the
   program's, a name pasted together by the preprocessor would not be) */
#define SEQ_CALL(call, line) { unsigned f = pfsdl_audio_enter(); if (A) call(A, h); pfsdl_audio_leave(f); pfsdl_audio_tr(line, drv, h, 0, 0, 0); }
void pf_audio_release_sequence(int drv, int h) SEQ_CALL(pfa_seq_release, "pf_audio_release_sequence %ld %ld -> pfa_seq_release")
void pf_audio_start_sequence(int drv, int h) SEQ_CALL(pfa_seq_start, "pf_audio_start_sequence %ld %ld -> pfa_seq_start")
void pf_audio_stop_sequence(int drv, int h) SEQ_CALL(pfa_seq_stop, "pf_audio_stop_sequence %ld %ld -> pfa_seq_stop")
void pf_audio_resume_sequence(int drv, int h) SEQ_CALL(pfa_seq_resume, "pf_audio_resume_sequence %ld %ld -> pfa_seq_resume")
int pf_audio_sequence_status(int drv, int h)
{
    unsigned f = pfsdl_audio_enter(); int r = PFA_SEQ_DONE;
    if (A) r = pfa_seq_status(A, h);
    pfsdl_audio_leave(f);
    pfsdl_audio_tr("pf_audio_sequence_status %ld %ld -> pfa_seq_status = %ld", drv, h, r, 0, 0);
    return r;
}
int pf_audio_sequence_volume(int drv, int h)
{
    unsigned f = pfsdl_audio_enter(); int r = 0;
    if (A) r = pfa_seq_volume(A, h);
    pfsdl_audio_leave(f);
    pfsdl_audio_tr("pf_audio_sequence_volume %ld %ld -> pfa_seq_volume = %ld", drv, h, r, 0, 0);
    return r;
}
void pf_audio_set_sequence_volume(int drv, int h, int vol, int ms)
{
    unsigned f = pfsdl_audio_enter();
    if (A) pfa_seq_set_volume(A, h, vol, ms);
    pfsdl_audio_leave(f);
    pfsdl_audio_tr("pf_audio_set_sequence_volume %ld %ld %ld %ld -> pfa_seq_set_volume", drv, h, vol, ms, 0);
}
void pf_audio_set_sequence_tempo(int drv, int h, int pct, int ms)
{
    unsigned f = pfsdl_audio_enter();
    if (A) pfa_seq_set_tempo(A, h, pct, ms);
    pfsdl_audio_leave(f);
    pfsdl_audio_tr("pf_audio_set_sequence_tempo %ld %ld %ld %ld -> pfa_seq_set_tempo", drv, h, pct, ms, 0);
}
TIMBRE_T pf_audio_timbre_request(int drv, int h)
{
    unsigned f = pfsdl_audio_enter(); unsigned r = PF_AUDIO_TIMBRE_NONE;
    if (A) r = pfa_timbre_request(A, h);
    pfsdl_audio_leave(f);
    pfsdl_audio_tr("pf_audio_timbre_request %ld %ld -> pfa_timbre_request = %04lx", drv, h, (long)r, 0, 0);
    return (TIMBRE_T)r;
}
void pf_audio_install_timbre(int drv, int bank, int patch, void *timbre)
{
    unsigned f = pfsdl_audio_enter();
    if (A) pfa_timbre_install(A, bank, patch, timbre);
    pfsdl_audio_leave(f);
    pfsdl_audio_tr("pf_audio_install_timbre %ld %ld %ld -> pfa_timbre_install", drv, bank, patch, 0, 0);
}
void pf_audio_format_voc_file(int drv, void *voc, int block) { (void)voc; pfsdl_audio_tr("pf_audio_format_voc_file %ld %ld", drv, block, 0, 0, 0); }
void pf_audio_play_voc_file(int drv, void *voc, int seg, int block)
{
    unsigned f = pfsdl_audio_enter(); int r = 0;
    (void)seg;
    if (A) r = pfa_voc_load(A, voc, pfsdl_audio_extent(voc), block);
    pfsdl_audio_leave(f);
    pfsdl_audio_tr("pf_audio_play_voc_file %ld %ld -> pfa_voc_load = %ld", drv, block, r, 0, 0);
}
void pf_audio_start_digital(int drv) { unsigned f = pfsdl_audio_enter(); if (A) pfa_voc_start(A); pfsdl_audio_leave(f); pfsdl_audio_tr("pf_audio_start_digital %ld -> pfa_voc_start", drv, 0, 0, 0, 0); }
void pf_audio_stop_digital(int drv) { unsigned f = pfsdl_audio_enter(); if (A) pfa_voc_stop(A); pfsdl_audio_leave(f); pfsdl_audio_tr("pf_audio_stop_digital %ld -> pfa_voc_stop", drv, 0, 0, 0, 0); }
int pf_audio_digital_status(int drv)
{
    unsigned f = pfsdl_audio_enter(); int r = PFA_DAC_DONE;
    if (A) r = pfa_voc_status(A);
    pfsdl_audio_leave(f);
    pfsdl_audio_tr("pf_audio_digital_status %ld -> pfa_voc_status = %ld", drv, r, 0, 0, 0);
    return r;
}
