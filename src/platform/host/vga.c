/* @modular CODE1 CODE2 */
/* vga.c - the VGA of the host build (docs/REFACTOR.md 6.6, "Status: 5.C"): a model of the hardware that the
   video code (the mode-X C code src/platform/video/vga_modex.c) and the engine's C references of drawing
   assembler program directly, so that the same C code draws the same planes on a host.  Not a module of the DOS
   programs (no line of link/modular/<PROG>/order.txt: neither build compiles it); the host build (tools/port/hosttest.py) links it.
   What is modelled:
   - video memory: four planes of 64 KB behind the window 0xA0000..0xAFFFF (the graphics controller's memory map 1,
     the one the game uses); an access goes through vram.h (VRD8 / VWR8 / ...), the address is the DOS linear address
     and is never dereferenced.  A read loads the four latches and returns the read map's plane (read mode 0) or the
     colour compare result (read mode 1); a write goes through write mode 0 - 3 with set / reset, enable set / reset,
     rotate, function (replace, and, or, xor) and bit mask, into the planes the sequencer's map mask enables (chain 4
     is not modelled: the game unchains at once).  An access outside the window is counted and does nothing (a read
     returns 0 and leaves the latches) - the DOS machine's conventional memory is not modelled;
   - ports (inp / outp / inpw / outpw of Watcom's <conio.h>): sequencer 3C4h / 3C5h, graphics controller 3CEh / 3CFh,
     CRT controller 3D4h / 3D5h, the DAC 3C7h / 3C8h / 3C9h (256 x 3 six-bit values), miscellaneous output 3C2h /
     3CCh, input status 1 at 3DAh (bit 3, vertical retrace, and bit 0 alternate on every read, so that a wait for the
     start of a retrace ends); every other port reads 0 and ignores writes (counted);
   - BIOS int 10h (bios_video, the inline call of vga_modex.c): AH = 0 sets a mode (13h: the registers as the BIOS
     leaves them, memory cleared unless bit 7 of AL; 3: text, nothing else), AH = 0Fh returns the mode.
   pf_vga_plane() gives the test harness a plane's bytes (page CRCs).
   Lane 5.O: compiled with PF_VGA_LINEAR (the SDL direct build, the linear host configuration `make test HOST=1
   VIDEO=linear`) the video memory is a linear (chunky) buffer, one byte per pixel: offset o of plane p is pixel
   4o + p, so that the 80 bytes of a display row at offset r are the 320 pixels 4r .. 4r + 319 in order; the latches
   are the four pixels 4o .. 4o + 3.  Only the storage index differs (PIX below): every register, write mode and
   latch rule is the same text.  pf_vga_plane() then gathers the plane from the pixels (pixel x of a row lies in
   plane x & 3 at offset x >> 2), pf_vga_scanout() copies rows, pf_vga_pixels() gives the buffer
   (docs/refactor/native-inventory.md section 9).
   Lane 5.F: a machine model above the VGA (the SDL3 backend, src/platform/sdl/machine.c) may answer the ports the VGA
   does not decode (keyboard controller, interrupt controller, the input status register's timing) and the BIOS tick
   through the weak hooks pf_machine_in / pf_machine_out / pf_machine_bios_tick; a program without them (the host
   tests) behaves as described above.  pf_vga_scanout() is what the CRT controller shows: the display as the monitor
   gets it, for a window. */
#include <string.h>
#include <stdio.h>
#include <stdlib.h>

#if defined(PF_VGA_LINEAR)
static unsigned char pixels[4 * 0x10000];           /* lane 5.O: offset o of plane p at pixel 4o + p */
#define PIX(p, o) pixels[(unsigned)(o) << 2 | (unsigned)(p)]
#define VMEM      pixels
#else
static unsigned char plane[4][0x10000];
#define PIX(p, o) plane[p][o]
#define VMEM      plane
#endif
static unsigned char latch[4];
static unsigned char sc[8], gc[16], crtc[0x20], sc_idx, gc_idx, crtc_idx, misc_out = 0x63;
static unsigned char dac[256][3], dac_t[3]; static int dac_w, dac_r, dac_wc, dac_rc;
static unsigned status_reads, bios_mode = 3;
/* the bits a graphics controller register keeps (read back as written): set / reset, enable, colour compare and
   don't care 4 bits, read map select 2 */
static const unsigned char gc_bits[16] = { 0x0f, 0x0f, 0x0f, 0xff, 0x03, 0xff, 0xff, 0x0f, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff };
static unsigned long outside, other_ports;

/* the CRT controller registers 0 .. 18h the BIOS programs for mode 13h */
static const unsigned char crtc13[0x19] = { 0x5f, 0x4f, 0x50, 0x82, 0x54, 0x80, 0xbf, 0x1f, 0x00, 0x41, 0, 0, 0, 0, 0, 0,
                                            0x9c, 0x8e, 0x8f, 0x28, 0x40, 0x96, 0xb9, 0xa3, 0xff };
static void mode13_regs(void)
{
    memset(sc, 0, sizeof sc); memset(gc, 0, sizeof gc); memcpy(crtc, crtc13, sizeof crtc13);
    sc[2] = 0x0f; sc[4] = 0x0e;                     /* map mask: all planes; memory mode: chain 4, odd / even off */
    gc[5] = 0x40; gc[6] = 0x05; gc[7] = 0x0f; gc[8] = 0xff;
    misc_out = 0x63;
}

unsigned long pf_vga_outside_accesses(void) { return outside; }
#if defined(PF_VGA_LINEAR)
const unsigned char *pf_vga_plane(int p)
{
    static unsigned char buf[4][0x10000]; unsigned o; p &= 3;
    for (o = 0; o < 0x10000; o++) buf[p][o] = PIX(p, o);
    return buf[p];
}
unsigned char *pf_vga_pixels(void) { return pixels; }
/* the video interface's pixels of display page `page` of the 320 x 400 mode (include/pf_video.h, PF_VIDEO_LINEAR) */
unsigned char *pf_video_page_pixels(int page) { return pixels + ((unsigned long)page << 17); }
/* lane 5.S: the pixel at which display address addr (pf_video_page_base(page) + a byte column offset) begins:
   4 * its offset in the 64 KB window, the address's low 16 bits (include/pf_video.h) */
unsigned char *pf_video_address_pixels(unsigned long addr) { return pixels + ((addr & 0xffffUL) << 2); }
#else
const unsigned char *pf_vga_plane(int p) { return plane[p & 3]; }
#endif

static unsigned char rd(unsigned long a)
{
    unsigned o; int p; unsigned char r = 0;
    if (a < 0xa0000UL || a > 0xaffffUL) { outside++; return 0; }
    o = (unsigned)(a - 0xa0000UL);
    for (p = 0; p < 4; p++) latch[p] = PIX(p, o);
    if (!(gc[5] & 8)) return latch[gc[4] & 3];
    for (p = 0; p < 4; p++) {                       /* read mode 1: colour compare over the planes not "don't care" */
        unsigned char m = 0xff;
        if (gc[7] & (1 << p)) m &= (unsigned char)(gc[2] & (1 << p) ? latch[p] : ~latch[p]);
        r = p ? (unsigned char)(r & m) : m;
    }
    return r;
}

static void wr(unsigned long a, unsigned char v)
{
    unsigned o; int p, rot = gc[3] & 7, fn = (gc[3] >> 3) & 3, wm = gc[5] & 3; unsigned char x, bm = gc[8];
    if (a < 0xa0000UL || a > 0xaffffUL) { outside++; return; }
    o = (unsigned)(a - 0xa0000UL);
    if (wm == 1) { for (p = 0; p < 4; p++) if (sc[2] & (1 << p)) PIX(p, o) = latch[p]; return; }
    if (wm == 0 || wm == 3) v = (unsigned char)(v >> rot | v << ((8 - rot) & 7));
    if (wm == 3) { bm = (unsigned char)(bm & v); }
    for (p = 0; p < 4; p++) {
        if (!(sc[2] & (1 << p))) continue;
        if (wm == 0) x = gc[1] & (1 << p) ? (gc[0] & (1 << p) ? 0xff : 0) : v;
        else if (wm == 2) x = v & (1 << p) ? 0xff : 0;
        else x = gc[0] & (1 << p) ? 0xff : 0;
        if (wm != 3) {
            if (fn == 1) x &= latch[p]; else if (fn == 2) x |= latch[p]; else if (fn == 3) x ^= latch[p];
        }
        PIX(p, o) = (unsigned char)((x & bm) | (latch[p] & ~bm));
    }
}

unsigned long pf_vram_read(unsigned long addr, int width)
{
    unsigned long v = 0; int k;
    for (k = 0; k < width; k++) v |= (unsigned long)rd(addr + k) << (8 * k);
    return v;
}

void pf_vram_write(unsigned long addr, unsigned long value, int width)
{
    int k;
    for (k = 0; k < width; k++) wr(addr + k, (unsigned char)(value >> (8 * k)));
}

/* lane 5.F: the machine model's hooks (weak: absent in the host tests).  pf_machine_in returns 1 and *value if it
   answers the port (before the VGA decodes it), pf_machine_out 1 if it takes the write. */
extern int pf_machine_in(unsigned port, unsigned *value) __attribute__((weak));
extern int pf_machine_out(unsigned port, unsigned value) __attribute__((weak));
extern unsigned long pf_machine_bios_tick(void) __attribute__((weak));

unsigned inp(unsigned port)
{
    unsigned mv;
    if (pf_machine_in && pf_machine_in(port & 0xffff, &mv)) return mv & 0xff;
    switch (port & 0xffff) {
    case 0x3c4: return sc_idx;
    case 0x3c5: return sc[sc_idx & 7];
    case 0x3ce: return gc_idx;
    case 0x3cf: return gc[gc_idx & 15];
    case 0x3d4: return crtc_idx;
    case 0x3d5: return crtc[crtc_idx & 0x1f];
    case 0x3cc: return misc_out;
    case 0x3c7: return 3;                            /* DAC state: read mode */
    case 0x3c8: return (unsigned)dac_w;
    case 0x3c9: { unsigned v = dac[dac_r][dac_rc]; if (++dac_rc == 3) { dac_rc = 0; dac_r = (dac_r + 1) & 0xff; } return v; }
    case 0x3da: status_reads++; return status_reads & 1 ? 0x09 : 0x00;
    }
    other_ports++;
    return 0;
}

unsigned outp(unsigned port, unsigned value)
{
    unsigned char v = (unsigned char)value;
    if (pf_machine_out && pf_machine_out(port & 0xffff, value & 0xff)) return value;
    switch (port & 0xffff) {
    case 0x3c4: sc_idx = v; break;
    case 0x3c5: sc[sc_idx & 7] = (sc_idx & 7) == 2 ? (unsigned char)(v & 0x0f) : v; break;      /* map mask: 4 bits */
    case 0x3ce: gc_idx = v; break;
    case 0x3cf: gc[gc_idx & 15] = (unsigned char)(v & gc_bits[gc_idx & 15]); break;
    case 0x3d4: crtc_idx = v; break;
    case 0x3d5:                                     /* registers 0 .. 7 are write-protected while bit 7 of 11h is set */
        if ((crtc_idx & 0x1f) > 7 || !(crtc[0x11] & 0x80)) crtc[crtc_idx & 0x1f] = v;
        break;
    case 0x3c2: misc_out = v; break;
    case 0x3c7: dac_r = v; dac_rc = 0; break;
    case 0x3c8: dac_w = v; dac_wc = 0; break;
    case 0x3c9:                                     /* an entry changes when its third component is written */
        dac_t[dac_wc] = (unsigned char)(v & 0x3f);
        if (++dac_wc == 3) { memcpy(dac[dac_w], dac_t, 3); dac_wc = 0; dac_w = (dac_w + 1) & 0xff; }
        break;
    default: other_ports++; break;
    }
    return value;
}

/* lane 5.O: the register services of include/vram.h (VMAPMASK, VREADMAP, VGCMODE): the index and the value, as the
   outpw they stand for writes them (the index register is left at the index) */
void pf_vram_map_mask(unsigned m) { outp(0x3c4, 2); outp(0x3c5, m & 0xff); }
void pf_vram_read_map(unsigned p) { outp(0x3ce, 4); outp(0x3cf, p & 0xff); }
void pf_vram_gc_mode(unsigned m) { outp(0x3ce, 5); outp(0x3cf, m & 0xff); }

unsigned inpw(unsigned port) { return inp(port) | inp(port + 1) << 8; }
unsigned outpw(unsigned port, unsigned value) { outp(port, value & 0xff); outp(port + 1, (value >> 8) & 0xff); return value; }

/* int 10h, AX = ax (vga_modex.c bios_video): returns EAX */
unsigned long bios_video(unsigned long ax)
{
    unsigned ah = (unsigned)(ax >> 8) & 0xff, al = (unsigned)ax & 0xff;
    if (ah == 0) {
        bios_mode = al & 0x7f;
        if (bios_mode == 0x13) {
            mode13_regs();
            if (!(al & 0x80)) memset(VMEM, 0, sizeof VMEM);
        }
        return ax;
    }
    if (ah == 0x0f) return (ax & ~0xffffUL) | 80u << 8 | bios_mode;
    return ax;
}

/* the BIOS data area as far as the host keeps it: 49h the current mode; the timer tick at 6Ch: 0, as the integration
   runs pin it (nothing on the host advances it) unless a machine model counts it (pf_machine_bios_tick) */
unsigned char pf_bios_data8(unsigned off)
{
    if (off >= 0x6c && off < 0x70 && pf_machine_bios_tick) return (unsigned char)(pf_machine_bios_tick() >> (8 * (off - 0x6c)));
    return off == 0x49 ? (unsigned char)bios_mode : 0;
}
int pf_bios_data32(unsigned off)
{
    if (off == 0x6c && pf_machine_bios_tick) return (int)pf_machine_bios_tick();
    return off == 0x49 ? (int)bios_mode : 0;
}

__attribute__((constructor)) static void vga_init(void) { mode13_regs(); }

/* the block forms of vram.h (the tests' page fills and read-backs) */
void pf_vram_fill(unsigned long addr, int c, unsigned long n) { while (n--) wr(addr++, (unsigned char)c); }
void pf_vram_copy_to(unsigned long addr, const void *src, unsigned long n)
{
    const unsigned char *s = (const unsigned char *)src;
    while (n--) wr(addr++, *s++);
}
unsigned char *pf_vram_block(unsigned long addr, unsigned long n)
{
    static unsigned char buf[0x20000]; unsigned long k;
    if (n > sizeof buf) n = sizeof buf;
    for (k = 0; k < n; k++) buf[k] = rd(addr + k);
    return buf;
}

/* lane 5.F: the picture the CRT controller scans out of the planes, as 8-bit colour indices, a row of 320 pixels per
   scan line (the 640-dot / 25 MHz timing of modes 13h and X: the horizontal display end of 80 character clocks of
   four pixels in 256-colour mode, each byte address showing planes 0..3 in turn), and the DAC's 256 colours as 8-bit
   RGB (a 6-bit value v scaled to v << 2 | v >> 4).  Rows: the vertical display end + 1 scan lines (400 in both modes);
   a memory row is shown max scan line + 1 times (mode 13h: twice, the game's 320 x 400 mode X: once) and, with the
   CRTC's double scan bit 7 of register 9, twice that.  Addresses: from the start address (registers 0Ch / 0Dh), one
   memory row the offset register (13h) times 2 bytes on (byte mode as the game leaves it; word mode / doubleword
   mode change it: 2 bytes per offset unit in byte mode - mode control register 17h bit 6, the game's mode X -, 4 in
   word mode, 8 in doubleword mode - underline register 14h bit 6), wrapping at 64 KB; at the line compare scan line (18h, bit 4 of 07h, bit 6 of 09h) the address
   restarts at 0 (the split screen).  Not modelled: pixel panning, the attribute controller's palette (identity in
   256-colour mode), chain 4 (the game unchains), text modes (BIOS mode 3: no rows).  pix must hold 320 * maxrows bytes,
   rgb 768 (or 0); returns the rows written. */
int pf_vga_scanout(unsigned char *pix, int maxrows, unsigned char *rgb)
{
    unsigned start, offset, addr, row_addr, line_cmp, vde; int rows, rep, k, sl, x, p;
    if (rgb) for (k = 0; k < 256; k++) for (p = 0; p < 3; p++) rgb[3 * k + p] = (unsigned char)(dac[k][p] << 2 | dac[k][p] >> 4);
    if (bios_mode != 0x13) return 0;
    start = (unsigned)crtc[0x0c] << 8 | crtc[0x0d];
    offset = crtc[0x14] & 0x40 ? crtc[0x13] * 8u : crtc[0x17] & 0x40 ? crtc[0x13] * 2u : crtc[0x13] * 4u;
    line_cmp = crtc[0x18] | (crtc[7] & 0x10) << 4 | (crtc[9] & 0x40) << 3;
    vde = (crtc[0x12] | (crtc[7] & 0x02) << 7 | (crtc[7] & 0x40) << 3) + 1;
    rep = ((crtc[9] & 0x1f) + 1) * (crtc[9] & 0x80 ? 2 : 1);
    rows = (int)vde < maxrows ? (int)vde : maxrows;
    row_addr = start;
    for (sl = 0, k = 0; sl < rows; sl++) {
        if ((unsigned)sl == line_cmp) { row_addr = 0; k = 0; }
        addr = row_addr;
#if defined(PF_VGA_LINEAR)
        if (addr + 80 <= 0x10000) memcpy(pix + sl * 320, pixels + (addr << 2), 320);    /* a row copy */
        else
#endif
        for (x = 0; x < 320; x++) pix[sl * 320 + x] = PIX(x & 3, (addr + (unsigned)(x >> 2)) & 0xffff);
        if (++k == rep) { k = 0; row_addr = (row_addr + offset) & 0xffff; }
    }
    return rows;
}
/* lane 5.F: the CRT controller's start address (the page shown) */
unsigned pf_vga_start_address(void) { return (unsigned)crtc[0x0c] << 8 | crtc[0x0d]; }
