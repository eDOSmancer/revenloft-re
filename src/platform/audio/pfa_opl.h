/* @host */
/* pfa_opl.h - the one C interface of the audio engine to an OPL chip emulator (lane 5.D, docs/REFACTOR.md 6.6).
   Implemented in pfa_opl.cpp on top of ymfm (src/thirdparty/ymfm, BSD-3-Clause): OPL2 = ymfm::ym3812 at the Ad Lib
   clock 3579545 Hz, OPL3 = ymfm::ymf262 at 14318181 Hz; both produce one sample per 72 (OPL3: 288) clocks, 49716 Hz.
   Everything the engine needs from a chip: reset, a register write, and native-rate samples.  Levels: ymfm's OPL2
   output is the chip's sum shifted right by one (the YM3014 DAC input); the OPL3's channels A / B are halved here
   to match, so that the same notes are as loud on both and the OPL3 keeps headroom for the sample mixer. */
#ifndef PFA_OPL_H
#define PFA_OPL_H
#include <stdint.h>
#ifdef __cplusplus
extern "C" {
#endif

struct pfa_opl;                                             /* opaque; owned by the engine context */
struct pfa_opl *pfa_opl_create(int opl3);                   /* 0 on allocation failure */
void pfa_opl_destroy(struct pfa_opl *chip);
void pfa_opl_reset(struct pfa_opl *chip);
void pfa_opl_write(struct pfa_opl *chip, unsigned reg, unsigned value);     /* reg 0x000..0x0ff, OPL3 also 0x100..0x1ff */
void pfa_opl_sample(struct pfa_opl *chip, int32_t *left, int32_t *right);   /* the next native-rate sample */
uint32_t pfa_opl_clock(int opl3);                           /* input clock in Hz */
uint32_t pfa_opl_divider(int opl3);                         /* clocks per native sample */

#ifdef __cplusplus
}
#endif
#endif
