/* pf_audio.h - the platform interface: sound devices (docs/REFACTOR.md 4.3, phase 3 step 3.1).  The music and
   sample drivers are the AIL/32 run-time (src/thirdparty/ail, include/snd.h); what the game asks of the machine
   besides them is here.  Backend: src/platform/dos/services.c. */
#ifndef PF_AUDIO_H
#define PF_AUDIO_H

extern void pf_speaker_on(unsigned hz);                    /* PC speaker tone (the beep) */
extern void pf_speaker_off(void);
extern void pf_mixer_write(int io_base, int reg, int value);   /* a mixer register of the sound card at io_base */

#endif
