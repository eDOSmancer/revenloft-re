/* VGA helpers of the video tests (tests/vgat.c, linked with link=vgat.c): put the emulated VGA into the unchained
   256-colour memory layout of mode X, fill the four planes with a known pattern, and read them back.  No game
   symbols; C89, Watcom 9.5b and 10.0a.  Offsets are offsets into the 64 KB of a plane (0xA0000 = offset 0), not
   program addresses, so they may be printed. */
#ifndef VGAT_H
#define VGAT_H
void vt_modex(void);                        /* BIOS mode 13h, chain-4 off (sequencer 4 = 06h), GC 5 = 40h, GC 6 = 05h */
void vt_text(void);                         /* BIOS text mode 3 */
void vt_fill(unsigned long seed);           /* every byte of every plane = vt_pat(seed, plane, offset) */
unsigned char vt_pat(unsigned long seed, int plane, unsigned off);
int vt_get(int plane, unsigned off);        /* one byte of one plane (read map select) */
void vt_put(int plane, unsigned off, int v);
void vt_planes(int mask);                   /* sequencer map mask */
unsigned char *vt_mem(void);                /* the video memory, 0xA0000 as a near pointer */
/* compare the whole video memory (4 x 64 KB) with the pattern: number of changed bytes, CRC over the changed
   (plane, offset, value) triples, and the bounding box of the changed offsets per plane-independent row of 80 bytes;
   `inside` counts the changes within [lo, hi) rows lo_row..hi_row and byte columns lo_col..hi_col (all planes). */
typedef struct {
    long changed, inside;                   /* bytes changed; of these inside the box */
    unsigned long crc;                      /* CRC of the changed triples in plane-major order */
    long first, last;                       /* lowest / highest changed offset (-1 when none) */
} vt_diff;
void vt_compare(unsigned long seed, vt_diff *d, long row0, long row1, long col0, long col1, unsigned page_base);
/* CRC of a rectangle (all four planes, plane-major): rows row0..row1-1 of 80 bytes from page_base, byte columns col0..col1-1 */
unsigned long vt_crc_rect(unsigned page_base, int row0, int row1, int col0, int col1);
/* the pixel (x, y) of a page in mode-X layout: plane x & 3, byte page_base + y * 80 + x / 4 */
int vt_pixel(unsigned page_base, int x, int y);
#endif
