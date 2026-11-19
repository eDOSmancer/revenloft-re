/* @modular CODE2 */
#include "farproc.h"
#include "records.h"
#include "codes.h"
#include "c2clock.h"
#include "c2combat.h"
#include "c2eng.h"
#include "c2front.h"
#include "c2game.h"
#include "c2gfx.h"
#include "c2hud.h"
#include "c2items.h"
#include "c2level.h"
#include "c2menu.h"
#include "c2mon.h"
#include "c2party.h"
#include "c2pf.h"
#include "c2res.h"
#include "c2save.h"
#include "c2script.h"
#include "c2snd.h"
#include "c2spbook.h"
#include "c2spell.h"
#include "c2story.h"
#include "c2view.h"
#include "c2world.h"
#include <stdlib.h>
char *strcpy(char *, const char *);
#pragma intrinsic(strcpy)
/* @fragment CODE2:m2c0c0:6 */

extern void pf_file_seek(int, int, int), pf_file_read(void *, unsigned, int); extern int g_text_fd;
/* Reads string n from the open text file t into buf: offset table at n*4+4, 16-bit length, bytes stored XOR
   0xdc. */
void res_string_get(unsigned char *buf, int string_no)
{
    int offset; unsigned short length;
    pf_file_seek(string_no * 4 + 4, 0, g_text_fd);
    pf_file_read(&offset, 4, g_text_fd);
    pf_file_seek(offset, 0, g_text_fd);
    pf_file_read(&length, 2, g_text_fd);
    pf_file_read(buf, length, g_text_fd);
    buf[length] = 0;
    if (length) do buf[length - 1] ^= 0xdc; while (--length);
}
