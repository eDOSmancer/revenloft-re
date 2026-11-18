/* Hardware helpers of the interrupt-level tests (docs/REFACTOR.md 5.8, task 0.8b): tests/hw.c, linked with
   link=hw.c.  No game symbols; compiled -3s -s like the drivers (safe in handler context). */
#ifndef HW_H
#define HW_H
void hw_pic_mask(int bits);                 /* set the master PIC's mask register (bit 0 IRQ0, bit 1 IRQ1) */
int hw_pic_get(void);                       /* the master PIC's mask register */
void hw_kbc_wait(void);                     /* wait until the keyboard controller takes a byte */
void hw_inject(int sc);                     /* 8042 command D2h: put sc into the keyboard output buffer (port 60h) */
void hw_kbc_drain(void);                    /* read port 60h until the output buffer is empty */
int hw_rtc_reg(int r);                      /* read a CMOS register with interrupts off */
int hw_rtc_sec(void);                       /* RTC seconds (BCD), not during an update, read twice the same */
int hw_rtc_elapsed(int s0);                 /* seconds since s0 (0..30; the emulator's RTC flickers around a change) */
unsigned hw_pit(void);                      /* latched count of PIT counter 0 */
void hw_pit_divisor(unsigned d);            /* program counter 0, mode 3, divisor d (0 = 65536) */
long hw_bios_ticks(void);                   /* BIOS tick count 0040:006C */
long hw_ticks_in_seconds(int (*ticks)(void), int n);    /* ticks counted over n RTC seconds */
long hw_wraps_per_ticks(int (*ticks)(void), int n);     /* reloads of PIT counter 0 while ticks() advances by n */
#endif
