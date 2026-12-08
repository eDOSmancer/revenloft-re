/* tools/port/long32.h - force-included (-include) by tools/port/sdlprog.py --bits=64 (lane 5.U) into a shared object
   whose functions the game calls with its 32-bit `long` (src/platform/host/vga.c: pf_vram_read / _write ..., VGA
   addresses and values): the host C library's headers first, at their own widths, then `long` as the game has it
   (tools/port/compat.h PORT_LONG32), so that both sides of each prototype agree (docs/refactor/bits64-inventory.md
   section 4 item 1). */
#ifndef PORT_LONG32_H
#define PORT_LONG32_H
#include <stddef.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <signal.h>
#include <unistd.h>
#define long int
#endif
