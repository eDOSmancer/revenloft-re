/* @host */
// pfa_opl.cpp - thin C wrapper around the ymfm OPL2 / OPL3 cores (src/thirdparty/ymfm, BSD-3-Clause); the only C++
// of the audio engine (lane 5.D).  No timers, no IRQs, no busy flag: the AIL driver model never reads the chip.
#include "pfa_opl.h"
#include <new>
#include "ymfm_opl.h"

namespace {
struct quiet_interface : ymfm::ymfm_interface {};           // the defaults: no timers, no busy flag, no IRQ
}

struct pfa_opl {
    quiet_interface intf;
    int opl3;
    ymfm::ym3812 *opl2_chip;
    ymfm::ymf262 *opl3_chip;
};

extern "C" uint32_t pfa_opl_clock(int opl3) { return opl3 ? 14318181u : 3579545u; }
extern "C" uint32_t pfa_opl_divider(int opl3) { return opl3 ? 288u : 72u; }

extern "C" struct pfa_opl *pfa_opl_create(int opl3)
{
    pfa_opl *c = new (std::nothrow) pfa_opl;
    if (!c) return 0;
    c->opl3 = opl3 ? 1 : 0;
    c->opl2_chip = 0;
    c->opl3_chip = 0;
    if (c->opl3) c->opl3_chip = new (std::nothrow) ymfm::ymf262(c->intf);
    else c->opl2_chip = new (std::nothrow) ymfm::ym3812(c->intf);
    if (!c->opl2_chip && !c->opl3_chip) { delete c; return 0; }
    pfa_opl_reset(c);
    return c;
}

extern "C" void pfa_opl_destroy(struct pfa_opl *c)
{
    if (!c) return;
    delete c->opl2_chip;
    delete c->opl3_chip;
    delete c;
}

extern "C" void pfa_opl_reset(struct pfa_opl *c)
{
    if (c->opl3_chip) c->opl3_chip->reset();
    else c->opl2_chip->reset();
}

extern "C" void pfa_opl_write(struct pfa_opl *c, unsigned reg, unsigned value)
{
    if (c->opl3_chip) {
        if (reg & 0x100) c->opl3_chip->write_address_hi(static_cast<uint8_t>(reg));
        else c->opl3_chip->write_address(static_cast<uint8_t>(reg));
        c->opl3_chip->write_data(static_cast<uint8_t>(value));
    } else {
        if (reg & 0x100) return;                            // no second register array on an OPL2
        c->opl2_chip->write_address(static_cast<uint8_t>(reg));
        c->opl2_chip->write_data(static_cast<uint8_t>(value));
    }
}

extern "C" void pfa_opl_sample(struct pfa_opl *c, int32_t *left, int32_t *right)
{
    if (c->opl3_chip) {
        ymfm::ymf262::output_data out;
        c->opl3_chip->generate(&out, 1);
        *left = out.data[0] / 2;                            // channel A: register C0 bit 4 (halved: pfa_opl.h)
        *right = out.data[1] / 2;                           // channel B: register C0 bit 5
    } else {
        ymfm::ym3812::output_data out;
        c->opl2_chip->generate(&out, 1);
        *left = *right = out.data[0];
    }
}
